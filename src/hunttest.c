#define main lumenwild_entry
#include "main.c"
#undef main
static void shot(const char *name,int i) {
  char path[64]; snprintf(path,sizeof path,"%s%d",name,i);
  paint(); grab(basepath,path); assert(!done);
}
static void hunt_book(int i) {
  button(4); assert(page==MAP);
  button(14); assert(page==MAP && cur==1);
  button(3); assert(page==GUARDIANS);
  while (cur!=i) button(12);
}
static void road_battle(int i) {
  Player *p=self();
  Hunt *h=&s.hunt;
  Mob *m=s.crit+GUARDIAN;
  hunt_book(i);
  button(0); assert(page==GUARDIANS && notice[0]);
  button(2); assert(page==PLAY && tracking==TRACK_PLACE+i);
  visit_shrine(i);
  assert(boon(i) && altar_focus(aim(p))==i);
  button(3); assert(page==GUARDIANS && cur==i);
  shot("court",i);
  button(0); assert(page==PLAY && challenging(0) && h->area==i+1 && !tracking);
  V start=p->pos;
  int score=p->score;
  assert(!training && valid(&s));
  bool warning=false,open=false,cast=false;
  for (int t=0;t<HUNT_LIMIT && h->area;t++) {
    V d=add(add(m->pos,v(0,.9f,0)),mul(eyes(p),-1));
    float r=hypotf(d.x,d.z);
    Cmd c={.slot=-1,.yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI),
           .pit=atan2f(d.y,r)-p->pitch,.bits=DIG|WISP_ONLY};
    if (i==FROST && h->phase==WINDUP && h->timer==4) c.bits|=JUMP;
    if (i!=FROST && h->phase==WINDUP && h->timer<30) {
      float fromLane=p->pos.x-start.x;
      float x=(h->round&1 ? -1 : 1)*1.12f;
      float z=(i==WEIR || i==PEARL) ? (h->round&1 ? 0 : -1.93f*outward(i)) : 0;
      float dx=x-fromLane,dz=z+start.z-p->pos.z;
      float a=cosf(p->yaw),b=sinf(p->yaw);
      c.dx=8*(a*dx+b*dz);
      c.dz=8*(b*dx-a*dz);
    } else if (r>3.75f && h->phase!=RELEASING && h->phase!=WINDUP) c.dz=1;
    act_tick(c);
    if (!h->area) break;
    assert(valid(&s) && !terrain_overlap(m->pos,guardianBody) &&
           !actor_collision(m->pos,guardianBody,NULL,m));
    if (h->phase==WINDUP && h->timer==19 && !warning) { shot("warn",i); warning=true; }
    if (h->phase==RELEASING && h->timer==cast_time[i]-4 && !cast) { shot("release",i); cast=true; }
    if (h->phase==WEAK && h->timer==24 && !open) { shot("open",i); open=true; }
  }
  printf("court %d %u ticks hp %d score %+d %s\n",i,h->best[i],p->hp,p->score-score,p->note);
  assert(!h->area && (h->won&(1<<i)) && h->best[i] && p->score==score+200);
  assert(warning && open && cast && valid(&s) && p->hp==10 && m->hp==0);
  hunt_book(i);
  assert(relic_on(0,i));
  button(3); assert(!relic_on(0,i));
  button(3); assert(relic_on(0,i));
  shot("reward",i);
  button(1); assert(page==MAP && cur==1);
  button(1); assert(page==PLAY);
  act_tick((Cmd){.slot=-1,.op=RECALL});
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  new_mode(1);
  for (int i=0;i<4;i++) road_battle(i);
  assert(s.hunt.won==15);
  puts("PASS four road journeys, trials, guardians with R2, records, wear and stow relics");
  closeworld();
}
