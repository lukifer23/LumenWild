#pragma once
// Boards ride just above the highest water voxel. A board has a broader
// body than a swimmer. Respect its corners on both axes, even in a dash.
enum { SKIFF_RAMP=12, DASH_RECHARGE=72, DASH_LEN=17, COUNTDOWN=90, RACE_CUTOFF=30*300 };
typedef struct { int x,z; } Buoy;
static const Buoy channel[]={
  {132,100},{137,134},{174,131},{216,132},{248,152},{250,194},{238,237},
  {191,250},{148,242},{132,200},{134,158},{130,120},{134,86},{134,64}
};
static float to_buoy(V q,int index) {
  return hypotf(q.x-(channel[index].x+.5f),q.z-(channel[index].z+.5f));
}
static bool on_water(V q) {
  return get(add(q,v(0,-.1f,0)))==SEA && get(q)==AIR;
}
static bool board_space(Player *p,V q) {
  return on_water(q) && !terrain_overlap(q,boardBody) &&
         !actor_collision(q,boardBody,p,NULL);
}
static void embark(Player *p,V q) {
  int id=p-s.p;
  s.anglers[id].timer=s.anglers[id].airUsed=0;
  s.jump[id]=(JumpWindow){0};
  p->pos=q;
  p->mine=p->ground=p->fly=0;
  p->vy=0;
  s.far.sailing[id]=1;
}
static void start_channel(Player *p) {
  if (!s.far.layout || !near_port(p->pos)) { msg(p,"START AT A FERRY STOP"); return; }
  int id=p-s.p;
  for (int n=0;n<N;n++) {
    int lane=(id+n)%N;
    V q=v(130.5f+lane*2,SEA_LINE+.02f,64.5f);
    if (!board_space(p,q)) continue;
    disembark(id);
    embark(p,q);
    s.far.time[id]=1;
    p->yaw=PI;
    p->pitch=-.05f;
    p->hurt=max(p->hurt,COUNTDOWN+30);
    milestone=dirty=true;
    msg(p,"CHANNEL RUN   A DASH   B LEAVE");
    return;
  }
  msg(p,"START LINE BLOCKED - CLEAR THE WATER");
}
static void record_gate(Player *p) {
  int id=p-s.p;
  Voyage *v=&s.far;
  if (!v->time[id]) return;
  D ticks=v->time[id]-COUNTDOWN;
  if (ticks>RACE_CUTOFF) {
    v->time[id]=v->gate[id]=0;
    msg(p,"TIME UP   FREE SAIL");
    return;
  }
  if (to_buoy(p->pos,v->gate[id])>4.1f) return;
  v->boosts[id]=0;
  if (++v->gate[id]<LEN(channel)) return;
  bool best=!v->best[id] || ticks<v->best[id];
  if (best) v->best[id]=ticks;
  v->time[id]=v->gate[id]=0;
  milestone=true;
  char a[44];
  snprintf(a,sizeof a,"P%d   %s   %u.%02u SEC",id,
           best ? "NEW CHANNEL BEST" : "CHANNEL RUN",ticks/30,ticks%30*100/30);
  allmsg(a);
}
static bool drive_skiff(Player *p,Cmd *input) {
  int id=p-s.p;
  Voyage *f=&s.far;
  Cmd c=*input;
  if (!f->sailing[id]) {
    if (!(c.bits&FLY) || p->fly || get(eyes(p))==SEA) return false;
    V q=p->pos;
    if (get(q)!=SEA && get(add(q,v(0,-.14f,0)))!=SEA) return false;
    input->bits&=~FLY;
    while (get(q)==SEA) q.y=fl(q.y)+1;
    q.y=fl(q.y)+.02f;
    // Do not pop through a low bridge when surfacing.
    if (!board_space(p,q) || blocked(add(p->pos,v(0,(q.y-p->pos.y)*.5f,0)))) {
      msg(p,"SKIFF NEEDS OPEN WATER");
      return false;
    }
    embark(p,q);
    msg(p,"SKIFF   A DASH   B HOP OFF");
  } else if ((c.bits&(DOWN|FLY)) || !on_water(p->pos)) {
    input->bits&=~FLY;
    bool left=f->time[id]!=0;
    disembark(id);
    msg(p,left ? "CHANNEL RUN ENDED" : "SKIFF STOWED");
    // A small hop lets the rider step onto a one-block-high jetty.
    if (on_water(p->pos)) p->vy=.295f;
    return false;
  }
  if (f->time[id] && ++f->time[id]<=COUNTDOWN) return true;
  if (f->boosts[id]) f->boosts[id]--;
  float amount=hypotf(c.dx,c.dz);
  if (amount>.03f) f->wake[id]=min(SKIFF_RAMP,f->wake[id]+1);
  else f->wake[id]=max(0,f->wake[id]-2);
  if ((c.bits&JUMP) && !s.jump[id].held && !f->boosts[id] && amount>.03f)
    f->boosts[id]=DASH_RECHARGE;
  s.jump[id].held=!!(c.bits&JUMP);
  float speed=(f->lights ? .41f : .335f)*(.44f+.56f*f->wake[id]/SKIFF_RAMP);
  if (f->boosts[id]>DASH_RECHARGE-DASH_LEN) speed+=.245f;
  speed/=fmaxf(1,amount);
  float x=sinf(p->yaw)*speed,z=cosf(p->yaw)*speed;
  float dx=z*c.dx+x*c.dz,dz=x*c.dx-z*c.dz;
  // Resolve the swept path in <= .22 block pieces. Checking the other
  // component independently allows a glancing impact to slide along shore.
  int parts=1+fl(fmaxf(fabsf(dx),fabsf(dz))/.22f);
  for (int j=0;j<parts;j++) {
    V q=add(p->pos,v(dx/parts,0,0));
    if (board_space(p,q)) p->pos=q;
    q=add(p->pos,v(0,0,dz/parts));
    if (board_space(p,q)) p->pos=q;
  }
  if (f->time[id]) record_gate(p);
  return true;
}
