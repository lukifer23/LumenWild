#pragma once
// The raid: waves that march on the watchfire, traps that stop them, and
// the mending afterwards. Nothing here runs until a fire is lit.
static const U hardness[MATERIALS]={
  [GRASS]=36,[DIRT]=36,[SAND]=30,[SNOW]=20,[ICE]=45,[LEAF]=14,[WOOL]=24,[LOG]=54,[BOARD]=54,[TRELLIS]=24,
  [GLASS]=30,[LAMP]=30,[ROCK]=90,[BLOCK]=110,[BRICK]=110,[TILES]=110,[COPPER]=100,[ROSE]=60,[CHAR]=130,[JADE]=150,
  [ASH]=24,[PEAT]=30,[MOUND]=24,[DOOR]=60,[DOOR_TOP]=60,[OPEN_DOOR]=60,[OPEN_TOP]=60,[STEPS]=30,
  [SPIKES]=90,[DART_N]=100,[DART_E]=100,[DART_S]=100,[DART_W]=100,[CRUSHER]=130
};
enum { RAM_WARN=34, RAM_RUN=26, RAM_STUN=66, GATHER=150, LULL=150, WAVE_LIMIT=900, PATIENCE=9 };
enum { SPIKE_BEAT=30, DART_RATE=36, CRUSH_BEAT=84, DART_RANGE=9 };
static int fire_cell(void) { return tile_cell(s.raid.site,W); }
static V fire_spot(void) { return v((s.raid.site&255)+.5f,s.raid.site>>16,((s.raid.site>>8)&255)+.5f); }
static bool raider(const Mob *m) { return raiding() && m->kind==2 && m->hp>0; }
static int raiders_up(void) { int n=0;for(int i=0;i<M;i++) n+=raider(s.crit+i);return n; }
static int raid_waves(int held) { return min(RAID_WAVES,2+(held+1)/2); }
static int wave_size(int held,int wave,int crew) { return min(20,2+wave+min(held,8)/2+2*(crew-1)); }
// The last creatures of the last wave are rammers, once two raids are held.
static int wave_breed(int held,int wave,int n,int size) {
  int rams=held<2 ? 0 : 1+(held>=6);
  if(wave==raid_waves(held) && n>=size-rams) return RAMMER;
  if(n%4==1 && held>=1 && wave>1) return BRUTE;
  if(n%4==2 && held>=1) return SPITTER;
  if(n%2==1 && (wave>1 || held>=1)) return BURROWER;
  return 0;
}
static bool guest_room(int k) {
  for(int j=0;j<LODGERS;j++) {
    D cot=s.guests[j].cot;
    if(!cot) continue;
    int dy=k/(W*W)+1-(int)(cot>>16);
    if(dy>=-1 && dy<=ROOF_HIGH+1 && abs(k%W-(int)(cot&255))<=ROOM_RANGE+1 && abs(k/W%W-(int)((cot>>8)&255))<=ROOM_RANGE+1) return true;
  }
  return false;
}
// Furniture, crops, signs, tracks, guest rooms and the landmarks are safe.
static bool breakable(int k) {
  if(!raiding() || k<W*W || k>=SZ-W*W || !hardness[world[k]]) return false;
  int x=k%W-(int)(s.raid.site&255),z=k/W%W-(int)((s.raid.site>>8)&255);
  if(abs(x)>RAID_REACH+3 || abs(z)>RAID_REACH+3) return false;
  int up=world[k+W*W];
  if(up!=AIR && up!=SEA && (!hardness[up] || up==DOOR || up==OPEN_DOOR)) {
    if(up!=CHEST && up!=SHELF && up!=CLOCK_BLOCK && up!=GLASS) return false;
  }
  if(k-W*W==fire_cell() || k+W*W==fire_cell() || cove_area(k%W,k/(W*W),k/W%W)>=0) return false;
  return !guest_room(k) && !dig_limit(s.p,k);
}
static void to_vault(int a) {
  if(a>0 && a<ITEMS && placeable(a)) s.vault[a]=min(999,s.vault[a]+1);
}
static bool raid_break(int k) {
  if(!breakable(k)) return false;
  int first=k,n=1;
  if(door(world[k])) { first=k-((world[k]-DOOR)&1)*W*W;n=2; }
  if(n==2 && (first<W*W || world[first+W*W]!=world[first]+1)) return false;
  int count=wrecks(&s),fresh=0;
  for(int j=0;j<n;j++) fresh+=wreck_at(first+j*W*W)<0;
  if(nc+n>LEN(changes) || count+fresh>WRECKS) return false;
  for(int j=n-1;j>=0;j--) {
    int cell=first+j*W*W,old=world[cell];
    bool known=wreck_at(cell)>=0;
    if(!change(cell,mined_space(cell))) return j<n-1;
    if(known) to_vault(old);
    else s.raid.wreck[count++]=cell_tile(cell)|(D)old<<24;
  }
  return true;
}
// --- Mending
static bool lift_out(int x,int y,int z) {
  bool moved=false;
  for(int j=0;j<N+M;j++) {
    bool crew=j<N;
    Mob *m=crew ? NULL : s.crit+j-N;
    V *q=crew ? &s.p[j].pos : &m->pos;
    if(crew ? !present_player(j) : m->hp<=0) continue;
    if(!in_cell(*q,crew ? traveler(j) : body(m),x,y,z)) continue;
    for(int h=1;y+h<H-2;h++) {
      V up=v(q->x,y+h+.001f,q->z);
      if(crew ? blocked(up) : terrain_overlap(up,body(m))) continue;
      *q=up;moved=true;break;
    }
  }
  return moved;
}
static bool mend_one(void) {
  Raid *r=&s.raid;
  for(int i=wrecks(&s)-1;i>=0;i--) {
    int k=tile_cell(wreck_tile(r->wreck[i]),W),block=wreck_block(r->wreck[i]),n=1;
    // Both halves of a door return together.
    if(door(block)) {
      for(int j=0;j<i;j++) if(door(wreck_block(r->wreck[j])) && abs(tile_cell(wreck_tile(r->wreck[j]),W)-k)==W*W) {
        D low=r->wreck[j];
        memmove(r->wreck+j,r->wreck+j+1,(i-1-j)*sizeof *r->wreck);
        r->wreck[i-1]=low;n=2;break;
      }
    }
    if(nc+n>LEN(changes)) return false;
    const char *busy=NULL;
    for(int j=0;j<n;j++) {
      int c=tile_cell(wreck_tile(r->wreck[i-j]),W),x=c%W,y=c/(W*W),z=c/W%W;
      if(!solid(wreck_block(r->wreck[i-j])) || !(busy=site_occupant(x,y,z,x,y,z))) continue;
      if(r->clock>150 && lift_out(x,y,z) && !(busy=site_occupant(x,y,z,x,y,z))) continue;
      break;
    }
    if(busy) {
      for(int j=0;j<N;j++) if(present_player(j) && in_cell(s.p[j].pos,traveler(j),k%W,k/(W*W),k/W%W)) msg(s.p+j,"STEP OUT OF THE GAP   IT MENDS");
      continue;
    }
    bool done=true;
    for(int j=0;j<n && done;j++) {
      int c=tile_cell(wreck_tile(r->wreck[i-j]),W),now=world[c];
      if(now==wreck_block(r->wreck[i-j])) { to_vault(now);continue; }
      done=change(c,wreck_block(r->wreck[i-j]));
      if(done) to_vault(now);
    }
    if(!done) continue;
    int total=wrecks(&s);
    memmove(r->wreck+i-n+1,r->wreck+i+1,(total-i-1)*sizeof *r->wreck);
    memset(r->wreck+total-n,0,n*sizeof *r->wreck);
    return true;
  }
  return false;
}
static void raid_rest(void) {
  s.raid=(Raid){.ready=1,.built=s.raid.built,.held=s.raid.held};
}
static void clear_raiders(void) {
  for(int i=0;i<M;i++) if(s.crit[i].kind==2) {
    s.crit[i].hp=0;s.crit[i].wait=90+i*25;
    s.wild.breed[i]=s.wild.phase[i]=s.wild.timer[i]=s.wild.clang[i]=0;
  }
  memset(s.wild.glob,0,sizeof s.wild.glob);
}
static void raid_over(bool won) {
  Raid *r=&s.raid;
  if(!change(fire_cell(),WATCHFIRE)) return;
  clear_raiders();
  for(int i=0;i<M;i++) if(s.crit[i].kind==2) s.wild.breed[i]=assigned_breed(i);
  r->phase=RAID_MEND;r->clock=0;r->lull=0;r->left=0;
  memset(r->shot,0,sizeof r->shot);
  char line[64];
  if(won) {
    int level=min(99,++r->held);
    r->held=level;
    for(int j=0;j<N;j++) if(present_player(j)) {
      give(s.p+j,STAR,3+min(level,9));give(s.p+j,COPPER,4+min(level,8));give(s.p+j,FOOD,1);
      s.p[j].score+=100+40*level;
    }
    snprintf(line,sizeof line,"%s",level==HELD_GATE ? "HELD   CRUSHER GATE PLAN UNLOCKED" : level==HELD_TEMPER ? "HELD   YOUR TRAPS NOW HIT HARDER" :
             level==HELD_EMBERS ? "HELD   YOUR FIRES BURN STRONGER" : level==HELD_GOLD ? "TEN RAIDS HELD   THE FIRE BURNS GOLD" : "");
    if(!line[0]) snprintf(line,sizeof line,"HELD   +%d SUNSTONE  +%d COPPER  +1 PIE",3+min(level,9),4+min(level,8));
  } else snprintf(line,sizeof line,"THE FIRE WENT OUT   YOUR WALLS WILL MEND");
  allmsg(line);
  milestone=true;
}
// --- Lighting the fire
static bool raid_landing(float a,float d,V *out) {
  V f=fire_spot();
  float x=f.x+sinf(a)*d,z=f.z-cosf(a)*d;
  int u=fl(x),w=fl(z),sy=fl(f.y);
  if(u<2 || w<2 || u>=W-2 || w>=W-2) return false;
  for(int y=min(H-4,sy+7);y>=max(2,sy-8);y--) {
    int floor=at(u,y-1,w);
    if(!solid(floor)) { if(floor==SEA) return false;continue; }
    if(floor==LEAF || at(u,y,w)!=AIR || at(u,y+1,w)!=AIR || at(u,y+2,w)!=AIR || !outdoors(idx(u,y,w))) return false;
    *out=v(u+.5f,y+.001f,w+.5f);
    return true;
  }
  return false;
}
// Eight compass points. Zero means no side has enough open land.
static int raid_side(int salt) {
  int first=hash(s.seed+s.raid.site+salt*977)%8;
  for(int i=0;i<8;i++) {
    int side=(first+i*3)%8,n=0;
    V q;
    for(int a=-2;a<=2;a++) for(int d=12;d<=16;d+=2) n+=raid_landing(side*PI/4+a*.2f,d,&q);
    if(n>=5) return side+1;
  }
  return 0;
}
static const char *const raidSides[]={"","THE NORTH","THE NORTHEAST","THE EAST","THE SOUTHEAST","THE SOUTH","THE SOUTHWEST","THE WEST","THE NORTHWEST"};
static D dusk_wait(void) {
  D t=solar_tick()%DAY;
  return (DUSK+DAY-t)%DAY*day_scale();
}
static bool at_dusk(void) { D t=solar_tick()%DAY;return t>=DUSK && t<DUSK+600; }
static bool raid_use(Player *p,int k) {
  int a=world[k];
  Raid *r=&s.raid;
  if(raid_part(a) && a>WATCHFIRE_LIT) { msg(p,a==SPIKES ? "SPIKES   RAIDERS STEP ON THEM" : a==CRUSHER ? "CRUSHER   FALLS ON RAIDERS BELOW" : "DART POST   SHOOTS DOWN ITS LANE");return true; }
  if(a==WATCHFIRE) {
    if(!raid_rules()) { msg(p,"RAIDS NEED AN EXPEDITION OR DUSK RUSH");return true; }
    if(r->phase==RAID_MEND) { msg(p,"THE BASE IS STILL MENDING");return true; }
    if(r->phase) { msg(p,"ANOTHER FIRE IS ALREADY LIT");return true; }
    if(!outdoors(k)) { msg(p,"THE FIRE NEEDS OPEN SKY");return true; }
    if(p->inv[BOARD]<4) { msg(p,"NEED 4 PLANKS TO LIGHT IT");return true; }
    r->site=cell_tile(k);
    int side=raid_side(r->held*8+1);
    if(!side || !change(k,WATCHFIRE_LIT)) { msg(p,side ? "BUSY - USE AGAIN" : "TOO LITTLE OPEN LAND AROUND THE FIRE");raid_rest();return true; }
    p->inv[BOARD]-=4;
    r->phase=RAID_SET;r->side=side;
    char line[44];
    snprintf(line,sizeof line,"LIT   RAIDERS COME AT DUSK");
    allmsg(line);
    milestone=true;
    return true;
  }
  if(a!=WATCHFIRE_LIT || k!=fire_cell()) return false;
  if(r->phase==RAID_SET) {
    if(!change(k,WATCHFIRE)) { msg(p,"BUSY - USE AGAIN");return true; }
    give(p,BOARD,4);
    raid_rest();
    msg(p,"FIRE PUT OUT   NO RAID TONIGHT");
    milestone=true;
  } else if(r->phase==RAID_ON) {
    if(r->fire>=r->full) msg(p,"THE FIRE BURNS WELL");
    else if(!p->inv[BOARD]) msg(p,"NEED PLANKS TO FEED IT");
    else if(!r->stoke) { p->inv[BOARD]--;r->fire=min(r->full,r->fire+2);r->stoke=9;msg(p,"FIRE +2"); }
  }
  return true;
}
static void dismantle_trap(Player *p,int k) {
  const TrapPart *part=trap_parts(world[k]);
  if(s.mode!=2) for(int j=0;j<3;j++) if(part[j].n && p->inv[part[j].item]+part[j].n>999) { msg(p,"MAKE ROOM FOR THE PARTS");return; }
  char line[44];
  snprintf(line,sizeof line,"%s TAKEN APART",names[world[k]]);
  if(!change(k,mined_space(k))) return;
  if(s.mode!=2) for(int j=0;j<3;j++) give(p,part[j].item,part[j].n);
  p->score++;
  msg(p,line);
}
// --- Waves
static void raid_begin(void) {
  Raid *r=&s.raid;
  if(s.hunt.area) return;
  clear_raiders();
  int crew=0;
  for(int i=0;i<N;i++) crew+=s.p[i].active!=0;
  r->crew=max(1,crew);
  r->full=50+10*(r->crew-1)+(r->held>=HELD_EMBERS ? 25 : 0);
  r->fire=r->full;
  r->phase=RAID_ON;r->wave=0;r->left=0;r->lull=GATHER;r->age=0;r->clock=0;
  char line[44];
  snprintf(line,sizeof line,"RAID %d   FROM %s",r->held+1,raidSides[r->side]);
  allmsg(line);
  milestone=true;
}
static bool spawn_raider(void) {
  Raid *r=&s.raid;
  if(raiders_up()>=RAID_CROWD) return false;
  int size=wave_size(r->held,r->wave,r->crew),b=wave_breed(r->held,r->wave,size-r->left,size);
  for(int i=M-1;i>=0;i--) {
    Mob *m=s.crit+i;
    if(m->kind!=2 || m->hp>0 || m->wait>0 || (b && i==GUARDIAN)) continue;
    for(int tries=0;tries<6;tries++) {
      float a=(r->side-1)*PI/4+((int)(rnd()%101)-50)*.009f;
      V q;
      if(!raid_landing(a,12+rnd()%5,&q)) continue;
      bool close=false;
      for(int j=0;j<N;j++) close|=present_player(j) && dist(s.p[j].pos,q)<5;
      s.wild.breed[i]=b;
      if(close || mob_blocked(m,q)) { s.wild.breed[i]=0;continue; }
      m->pos=q;m->a=a+PI;m->wait=0;
      m->hp=(b==RAMMER ? 10 : foeHealth[b])+min(6,r->held/2);
      foe_phase(i,FOE_LURK,b ? 20 : 0);
      r->chew[i]=r->dodge[i]=r->stale[i]=0;r->near[i]=255;
      return true;
    }
    return false;
  }
  return false;
}
static void raid_hurt(int i,int points) {
  Mob *m=s.crit+i;
  m->hp-=points+(s.raid.held>=HELD_TEMPER)+(s.raid.held>=HELD_EMBERS);
  m->wait=max(m->wait,6);
  if(m->hp>0) return;
  m->hp=0;m->wait=30;
  foe_phase(i,FOE_LURK,0);
  s.wild.breed[i]=0;
}
static bool raid_spoils(Player *p,Mob *m) {
  if(!raiding() || m->kind!=2) return false;
  static const struct { int item,n; } loot[]={{BUSH,1},{COPPER,1},{BUSH,2},{STAR,2},{STAR,4}};
  int i=m-s.crit,b=s.wild.breed[i];
  give(p,loot[b].item,loot[b].n);
  p->score+=25;
  m->hp=0;m->wait=30;
  foe_phase(i,FOE_LURK,0);
  s.wild.breed[i]=0;
  char line[44];
  snprintf(line,sizeof line,"+25 SCORE   +%d %s",loot[b].n,names[loot[b].item]);
  msg(p,line);
  return true;
}
static void burn_down(int points) {
  s.raid.fire=max(0,s.raid.fire-points);
  s.raid.flash=10;
}
// The nearest solid cell a step would enter. Taking the upper one first
// lets a walker climb over what is left.
static int wall_ahead(Mob *m,V q) {
  Body b=body(m);
  int other=-1;
  for(int y=last_cell(q.y+b.high);y>=fl(q.y+b.low);y--) for(int z=fl(q.z-b.radius);z<=last_cell(q.z+b.radius);z++)
    for(int x=fl(q.x-b.radius);x<=last_cell(q.x+b.radius);x++) {
      if(!inside(x,y,z) || !solid(at(x,y,z))) continue;
      int k=idx(x,y,z);
      if(breakable(k)) return k;
      other=-2;
    }
  return other;
}
static void walk_on(Mob *m,V goal,float heading,float speed) {
  float dx=sinf(heading)*speed,dz=-cosf(heading)*speed;
  V q=m->pos,a=add(q,v(dx,0,0));
  bool x=wisp_clear(m,a);
  if(x) q=a;
  V b=add(q,v(0,0,dz));
  bool z=wisp_clear(m,b);
  if(z) q=b;
  if(!x || !z) {
    V step=v(m->pos.x,fl(m->pos.y)+1.001f,m->pos.z),on=add(step,v(sinf(heading)*.2f,0,-cosf(heading)*.2f));
    if(wisp_clear(m,step) && wisp_clear(m,on)) q=on;
    else if(skirt_wall(m,m->pos,goal,!x,!x ? dx : dz,speed,&a) && a.y<=m->pos.y+.01f) q=a;
  }
  m->pos=q;
}
static void settle_down(Mob *m) {
  V fall=add(m->pos,v(0,-.16f,0));
  if(wisp_clear(m,fall)) { m->pos=fall;return; }
  fall.y=fl(m->pos.y)+.001f;
  if(fall.y<m->pos.y && wisp_clear(m,fall)) m->pos=fall;
}
static void march(Mob *m,int i,V goal,float speed,bool fly,int power) {
  Raid *r=&s.raid;
  V from=m->pos;
  float heading=atan2f(goal.x-from.x,from.z-goal.z);
  m->a+=limit(remainderf(heading-m->a,2*PI),-.2f,.2f);
  if(r->dodge[i]) { r->dodge[i]--;heading+=((s.tick>>7)+i)&1 ? 1.25f : -1.25f; }
  if(fly) glide(m,goal,heading,speed);
  else walk_on(m,goal,heading,speed);
  // Coming closer is the only progress. Patience leaves time to follow a
  // wall to a door or a gap, so an opening draws them in.
  int close=(int)limit(hypotf(goal.x-m->pos.x,goal.z-m->pos.z)*8,0,254);
  if(close>r->near[i]+12) r->near[i]=close; // Knocked back or led astray.
  if(close+1<r->near[i]) { r->near[i]=close;r->stale[i]=0;return; }
  if(r->stale[i]>=PATIENCE) {
    int k=wall_ahead(m,add(from,v(sinf(heading)*.2f,0,-cosf(heading)*.2f)));
    if(k>=0) {
      int need=min(255,hardness[world[k]]*2);
      m->pos=from;
      if(s.tick%2) r->chew[i]=min(need,r->chew[i]+power);
      if(r->chew[i]>=need && raid_break(k)) { r->chew[i]=0;r->near[i]=255; }
      if(r->chew[i]<need) return;
    } else if(!r->dodge[i] && s.tick%16==0) r->dodge[i]=40;
  }
  // Boxed in by stone it may not break, or by its own kind. Try again
  // from open ground instead of standing there until dawn.
  if(s.tick%4==0 && ++r->stale[i]>=150) {
    V q;
    r->stale[i]=0;r->near[i]=255;
    for(int n=0;n<8;n++) if(raid_landing(hash(s.tick+n*31+i)%628*.01f,12+n%5,&q) && !mob_blocked(m,q)) { m->pos=q;break; }
  }
}
static void ram_step(Mob *m,int i,Player *p,float d) {
  U *timer=&s.wild.timer[i],*chew=s.raid.chew+i;
  V fire=fire_spot(),goal=p && d<7.5f && wisp_lane(i,p) ? p->pos : fire;
  float want=atan2f(goal.x-m->pos.x,m->pos.z-goal.z),h=hypotf(goal.x-m->pos.x,goal.z-m->pos.z);
  if(*timer) --*timer;
  settle_down(m);
  switch(s.wild.phase[i]) {
    case FOE_LURK:
      if(!*timer && h<9 && fabsf(goal.y-m->pos.y)<2.5f) { m->a=want;foe_phase(i,FOE_WARN,RAM_WARN);return; }
      march(m,i,goal,.043f,false,2);
      return;
    case FOE_WARN:
      if(*timer>9) m->a+=limit(remainderf(want-m->a,2*PI),-.08f,.08f);
      if(!*timer) { foe_phase(i,FOE_HIT,RAM_RUN);*chew=0; }
      return;
    case FOE_HIT: {
      for(int n=0;n<2;n++) {
        V q=add(m->pos,v(sinf(m->a)*.15f,0,-cosf(m->a)*.15f)),up=v(q.x,fl(q.y)+1.001f,q.z);
        if(hypotf(fire.x-m->pos.x,fire.z-m->pos.z)<1.5f && fabsf(fire.y-m->pos.y)<1.6f) { burn_down(5);foe_phase(i,FOE_OPEN,RAM_STUN);return; }
        if(wisp_clear(m,q)) { m->pos=q;continue; }
        int k=wall_ahead(m,q);
        if(k<0 && wisp_clear(m,up)) { m->pos=up;continue; }
        if(k>=0 && *chew<3 && raid_break(k)) { ++*chew;continue; }
        foe_phase(i,FOE_OPEN,RAM_STUN);
        return;
      }
      for(int j=0;j<N;j++) if(present_player(j) && dist(s.p[j].pos,m->pos)<1.35f && wisp_lane(i,s.p+j)) {
        foe_blow(s.p+j,i,4);
        if(s.wild.phase[i]==FOE_HIT) foe_phase(i,FOE_OPEN,40);
        return;
      }
      if(!*timer) foe_phase(i,FOE_OPEN,40);
      return;
    }
    default: if(!*timer) foe_phase(i,FOE_LURK,36);
  }
}
static bool lob(Mob *m,int i,V to) {
  for(int j=0;j<GLOBS;j++) if(!s.wild.glob[j].life) {
    V from=add(m->pos,v(sinf(m->a)*.42f,.72f,-cosf(m->a)*.42f));
    to=add(to,mul(from,-1));
    float time=fmaxf(6,hypotf(to.x,to.z)/.2f);
    s.wild.glob[j]=(Glob){from,v(to.x/time,(to.y+.5f*GLOB_FALL*time*(time+1))/time,to.z/time),90,i+1,0,0};
    return true;
  }
  return false;
}
static void raid_turn(Mob *m,int i) {
  Raid *r=&s.raid;
  int b=s.wild.breed[i],phase=s.wild.phase[i];
  if(s.wild.clang[i]) s.wild.clang[i]--;
  if(m->wait>0) m->wait--;
  if(m->hp<=0) return;
  float d;
  Player *p=wisp_prey(m,&d);
  V fire=fire_spot();
  float h=hypotf(fire.x-m->pos.x,fire.z-m->pos.z),rise=m->pos.y-fire.y;
  if(get(m->pos)==SEA || terrain_overlap(m->pos,body(m))) {
    V up=add(m->pos,v(0,.2f,0));
    if(!mob_blocked(m,up)) m->pos=up;
    else if(++r->stale[i]>=150) { V q;r->stale[i]=0;if(raid_landing((r->side-1)*PI/4,14,&q)) m->pos=q; }
    return;
  }
  if(b==RAMMER) { ram_step(m,i,p,d);return; }
  bool seen=p && d<(b==SPITTER ? 8 : 4.6f) && (phase!=FOE_LURK || wisp_lane(i,p));
  if(b==BURROWER && phase!=FOE_LURK) { burrow(m,i);return; }
  if(phase!=FOE_LURK && !p) { foe_phase(i,FOE_LURK,0);phase=FOE_LURK; }
  if(seen || phase!=FOE_LURK) {
    if(b==BURROWER) {
      if(s.wild.timer[i]) s.wild.timer[i]--;
      settle_down(m);
      m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
      if(d<2.7f && !s.wild.timer[i] && fabsf(p->pos.y-m->pos.y)<1.3f) foe_phase(i,FOE_WARN,BURROW_WARN);
      else if(d>1.6f) walk_on(m,p->pos,m->a,.066f);
    } else if(b) stalk(m,i,p,d);
    else { m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);haunt(m,i,p,d); }
    return;
  }
  if(s.wild.timer[i]) s.wild.timer[i]--;
  bool fly=!b || b==SPITTER;
  if(!fly) settle_down(m);
  if(b==SPITTER && h<7.5f && rise>-1.5f) {
    V from=add(m->pos,v(0,.72f,0)),to=add(fire,v(0,.7f,0));
    m->a=atan2f(fire.x-m->pos.x,m->pos.z-fire.z);
    if(trace(from,add(to,mul(from,-1)),.9f,BODY_RAY).k<0) {
      if(!s.wild.timer[i] && lob(m,i,to)) s.wild.timer[i]=100;
      return;
    }
  }
  if(h<(b==BRUTE ? 1.5f : 1.3f) && fabsf(rise)<1.6f) {
    m->a=atan2f(fire.x-m->pos.x,m->pos.z-fire.z);
    int beat=b==BRUTE ? 50 : 38;
    if(++r->chew[i]>=beat) { r->chew[i]=0;burn_down(b==BRUTE ? 3 : b==BURROWER ? 2 : 1); }
    return;
  }
  march(m,i,fly ? add(fire,v(0,b ? 1.6f : .15f,0)) : fire,b==BRUTE ? .046f : b==BURROWER ? .07f : .058f,fly,b==BRUTE ? 3 : b==BURROWER ? 2 : 1);
}
// --- Traps. They only ever hurt raiders.
typedef struct { int cell[RAID_TRAPS],n,width;D revision,site,seed; } TrapIndex;
static void find_traps(TrapIndex *t,int cx,int cy,int cz,int reach,D mark) {
  if(t->revision==terrainRevision && t->site==mark && t->width==W && t->seed==s.seed) return;
  *t=(TrapIndex){.width=W,.revision=terrainRevision,.site=mark,.seed=s.seed};
  for(int y=max(1,cy-7);y<=min(H-2,cy+9);y++) for(int z=max(0,cz-reach);z<=min(W-1,cz+reach);z++) {
    const U *row=world+idx(0,y,z);
    for(int x=max(0,cx-reach);x<=min(W-1,cx+reach);x++)
      if(row[x]>=WATCHFIRE && row[x]<=CRUSHER && t->n<RAID_TRAPS) t->cell[t->n++]=idx(x,y,z);
  }
}
static void fired(int k,int reach,int life) {
  for(int j=0;j<SHOTS;j++) if(!s.raid.shot[j].life) { s.raid.shot[j]=(TrapShot){cell_tile(k),world[k],life,reach,0};return; }
}
static void traps_tick(void) {
  static TrapIndex t;
  find_traps(&t,s.raid.site&255,s.raid.site>>16,(s.raid.site>>8)&255,RAID_REACH+3,s.raid.site);
  for(int n=0;n<t.n;n++) {
    int k=t.cell[n],a=world[k],beat=a==SPIKES ? SPIKE_BEAT : a==CRUSHER ? CRUSH_BEAT : DART_RATE;
    if(a<=WATCHFIRE_LIT || (s.tick+hash(k))%beat) continue;
    float x=k%W+.5f,y=k/(W*W),z=k/W%W+.5f;
    int pick=-1;
    float best=99;
    int dx=0,dz=0;
    if(dart_post(a)) { dx=glowX[a-DART_N];dz=glowZ[a-DART_N]; }
    for(int i=0;i<M;i++) {
      Mob *m=s.crit+i;
      if(!raider(m)) continue;
      float u=m->pos.x-x,w=m->pos.z-z,up=m->pos.y-y,r=body(m).radius;
      if(a==SPIKES) {
        if(fabsf(u)<.5f+r && fabsf(w)<.5f+r && up>-.3f && up<.9f) { raid_hurt(i,2);pick=i; }
      } else if(a==CRUSHER) {
        if(fabsf(u)<.5f+r && fabsf(w)<.5f+r && up<-.5f && up>-4.5f) { raid_hurt(i,6);pick=i;best=fminf(best,-up-1); }
      } else {
        float ahead=u*dx+w*dz,side=fabsf(u*dz)+fabsf(w*dx);
        if(ahead<.4f || ahead>DART_RANGE || side>.35f+r || up>.75f || up+body(m).high<.35f || ahead>=best) continue;
        V from=v(x+dx*.52f,y+.5f,z+dz*.52f);
        if(trace(from,v(dx,0,dz),ahead-.5f,BODY_RAY).k>=0) continue;
        best=ahead;pick=i;
      }
    }
    if(pick<0) continue;
    if(dart_post(a)) raid_hurt(pick,3);
    fired(k,a==SPIKES ? 0 : (int)limit(best+.5f,1,10),a==CRUSHER ? 26 : a==SPIKES ? 14 : 10);
  }
}
static void raid_tick(void) {
  Raid *r=&s.raid;
  if(r->flash) r->flash--;
  if(r->stoke) r->stoke--;
  if(r->phase==RAID_SET) { if(at_dusk()) raid_begin();return; }
  if(r->phase==RAID_MEND) {
    if(r->clock<60000) r->clock++;
    if(r->clock<20 || s.tick%2) return;
    if(!r->wreck[0]) raid_rest(),milestone=true;
    else mend_one();
    return;
  }
  r->age++;
  for(int j=0;j<SHOTS;j++) if(r->shot[j].life && !--r->shot[j].life) r->shot[j]=(TrapShot){0};
  if(!r->fire || world[fire_cell()]!=WATCHFIRE_LIT) { raid_over(false);return; }
  if(sun()>=.36f) { raid_over(true);return; }
  traps_tick();
  int waves=raid_waves(r->held);
  if(r->lull) {
    if(--r->lull) return;
    r->wave++;r->clock=0;r->spawn=1;
    r->left=wave_size(r->held,r->wave,r->crew);
    return;
  }
  if(r->clock<WAVE_LIMIT) r->clock++;
  if(r->left && !--r->spawn) { if(spawn_raider()) r->left--;r->spawn=r->held>4 ? 13 : 20; }
  bool clear=!r->left && !raiders_up();
  if(clear && r->wave>=waves) { raid_over(true);return; }
  if(r->wave<waves && !r->left && (clear || r->clock>=WAVE_LIMIT)) {
    int side=raid_side(r->held*8+r->wave+1);
    if(side) r->side=side;
    r->lull=LULL;
    char line[44];
    snprintf(line,sizeof line,"%s FROM %s",r->wave+1==waves ? "LAST WAVE" : "NEXT WAVE",raidSides[r->side]);
    allmsg(line);
  }
}
