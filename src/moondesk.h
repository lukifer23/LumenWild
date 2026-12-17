#pragma once
typedef struct {
  int id,dir,hint,left;
  D version,noticeAt;
  const char *warning;
  bool confirm;
} MoonDesk;
static MoonDesk moonDesk;
static void board_note(const char *word) {
  moonDesk.warning=word;
  moonDesk.noticeAt=millis();
  cue(FXChink,.33f,.7f,0);
}
static void moon_open(int id) {
  if (id<0 || id!=near_moon(self()->pos) || s.loss || down(me)) return;
  moonDesk=(MoonDesk){.id=id,.dir=moon_heading(self(),id),.hint=-1,
                      .version=s.hollow.game[id].revision};
  MoonGame game=s.hollow.game[id];
  int mirror=moon_mirror(&s,id);
  // Face the same way as the player if a slide is possible. On the
  // first visit avoid opening with a direction blocked by the rim.
  for(int n=0;n<4;n++) {
    int p=game.petals;
    if(moon_step(moonMaps+id,game.cell,moon_direction(moonDesk.dir,mirror),&p)!=game.cell) break;
    moonDesk.dir=(moonDesk.dir+1)%4;
  }
  openpage(MOON_BOARD);
  cue(FXLatch,.5f,1.26f,0);
}
static void moon_close(void) {
  openpage(PLAY);
  freeze=1;
  cue(FXBack,.46f,1,0);
}
static bool on_board(int id) {
  return !down(me) && !s.loss && near_moon(self()->pos)==id;
}
static bool board_live(void) {
  return next.op==MOON_PLAY || moon_moving(s.hollow.game+moonDesk.id);
}
static void follow_board(MoonGame b) {
  if(b.revision==moonDesk.version) return;
  moonDesk.version=b.revision;
  moonDesk.hint=-1;
  moonDesk.warning=NULL;
  moonDesk.confirm=false;
}
static void moon_button(int btn) {
  MoonDesk *m=&moonDesk;
  int id=m->id;
  MoonGame b=s.hollow.game[id];
  const MoonMap *a=moonMaps+id;
  int mirror=moon_mirror(&s,id);
  follow_board(b);
  if(!on_board(id)) { moon_close();return; }
  if(btn==1) {
    if(m->confirm) { m->confirm=false;cue(FXBack,.4f,1,0); }
    else moon_close();
    return;
  }
  if(!moon_ready(&s,id)) { board_note("TAKE THE LENS FIRST");return; }
  if(board_live()) return;
  int action=0;
  bool done=moon_done(a,b);
  if(m->confirm) {
    if(btn==0) action=MOON_AGAIN;
    else if(btn==6) m->confirm=false;
    else return;
  } else if(btn==6 || (done && btn==0)) {
    m->confirm=true;
    m->warning=NULL;
    cue(FXClick,.38f,.94f,0);return;
  } else if(done && btn==2) {
    tracking=moon_stars(&s,id/3)==3 ? TRACK_PLACE+CAMP : HOLLOW_ROUTE+id/3;
    moon_close();return;
  } else if(done) return;
  else if(btn>=11 && btn<=14) {
    static const int selectDir[]={0,2,3,1};
    m->dir=selectDir[btn-11];m->warning=NULL;
    m->hint=-1;
    cue(FXTurn,.46f,1.25f,0);return;
  } else if(btn==3) {
    U depth[MOON_NODES];
    MoonHint h=moon_route(a,b.cell,b.petals,depth);
    if(h.direction<0) { board_note("START TO TRY AGAIN");return; }
    m->hint=m->dir=moon_direction(h.direction,mirror);
    m->left=h.remaining;
    m->warning=NULL;
    cue(FXChink,.6f,1.44f,0);return;
  } else if(btn==2) {
    if(b.action<1 || b.action>4 || !b.slides) { board_note("NO SLIDE TO UNDO");return; }
    action=MOON_UNDO;
  } else if(btn==0) {
    int p=b.petals;
    if (moon_step(a,b.cell,moon_direction(m->dir,mirror),&p)==b.cell) {
      board_note("BLOCKED   TURN FIRST");return;
    }
    action=m->dir+1;
  }
  if(action) {
    next=moon_order(id,action);
    m->warning=NULL;m->confirm=false;m->hint=-1;
  }
}
// The same four-wing silhouette marks the three rescued colonies.
static void moon_badge(int x,int y,D c,float phase) {
  int w=5+(int)(5+4*sinf(phase));
  for(int d=-1;d<=1;d+=2) {
    for(int j=0;j<9;j++) {
      int half=w*(10-j)/10,outer=w-j/3;
      int i=d>0 ? x+1+outer-half : x-outer;
      box(i,y-8+j,half,1,lit(c,155+j*8));
    }
    int n=w*2/3;
    box(x+(d>0 ? 2 : -n-1),y,n,5,lit(c,143));
    box(x+d*(w-2)-1,y-6,3,3,GOLD);
    box(x+2*d,y-6,1,3,WHITE);
    box(x+3*d,y-7,1,1,WHITE);
  }
  box(x-1,y-3,3,10,0x19243d);box(x,y-3,1,8,GOLD);
}
static void moon_flower(int x,int y,bool litUp) {
  D c=litUp ? TEAL : PINK;
  for(int d=0;d<4;d++) {
    int cx=x+moonX[d]*4,cy=y+moonZ[d]*4;
    box(cx-2,cy-2,5,5,c);
    box(cx-1,cy-1,3,3,litUp ? WHITE : 0x6b295a);
  }
  box(x-1,y-1,3,3,litUp ? GOLD : WHITE);
}
static void moon_arrow(int x,int y,int d,D c) {
  int a=moonX[d],b=-moonZ[d];
  for(int j=-4;j<=4;j++) box(x+a*j-1,y+b*j-1,3,3,c);
  for(int j=0;j<5;j++) for(int sign=-1;sign<=1;sign+=2)
    box(x+a*(4-j)+sign*b*j-1,y+b*(4-j)+sign*a*j-1,3,3,c);
}
static const char *moonDirections[]={"UP","RIGHT","DOWN","LEFT"};
static void moon_panel(D time) {
  MoonDesk *m=&moonDesk;
  int id=m->id,i=id/3,mirror=moon_mirror(&s,id);
  const MoonMap *a=moonMaps+id;
  MoonGame b=s.hollow.game[id];
  follow_board(b);
  int count=moon_stars(&s,i),cell=moon_local(b.cell,mirror);
  D hue=moonHue[i];
  float phase=(time%12000)*PI/750;
  bool ready=moon_ready(&s,id),moving=moon_moving(&b),done=moon_done(a,b) && !moving;
  for(int y=0;y<SH;y++) box(0,y,SW,1,mix(0x14132e,0x243855,y));
  text(10,9,hue,2,"%s",a->name);
  text(182,13,DIM,1,"HOLLOW  %d   FLOOR  %d/3",i+1,id%3+1);
  plate(9,33,156,156,hue);
  float progress=moon_progress(b,poseFraction);
  int to=cell,p=b.petals;
  if(ready && !done && !moving)
    to=moon_local(moon_step(a,b.cell,moon_direction(m->dir,mirror),&p),mirror);
  int traveled=abs(to%7-cell%7)+abs(to/7-cell/7);
  for(int j=0;j<49;j++) {
    int x=23+21*(j%7),y=174-21*(j/7);
    char tile=a->floor[moon_local(j,mirror)];
    if(tile=='#') {
      box(x-10,y-10,20,20,0x2c2543);
      box(x-10,y-10,20,16,0x655275);
      box(x-9,y-9,18,2,0x887399);
      box(x-9,y-7,2,12,0x756485);
    } else {
      box(x-10,y-10,20,20,(j&1) ? 0x17435b : 0x1e4b63);
      if(tile=='N') {
        glimmer(x,y,8,GOLD);glimmer(x,y,4,WHITE);
        box(x-6,y-6,2,2,GOLD);box(x+5,y-6,2,2,GOLD);
        box(x-6,y+5,2,2,GOLD);box(x+5,y+5,2,2,GOLD);
      }
      if(tile=='1' || tile=='2') moon_flower(x,y,moon_lit(b,moon_local(j,mirror),tile,progress));
    }
  }
  int x=23+21*(cell%7),y=174-21*(cell/7);
  D arrow=m->hint>=0 ? GOLD : TEAL;
  if(traveled) {
    int dx=moonX[m->dir],dy=-moonZ[m->dir];
    for(int j=1;j<traveled*4;j++) {
      int t=5*j+(int)(time/64%5);
      if(j%4==0) continue;
      box(x+t*dx-1,y+t*dy-1,3,3,arrow);
    }
    int tx=x+traveled*21*dx,ty=y+traveled*21*dy;
    for(int u=-1;u<=1;u+=2) for(int v=-1;v<=1;v+=2) {
      box(tx+u*7-2,ty+v*9-1,6,2,arrow);box(tx+u*9-1,ty+v*7-2,2,6,arrow);
    }
  }
  if(moving && b.action!=MOON_AGAIN) {
    int start=moon_local(b.from,mirror);
    float t=moon_progress(b,poseFraction);
    int dx=start%7-cell%7,dz=start/7-cell/7;
    x+=lroundf((1-t)*21*dx);y-=lroundf((1-t)*21*dz);
    for(int j=1;j<=4;j++)
      box(x+dx*j-1,y-dz*j-1,3,3,lit(hue,245-29*j));
  }
  for(int j=-8;j<=8;j++) {
    int w=8-max(0,abs(j)-4);
    box(x-w,y+j,2*w+1,1,abs(j)==8 ? INK : j>4 ? 0xc55d35 : lit(0xffae54,252-6*j));
  }
  box(x-5,y-5,4,3,WHITE);
  if(!moving && !done && ready) moon_arrow(x,y,m->dir,traveled ? INK : 0x992732);
  if(done) {
    glimmer(x,y,6,WHITE);
    for(int j=0;j<6;j++) {
      float a=phase+j*PI/3,r=13+4*sinf(phase*1.5f+j);
      int px=x+lroundf(r*cosf(a)),py=y+lroundf(r*sinf(a));
      if(px>=13 && px<=160 && py>=36 && py<=185)
        glimmer(px,py,2,j&1 ? GOLD : hue);
    }
  }
  box(173,34,138,155,0x101c35);
  box(173,34,138,2,lit(hue,168));
  moon_badge(193,53,count==3 ? hue : 0x8196bc,phase);
  text(216,43,WHITE,1,"MOONWINGS");
  text(216,56,hue,1,"%d/3 LIT",count);
  for(int j=0;j<3;j++) glimmer(270+j*14,59,4,s.hollow.game[i*3+j].best ? GOLD : 0x435770);
  box(182,71,119,1,0x38415f);
  text(184,80,WHITE,1,"SLIDES  %3d",b.slides);
  text(259,80,GOLD,1,"PAR %2d",a->par);
  text(184,95,DIM,1,"BEST");
  if (b.best) {
    int grade=moon_grade(a,b.best);
    text(220,95,medalHue[grade],1,"%d   %s",b.best,medalName[grade]);
  } else text(223,95,DIM,1,"-");
  box(182,109,119,1,0x38415f);
  bool warn=m->warning && time-m->noticeAt<1500;
  if (m->confirm) {
    text(184,120,GOLD,1,"RESTART THIS FLOOR?");
    text(184,136,DIM,1,"BEST IS SAFE");
    text(184,166,WHITE,1,"A YES     B BACK");
  } else if(!ready) {
    text(184,120,PINK,1,"RETURN UPSTAIRS");
    text(184,140,WHITE,1,"L2 TAKE THE LENS");
    text(184,155,WHITE,1,"ON THE LANDING");
  } else if(done) {
    text(184,120,GOLD,1,"%s RUN",medalName[moon_grade(a,b.slides)]);
    text(184,139,WHITE,1,"%s",count==3 ? "MOONWING FREED" : "STAR LIT");
    text(184,155,hue,1,"%s",count<3 ? "TRY THE NEXT FLOOR" :
         wings(&s)==1 ? "COPPER SCOUT" : wings(&s)==2 ? "SUNSTONE SCOUT" : "FAST MINING");
    if(count<3) text(184,174,DIM,1,"%s",moonMaps[next_floor(i)].name);
    else text(184,174,DIM,1,"%d OF 3 FREED",wings(&s));
  } else {
    if(a->flowers) {
      moon_flower(190,122,a->flowers==b.petals);
      text(204,119,WHITE,1,"%s",a->flowers==b.petals ? "FLOWERS LIT" : "CROSS FLOWERS");
    } else text(184,119,WHITE,1,"SLIDE TO A WALL");
    glimmer(190,141,6,GOLD);text(204,138,WHITE,1,"STOP ON STAR");
    if(warn) text(182,166,PINK,1,"%s",m->warning);
    else if(m->hint>=0) {
      text(184,158,GOLD,1,"TRY %s",moonDirections[m->hint]);
      text(184,172,DIM,1,"%d %s TO GO",m->left,m->left==1 ? "SLIDE" : "SLIDES");
    } else if (moving) text(184,165,hue,1,"GLIDING");
    else {
      moon_arrow(190,168,m->dir,traveled ? TEAL : PINK);
      text(204,165,traveled ? TEAL : PINK,1,"%s",traveled ? moonDirections[m->dir] : "BLOCKED");
    }
  }
  if(!on_board(id)) {
    panel(34,93,252,51);text(-1,105,PINK,1,"YOU LEFT THE ROOM");
    text(-1,124,WHITE,1,"B RETURN TO PLAY");
  }
  if (!ready || done || m->confirm) {
    if(done && !m->confirm) {
      harbor_button(15,198,"A","REPLAY",TEAL);
      harbor_button(93,198,"X",count==3 ? "GUIDE TO FERRY" : "NEXT FLOOR",GOLD);
      harbor_button(238,198,"B","LEAVE",PINK);
    } else text(-1,202,hue,1,"%s",!ready ? "B   BACK TO THE MINE" :
                "A   START AGAIN      B   KEEP PLAYING");
    text(-1,222,DIM,1,"%s",done && count==3 ? "AT LIGHTHOUSE   ATLAS THEN SEL+L1   X TO SAIL" :
         "ONE STAR PER FLOOR   THREE TO FREE A MOONWING");
  } else {
    harbor_button(12,197,"PAD","AIM",hue);
    harbor_button(81,197,"A","SLIDE",TEAL);
    harbor_button(153,197,"X","UNDO",0x93c1ff);
    harbor_button(222,197,"Y","HINT",GOLD);
    harbor_button(12,218,"START","RESTART",DIM);
    harbor_button(143,218,"B","BACK TO MINE",PINK);
  }
}
