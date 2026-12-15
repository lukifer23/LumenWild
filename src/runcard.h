#pragma once
// A read-only chart. Looking at records never arms a clock or changes the
// current player route. Crew can replace a course while this page is up.
enum { DIAL_MAP, DIAL_TIMES, DIAL_RULES };
typedef struct {
  D root,layout;
  int tab,item,line;
  bool trace;
} RaceChart;
static RaceChart courseCard;

static void clock_open(int k) {
  D origin=track_tile(k);
  if(!origin || world[k]!=RUN_CLOCK) return;
  openpage(COURSE_CARD);
  freeze=1;
  courseCard=(RaceChart){.root=origin,.layout=live_course(origin).layout};
  cue(FXLatch,.36f,1.26f,0);
  cue(FXChink,.26f,1.21f,78);
}
static RunCourse dial_read(void) {
  RunCourse c=live_course(courseCard.root);
  if(c.layout!=courseCard.layout) {
    courseCard.layout=c.layout;
    courseCard.item=0;
    courseCard.trace=false;
  }
  return c;
}
static int clock_points(const RunCourse *c) {
  return 1+min(MAX_RUN_BELLS,c->count)+min(LEN(c->mat),c->springs);
}
static D clock_point(const RunCourse *c,int i) {
  int n=min(MAX_RUN_BELLS,c->count);
  return !i ? c->origin : i<=n ? c->bell[i-1] : c->mat[i-n-1];
}
static int clock_times(void) {
  int n=0;
  while(n<RUN_RECORDS && s.runs.best[n].origin) n++;
  return n;
}
static void clock_button(int b) {
  RaceChart *q=&courseCard;
  RunCourse c=dial_read();
  if(b==1 || b==6) {
    if(b==1 && q->tab!=DIAL_MAP) q->tab=DIAL_MAP;
    else { openpage(PLAY);freeze=1; }
    cue(FXBack,.28f,1.22f,0);
    return;
  }
  int move=(b==14 || b==12 || b==10)-(b==13 || b==11 || b==9);
  if(b==2) q->tab=q->tab==DIAL_TIMES ? DIAL_MAP : DIAL_TIMES;
  else if(b==3) q->tab=q->tab==DIAL_RULES ? DIAL_MAP : DIAL_RULES;
  else if(q->tab==DIAL_MAP) {
    int count=clock_points(&c);
    if(b==0 && c.layout && run_record(&s.runs,q->root,q->layout)>=0) q->trace=!q->trace;
    else if(move && count>1) q->item=(q->item+move+count)%count;
    else return;
  } else if(q->tab==DIAL_TIMES && clock_times()>0 && move)
    q->line=(q->line+move+clock_times())%clock_times();
  else return;
  cue(FXTurn,.31f,move<0 ? .95f : 1.21f,0);
}
static int dial_x(D tile) { return (int)(tile&255)-(int)(courseCard.root&255); }
static int dial_z(D tile) { return (int)((tile>>8)&255)-(int)((courseCard.root>>8)&255); }
static int dial_h(D tile) { return (int)(tile>>16)-(int)(courseCard.root>>16); }
static void podium(int x,int y,int j) {
  bool win=s.runs.medals&(1<<j);
  D col=!win ? 0x465770 : j==0 ? TEAL : j==1 ? PINK : GOLD;
  box(x-5,y,4,10,win ? 0xb34e65 : 0x243a57);
  box(x+1,y,4,10,win ? 0x944863 : 0x243a57);
  box(x-4,y-6,9,12,col);
  box(x-6,y-4,13,8,col);
  box(x-4,y-4,9,8,win ? INK : 0x172740);
  text(x-2,y-3,win ? WHITE : DIM,1,"%d",j+1);
}
static void watch_face(int x,int y,int r,D rim) {
  box(x-2,y-r-3,5,3,rim);
  for(int j=-r;j<=r;j++) {
    int n=min(r,r-abs(j)+(r*2)/5);
    box(x-n,y+j,2*n+1,1,rim);
    if(abs(j)<r-1 && n>=3) box(x-n+2,y+j,n*2-3,1,0x0b1831);
  }
  box(x,y-r+3,1,r-2,WHITE);
  box(x,y,r-2,1,0xff7150);
}
static void clock_guide(void) {
  text(13,41,TEAL,1,"COURSE KIT");
  text(166,41,DIM,1,"START L1   SINGLE L2");
  static const char *const steps[][2]={
    {"CLOCK   L2 TO ARM OR CANCEL","STAND ON THE CLOCK. MOVE TO START."},
    {"BELL   LAND ON 2 TO 8 GOLD TILES","ANY ORDER. RETURN BEFORE 120 SECONDS."},
    {"SPRING   A HIGH JUMP   B SOFT LANDING","JUMP FIRST. STEER AT THE TOP OF THE ARC."}
  };
  for(int i=0;i<3;i++) {
    int y=55+i*30;
    icon(14,y+5,i==0 ? RUN_CLOCK : i==1 ? RUN_BELL : SPRING_MAT,2);
    text(41,y+3,i==2 ? PINK : i ? GOLD : TEAL,1,"%s",steps[i][0]);
    text(41,y+15,WHITE,1,"%s",steps[i][1]);
  }
  text(12,149,DIM,1,"RANGE  10 N S E W   6 BELOW TO 10 ABOVE");
  box(9,164,302,1,0x314965);
  for(int j=0;j<3;j++) {
    int x=13+j*101;
    podium(x+5,183,j);
    text(x+17,180,WHITE,1,"%s",((const char *[]){"FINISH","4 BELLS","2 HIGH"})[j]);
  }
  text(-1,203,GOLD,1,s.runs.medals==RUN_RIBBONS ?
       "SKYRUNNER   READY TO WEAR" : "3 RIBBONS EARN THE SKYRUNNER OUTFIT");
}
static RunLap clock_result(int line) {
  RunBook *b=&s.runs;
  return b->best[(b->write+RUN_RECORDS-line-1)%RUN_RECORDS];
}
static void record_order(int x,int y,RunLap a) {
  for(int i=0;i<a.count;i++) {
    box(x+i*15,y,12,12,i==0 ? GOLD : 0x304768);
    text(x+i*15+4,y+3,i==0 ? INK : WHITE,1,"%d",ring_order(a.order,i)+1);
  }
}
static void clock_scores(void) {
  int n=clock_times();
  if(!n) {
    watch_face(160,85,17,TEAL);
    text(-1,124,GOLD,1,"YOUR FIRST TIME GOES HERE");
    text(-1,144,WHITE,1,"TOUCH EVERY BELL AND RETURN TO THE CLOCK");
    text(-1,171,DIM,1,"12 LAYOUTS PER ISLAND");
    return;
  }
  int line=min(n-1,courseCard.line),offset=(line/6)*6;
  text(13,40,DIM,1,"CLOCK  X   Z   H     BELLS   SEAT     TIME");
  for(int i=offset;i<min(n,offset+6);i++) {
    int y=56+(i-offset)*18;
    RunLap a=clock_result(i);
    bool here=a.origin==courseCard.root && a.layout==courseCard.layout;
    if(line==i) { box(9,y-4,302,15,0x304764);box(9,y-4,3,15,GOLD); }
    char time[14];lap_time(time,sizeof time,a.ticks);
    text(17,y,here ? TEAL : DIM,1,"%s",here ? "HERE" : "    ");
    text(50,y,WHITE,1,"%3u %3u %3u",a.origin&255,(a.origin>>8)&255,a.origin>>16);
    text(154,y,GOLD,1,"%d",a.count);
    text(199,y,TEAL,1,"P%d",a.seat);
    text(240,y,WHITE,1,"%s S",time);
  }
  RunLap a=clock_result(line);
  box(9,166,302,1,0x334965);
  text(12,180,GOLD,1,"FASTEST ORDER");
  record_order(112,177,a);
  text(271,180,TEAL,1,"%d/%d",line+1,n);
  bool same=a.origin==courseCard.root && a.layout==courseCard.layout;
  text(-1,203,DIM,1,same ? "CURRENT LAYOUT   A ON MAP SHOWS ORDER" :
       "CHANGE BELLS OR MATS TO START A NEW RECORD");
}

