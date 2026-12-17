#pragma once
// The Cove Log is local to each screen. Tracking a shell never changes a
// companion's job or consumes a host command.
typedef struct { int from,row,c;bool map; } CoveLog;
static CoveLog covelog;
static void open_covelog(int c,int j) {
  if(!s.lagoon && !s.far.layout) { warn("ADD THE LAGOON TO A COPY FIRST");return; }
  if(!cove_exists(&s,c)) c=s.lagoon ? 0 : 1;
  if(j<0) {
    j=0;
    for(int i=1;i<=YOUNG;i++) if(!reunited(c,i)) { j=i;break; }
  }
  covelog=(CoveLog){page,cur,c,false};
  openpage(COVE_LOG);cur=j;
  cue(FXWater,.4f,1.13f,0);cue(FXChink,.44f,1.42f,87);
  freeze=1;
}
static void shell_interact(int j) {
  int c=cove_number(self()->pos);
  int key=escort_id(c,j);
  int owner=j ? leading(key) : -1;
  if(!j || reunited(c,j) || (owner!=me && (s.reef.lead[me].child ||
     (owner>=0 && s.p[owner].active)))) {
    open_covelog(c,j ? j : -1);return;
  }
  sendop(TURTLE_CALL,owner==me ? SHELL_WAIT+key : key);
}
static void covelog_button(int b) {
  if(down(me) || s.loss || b==6) { openpage(PLAY);freeze=1;return; }
  int c=covelog.c;
  if(b==1 || b==8) {
    openpage(covelog.from);cur=covelog.row;
    cue(FXBack,.4f,.97f,0);freeze=1;
  } else if(b==11 || b==12) {
    cur=(cur+(b==11 ? YOUNG : 1))%(YOUNG+1);
    cue(FXClick,.42f,1+.095f*cur,0);
  } else if(b==9 || b==10 || b==13 || b==14) {
    int n=c;
    do n=(n+((b==9 || b==13) ? COVES-1 : 1))%COVES;while(!cove_exists(&s,n));
    if(c!=n) { covelog.c=n;cue(FXTurn,.52f,1,0); }
  } else if(b==2) {
    covelog.map=!covelog.map;
    cue(FXTurn,.51f,covelog.map ? 1.2f : .91f,0);
  } else if(b==0) {
    int goal=to_shell(c,cur);
    tracking=tracking==goal ? 0 : goal;
    openpage(PLAY);freeze=1;
    cue(FXChink,.53f,tracking ? 1.24f : .88f,0);
  } else if(b==3 && s.reef.lead[me].child) {
    int key=s.reef.lead[me].child;
    openpage(PLAY);freeze=1;
    sendop(TURTLE_CALL,SHELL_WAIT+key);
    tracking=to_shell(family_of(key),child_no(key));
  }
}
static void covelog_map(int c,int j,float t) {
  // Local U follows the pier, so even the east coast is shown with the
  // island inland and the tip pointing up. Read the actual edited blocks.
  int top=pool_top(c);
  for(int i=0;i<POOL_U;i++) for(int d=0;d<POOL_D;d++) {
    int a=POOL_LEFT+i,b=pool_start(c)+d;
    int x=pool_x(c,a,b),z=pool_z(c,a,b);
    int deep=0;
    while(deep<7 && at(x,top-deep,z)==SEA) deep++;
    int tile=at(x,top,z);
    D col=deep ? mix(0x23aeab,0x102f60,deep*33) : tile==BOARD || tile==LOG ? 0xcb9564 :
          tile==SAND ? 0xeac586 : tile==AIR ? 0x297567 : 0x264557;
    box(21+4*i,48+4*d,4,4,col);
  }
  for(int n=-1;n<=YOUNG;n++) {
    int k=n<0 ? -1 : (j+n+1)%(YOUNG+1);
    V q=self()->pos;
    if(k<0 ? !in_cove(c,q,4) : !turtle_at(c,k,1,&q)) continue;
    int a=fl(q.x),b=fl(q.z);
    int u=(c ? shore_u(c-1,a,b) : a)-POOL_LEFT,d=(c ? shore_d(c-1,a,b) : b)-pool_start(c);
    if((unsigned)u>=POOL_U || (unsigned)d>=POOL_D) continue;
    int x=23+4*u,y=50+4*d;
    D col=k<0 ? PINK : k==j ? GOLD : k && !reunited(c,k) ? WHITE : TEAL;
    box(x-3,y-3,7,7,INK);
    box(x-2,y-2,5,5,col);
    if(k<0) box(x-1,y-1,3,3,INK);
    if(k==j) {
      int r=5+(int)(1+sinf(t*.11f));
      for(int a=-1;a<=1;a+=2) {
        box(x+a*r,y-2,1,5,GOLD);box(x-2,y+a*r,5,1,GOLD);
      }
    }
  }
  text(21,134,PINK,1,"YOU");text(55,134,GOLD,1,"FOCUS");text(102,134,WHITE,1,"LOST");
}
static void covelog_portrait(int c,int member,float t) {
  int style=kin_style(c);
  D col=shellColors[style];
  memset(depth,0,sizeof depth);
  for(int y=41;y<143;y++) {
    D water=mix(0x081c40,mix(0x0a7082,col,116),2*(143-y));
    for(int x=14;x<152;x++) {
      int bar=(x+(y-39)/3)%49;
      pixels[y][x]=bar<8 || bar==15 ? mix(water,WHITE,(147-y)/3) : water;
      depth[y][x]=20;
    }
  }
  for(int i=0;i<18;i++) {
    D h=hash(i+c*419);
    int x=14+7*i,y=133+h%6;
    box(x,y,10,143-y,0x183853);
    box(x,y,10,2,0x278082);
    if(i<3 || i>14) for(int a=1;a<=4;a++) {
      int k=x+3+2*sinf(t*.058f+i+.62f*a);
      box(k,y-6*a,3,6,0x1c8982);
      box(k-(a%2)*2,y-6*a,5,3,a==4 ? col : 0x3dbe94);
    }
  }
  for(int n=0;n<16;n++) {
    int x=19+hash(n+811*c)%126,y=45+(int)fmodf(98+73*n-fmodf(t*(.32f+.041f*(n%5)),92),92);
    box(x,y,2,2,0xa7e9eb);
    if(n&1) box(x+1,y+1,1,1,0x277f95);
  }
  Lens l={.right={1,0,0},.up={0,1,0},.forward={0,0,-1}};
  float save=focal;
  set_projection(191);
  float z=3.72f,k=z/191;
  float a=2.44f+.195f*sinf(.032f*t);
  V q=v((-78+2*sinf(t*.038f))*k,(32+2*sinf(t*.093f))*k,-z);
  Joint root=pivot(upright(q,a),0,0,0,-.59f+.065f*sinf(t*.056f));
  terrapin_model(l,root,style,member,t*.138f,1.10f,true);
  set_projection(save);
}
static void covelog_panel(float t) {
  int c=covelog.c,j=cur,n=home_count(&s,c),id=me;
  D tint=shellColors[kin_style(c)];
  const char *place=c ? coasts[kin_style(c)-1].name : "SUNFIN PIER";
  box(0,0,SW,SH,0x091528);
  text(11,10,GOLD,2,"COVE LOG");
  text(125,14,tint,1,"%s",place);
  if(s.far.layout) text(248,14,WHITE,1,"L1 R1 %d/%d",c+!!s.lagoon,SHORES+!!s.lagoon);
  else text(254,14,TEAL,1,"LAGOON");
  box(10,30,300,1,0x365872);
  plate(11,38,144,108,tint);
  if(covelog.map) covelog_map(c,j,t);else covelog_portrait(c,j,t);
  for(int i=0;i<=YOUNG;i++) {
    int y=38+i*27;
    bool home=i && reunited(c,i),selected=i==j;
    if(selected) {
      plate(161,y,148,25,scutes(kin_style(c),i));
    }
    box(164,y+5,3,14,scutes(kin_style(c),i));
    int lead=i ? leading(escort_id(c,i)) : -1;
    const char *state=!i ? "NEST" : home ? "HOME" : lead==me ? "WITH YOU" :
      lead>=0 && s.p[lead].active ? "FRIEND" : lead>=0 ? "WAITING" : "LOST";
    text(172,y+9,selected ? GOLD : WHITE,1,"%s",kin(c,i));
    text(301-6*strlen(state),y+9,!i || home ? tint : lead==me ? GOLD : DIM,1,"%s",state);
  }
  V q;
  bool known=turtle_at(c,j,1,&q);
  if(known && fl(q.y)==pool_top(c)) text(12,156,WHITE,1,"%s   X%d Z%d   SURFACE",kin(c,j),fl(q.x),fl(q.z));
  else if(known) text(12,156,WHITE,1,"%s   X%d Z%d   %dM DOWN",kin(c,j),fl(q.x),fl(q.z),pool_top(c)-fl(q.y));
  else text(12,156,PINK,1,"OPEN WATER NEEDED BY THE PIER");
  text(259,156,tint,1,"%d/3 HOME",n);
  const char *tip=n==YOUNG ? "SWIM TO THE NEST FOR AIR   SEL+L1 WAVE DASH" :
    s.reef.lead[id].child ? "STAY CLOSE AND SWIM TOWARD THE NEST" :
    j && reunited(c,j) ? "THIS HATCHLING IS SAFE AT THE NEST" :
    "Y CALL A HATCHLING   SWIM BACK TO ITS NEST";
  text(12,172,tint,1,"%s",tip);
  text(12,188,DIM,1,"%s",n==YOUNG ? !s.far.layout || swimmer_count(&s)==SHORES+!!s.lagoon ? "X PACK   X GEAR   Y SHELLBACK OUTFIT" : "MORE FAMILIES RECHARGE YOUR DASH FASTER" :
       "A SWIM UP   B DIVE   THREE HOME EARN SEL+L1 DASH");
  box(10,206,300,1,0x365872);
  text(-1,219,WHITE,1,"A %s   X %s%s   B BACK",
       tracking==to_shell(c,j) ? "UNTRACK" : "TRACK",covelog.map ? "VIEW" : "MAP",
       s.reef.lead[id].child ? "   Y WAIT" : "");
}
