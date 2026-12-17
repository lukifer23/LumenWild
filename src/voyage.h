#pragma once
// Coordinates are derived on the host. A guest only requests a named
// destination or interacts with a landmark the normal six-block ray hit.
enum { CLIMB, PRISMS, SALT, TOWER, TASKS };
static const char *taskName[TASKS]={"SPIRAL STEPS","PRISM COURT","SALT MINE","LIGHTHOUSE"};
static int next_lens(int i) {
  for (int j=0;j<3;j++) if (!(s.far.trials[i]&(1<<j))) return j;
  return TOWER;
}
static int three_count(int n) { return (n&1)+((n>>1)&1)+((n>>2)&1); }
static bool can_glide(void) { return badges()>=3 || three_count(s.far.lights)>=2; }
static bool free_flight(void) { return s.mode==2 || badges()==6 || s.far.restored; }
static int shore_cell(int i,int u,int y,int d) {
  return idx(shore_x(i,u,d),y,shore_z(i,u,d));
}
static int coast_at(V q) {
  return s.far.layout ? shore_id(fl(q.x),fl(q.z)) : -1;
}
static bool near_port(V q) {
  if (!s.far.layout) return false;
  int i=coast_at(q);
  if (i<0) return dist(q,v(64.5f,18,64.5f))<10;
  int x=fl(q.x),z=fl(q.z),u=shore_u(i,x,z),d=shore_d(i,x,z);
  return q.y>=15 && q.y<=24 && abs(u-64)<=7 && (abs(d-13)<=7 || abs(d-64)<=8);
}
static void disembark(int id) {
  Voyage *f=&s.far;
  f->sailing[id]=f->boosts[id]=f->wake[id]=0;
  f->time[id]=f->gate[id]=0;
}
static bool can_call_ferry(Player *p) {
  if (aloft(p-s.p)) return false;
  if (near_port(p->pos)) return true;
  if (s.cloud.won!=7 || !p->ground || p->fly || challenging(p-s.p) ||
      get(p->pos)==SEA || !solid(get(add(p->pos,v(0,-.1f,0))))) return false;
  return outdoors(idx(fl(p->pos.x),fl(p->pos.y),fl(p->pos.z)));
}
static void ferry(Player *p,int ticket) {
  if ((unsigned)ticket>SHORES || !s.far.layout || down(p-s.p)) return;
  if (!can_call_ferry(p)) {
    msg(p,s.cloud.won==7 ? "STAND ON DRY GROUND UNDER OPEN SKY" : "BOARD AT CAMP, A DOCK OR A LIGHTHOUSE"); return;
  }
  int i=ticket-1,id=p-s.p,x=64,y=18,z=66;
  if (i>=0) { x=shore_x(i,64,12); z=shore_z(i,64,12); y=SEA_LINE+1; }
  V q;
  if (!landing(p,x,y,z,&q)) {
    msg(p,"LANDING BLOCKED - CLEAR THE DOCK");
    return;
  }
  disembark(id);
  s.far.moored[id]=ticket;
  s.jump[id]=(JumpWindow){0};
  cut_line(id);
  s.anglers[id].airUsed=0;
  p->pos=q;
  p->vy=0;
  p->mine=p->ground=0;
  p->pitch=0;
  p->yaw=i<0 ? 0 : i ? PI : PI*.5f;
  p->hurt=max(45,p->hurt);
  if (i>=0) {
    s.far.visits|=1<<i;
    char a[44];
    int kind=coast_kind(s.far.layout,i);
    if (harbors()) {
      snprintf(a,sizeof a,"%s   ROAD TO LIGHTHOUSE",coasts[kind].name);
    } else snprintf(a,sizeof a,"%s   FOLLOW THE ROAD",coasts[kind].name);
    msg(p,a);
  } else msg(p,"CAMP FERRY   WELCOME HOME");
  milestone=dirty=true;
}
static void discover_shore(Player *p) {
  int i=coast_at(p->pos);
  if (i<0 || (s.far.visits&(1<<i)) || p->pos.y<16) return;
  int u=shore_u(i,fl(p->pos.x),fl(p->pos.z));
  int d=shore_d(i,fl(p->pos.x),fl(p->pos.z));
  if (u<10 || u>117 || d<9 || d>117 || (!p->ground && !p->fly)) return;
  s.far.visits|=1<<i;
  char a[44];
  snprintf(a,sizeof a,"%s FOUND   ATLAS THEN SEL+L1",coasts[coast_kind(s.far.layout,i)].name);
  allmsg(a);
  milestone=true;
}
static void earned_lens(Player *p,int i,int trial) {
  if (s.far.trials[i]&(1<<trial)) return;
  s.far.visits|=1<<i;
  s.far.trials[i]|=1<<trial;
  p->score+=75;
  milestone=true;
  int n=three_count(s.far.trials[i]);
  char a[44];
  snprintf(a,sizeof a,"%s  %d/3 LENSES  %s",coasts[coast_kind(s.far.layout,i)].name,n,
           n==3 ? "LIGHT THE TOWER" : "+75 SCORE");
  allmsg(a);
}
// Each switch flips itself and its neighbors. The three masks span all
// eight configurations, so no order, including simultaneous inputs,
// can leave the court unsolvable. Completion locks all three on.
static int prism_mask(int key) { return (int[]){3,7,6}[key]; }
static inline int prism_hint(int bits) {
  for(int mask=1;mask<8;mask++) {
    int after=bits,first=-1;
    for(int j=2;j>=0;j--) if (mask&(1<<j)) { after^=prism_mask(j); first=j; }
    if (after==7) return first;
  }
  return -1;
}
static void press_prism(Player *p,int i,int key) {
  if (s.far.trials[i]&(1<<PRISMS)) { msg(p,"ALL PRISMS LIT"); return; }
  if (nc+3>LEN(changes)) return;
  int bits=s.far.drums[i], flip=prism_mask(key);
  for(int j=0;j<3;j++) {
    int k=shore_cell(i,97+j*3,21,64);
    if (world[k]!=(bits&(1<<j) ? GLEAM : PRISM)) return;
  }
  bits=s.far.drums[i]^=flip;
  for(int j=0;j<3;j++) if (flip&(1<<j))
    change(shore_cell(i,97+j*3,21,64),bits&(1<<j) ? GLEAM : PRISM);
  milestone=true;
  if (bits==7) earned_lens(p,i,PRISMS);
  else msg(p,"FLIPS ITS NEIGHBORS   LIGHT ALL THREE");
}
static void light_tower(Player *p,int i,int k) {
  if (s.far.lights&(1<<i)) { msg(p,"THIS LIGHTHOUSE IS RESTORED"); return; }
  if (s.far.trials[i]!=7) {
    char a[44];
    snprintf(a,sizeof a,"%d/3 LENSES   FIND %s",three_count(s.far.trials[i]),taskName[next_lens(i)]);
    msg(p,a);
    return;
  }
  if (nc+5>LEN(changes)) return;
  for(int y=34;y<=37;y++) if (world[shore_cell(i,64,y,64)]!=QUAY) return;
  change(k,SUNLIT);
  for(int y=34;y<=37;y++) change(shore_cell(i,64,y,64),SUNLIT);
  s.far.lights|=1<<i;
  s.far.restored=s.far.lights==7;
  p->score+=300;
  milestone=true;
  allmsg(s.far.restored ? "ALL THREE LIT - UP FOR FREE FLIGHT" :
        three_count(s.far.lights)==2 ? "TWO LIGHTS - HOLD A TO GLIDE" : "FIRST LIGHT - FASTER SKIFFS FOR ALL");
}
static void use_landmark(Player *p,int k) {
  int x=k%W,z=k/W%W,i=shore_id(x,z);
  if (i<0 || !s.far.layout) return;
  int u=shore_u(i,x,z),d=shore_d(i,x,z),y=k/(W*W),m=world[k];
  if (m==LIGHTHOUSE && u==64 && d==64 && y==21) light_tower(p,i,k);
  else if (m==SUNLIT) msg(p,"DOCK OPEN   ATLAS THEN SEL+L1");
  else if (m==SOCKET) msg(p,"LENS ALREADY COLLECTED");
  else if (m==LENS) {
    int task=u==28 && d==64 && y==36 ? CLIMB : u==64 && d==100 && y==10 ? SALT : -1;
    if (task>=0 && change(k,SOCKET)) earned_lens(p,i,task);
  } else if ((m==PRISM || m==GLEAM) && d==64 && y==21 &&
             u>=97 && u<=103 && !((u-97)%3))
    press_prism(p,i,(u-97)/3);
}
static bool port_clearance(int x,int y,int z) {
  if (!s.far.layout) return false;
  int i=shore_id(x,z);
  if (i<0) return false;
  int u=shore_u(i,x,z),d=shore_d(i,x,z);
  if (abs(u-64)<=2 && d>=10 && d<=14 && y>=16 && y<20) return true;
  if (abs(u-64)<=1 && abs(d-64)<=1 && y>=20 && y<=22) return true;
  if (abs(u-100)<=4 && abs(d-64)<=1 && y>=20 && y<=22) return true;
  return (abs(u-28)<=1 && abs(d-64)<=1 && y>=35 && y<=38) ||
         (abs(u-64)<=1 && abs(d-100)<=1 && y>=9 && y<=12);
}