// North stays up on both the chart and the island atlas. Fit a little
// margin round small starter yards and preserve one square per tile.
typedef struct { int x,z,unit; } RaceGrid;
static RaceGrid dial_grid(const RunCourse *c) {
  int l=0,r=0,t=0,b=0;
  for(int i=1;i<clock_points(c);i++) {
    D a=clock_point(c,i);
    l=min(l,dial_x(a));r=max(r,dial_x(a));t=min(t,dial_z(a));b=max(b,dial_z(a));
  }
  int size=151/min(21,max(7,3+max(b-t,r-l)));
  return (RaceGrid){85-size*(r+l)/2,115-size*(b+t)/2,size};
}
static void dial_deck(RaceGrid g) {
  int u=g.unit;
  box(7,37,157,157,0x42647e);
  box(8,38,155,155,0x101f33);
  int x=courseCard.root&255,z=(courseCard.root>>8)&255,y=(courseCard.root>>16)-1;
  for(int j=-RUN_RANGE;j<=RUN_RANGE;j++) for(int k=-RUN_RANGE;k<=RUN_RANGE;k++) {
    int a=g.x+k*u-u/2,b=g.z+j*u-u/2;
    if(a<9 || a+u>162 || b<39 || b+u>192 || !inside(x+k,y,z+j)) continue;
    D base=0x192d43;
    int h=min(y+RUN_UP,skyline[(z+j)*W+x+k]-1);
    for(;h>=max(0,y-RUN_DOWN);h--) {
      int m=at(x+k,h,z+j);
      if(!solid(m) && m!=SEA) continue;
      base=m==SEA ? 0x184966 : track_block(m) || m==BOARD ?
        h>y ? 0x9a6150 : 0x63404a : h>y ? 0x46637a : h==y ? 0x324b60 : 0x1d354b;
      break;
    }
    box(a,b,u-1,u-1,base);
    if(h>y) box(a,b,u-1,1,0xc69b72);
  }
}
static void clock_path(RaceGrid g,const RunCourse *c,RunLap a) {
  D prev=c->origin;
  for(int i=0;i<=a.count;i++) {
    D next=i==a.count ? c->origin : c->bell[ring_order(a.order,i)];
    int x=g.x+g.unit*dial_x(prev),y=g.z+g.unit*dial_z(prev);
    int dx=g.x+g.unit*dial_x(next)-x,dy=g.z+g.unit*dial_z(next)-y;
    int n=max(abs(dx),abs(dy));
    for(int j=1;j<n;j+=4) box(x+j*dx/n-1,y+j*dy/n-1,2,2,TEAL);
    prev=next;
  }
}
static void clock_marker(RaceGrid g,const RunCourse *c,int i,bool on) {
  D d=clock_point(c,i);
  int x=g.x+dial_x(d)*g.unit,y=g.z+dial_z(d)*g.unit;
  int r=min(g.unit/2,8);
  bool spring=i>min(c->count,MAX_RUN_BELLS);
  D color=spring ? PINK : i ? GOLD : TEAL;
  box(x-r,y-r,2*r+1,2*r+1,on ? WHITE : color);
  if(r>4) box(x-r+1,y-r+1,2*r-1,2*r-1,on ? color : INK);
  D ink=on || r<=4 ? INK : color;
  if(spring) for(int j=0;j<=2;j++) {
    box(x-j,y-3+j,1,2,ink);box(x+j,y-3+j,1,2,ink);
    box(x-j,y+j,1,2,ink);box(x+j,y+j,1,2,ink);
  } else if(i) text(x-2,y-3,ink,1,"%d",i);
  else if(r>=6) watch_face(x,y+1,r-2,on ? WHITE : TEAL);
  else text(x-2,y-3,ink,1,"C");
  if(on) {
    for(int sx=-1;sx<=1;sx+=2) for(int sy=-1;sy<=1;sy+=2) {
      int a=x+sx*(r+1),b=y+sy*(r+1);
      box(a-(sx>0 ? 2 : 0),b,3,1,WHITE);
      box(a,b-(sy>0 ? 2 : 0),1,3,WHITE);
    }
  }
}
static void clock_map(const RunCourse *c) {
  int i=courseCard.item;
  bool ready=c->count>=2 && c->count<=MAX_RUN_BELLS;
  int stop=ready ? blocked_bell(c) : -1;
  D d=clock_point(c,i);
  RaceGrid grid=dial_grid(c);
  dial_deck(grid);
  int slot=ready ? run_record(&s.runs,c->origin,c->layout) : -1;
  RunLap best=slot>=0 ? s.runs.best[slot] : (RunLap){0};
  if(slot>=0 && courseCard.trace) clock_path(grid,c,best);
  for(int j=0;j<clock_points(c);j++) if(i!=j) clock_marker(grid,c,j,false);
  clock_marker(grid,c,i,true);
  Player *p=self();
  int x=grid.x+(int)roundf(grid.unit*(p->pos.x-paw_center(c->origin).x));
  int y=grid.z+(int)roundf(grid.unit*(p->pos.z-paw_center(c->origin).z));
  if(x>12 && x<158 && y>42 && y<188) {
    box(x-2,y-2,5,5,INK);box(x-1,y-1,3,3,WHITE);
    box(x-1+(int)roundf(sinf(p->yaw)*4),y-1-(int)roundf(cosf(p->yaw)*4),2,2,WHITE);
  }
  text(11,201,TEAL,1,"N UP");
  text(48,201,WHITE,1,"YOU");
  box(41,203,3,3,WHITE);
  text(76,201,PINK,1,"MAT");
  text(103,201,GOLD,1,"1-8 BELL");
  if(!c->layout) {
    text(176,89,PINK,1,"CLOCK REMOVED");
    text(176,112,WHITE,1,"REBUILD TO RESTART");
    return;
  }
  text(174,42,GOLD,1,"%d BELLS  %d MATS",c->count,c->springs);
  text(174,57,TEAL,1,"RISE %d   DROP %d",c->high+1-(int)(c->origin>>16),
       (int)(c->origin>>16)-1-c->low);
  box(173,71,136,1,0x344963);
  if(!i) text(174,81,TEAL,2,"CLOCK");
  else if(i<=min(c->count,MAX_RUN_BELLS)) text(174,81,GOLD,2,"BELL %d",i);
  else text(174,81,PINK,2,"MAT %d",i-min(c->count,MAX_RUN_BELLS));
  text(174,104,WHITE,1,"X%+d  Z%+d  H%+d",dial_x(d),dial_z(d),dial_h(d));
  text(174,118,DIM,1,"< >  INSPECT  %d/%d",i+1,clock_points(c));
  box(173,133,136,1,0x344963);
  if(stop>=0) {
    text(174,147,PINK,1,"LANDING BLOCKED");
    text(174,165,WHITE,1,stop ? "ABOVE BELL %d" : "ABOVE THE CLOCK",stop);
    text(174,181,DIM,1,"CLEAR TWO SPACES");
  } else if(slot>=0) {
    char time[14];lap_time(time,sizeof time,best.ticks);
    text(174,142,TEAL,1,"BEST   PLAYER %d",best.seat);
    text(174,155,WHITE,2,"%s S",time);
    record_order(174,175,best);
    text(174,201,GOLD,1,courseCard.trace ? "A HIDE ORDER" : "A SHOW ORDER");
  } else if(!ready) {
    text(174,147,PINK,1,c->count<2 ? "ADD BELL TILES" : "TOO MANY BELLS");
    text(174,165,WHITE,1,"NEED 2 TO 8 BELLS");
    text(174,181,DIM,1,"Y FOR CLOCK RANGE");
    if(c->count>MAX_RUN_BELLS) text(174,199,DIM,1,"FIRST 8 SHOWN");
  } else {
    text(174,146,TEAL,1,"OPEN RECORD");
    text(174,164,WHITE,1,"L2 AT THE CLOCK");
    text(174,180,DIM,1,"STAND ON CYAN");
    text(174,196,DIM,1,"MOVE TO BEGIN");
  }
}
static void clock_panel(void) {
  RunCourse c=dial_read();
  box(0,0,SW,SH,0x0c172c);
  box(0,0,SW,30,0x1a2a46);
  box(0,30,SW,1,0x344963);
  watch_face(18,16,9,GOLD);
  text(36,8,WHITE,2,"BELL RUN");
  text(151,12,TEAL,1,"%s",((const char *[]){"COURSE MAP","ISLAND BESTS","HOW TO RUN"})[courseCard.tab]);
  for(int j=0;j<3;j++) podium(250+24*j,13,j);
  if(courseCard.tab==DIAL_TIMES) clock_scores();
  else if(courseCard.tab==DIAL_RULES) clock_guide();
  else clock_map(&c);
  box(0,219,SW,1,0x2f405e);
  text(-1,227,WHITE,1,"%s",courseCard.tab==DIAL_MAP ? "X TIMES    Y GUIDE    B CLOSE" :
       courseCard.tab==DIAL_RULES ? "X TIMES    B MAP    START CLOSE" : "UP DOWN    Y GUIDE    B MAP    START CLOSE");
}
