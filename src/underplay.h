#pragma once
// Rules of the Underway. Nothing here runs on an island without it, and
// no random number is drawn, so every crew member sees the same traps.
enum { DART_BEAT=66, DART_WARN=22, DART_FLY=13, BANDS=3, BARS=3, BAR_BEAT=96, BAR_WARN=30, BAR_DROP=48, BAR_HOLD=12 };
enum { ASLEEP, STALKS, WINDS, RUSHES, QUAKES, OPENS, ROCKS=5, DEEP_RIM=7 };
enum { FAULT_PICK=1, QUAKE_BOOTS=2, HEARTSTONE=4 };
static const struct { const char *name,*power; D hue; } deepGear[3]={
  {"FAULT PICK","STONE BREAKS TWO BLOCKS AT A TIME",0x7fd8ff},
  {"QUAKE BOOTS","HARD LANDINGS HIT NEARBY CREATURES",0xffb04a},
  {"HEARTSTONE","WOUNDS HEAL TWICE AS FAST",0xff7f96}};
static const V deepCenter={115,2,62.5f};
static bool deep_gear(int seat,int bit) { return s.under.gear[seat]&bit; }
static int plinth_x(int i) { return 112+2*i+(i>0); }
static int plinth_at(int k) {
  if (k/(W*W)==2 && k/W%W==43) for (int i=0;i<3;i++) if (k%W==plinth_x(i)) return i;
  return -1;
}
static int under_room(V q) {
  if (!s.under.built) return -1;
  for (int i=0;i<UNDER_ROOMS;i++) {
    const UnderRoom *r=underRooms+i;
    if (q.x>=r->x0 && q.x<r->x1+1 && q.z>=r->z0 && q.z<r->z1+1 && q.y>=(i==BROKEN_FLOOR ? 1.9f : r->level-.1f) && q.y<r->roof) return i;
  }
  return -1;
}
static bool deep(Player *p) { return under_room(p->pos)==DEEP_HALL; }
// Three volleys cross the hall in turn. The pillars stand in safe rows.
static int dart_clock(int band) { return (s.tick+band*DART_BEAT/BANDS)%DART_BEAT; }
static float dart_z(int band,int i) { return 54.5f+4*band+i; }
static bool dart_x(int band,float shift,float *x) {
  float t=dart_clock(band)-DART_WARN+shift;
  if (t<0 || t>DART_FLY) return false;
  *x=band&1 ? 93-t*.62f : 85+t*.62f;
  return true;
}
static int bar_clock(int i) { return (s.tick+i*BAR_BEAT/BARS)%BAR_BEAT; }
static int bar_z(int i) { return 65+4*i; }
// Height of the block's lower face above the floor.
static float bar_gap(int i,float shift) {
  float t=bar_clock(i)+shift-BAR_DROP;
  if (t<0) return 4;
  if (t<4) return 4-t;
  if (t<4+BAR_HOLD) return 0;
  return fminf(4,(t-4-BAR_HOLD)*.16f);
}
static void shove_to(Player *p,float x,float z) {
  V q=v(x,p->pos.y,z);
  if (!blocked(q)) p->pos=q;
}
static void under_traps(Player *p) {
  int room=under_room(p->pos),seat=p-s.p;
  Under *u=&s.under;
  if (u->sting[seat]) u->sting[seat]--;
  if (room==DART_HALL) for (int b=0;b<BANDS;b++) {
    float x;
    if (!dart_x(b,0,&x) || p->pos.y>7.05f) continue;
    for (int i=0;i<3;i++)
      if (fabsf(p->pos.x-x)<.62f && fabsf(p->pos.z-dart_z(b,i))<.42f) damage(p,2,TRAP);
  }
  if (room==BROKEN_FLOOR && p->ground && p->pos.y<3.2f && !u->sting[seat]) {
    u->sting[seat]=150;
    damage(p,2,TRAP);
  }
  if (room==CRUSHERS) for (int i=0;i<BARS;i++) {
    float from=bar_z(i)-person.radius,to=bar_z(i)+2+person.radius,gap=bar_gap(i,0);
    if (p->pos.z<=from || p->pos.z>=to || p->pos.y+person.high<=4+gap) continue;
    int t=bar_clock(i)-BAR_DROP;
    if (t>=0 && t<=4) damage(p,4,TRAP);
    if (!p->hp) return;
    bool north=p->pos.z<bar_z(i)+1;
    shove_to(p,p->pos.x,north ? from-.01f : to+.01f);
  }
}
static bool pad_taken(int i,float low,float high) {
  for (int j=0;j<N;j++) if (present_player(j)) {
    V q=s.p[j].pos;
    if (q.x>padAt[i].x-.3f && q.x<padAt[i].x+2.3f && q.z>padAt[i].z-.3f && q.z<padAt[i].z+2.3f &&
        q.y>low && q.y<high) return true;
  }
  return false;
}
static void under_pads(void) {
  for (int i=0;i<PADS;i++) {
    U *t=&s.under.fall[i];
    if (!*t) { if (pad_taken(i,4.9f,5.1f)) *t=1;continue; }
    bool drop=*t==PAD_DROP,back=*t==PAD_BACK;
    if (drop || back) {
      if (nc+4>LEN(changes) || (back && pad_taken(i,2.1f,5))) continue;
      for (int c=0;c<4;c++) change(idx(padAt[i].x+c%2,PAD_Y,padAt[i].z+c/2),drop ? AIR : BOARD);
    }
    if (back) *t=0;
    else ++*t;
  }
}
// --- The Delver
static bool delver_up(void) { return s.under.built && s.under.hp>0; }
static bool delver_rage(void) { return 2*s.under.hp<=s.under.full; }
static bool delver_blocked(V q) {
  for (int y=2;y<5;y++) for (int a=-1;a<=1;a++) for (int b=-1;b<=1;b++)
    if (solid(at(fl(q.x+.95f*a),y,fl(q.z+.95f*b)))) return true;
  return false;
}
static V rock_spot(int i) {
  // The first stone is aimed. The others fall around it.
  const Under *u=&s.under;
  float a=i*1.5708f+u->round*.7f;
  V q=i ? add(u->mark,v(2.9f*cosf(a),0,2.9f*sinf(a))) : u->mark;
  return v(limit(q.x,108.6f,121.4f),2,limit(q.z,52.6f,72.4f));
}
static float quake_size(float shift) { return (28-s.under.timer+1+shift)*.33f; }
enum { DO_RUSH, DO_QUAKE, DO_ROCKS };
static int delver_move(void) {
  int i=s.under.round%(delver_rage() ? 3 : 2);
  return i==0 ? DO_RUSH : i==1 ? DO_QUAKE : DO_ROCKS;
}
static int wind_time(void) { return delver_move()==DO_ROCKS ? 46 : delver_rage() ? 30 : 36; }
static void delver_phase(int phase,int ticks) { s.under.phase=phase;s.under.timer=ticks; }
static void delver_rest(void) {
  Under *u=&s.under;
  u->hp=u->full=u->round=u->struck=u->clang=u->flash=u->away=0;
  u->age=0;
  u->pos=u->mark=v(0,0,0);u->a=0;
  delver_phase(ASLEEP,0);
}
static bool under_blow(int j,int points) {
  if (s.under.struck&(1<<j)) return false;
  s.under.struck|=1<<j;
  damage(s.p+j,points+!!(s.far.rules&TOUGH_NIGHTS),GUARDIAN_HIT);
  return true;
}
static void delver_wakes(int crew) {
  Under *u=&s.under;
  u->full=u->hp=78+26*(crew-1);
  u->pos=deepCenter;u->mark=u->pos;u->a=-PI/2;
  u->age=0;
  delver_phase(STALKS,60);
  for (int j=0;j<N;j++) if (present_player(j) && deep(s.p+j)) msg(s.p+j,"THE DELVER WAKES");
}
static void delver_tick(void) {
  Under *u=&s.under;
  Player *p=NULL;
  float d=1000;
  int crew=0;
  bool close=false;
  for (int j=0;j<N;j++) if (present_player(j) && deep(s.p+j)) {
    crew++;
    close|=s.p[j].pos.x>109.2f;
    float q=dist(u->hp ? u->pos : deepCenter,s.p[j].pos);
    if (q<d) { d=q;p=s.p+j; }
  }
  if (!u->hp) {
    if (close && (D)s.days>=u->rest) delver_wakes(crew);
    return;
  }
  if (!p) { if (++u->away>=75) delver_rest();return; }
  u->away=0;
  // Help that arrives late still counts. Nobody leaving makes it weaker.
  if (u->full<78+26*(crew-1)) {
    int more=78+26*(crew-1)-u->full;
    u->full+=more;u->hp+=more;
  }
  if (u->age<30*3600) u->age++;
  if (u->clang) u->clang--;
  if (u->flash) u->flash--;
  float want=atan2f(p->pos.x-u->pos.x,u->pos.z-p->pos.z);
  if (u->timer) u->timer--;
  switch (u->phase) {
    case STALKS: {
      u->a=remainderf(u->a+limit(remainderf(want-u->a,2*PI),-.07f,.07f),2*PI);
      float pace=delver_rage() ? .078f : .056f;
      if (d>2.1f) for (int i=0;i<2;i++) {
        V q=u->pos;
        if (i) q.z-=cosf(u->a)*pace;
        else q.x+=sinf(u->a)*pace;
        if (!delver_blocked(q)) u->pos=q;
      }
      if (u->timer) return;
      u->struck=0;u->mark=p->pos;u->mark.y=2;
      delver_phase(WINDS,wind_time());
      return;
    }
    case WINDS:
      // A rush is aimed until the drill reaches full speed, then it is not.
      if (delver_move()==DO_RUSH && u->timer>11) u->a=want;
      if (u->timer) return;
      if (delver_move()==DO_RUSH) delver_phase(RUSHES,60);
      else if (delver_move()==DO_QUAKE) delver_phase(QUAKES,28);
      else {
        for (int j=0;j<N;j++) if (present_player(j) && deep(s.p+j)) for (int i=0;i<ROCKS;i++) {
          V q=rock_spot(i);
          if (hypotf(q.x-s.p[j].pos.x,q.z-s.p[j].pos.z)<1.15f) under_blow(j,2);
        }
        delver_phase(OPENS,44);
      }
      return;
    case RUSHES: {
      V q=add(u->pos,v(sinf(u->a)*.34f,0,-cosf(u->a)*.34f));
      bool wall=delver_blocked(q);
      if (!wall) u->pos=q;
      for (int j=0;j<N;j++) if (present_player(j) && deep(s.p+j) && s.p[j].pos.y<4.4f &&
          hypotf(u->pos.x-s.p[j].pos.x,u->pos.z-s.p[j].pos.z)<1.5f) under_blow(j,3);
      if (!wall && u->timer) return;
      // Driving the drill into a pillar jams it for twice as long.
      bool pillar=false;
      for (int i=0;i<4;i++) pillar|=hypotf(u->pos.x-(i&1 ? 118.5f : 111.5f),u->pos.z-(i&2 ? 69.5f : 55.5f))<2.3f;
      delver_phase(OPENS,wall && pillar ? 110 : 54);
      return;
    }
    case QUAKES:
      for (int j=0;j<N;j++) if (present_player(j) && deep(s.p+j) && s.p[j].pos.y<2.55f &&
          fabsf(hypotf(u->pos.x-s.p[j].pos.x,u->pos.z-s.p[j].pos.z)-quake_size(0))<.46f) under_blow(j,2);
      if (!u->timer) delver_phase(OPENS,50);
      return;
    default:
      if (u->timer) return;
      u->round=(u->round+1)%6;
      delver_phase(STALKS,delver_rage() ? 28 : 44);
  }
}
// A solid machine. It shoulders explorers aside rather than trapping them.
static void delver_bulk(Player *p) {
  Under *u=&s.under;
  if (!delver_up() || u->phase==RUSHES || p->pos.y>4.6f || !deep(p)) return;
  float dx=p->pos.x-u->pos.x,dz=p->pos.z-u->pos.z,r=hypotf(dx,dz);
  if (r>=1.35f) return;
  if (r<.01f) { dx=1;dz=0;r=1; }
  shove_to(p,u->pos.x+dx/r*1.36f,p->pos.z);
  shove_to(p,p->pos.x,u->pos.z+dz/r*1.36f);
}
static bool delver_aim(Player *p) {
  if (!delver_up() || !deep(p)) return false;
  V o=eyes(p),d=dir(p);
  for (float t=.2f;t<4.4f;t+=.15f) {
    V q=add(o,mul(d,t));
    if (solid(get(q))) return false;
    if (q.y>1.9f && q.y<5 && hypotf(q.x-s.under.pos.x,q.z-s.under.pos.z)<1.05f) return true;
  }
  return false;
}
static void delver_falls(void) {
  Under *u=&s.under;
  D age=u->age;
  bool faster=!u->best || age<u->best;
  if (faster) u->best=age;
  for (int j=0;j<N;j++) if (present_player(j) && deep(s.p+j)) {
    Player *p=s.p+j;
    if (u->wins[j]<250) u->wins[j]++;
    p->score+=500;
    bool spoils=u->wins[j]>3;
    if (spoils) { give(p,STAR,5);give(p,COPPER,10); }
    char note[44];
    snprintf(note,sizeof note,spoils ? "DELVER BEATEN   +5 SUNSTONE   +10 COPPER" : "DELVER BEATEN   CHOOSE IN THE VAULT");
    msg(p,note);
  }
  if (!(u->opened&VAULT_OPEN)) {
    u->opened|=VAULT_OPEN;
    for (int y=2;y<5;y++) for (int x=114;x<116;x++) change(idx(x,y,50),AIR);
  }
  delver_rest();
  u->rest=s.days+1;
  milestone=dirty=true;
}
static void delver_strike(Player *p,int period) {
  Under *u=&s.under;
  int id=p-s.p;
  p->cool=period;
  if (u->phase!=OPENS) {
    u->clang=10;
    msg(p,"ARMORED   STRIKE WHILE ITS CORE IS OPEN");
    return;
  }
  int points=3+relic_on(id,ECHO)+gifted(id,EMBERFALL);
  if (u->hp<=points && nc+6>LEN(changes)) return;
  s.impact[id].hitTick=s.tick;
  u->flash=7;
  if (u->hp>points) u->hp-=points;
  else delver_falls();
}
// --- Things to use
static bool under_use(Player *p,int k) {
  if (!s.under.built) return false;
  Under *u=&s.under;
  int id=p-s.p,i=plinth_at(k);
  char note[44];
  if (i>=0) {
    if (u->gear[id]&(1<<i)) snprintf(note,sizeof note,"%s   WORN",deepGear[i].name);
    else if (min(3,u->wins[id])<=__builtin_popcount(u->gear[id])) snprintf(note,sizeof note,"BEAT THE DELVER TO EARN THIS");
    else {
      u->gear[id]|=1<<i;
      milestone=dirty=true;
      snprintf(note,sizeof note,"%s IS YOURS",deepGear[i].name);
    }
    msg(p,note);
    return true;
  }
  if (under_part(k%W,k/(W*W),k/W%W)!=WAY_LIGHT) return false;
  if (u->opened&WAY_OPEN) { msg(p,"THE WAY BACK IS OPEN");return true; }
  if (nc+7>LEN(changes)) { msg(p,"BUSY - USE AGAIN");return true; }
  u->opened|=WAY_OPEN;
  change(k,WICK_LIT);
  for (int y=7;y<10;y++) for (int z=43;z<45;z++) change(idx(93,y,z),AIR);
  p->score+=100;
  milestone=dirty=true;
  allmsg("SHORTCUT OPEN   STAIRS TO THE GATEHOUSE");
  return true;
}
static const char *under_dig(int k) {
  int x=k%W,y=k/(W*W),z=k/W%W;
  if (!in_under(x,y,z)) return NULL;
  int i=under_part(x,y,z);
  return i==WAY_LIGHT ? "L2 LIGHT THE WAY BACK" : i==WAY_GATE ? "OPENS FROM THE BRAZIER ROOM" :
         i==VAULT_GATE ? "BEAT THE DELVER TO OPEN THE VAULT" : plinth_at(k)>=0 ? "L2 TAKE THE GEAR" : "THE UNDERWAY   TOO HARD TO DIG";
}
static void under_tick(void) {
  under_pads();
  for (int j=0;j<N;j++) if (present_player(j) && under_room(s.p[j].pos)>=0) {
    under_traps(s.p+j);
    if (present_player(j)) delver_bulk(s.p+j);
  } else s.under.sting[j]=0;
  delver_tick();
}
static bool valid_under(const State *t) {
  const Under *u=&t->under;
  static const Under none;
  if (!u->built) return !memcmp(u,&none,sizeof *u);
  if (u->built!=1 || u->opened>3 || u->phase>OPENS || u->timer>120 || u->round>5 || u->struck>=1<<N || u->armed ||
      u->hp>u->full || u->full>78+26*(N-1) || u->clang>10 || u->flash>7 || u->away>75 || u->spare[0] || u->spare[1] ||
      u->age>30*3600 || u->best>30*3600 || t->crit[WEST_MOTH].kind!=MOTH) return false;
  if (!u->hp!=!u->phase || !u->hp!=!u->full || !isfinite(u->a) || fabsf(u->a)>7) return false;
  if (u->hp && (!(u->pos.x>107 && u->pos.x<123 && u->pos.z>51 && u->pos.z<74 && u->pos.y==2) ||
      !(u->mark.x>105 && u->mark.x<124 && u->mark.z>50 && u->mark.z<75 && u->mark.y==2))) return false;
  for (int i=0;i<PADS;i++) if (u->fall[i]>PAD_BACK) return false;
  for (int i=0;i<N;i++) if (u->gear[i]>7 || u->sting[i]>150 || u->wins[i]>250 ||
      __builtin_popcount(u->gear[i])>min(3,u->wins[i])) return false;
  return true;
}
