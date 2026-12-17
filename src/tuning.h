#pragma once
// The stick being tested never drives its own menu. Use the D-pad to
// edit this working copy. Only a successful save publishes both sticks.
static struct {
  PadProfile edit;
  int which,row;
  bool open,sampling,checking;
  D began;
  struct { int lo,hi; int64_t sum; } range[2];
  int n;
  const char *note;
} padEdit;
static void center_cancel(const char *reason) {
  padEdit.sampling=false;
  padEdit.note=reason;
}
static void center_start(D now) {
  padEdit.began=now;
  padEdit.sampling=true;
  padEdit.n=0;
  for(int i=0;i<2;i++) {
    padEdit.range[i].lo=32768;
    padEdit.range[i].hi=-32768;
    padEdit.range[i].sum=0;
  }
  padEdit.note=NULL;
}
static void center_read(D now,bool attached,int rx,int ry) {
  if(!padEdit.sampling) return;
  if(!attached) { center_cancel("CONNECT A CONTROLLER FIRST");return; }
  D dt=now-padEdit.began;
  if(dt<480) return;
  if(dt>2500 || abs(rx)>8192 || abs(ry)>8192 || rx*rx+ry*ry>8192*8192) {
    center_cancel("LET GO OF THE STICK AND TRY AGAIN");return;
  }
  for(int i=0;i<2;i++) {
    int q=i ? ry : rx;
    padEdit.range[i].lo=min(q,padEdit.range[i].lo);
    padEdit.range[i].hi=max(q,padEdit.range[i].hi);
    if(padEdit.range[i].hi-padEdit.range[i].lo>1640) {
      center_cancel("STICK MOVED   Y TO TRY AGAIN");return;
    }
    padEdit.range[i].sum+=q;
  }
  padEdit.n++;
  if(dt<1480) return;
  if(padEdit.n<10) { center_cancel("TOO FEW SAMPLES   Y TO TRY AGAIN");return; }
  StickProfile *v=&padEdit.edit.stick[padEdit.which];
  v->x=padEdit.range[0].sum/padEdit.n;
  v->y=padEdit.range[1].sum/padEdit.n;
  center_cancel("CENTER FOUND   TEST WITH THE STICK");
}
static void edit_sticks(void) {
  memset(&padEdit,0,sizeof padEdit);
  padEdit.open=true;
  padEdit.which=1;
  padEdit.edit=padProfile;
}
static void tune_button(int b) {
  if(b==1 || b==6) {
    if(padEdit.sampling) center_cancel("CENTER CHECK CANCELED");
    else { padEdit.open=false;padEdit.note="CHANGES CANCELED"; }
    cue(FXBack,.45f,1,0);
    return;
  }
  if(padEdit.sampling) return;
  StickProfile *v=&padEdit.edit.stick[padEdit.which];
  if(b==0) {
    PadProfile before=padProfile;
    padProfile=padEdit.edit;
    notice[0]=0;
    if(!prefs(true)) {
      padProfile=before;
      padEdit.note="SAVE FAILED   A RETRY   B CANCEL";
      return;
    }
    padEdit.open=false;
    padEdit.note=notice[0] ? "CHECK SETTINGS AFTER RESTART" : "STICK SETTINGS SAVED";
    cue(FXPack,.54f,1.1f,0);
    return;
  }
  padEdit.note=NULL;
  if(b==9 || b==10) padEdit.which^=1;
  else if(b==11 || b==12) padEdit.row=(padEdit.row+(b==12 ? 1 : 2))%3;
  else if(b==13 || b==14) {
    int d=b==13 ? -1 : 1;
    if(padEdit.row==0) v->dead=limit(v->dead+d,4,32);
    else if(padEdit.row==1) v->full=limit(v->full+d,70,100);
    else v->curve=limit(v->curve+d*3,0,90);
  } else if(b==2) {
    *v=factoryPad.stick[padEdit.which];
    padEdit.note=padEdit.which ? "RIGHT STICK RESET   A TO SAVE" : "LEFT STICK RESET   A TO SAVE";
  } else if(b==3) center_start(millis());
  else return;
  cue(FXTurn,.38f,1,0);
}
static int raw_coord(int corrected,int zero) {
  float c=zero*(1.f/32768);
  return (int)roundf(44*c+corrected*(corrected>=0 ? 1-c : 1+c));
}
static void stick_ring(int x,int y,int r,D col,StickProfile profile) {
  // Midpoint circle. The two radii show the amount of stick travel
  // ignored at rest and the distance needed for full speed.
  int u=0,v=r,d=1-r;
  while(u<=v) {
    for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2) {
      pixels[y+raw_coord(v*b,profile.y)][x+raw_coord(u*a,profile.x)]=col;
      pixels[y+raw_coord(u*b,profile.y)][x+raw_coord(v*a,profile.x)]=col;
    }
    if(d<0) d+=2*u+3;
    else { d+=2*(u-v)+5;v--; }
    u++;
  }
}
static void stick_target(int x,int y,float rx,float ry,StickProfile v) {
  Stick move=stick_response(rx,ry,v);
  box(x-46,y-46,93,93,0x101f32);
  box(x-46,y,93,1,0x34485a);box(x,y-46,1,93,0x34485a);
  stick_ring(x,y,(int)roundf(44*v.full/100.f),0x506f87,v);
  stick_ring(x,y,(int)roundf(44*v.dead/100.f),0xcb8041,v);
  int ax=x+(int)roundf(44*rx),ay=y+(int)roundf(44*ry);
  int bx=x+(int)roundf(44*move.x),by=y+(int)roundf(44*move.y);
  for(int i=1;i<44;i+=2)
    box(x+(int)roundf(i*move.x),y+(int)roundf(i*move.y),1,1,0x508b9e);
  box(ax-4,ay-4,9,9,GOLD);box(ax-3,ay-3,7,7,INK);
  box(bx-2,by-2,5,5,TEAL);
}
static void tuning_panel(D now,float rx,float ry,bool connected) {
  StickProfile v=padEdit.edit.stick[padEdit.which];
  Stick move=stick_response(rx,ry,v);
  box(0,0,SW,SH,0x091423);
  text(11,10,GOLD,2,"STICK TUNING");
  text(181,14,TEAL,1,"L1  %s  R1",padEdit.which ? "RIGHT LOOK" : "LEFT MOVE ");
  box(10,30,300,1,0x38516a);
  panel(10,36,122,129);
  stick_target(71,91,rx,ry,v);
  int input=(int)roundf(100*hypotf(rx,ry));
  int output=(int)roundf(100*hypotf(move.x,move.y));
  text(16,149,GOLD,1,"RAW %3d%%",input);
  text(72,149,TEAL,1,"GAME %3d%%",output);
  const char *labels[]={"DEAD ZONE","FULL TILT","FINE CONTROL"};
  int value[]={v.dead,v.full,v.curve},minV[]={4,70,0},maxV[]={32,100,90};
  for(int j=0;j<3;j++) {
    int x=140,y=36+j*37;
    bool on=j==padEdit.row && !padEdit.sampling;
    D col=on ? TEAL : DIM;
    box(x,y,170,33,on ? 0x16384a : 0x122339);
    box(x,y,3,33,on ? TEAL : 0x284056);
    text(x+10,y+6,on ? WHITE : DIM,1,"%s",labels[j]);
    text(x+117,y+6,col,1,on ? "<%3d%%>" : " %3d%%",value[j]);
    box(x+10,y+21,149,4,0x304a61);
    int w=148*(value[j]-minV[j])/(maxV[j]-minV[j]);
    box(x+10,y+21,w,4,col);
    box(x+9+w,y+19,3,8,WHITE);
  }
  text(144,151,connected ? DIM : PINK,1,connected ? "CENTER   X %+3d   Y %+3d" : "NO PAD CONNECTED",
       (int)roundf(v.x*100.f/32768),(int)roundf(v.y*100.f/32768));
  if(padEdit.sampling) {
    text(-1,176,GOLD,1,"RELEASE THE %s STICK",padEdit.which ? "RIGHT" : "LEFT");
    box(29,192,262,5,0x294459);
    box(29,192,262*min(1480,now-padEdit.began)/1480,5,TEAL);
    text(-1,217,DIM,1,"MEASURING CENTER   B CANCEL");
  } else {
    static const char *help[]={"INCREASE TO STOP DRIFT WHILE AT REST",
      "LOWER TO REACH FULL SPEED WITH LESS TRAVEL",
      "INCREASE FOR SMALLER MOVES NEAR THE CENTER"};
    box(10,170,300,18,0x1c3046);
    text(-1,175,padEdit.note ? GOLD : WHITE,1,"%s",padEdit.note ? padEdit.note : help[padEdit.row]);
    text(-1,199,DIM,1,"D PAD ADJUST    Y CENTER    X RESET STICK");
    text(-1,220,TEAL,1,"A SAVE BOTH     B CANCEL");
  }
}
