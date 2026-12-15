#pragma once
#include "portfx.h"
// A north-up plan of this deck. Reef walls are sampled under water at the
// height a diver can swim through. Lily pads and ladders are sampled above it.
static void course_map(const CloudRun *r,int kind,Tile c) {
  const int cx=285,cy=35;
  plate(cx-31,cy-31,62,62,ports[kind].trim);
  box(cx-28,cy-28,56,56,0x0e1d34);
  if (kind==GLACIER) {
    for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) {
      int x=cx+a*11,y=cy+b*11;
      bool stop=ice_rock(a*4,b*4);
      box(x-5,y-5,10,10,stop ? 0x22304a : 0x407fa7);
      if (stop) { box(x-3,y-3,6,6,0x171a32); box(x-3,y-3,6,1,WHITE); }
    }
  } else for(int z=-13;z<=13;z++) for(int x=-13;x<=13;x++) {
    if(abs(x)+abs(z)>22) continue;
    int u=c.x+x,w=c.z+z;
    int atEye=at(u,kind==REEF ? 33 : 36,w),floor=at(u,35,w);
    D col=solid(atEye) ? 0x13182c : 0x426574;
    if (kind==FEN) col=floor==STEPS ? TEAL : atEye==LOG ? 0x744242 :
      solid(atEye) ? 0x0d2537 : floor==AIR ? 0x1e456c : 0x51a95c;
    if (kind==JADE_HILLS) col=solid(atEye) ? 0x132d30 : 0x75a273;
    if (kind==REEF) col=atEye==SEA ? floor==LAMP ? WHITE : 0x216a9a : floor==QUAY ? 0xc98e6b : 0x1b1b34;
    if (kind==SAFFRON && floor==TILES) col=0xb09065;
    box(cx+x*2-1,cy+z*2-1,2,2,col);
  }
  if (kind==SAFFRON) {
    box(cx-16,cy+12,16,1,GOLD);
    box(cx-2,cy+10,4,4,WHITE);
    box(cx+13,cy+9,6,6,GOLD);
    box(cx+14,cy+10,4,4,INK);
  }
  for(int j=0;j<3;j++) {
    bool done=r->marks&(1<<j);
    Tile q=ports[kind].mark[j];
    int x=cx+(kind==GLACIER ? q.x/4*11 : q.x*2),y=cy+(kind==GLACIER ? q.z/4*11 : q.z*2);
    if (kind==CINDER_RIFT && !done) {
      D hue=vent_tone[vent_cycle(r,j)];
      box(x-5,y-5,11,11,hue);
      box(x-4,y-4,9,9,INK);
    }
    if (kind==SAFFRON) {
      Tile d=cardinal[r->dial[j]];
      for(int k=2;k<=7;k++) box(x+k*d.x-1,y+k*d.z-1,2,2,done ? TEAL : WHITE);
    }
    box(x-2,y-2,5,5,INK);
    box(x-2,y-1,5,3,done ? TEAL : GOLD);
    box(x-1,y-2,3,5,done ? TEAL : GOLD);
    box(x-1,y-1,2,2,done ? INK : r->time%33<10 ? WHITE : 0xe67e2c);
  }
  float scale=kind==GLACIER ? 2.75f : 2;
  for(int i=0;i<N;i++) {
    int k=(me+i+1)%N;
    if(k!=me && (!present_player(k) || s.cloud.run[k].isle!=r->isle)) continue;
    const Player *p=s.p+k;
    int x=cx+fl((p->pos.x-c.x-.5f)*scale+.5f),y=cy+fl((p->pos.z-c.z-.5f)*scale+.5f);
    D hue=k==me ? WHITE : PINK;
    float a=sinf(p->yaw),b=-cosf(p->yaw);
    for(int d=0;d<6;d++) box(x+fl(a*d)-1,y+fl(b*d)-1,3,3,INK);
    box(x-2,y-2,5,5,INK);
    for(int d=1;d<6;d++) box(x+fl(a*d),y+fl(b*d),1,1,hue);
    box(x-1,y-1,3,3,hue);
  }
  box(cx-2,4,5,2,WHITE);
}
static void course_clear(CloudRun *r,D beat) {
  int i=r->isle-1;
  D ink=ports[port_kind(i)].trim;
  dim(108);
  for(int n=0;n<61;n++) {
    D z=hash(n+71);
    int y=(z%240+(beat*(1+n%3))/2)%242;
    int x=(z>>10)%320+fl(sinf((beat%4096)*.083f+2*n)*6);
    box(x,y,1+(n%3),2,n%2 ? GOLD : ink);
  }
  plate(26,34,268,170,ink);
  box(52,50,216,1,0x3f5363);
  caption(44,ink,ports[port_kind(i)].name);
  text(-1,68,GOLD,2,"%s",r->record && !r->reward ? "NEW RECORD" : "COURSE CLEAR");
  text(64,95,DIM,1,"TIME");
  port_clock(52,107,WHITE,course_time(r));
  text(207,95,DIM,1,"BEST");
  port_clock(195,107,TEAL,s.cloud.best[i]);
  for(int k=0;k<3;k++) {
    int x=142+k*18;
    box(x-5,100,11,5,0xd5923f);
    box(x-3,97,7,10,GOLD);
    box(x-2,99,4,5,WHITE);
  }
  box(51,125,218,1,0x3f5363);
  if(r->reward) {
    text(-1,135,GOLD,1,"+250   CREW GIFT   %s",port_gift[r->reward-1]);
    text(-1,150,WHITE,1,"%s",port_power[r->reward-1]);
  } else {
    text(-1,135,WHITE,1,"COURSES CLEARED   %d/3",ports_won());
    if(r->strikes) text(-1,150,GOLD,1,"INCLUDES %d SECONDS OF PENALTIES",r->strikes*2);
    else text(-1,150,TEAL,1,"NO TIME PENALTIES");
  }
  box(43,172,234,22,0x21374e);
  text(-1,180,WHITE,1,"A RETURN TO PIER    X RETRY");
  if(self()->ttl && !strncmp(self()->note,"DOCK ",5)) caption(213,PINK,self()->note);
}
static void port_hud(void) {
  Player *p=self();
  CloudRun *r=&s.cloud.run[me];
  int i=r->isle-1,kind=port_kind(i);
  const CloudPort *a=ports+kind;
  Tile c=cloud_center(i);
  if (r->finished) {
    course_clear(r,s.tick);
    if (diskFault || writer.thread) caption(10,diskFault ? PINK : GOLD,diskFault ? "SAVE ERROR" : "SAVING...");
    return;
  }
  plate(4,4,94,33,a->trim);
  text(10,10,a->trim,1,"%s",a->name);
  port_clock(10,23,WHITE,course_time(r));
  for(int j=0;j<3;j++) {
    int x=64+j*10;
    D color=r->marks&(1<<j) ? r->flash>12 ? WHITE : TEAL : 0x566580;
    box(x,24,8,4,color);
    box(x+2,22,4,8,color);
    box(x+3,24,2,3,r->marks&(1<<j) ? WHITE : INK);
  }
  if(r->strikes) {
    plate(4,38,74,14,0x80364d);
    text(11,42,PINK,1,"+%d SEC",r->strikes*2);
  }
  if (s.mode==3 && !s.won) {
    int left=(3*DAY*day_scale()-s.tick+29)/30;
    plate(4,53,81,14,0x954753);
    text(11,56,left<=60 ? PINK : GOLD,1,"DUSK %02d:%02d",left/60,left%60);
  }
  course_map(r,kind,c);
  const char *help=a->tip;
  D accent=a->trim;
  if (kind==SAFFRON) {
    int target=sun_focus(p,c);
    D focus=target>=0 ? GOLD : WHITE;
    box(155,119,11,3,INK); box(159,115,3,11,INK);
    box(156,120,9,1,focus); box(160,116,1,9,focus);
    if (target>=0) {
      char note[46];
      snprintf(note,sizeof note,"L2 TURN   MIRROR %d   %s",target+1,
               ((const char *[]){"NORTH","EAST","SOUTH","WEST"})[r->dial[target]]);
      caption(138,GOLD,note);
    }
    help="L2 TURN MIRROR    SELECT OPTIONS";
  } else if (kind==CINDER_RIFT) {
    plate(104,4,136,28,0x655069);
    for(int j=0;j<3;j++) {
      int x=110+j*43,state=vent_cycle(r,j);
      bool won=r->marks&(1<<j);
      int value=(r->time+53*j)%150;
      int elapsed=state==0 ? value : state==1 ? value-73 : value-106;
      int duration=state==0 ? 73 : state==1 ? 33 : 44;
      D col=won ? TEAL : vent_tone[state];
      text(x+3,10,col,1,"%s",won ? "DONE" : ((const char *[]){"COOL","MOVE","HOT"})[state]);
      box(x+1,22,33,3,0x361721);
      box(x+1,22,won ? 33 : 33-elapsed*33/duration,3,col);
    }
    if(r->heat) {
      plate(118,134,84,10,0x357577);
      box(122,137,76*r->heat/16,4,TEAL);
    }
    help="STAND ON COOL MARKS    SELECT OPTIONS";
  } else if (kind==REEF) {
    bool pearl=relic_on(me,PEARL);
    int left=180-r->breath;
    plate(108,4,120,24,0x3385af);
    D tone=pearl || left>50 ? TEAL : PINK;
    if(pearl) text(125,10,tone,1,"PEARL   FREE DIVE");
    else text(132,10,tone,1,"AIR   %d SEC",(left+14)/15);
    box(113,20,110,3,0x592539);
    box(113,20,left*110/180,3,tone);
    help=left<45 ? "LOW AIR    HOLD A TO SURFACE" : "B DIVE   A RISE   SELECT OPTIONS";
    accent=tone;
  } else if(kind==FEN) {
    help=p->pos.y<35.42f ? "SWIM TO TEAL STEM   HOLD A TO CLIMB" : "A JUMP   GOLD LIGHTS   SELECT OPTIONS";
  } else if(kind==GLACIER) help="STICK OR D PAD SLIDE   SELECT OPTIONS";
  else if(kind==JADE_HILLS) help="FIND THREE LIGHTS    SELECT OPTIONS";
  if (p->ttl) caption(205,WHITE,p->note);
  else if (showfps) {
    plate(4,70,63,14,0x485471);
    text(9,73,WHITE,1,"%d FPS",fps);
  }
  caption(222,accent,help);
  if (diskFault || writer.thread) caption(69,diskFault ? PINK : GOLD,diskFault ? "SAVE ERROR" : "SAVING...");
}
