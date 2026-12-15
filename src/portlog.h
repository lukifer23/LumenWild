#pragma once
static bool fromCrossing;
static void port_open(int i,bool fromMap) {
  if (!harbors() || (unsigned)i>=SHORES) return;
  fromCrossing=fromMap;
  openpage(PORT_LOG);
  cur=i;
  freeze=1;
  int kind=port_kind(i);
  if (fromMap || aloft(me)) cue(FXTurn,.41f,1.1f,0);
  else {
    cue(((enum Cue[]){FXForge,FXMeadow,FXSnow,FXDeck,FXChop,FXWater})[kind],.43f,.95f,0);
    cue(FXChink,.38f,.86f+kind*.072f,73);
    cue(FXChink,.28f,1.29f-kind*.046f,179);
  }
}
static void port_back(void) {
  int i=cur;
  if (fromCrossing) {
    openpage(CROSSINGS);
    sailing_tab(i+1);
  } else openpage(PLAY);
  freeze=1;
}
static void port_command(int berth) {
  builder.on=false;
  openpage(PLAY);
  sendop(SKY_TRIP,berth);
  freeze=1;
}
static bool port_button(int b) {
  if (!harbors() || s.loss || down(me)) return false;
  CloudRun *r=s.cloud.run+me;
  if (page==CROSSINGS && ticket && b==8) { port_open(ticket-1,true); return true; }
  if (page==PORT_LOG) {
    if (b==1 || b==4 || b==6) port_back();
    else if (!r->isle && fromCrossing && (b==9 || b==10 || b==13 || b==14)) {
      cur=(cur+(b==9 || b==13 ? 2 : 1))%SHORES;
      notice[0]=0;
      cue(FXTurn,.38f,1,0);
    } else if (!b) {
      if (r->isle) port_command(0);
      else if (can_board(self(),cur)) port_command(cur+1);
      else warn("STAND BY THE GUIDE AT THIS PIER");
    } else if (b==2 && r->isle) port_command(r->isle);
    else if (b==2 && fromCrossing) {
      if (!can_call_ferry(self())) warn("BOARD AT A PIER, CAMP OR LIGHTHOUSE");
      else {
        int ticket=cur+1;
        openpage(PLAY);
        tracking=TRACK_PLACE+OUTLAND+ticket-1;
        sendop(FERRY,ticket);
        freeze=1;
      }
    }
    return true;
  }
  if (page==PAUSED && r->isle && cur==1 && !b) {
    port_open(r->isle-1,false); return true;
  }
  if (page==PAUSED && r->isle && (b==7 || b==8 || b==9 || b==3)) {
    warn("SELECT DURING RUN FOR COURSE OPTIONS");
    return true;
  }
  if (page!=PLAY || training || sky.active) return false;
  if (r->isle) {
    if (b==6) openpage(PAUSED);
    else if (b==4 || b==3) port_open(r->isle-1,false);
    else if (r->finished) {
      if (!b) port_command(0);
      if (b==2) port_command(r->isle);
    } else if (skating(me) && b>=11 && b<=14) {
      next.bits=(next.bits&~SKATE_KEYS) | 1<<(20+(int[]){0,2,3,1}[b-11]);
    } else if (b==13) next.bits|=USE;
    else return b!=0 && b!=1 && b!=7;
    return true;
  }
  if (b==3 && !builder.on) {
    int i=pilot_talk(self());
    if (i>=0) { port_open(i,false); return true; }
  }
  return false;
}
static void port_clock(int x,int y,D color,D ticks) {
  if(ticks>=180000) {
    text(x,y,color,1,"%02u:%02u:%02u",ticks/108000,ticks/1800%60,ticks/30%60);
    return;
  }
  text(x,y,color,1,"%02u:%02u.%02u",ticks/1800,ticks/30%60,ticks%30*100/30);
}
static void port_log(D beat) {
  int kind=port_kind(cur);
  const CloudPort *a=ports+kind;
  D accent=a->trim,best=s.cloud.best[cur];
  bool live=aloft(me);
  box(0,0,SW,SH,0x0a1429);
  text(11,9,GOLD,2,"CLOUD HARBOR");
  text(186,13,TEAL,1,"%s",coasts[kind].name);
  box(9,30,302,1,0x36536b);
  plate(9,37,302,73,0x54758a);
  memset(depth,0,sizeof depth);
  for (int y=40;y<106;y++) for(int x=13;x<86;x++) {
    pixels[y][x]=mix(0x1f304d,a->cloth,35+2*(y-40));
    depth[y][x]=12;
  }
  Mob m=s.cloud.guide[cur];
  Player c={.pos={64,18,64}};
  m.pos=v(61.92f,19.07f,60.36f);
  m.a=PI-.54f+.11f*sinf(beat*.067f+cur);
  guide_model(lens(&c),m,kind,beat,true);
  text(94,46,accent,2,"%s",a->guide);
  text(156,50,DIM,1,"%s",a->role);
  const char *praise[]={"THE GLASS IS SINGING AGAIN.","THE FEN KNOWS YOUR FOOTSTEPS.",
    "SMOOTH AS A WINTER STREAM.","YOU FOUND A PATH THROUGH IT.","THE COALS ARE GLOWING AGAIN.","THE REEF SHINES AT LAST."};
  text(94,71,WHITE,1,"%s",best ? praise[kind] : a->rumor);
  text(94,91,GOLD,1,"%s",a->name);
  if (best) port_clock(245,91,TEAL,best);
  else text(222,91,DIM,1,"NO TIME YET");
  text(-1,119,WHITE,1,"%s",a->how);
  text(-1,133,accent,1,"%s",a->tip);
  int n=ports_won(),gift=min(2,n);
  plate(9,149,302,41,0x485471);
  text(17,157,GOLD,1,"%s   %s",n==3 ? "ALL CLEAR" : "NEXT GIFT",port_gift[gift]);
  for(int j=0;j<3;j++) {
    box(247+j*17,155,14,10,0x37516a);
    box(249+j*17,157,10,6,j<n ? TEAL : 0x10182e);
  }
  text(17,174,WHITE,1,"%s",port_power[gift]);
  text(-1,198,notice[0] || (s.mode==3 && !s.won) ? PINK : DIM,1,"%s",notice[0] ? notice :
       s.mode==3 && !s.won ? "DUSK CLOCK KEEPS RUNNING ON COURSES" : live ?
       "RETURNING TO THE PIER ENDS THIS RUN" : fromCrossing ? "LEFT RIGHT PORT    X FERRY TO PIER" :
       "NO HEALTH OR FOOD COST   SELECT TO LEAVE");
  box(0,214,SW,26,0x18314a);
  text(-1,223,TEAL,1,"%s",live ? "A RETURN TO PIER   X RETRY   B RESUME" :
       fromCrossing && !can_board(self(),cur) ? "X TAKE FERRY   B BACK" : "A BOARD    B BACK");
}
