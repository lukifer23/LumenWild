#pragma once
// Three creatures take the places of night spirits, so every weapon,
// charm and ward already knows how to deal with them. Nothing here
// runs, and no random number is drawn, on an island without them.
static const struct { int slot,breed,day; } roster[]={
  {11,BURROWER,1},{12,SPITTER,1},{13,BRUTE,2},{14,BURROWER,3},{16,SPITTER,4},{18,BRUTE,6}
};
static const int foeHealth[]={3,3,2,6,10};
enum { FOE_LURK, FOE_WARN, FOE_HIT, FOE_OPEN };
enum { BURROW_WARN=26, SPIT_WARN=30, SLAM_WARN=28, TROPHIES=5 };
static int foe_health(int i) { return foeHealth[s.wild.breed[i]]; }
static int assigned_breed(int i) {
  if(!(s.wild.rules&DARK_WILDS)) return 0;
  for(int j=0;j<LEN(roster);j++)
    if(roster[j].slot==i) return s.won || s.days>=roster[j].day ? roster[j].breed : 0;
  return 0;
}
static bool trophy(Player *p,int breed) { return s.wild.trophy[p-s.p][breed-1]>=TROPHIES; }
static void foe_phase(int i,int phase,int ticks) { s.wild.phase[i]=phase;s.wild.timer[i]=ticks; }
static float foe_reach(int i) { return ((float[]){1.27f,1.45f,0,2.3f,1.35f})[s.wild.breed[i]]; }
// Ticks until the next blow lands. Spit is judged when it arrives.
static int strike_left(int i) {
  int b=s.wild.breed[i],phase=s.wild.phase[i];
  if(!b) return 54-wisp_beat(i);
  if(b==SPITTER || phase==FOE_OPEN || phase==FOE_LURK) return 255;
  if(phase==FOE_HIT) return 1;
  return s.wild.timer[i]+(b==BURROWER ? 3 : 0);
}
static void foe_blow(Player *p,int i,int points) {
  if(p->hurt || lamp_ward(p)) return;
  // A catch throws the creature off balance before it is struck back.
  int phase=s.wild.phase[i],ticks=s.wild.timer[i];
  if(s.brace[p-s.p].window) foe_phase(i,FOE_OPEN,60);
  if(turn_wisp(p,i)) return;
  foe_phase(i,phase,ticks);
  damage(p,max(1,points-trophy(p,BRUTE)+!!(s.far.rules&TOUGH_NIGHTS)),WISP);
}
// Blows from the front glance off a brute until it has swung.
static bool shielded(Player *p,int i) {
  if(s.wild.breed[i]!=BRUTE || s.wild.phase[i]==FOE_OPEN) return false;
  Mob *m=s.crit+i;
  V d=add(p->pos,mul(m->pos,-1));
  float ahead=d.x*sinf(m->a)-d.z*cosf(m->a);
  return ahead>0 && ahead*ahead>.18f*(d.x*d.x+d.z*d.z);
}
static bool glance(Player *p,int i) {
  if(!shielded(p,i)) return false;
  s.wild.clang[i]=10;
  msg(p,"SHIELD   HIT FROM BEHIND OR AFTER ITS SWING");
  return true;
}
static bool reward_foe(Player *p,Mob *m) {
  int i=m-s.crit,b=s.wild.breed[i];
  if(!b) return false;
  static const struct { int item,n; const char *part,*perk; } spoils[]={
    {0},{COPPER,3,"CLAW","CLAWS   STONE BREAKS FASTER"},{BUSH,3,"GLAND","GLANDS   SPIT HURTS LESS"},
    {STAR,4,"PLATE","PLATES   HEAVY BLOWS HURT LESS"}};
  U *n=&s.wild.trophy[p-s.p][b-1];
  if(*n<99) ++*n;
  give(p,spoils[b].item,spoils[b].n);
  p->score+=40;
  m->wait=1300;
  foe_phase(i,FOE_LURK,0);
  char line[44];
  if(*n==TROPHIES) { snprintf(line,sizeof line,"FIVE %s",spoils[b].perk);milestone=true; }
  else snprintf(line,sizeof line,"+40 SCORE   %s %d%s",spoils[b].part,*n,*n<TROPHIES ? "/5" : "");
  msg(p,line);
  return true;
}
// Burrowers swim through natural ground. Anything built stops them.
static bool dig_floor(float x,float y,float z,int reach,V *out) {
  int a=fl(x),b=fl(z),base=fl(y);
  for(int j=0;j<=2*reach;j++) {
    int h=base+(j&1 ? -(j+1)/2 : j/2);
    if(h<2 || !inside(a,h+1,b) || at(a,h,b)!=AIR || at(a,h+1,b)!=AIR) continue;
    int floor=at(a,h-1,b);
    if(!natural_floor(floor) && floor!=COPPER && floor!=STAR) continue;
    *out=v(x,h+.001f,z);
    return true;
  }
  return false;
}
static bool below_ground(Player *p) {
  int i=p-s.p;
  return p->pos.y<14.5f && !p->fly && !riding(i) && !aloft(i) && !s.far.sailing[i] && get(p->pos)==AIR;
}
static void burrow(Mob *m,int i) {
  U *timer=&s.wild.timer[i];
  Player *p=NULL;
  float d=1000;
  for(int j=0;j<N;j++) if(present_player(j) && (raiding() || below_ground(s.p+j))) {
    float q=dist(m->pos,s.p[j].pos);
    if(q<d) { d=q;p=s.p+j; }
  }
  if(*timer) --*timer;
  if(m->wait) m->wait--;
  switch(s.wild.phase[i]) {
    case FOE_LURK: {
      if(!p) return;
      float dx=p->pos.x-m->pos.x,dz=p->pos.z-m->pos.z,h=hypotf(dx,dz);
      V q;
      if(h>15 || fabsf(p->pos.y-m->pos.y)>4) {
        if(*timer) return;
        // Come up through the floor of the same tunnel, out of reach.
        *timer=30;
        float a=(rnd()%628)*.01f,r=6+rnd()%4;
        if(dig_floor(p->pos.x+cosf(a)*r,p->pos.y,p->pos.z+sinf(a)*r,3,&q)) { m->pos=q;*timer=50; }
        return;
      }
      bool lit=nearby(p,LAMP);
      m->a=atan2f(dx,-dz);
      if(h<2.8f && fabsf(p->pos.y-m->pos.y)<1.3f && !*timer && !lit && !mob_blocked(m,m->pos) && wisp_lane(i,p)) {
        foe_phase(i,FOE_WARN,BURROW_WARN);
        return;
      }
      if(h<(lit ? 4.5f : 1.9f)) return;
      float x=sinf(m->a)*.072f,z=-cosf(m->a)*.072f;
      if(dig_floor(m->pos.x+x,m->pos.y,m->pos.z+z,1,&q) || dig_floor(m->pos.x+x,m->pos.y,m->pos.z,1,&q) ||
         dig_floor(m->pos.x,m->pos.y,m->pos.z+z,1,&q)) m->pos=q;
      return;
    }
    case FOE_WARN:
      // It commits to a direction before it jumps. Step aside late.
      if(p && *timer>7) m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
      if(!*timer) {
        if(mob_blocked(m,m->pos)) foe_phase(i,FOE_LURK,40);
        else foe_phase(i,FOE_HIT,11);
      }
      return;
    case FOE_HIT: {
      V q=add(m->pos,v(sinf(m->a)*.23f,0,-cosf(m->a)*.23f));
      if(wisp_clear(m,q)) m->pos=q;
      for(int j=0;j<N;j++) if(present_player(j) && dist(s.p[j].pos,m->pos)<foe_reach(i) && wisp_lane(i,s.p+j)) {
        foe_blow(s.p+j,i,3);
        *timer=0;
      }
      if(!*timer && s.wild.phase[i]==FOE_HIT) foe_phase(i,FOE_OPEN,52);
      return;
    }
    default: {
      // The leap can end over a drop. Settle onto the floor below.
      V q=add(m->pos,v(0,-.12f,0));
      if(wisp_clear(m,q)) m->pos=q;
      if(*timer) return;
      foe_phase(i,FOE_LURK,80);
      if(dig_floor(m->pos.x,m->pos.y,m->pos.z,3,&q)) m->pos=q;
    }
  }
}
// Handles respawns, dusk and dawn. True when this creature is finished
// for the tick and the shared spirit rules should leave it alone.
static bool wild_turn(Mob *m,int i,bool night) {
  int b=s.wild.breed[i],want=assigned_breed(i);
  if(s.wild.clang[i]) s.wild.clang[i]--;
  if(m->hp>0 && b!=want && !night && (b!=BURROWER || s.wild.phase[i]==FOE_LURK)) {
    s.wild.breed[i]=b=want;
    m->hp=foe_health(i);
    m->wait=0;
    foe_phase(i,FOE_LURK,0);
  }
  if(!b) return false;
  if(b==BURROWER) {
    if(s.mode==1 || s.mode==2 || spirits_gone()) return true;
    if(m->hp>0) burrow(m,i);
    else if(--m->wait<=0) { m->hp=foe_health(i);m->wait=0;foe_phase(i,FOE_LURK,90); }
    return true;
  }
  if(m->hp<=0) {
    if(--m->wait<=0) {
      return_wild(m);
      if(m->hp>0) m->hp=foe_health(i);
      foe_phase(i,FOE_LURK,30);
    }
    return true;
  }
  if(!night) foe_phase(i,FOE_LURK,0);
  return false;
}
static void glide(Mob *m,V goal,float heading,float speed) {
  V q=m->pos,up=add(q,v(0,limit(goal.y-q.y,-.07f,.07f),0));
  if(wisp_clear(m,up)) q=up;
  V start=q;
  float dx=sinf(heading)*speed,dz=-cosf(heading)*speed;
  V a=add(q,v(dx,0,0));
  bool moveX=wisp_clear(m,a);
  if(moveX) q=a;
  V b=add(q,v(0,0,dz));
  bool moveZ=wisp_clear(m,b);
  if(moveZ) q=b;
  if((!moveX && skirt_wall(m,start,goal,true,dx,speed,&a)) ||
     (!moveZ && skirt_wall(m,start,goal,false,dz,speed,&a))) q=a;
  m->pos=q;
}
static void spitter_step(Mob *m,int i,Player *p,float d) {
  U *timer=&s.wild.timer[i];
  if(*timer) --*timer;
  m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
  V goal=add(p->pos,v(0,1.1f,0));
  if(s.wild.phase[i]==FOE_WARN) {
    if(*timer) return;
    foe_phase(i,FOE_LURK,75);
    if(!wisp_lane(i,p)) return;
    for(int j=0;j<GLOBS;j++) if(!s.wild.glob[j].life) {
      V from=add(m->pos,v(sinf(m->a)*.42f,.72f,-cosf(m->a)*.42f));
      V to=add(add(p->pos,v(0,1,0)),mul(from,-1));
      float time=fmaxf(6,hypotf(to.x,to.z)/.2f);
      // A shallow arc. Aimed where the explorer stood, not where they go.
      s.wild.glob[j]=(Glob){from,v(to.x/time,(to.y+.5f*GLOB_FALL*time*(time+1))/time,to.z/time),90,i+1,0,0};
      break;
    }
    return;
  }
  if(!*timer && d<12 && d>2.2f && !m->wait && wisp_lane(i,p)) { foe_phase(i,FOE_WARN,SPIT_WARN);return; }
  float side=m->a+((s.tick/90+i)%2 ? 1.57f : -1.57f);
  if(d<5.5f) glide(m,goal,m->a+PI,.052f);
  else if(d>9) glide(m,goal,m->a,.064f);
  else glide(m,goal,side,.028f);
}
static void brute_step(Mob *m,int i,Player *p,float d) {
  U *timer=&s.wild.timer[i];
  if(*timer) --*timer;
  V fall=add(m->pos,v(0,-.16f,0));
  if(wisp_clear(m,fall)) m->pos=fall;
  else {
    fall.y=fl(m->pos.y)+.001f;
    if(fall.y<m->pos.y && wisp_clear(m,fall)) m->pos=fall;
  }
  float want=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z),turn=remainderf(want-m->a,2*PI);
  switch(s.wild.phase[i]) {
    case FOE_LURK: {
      // It turns slowly. Circle it to reach the unarmored back.
      m->a+=limit(turn,-.042f,.042f);
      if(d<1.95f && fabsf(turn)<.7f && !*timer && wisp_lane(i,p)) { foe_phase(i,FOE_WARN,SLAM_WARN);return; }
      if(d<1.5f || fabsf(turn)>1.2f) return;
      V q=m->pos;
      float dx=sinf(m->a)*.045f,dz=-cosf(m->a)*.045f;
      V a=add(q,v(dx,0,0)),b;
      bool x=wisp_clear(m,a);
      if(x) q=a;
      b=add(q,v(0,0,dz));
      bool z=wisp_clear(m,b);
      if(z) q=b;
      if(!x || !z) {
        V step=v(m->pos.x,fl(m->pos.y)+1.001f,m->pos.z),on=add(step,v(dx*4,0,dz*4));
        if(wisp_clear(m,step) && wisp_clear(m,on)) q=on;
        else if(skirt_wall(m,m->pos,p->pos,!x,!x ? dx : dz,.045f,&a) && a.y<=m->pos.y+.01f) q=a;
      }
      m->pos=q;
      return;
    }
    case FOE_WARN:
      if(*timer) return;
      foe_phase(i,FOE_HIT,5);
      for(int j=0;j<N;j++) if(present_player(j) && s.wild.phase[i]==FOE_HIT &&
          dist(s.p[j].pos,m->pos)<foe_reach(i) && fabsf(s.p[j].pos.y-m->pos.y)<1.1f && wisp_lane(i,s.p+j))
        foe_blow(s.p+j,i,4);
      return;
    case FOE_HIT: if(!*timer) foe_phase(i,FOE_OPEN,48); return;
    default: if(!*timer) foe_phase(i,FOE_LURK,26);
  }
}
static void stalk(Mob *m,int i,Player *p,float d) {
  if(s.wild.breed[i]==SPITTER) spitter_step(m,i,p,d);
  else brute_step(m,i,p,d);
}
static void spit_tick(void) {
  for(int j=0;j<GLOBS;j++) {
    Glob *g=s.wild.glob+j;
    if(!g->life) continue;
    if(!--g->life) continue;
    Hit wall=trace(g->pos,g->vel,1,BODY_RAY);
    if(wall.k>=0) { if(raiding() && world[wall.k]==WATCHFIRE_LIT) { s.raid.fire=max(0,s.raid.fire-2);s.raid.flash=10; } g->life=0;continue; }
    g->pos=add(g->pos,g->vel);
    g->vel.y-=GLOB_FALL;
    if(g->pos.x<1 || g->pos.z<1 || g->pos.x>=W-1 || g->pos.z>=W-1 || g->pos.y<1 || g->pos.y>=H-1 || get(g->pos)==SEA) { g->life=0;continue; }
    Mob *m=s.crit+g->owner-1;
    if(g->by) {
      if(!visible_mob(m) || s.wild.breed[g->owner-1]!=SPITTER) { g->life=0;continue; }
      if(dist(g->pos,add(m->pos,v(0,.6f,0)))<.75f) {
        land_blow(s.p+g->by-1,g->owner-1,3,6,atan2f(g->vel.x,-g->vel.z));
        g->life=0;
      }
      continue;
    }
    for(int i=0;i<N && g->life;i++) {
      Player *p=s.p+i;
      if(!present_player(i) || aloft(i) || dist(g->pos,add(p->pos,v(0,1,0)))>.7f) continue;
      Sunbrace *b=s.brace+i;
      if(b->window && !p->hurt && brace_free(p) && visible_mob(m) && face_wisp(p,m)) {
        V to=add(add(m->pos,v(0,.6f,0)),mul(g->pos,-1));
        float time=fmaxf(4,hypotf(to.x,to.z)/.34f);
        g->vel=v(to.x/time,(to.y+.5f*GLOB_FALL*time*(time+1))/time,to.z/time);
        g->by=i+1;g->life=60;
        b->window=0;b->target=g->owner;b->grade=1;b->flash=BRACE_SPARK;
        if(b->catches<UINT16_MAX) b->catches++;
        p->hurt=10;
        msg(p,"SPIT SENT BACK");
        break;
      }
      g->life=0;
      if(!lamp_ward(p)) damage(p,max(1,2-trophy(p,SPITTER)+!!(s.far.rules&TOUGH_NIGHTS)),WISP);
    }
  }
}
static bool spit_near(Player *p) {
  for(int j=0;j<GLOBS;j++) {
    Glob *g=s.wild.glob+j;
    if(g->life && !g->by && dist(g->pos,add(p->pos,v(0,1,0)))<.6f+.2f*BRACE_OPEN) return true;
  }
  return false;
}
