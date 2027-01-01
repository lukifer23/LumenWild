// Two real programs, each playing one guest in the same world. Menus are
// worked with controller events. In play the bot fills in the command the
// sticks and triggers would have made, and reads only what the host sent.
//   duopad seed NEW_DIR            prepare a world with both in the Deep Hall
//   duopad night NEW_DIR           prepare a camp with every night creature out
//   duopad SCENE SEAT NEW_DIR      SCENE is build, back, deep or stay. SEAT is 1 or 2
// LW_DUO_USB=1 joins through the cable helper instead of an address.
#define LW_DUO_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
enum { BUILDS, RETURNS, FIGHTS, STAYS };
static int scene,seat,act,step_,worstHp=10;
static D began,playAt,actAt,keyAt;
static bool finished;
static float turned;
static bool steering;
static float gaps[9000],replies[64];
static int gapCount,replyCount,stalls;
static D sentAt,tickAt,lastTick,firstTick,firstTickAt,worstStall;
static int wanted=-1;
static int other(void) { return 3-seat; }
static void press(int b) {
  SDL_Event e={.type=SDL_CONTROLLERBUTTONDOWN};
  e.cbutton.button=b;assert(SDL_PushEvent(&e)==1);
  e.type=SDL_CONTROLLERBUTTONUP;assert(SDL_PushEvent(&e)==1);
}
static void next_act(const char *what) {
  printf("seat %d %-34s %5.1f s\n",seat,what,(millis()-began)/1000.);fflush(stdout);
  act++;step_=0;actAt=millis();
}
static int ascending(const void *a,const void *b) { float d=*(const float*)a-*(const float*)b;return (d>0)-(d<0); }
static void report(void) {
  qsort(gaps,gapCount,sizeof *gaps,ascending);qsort(replies,replyCount,sizeof *replies,ascending);
  D span=tickAt-firstTickAt;
  printf("seat %d frames median %.1f p95 %.1f ms, host ticks %.1f a second, worst gap %u ms, %d gaps over 150 ms\n",seat,
    gapCount ? gaps[gapCount/2] : 0,gapCount ? gaps[gapCount*95/100] : 0,span ? (lastTick-firstTick)*1000./span : 0,worstStall,stalls);
  if(replyCount) printf("seat %d press to seen median %.0f worst %.0f ms over %d\n",seat,replies[replyCount/2],replies[replyCount-1],replyCount);
  fflush(stdout);
}
// The host adds each turn to the heading it holds, several ticks after the
// bot last saw it. Count turns already sent instead of sending them twice.
static void face(Cmd *c,float yaw,float pitch) {
  Player *p=self();
  if(!steering) { turned=p->yaw;steering=true; }
  c->yaw=limit(remainderf(yaw-turned,2*PI),-.6f,.6f);
  turned=remainderf(turned+c->yaw,2*PI);
  static float tilted;static D settled;
  if(!settled || s.tick-settled>12) { tilted=p->pitch;turned=remainderf(p->yaw+c->yaw,2*PI);settled=s.tick; }
  c->pit=limit(pitch-tilted,-.6f,.6f);tilted+=c->pit;
  if(c->yaw || fabsf(c->pit)>.001f) settled=s.tick;
}
static void face_point(Cmd *c,V q) {
  V d=add(q,mul(eyes(self()),-1));
  face(c,atan2f(d.x,-d.z),atan2f(d.y,hypotf(d.x,d.z)));
}
static bool walk(Cmd *c,float x,float z) {
  V p=self()->pos;
  float far=hypotf(p.x-x,p.z-z);
  if(far<.3f) return true;
  face(c,atan2f(x-p.x,p.z-z),0);
  if(fabsf(remainderf(self()->yaw-atan2f(x-p.x,p.z-z),2*PI))<.35f) c->dz=fminf(1,far*1.2f);
  return false;
}
// Four planks each, in a stack of two and a stack of two behind it.
static int plank(int who,int n) { return idx(who==1 ? 62 : 66,18+n%2,70-n/2); }
static int standing(int who) { int n=0;for(int i=0;i<4;i++) n+=world[plank(who,i)]==BOARD;return n; }
static void build_scene(Cmd *c) {
  Player *p=self();
  if(act==0) {
    if(s.p[other()].active && millis()-playAt>1200) next_act("sees the other player");
  } else if(act==1) {
    int k=plank(seat,step_),x=k%W,y=k/(W*W),z=k/W%W;
    if(world[k]==BOARD) {
      if(wanted==k) { replies[replyCount++]=millis()-sentAt;wanted=-1; }
      if(++step_==4) next_act("placed four planks");
      actAt=millis();return;
    }
    face_point(c,v(x+.5f,y-.01f,z+.5f));
    Hit h=aim(p);
    if(wanted<0 && millis()-actAt>450 && h.k==k-W*W && h.prev==k) { c->bits|=USE;c->slot=0;wanted=k;sentAt=millis(); }
    if(wanted==k && millis()-sentAt>1500) wanted=-1;
  } else if(act==2) {
    if(standing(1)+standing(2)==8) { grab(basepath,"both-built");next_act("sees all eight planks"); }
  } else if(act==3 && seat==1) {
    int k=plank(1,3);
    if(world[k]==AIR) { next_act("mined one back");return; }
    face_point(c,v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f));
    if(millis()-actAt>600) c->bits|=DIG;
  } else if(act==3) {
    if(world[plank(1,3)]==AIR) { next_act("saw the other player mine it");report();fflush(NULL);_exit(0); } // As if the battery died.
  } else if(act==4) {
    if(!s.p[2].active) next_act("saw the other player drop out");
  } else if(act==5) {
    if(s.p[2].active) next_act("saw the other player come back");
  } else if(act==6 && millis()-actAt>3000) next_act("done");
}
static void return_scene(Cmd *c) {
  (void)c;
  if(act) return;
  if(millis()-playAt<1500) return;
  assert(s.p[1].active && standing(2)==4 && standing(1)==3 && self()->inv[BOARD]==12);
  grab(basepath,"returned");
  next_act("is back with the same pack and world");
}
static void fight_scene(Cmd *c) {
  Player *p=self();
  Under *u=&s.under;
  worstHp=min(worstHp,p->hp);
  if(act==0) { if(s.p[other()].active && u->hp && millis()-playAt>800) { printf("seat %d Delver health %d for two\n",seat,u->full);next_act("meets the Delver"); } return; }
  if(act==1) {
    if(u->wins[seat]) { grab(basepath,"won");next_act("beat the Delver");return; }
    if(!p->hp) { if(!(s.tick%20)) c->op=RESPAWN;return; }
    if(under_room(p->pos)!=DEEP_HALL) return; // Sent back to camp. Cheer from there.
    float dx=p->pos.x-u->pos.x,dz=p->pos.z-u->pos.z,away=hypotf(dx,dz),toward=atan2f(-dx,dz);
    static bool shot;
    if(u->phase==OPENS) {
      face(c,toward,-.1f);
      if(away>2.2f) c->dz=1;
      if(away<3.2f) { c->bits|=DIG;if(!shot && u->flash) { grab(basepath,"fight");shot=true; } }
    } else if(u->phase==RUSHES || (u->phase==WINDS && delver_move()==DO_RUSH && u->timer<15)) {
      float side=sinf(u->a)*dz+cosf(u->a)*dx;
      face(c,u->a+(side>0 ? PI/2 : -PI/2),0);c->dz=1;c->bits|=SPRINT;
    } else if(u->phase==QUAKES) {
      float ring=quake_size(0);
      if(away-ring<2.6f && away-ring>.3f && p->ground) c->bits|=JUMP;
    } else if(u->phase==WINDS && delver_move()==DO_ROCKS) {
      V to=p->pos;float best=-1,now=9;
      for(int i=0;i<ROCKS;i++) now=fminf(now,hypotf(p->pos.x-rock_spot(i).x,p->pos.z-rock_spot(i).z));
      for(int a=0;a<16;a++) {
        V q=add(p->pos,v(1.9f*cosf(a*PI/8),0,1.9f*sinf(a*PI/8)));
        float gap=9;
        for(int i=0;i<ROCKS;i++) gap=fminf(gap,hypotf(q.x-rock_spot(i).x,q.z-rock_spot(i).z));
        if(!blocked(q) && gap>best) { best=gap;to=q; }
      }
      if(now<1.7f) { face(c,atan2f(to.x-p->pos.x,p->pos.z-to.z),0);c->dz=1; }
    } else if(away<4.2f) {
      face(c,atan2f((seat==1 ? 112 : 118)-p->pos.x,p->pos.z-62.5f)+(away<2 ? .9f : 0),0);c->dz=away<3.5f;
    }
  } else if(act==2) {
    static const float path[][2]={{114.9f,55},{114.9f,48},{0,44.8f}};
    if(!p->hp || p->pos.y>6) { next_act("fell, but still has the win");act=4;return; }
    if(step_<3) {
      float x=step_==2 ? (seat==1 ? 112.5f : 115.5f) : path[step_][0];
      // One at a time through the door.
      if(step_==0 && seat==2 && millis()-actAt<4000) return;
      if(walk(c,x,path[step_][1])) step_++;
      return;
    }
    face(c,0,-.55f);
    if(u->gear[seat]) { next_act("took its own piece of gear");act=4;return; }
    if(plinth_at(aim(p).k)>=0 && s.tick%15==0) c->bits|=USE;
  } else if(act==4 && millis()-actAt>2500) { act=5;actAt=millis(); }
}
// Half a minute of a busy night: run, turn, fight and lose the cable once.
static int lostLinks;
static D backAt;
static void stay_scene(Cmd *c) {
  Player *p=self();
  if(!p->hp) { if(!(s.tick%20)) c->op=RESPAWN;return; }
  if(act==0) {
    c->dz=1;c->yaw=.05f;c->bits=SPRINT|(s.tick%40<4 ? JUMP : 0)|(s.tick%30<3 ? DIG : 0);
    if(millis()-playAt>42000 && backAt && millis()-backAt>4000) { grab(basepath,"night");assert(lostLinks==(seat==2));next_act("stayed through the night"); }
    if(!lostLinks && seat==1) backAt=playAt;
  }
}
static bool scene_over(void) { return scene==STAYS ? act==1 && millis()-actAt>1500 : scene==BUILDS ? act==7 : scene==RETURNS ? act==1 && millis()-actAt>4000 : act==5; }
static void duo_command(Cmd *c) {
  if(!joined || page!=PLAY || finished) return;
  c->dx=c->dz=c->yaw=c->pit=0;c->bits=0;c->op=0;c->slot=-1;
  (scene==BUILDS ? build_scene : scene==RETURNS ? return_scene : scene==STAYS ? stay_scene : fight_scene)(c);
}
static void duo_frame(void) {
  static D last;
  static int keys;
  D now=millis();
  if(!began) began=now;
  if(now-began>(scene==FIGHTS || scene==STAYS ? 90000u : 45000u)) {
    printf("seat %d TIMEOUT page %d act %d step %d hp %d at %.1f %.1f %.1f  foe %d phase %d  %s\n",seat,page,act,step_,self()->hp,
      self()->pos.x,self()->pos.y,self()->pos.z,s.under.hp,s.under.phase,notice);
    report();fflush(NULL);_exit(4);
  }
  static Uint64 shown;
  Uint64 t=SDL_GetPerformanceCounter();
  static D gone;
  if(page==PLAY && joined) {
    if(gone) { printf("seat %d back in the world %.1f s later\n",seat,(now-gone)/1000.);gone=0;backAt=now;tickAt=now;lastTick=s.tick;steering=false; }
    if(shown && gapCount<LEN(gaps)) gaps[gapCount++]=(t-shown)*1000./SDL_GetPerformanceFrequency();
    shown=t;
    if(!playAt) { playAt=now;printf("seat %d in the world after %.1f s\n",seat,(now-began)/1000.);firstTick=lastTick=s.tick;firstTickAt=tickAt=now; }
    if(s.tick!=lastTick) {
      worstStall=max(worstStall,now-tickAt);stalls+=now-tickAt>150;
      lastTick=s.tick;tickAt=now;
    }
  } else shown=0;
  if(finished) {
    if(page==TITLE && now-keyAt>300) { report();printf("PASS seat %d\n",seat);fflush(stdout);done=1; }
    else if(now-keyAt>300) { press(page==PLAY ? 6 : page==PAUSED && cur!=entries()-1 ? 11 : 0);keyAt=now; }
    return;
  }
  if(playAt && scene_over()) { finished=true;keyAt=now;return; }
  if(freeze || now-last<160 || page==PLAY || page==WAITING) return;
  last=now;
  if(page==LOST_LINK) {
    static D asked;
    if(now-asked<1000) return;
    asked=now;
    if(!gone) { printf("seat %d link lost at %.1f s\n",seat,(now-began)/1000.);gone=now;lostLinks++; }
    press(0);return;
  }
  if(page==TITLE) { press(cur==2 ? 0 : 12);keys=0;return; }
  if(page==CONNECT) {
    bool usb=getenv("LW_DUO_USB")!=NULL;
    if(guest!=seat) press(cur ? 11 : 14);
    else if(cur!=(usb ? 6 : 5)) press(11);
    else if(++keys<3 || now-began>1000u*keys) press(0);
  }
}
static int prepare(const char *base,bool night) {
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  assert(!mkdir(base,0700) && !open_snapshot(base,1,0,1701,0,0,true) && s.under.built);
  for(int i=1;i<3;i++) {
    Player *p=s.p+i;
    if(night) { p->pos=v(63.5f+i,18.001f,70.5f);p->hp=p->food=10;continue; }
    p->pos=v(i==1 ? 109.5f : 112,2.001f,57.4f);p->yaw=PI/2;p->pitch=0;p->hp=p->food=10;
  }
  if(night) {
    s.days=5;s.tick=5*7200+5200;
    while(sun()>.3f) s.tick++;
    for(int j=0,n=0;j<M;j++) if(s.crit[j].kind==2 && !guardian_id(j)) { s.crit[j].hp=3;s.crit[j].wait=0;s.crit[j].pos=v(56+2*(n%8),18.1f,76+n/8);n++; }
  }
  dirty=true;assert(valid(&s) && savegame());closeworld();
  puts("PASS world ready");
  return 0;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IOLBF,0);
  if(argc==3) return prepare(argv[2],!strcmp(argv[1],"night"));
  if(argc!=4) return 2;
  memcpy(addr,(int[]){127,0,0,1},sizeof addr);
  scene=!strcmp(argv[1],"build") ? BUILDS : !strcmp(argv[1],"back") ? RETURNS : !strcmp(argv[1],"stay") ? STAYS : FIGHTS;
  seat=atoi(argv[2]);assert(seat==1 || seat==2);
  assert(!mkdir(argv[3],0700) || errno==EEXIST);
  char *args[]={argv[0],"--play",argv[3],NULL};
  return lumenwild_entry(3,args) || !finished;
}
