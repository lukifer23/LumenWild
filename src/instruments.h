#pragma once
// All instruments are in native 320x240 pixels, independent of terrain detail.
static int dial_minutes(void) { return (solar_tick()%DAY*1440/DAY+360)%1440; }
static void dial_weather(Player *p,int x,int y) {
  if (showers()) {
    bool snow=p->pos.y+1.57f>=24;
    box(x-7,y-3,15,4,0x76a5c9);
    box(x-5,y-5,10,5,DIM);
    box(x-2,y-7,5,4,WHITE);
    box(x-6,y-4,3,2,WHITE);
    for(int i=-1;i<=1;i++) {
      int k=(int)(s.tick/3+i*4+5)%5;
      if (storm() && !snow && !i) {
        box(x,y,3,3,GOLD); box(x-2,y+2,4,2,GOLD); box(x-2,y+4,2,3,WHITE);
      } else box(x+i*5-(snow && k>=3),y+2+k,2,snow ? 2 : 3,snow ? WHITE : TEAL);
    }
  } else if (mist()) {
    for(int i=0;i<4;i++) {
      int a=((s.tick/18+i)%4)-2;
      box(x-6+a,y-5+i*3,13,2,i%2 ? DIM : WHITE);
    }
  } else if (sun()<.36f) {
    for(int i=-6;i<=6;i++) for(int j=-6;j<=6;j++) {
      if (i*i+j*j<=36 && (i-3)*(i-3)+(j+3)*(j+3)>27) pixels[y+j][x+i]=j>3 ? TEAL : WHITE;
    }
    box(x+4,y-6,1,5,GOLD); box(x+2,y-4,5,1,GOLD);
    box(x+6,y,1,1,WHITE);
  } else {
    for(int i=-4;i<=4;i++) {
      int size=4-max(0,abs(i)-2);
      box(x-size,y+i,size*2+1,1,i<-1 ? WHITE : i>2 ? 0xff9141 : GOLD);
    }
    for(int a=-1;a<=1;a+=2) {
      box(x+a*7,y-1,1,3,GOLD); box(x-1,y+a*7,3,1,GOLD);
      for(int b=-1;b<=1;b+=2) box(x+a*5-(a<0),y+b*5-(b<0),2,2,0xffad51);
    }
  }
}
static void sundial(Player *p) {
  plate(220,4,95,25,0x66829a);
  dial_weather(p,231,16);
  int mins=dial_minutes();
  text(242,9,DIM,1,s.days<99 ? "DAY%d" : "D%d",s.days+1);
  text(279,9,WHITE,1,"%02d:%02d",mins/60,mins%60);
  if (s.mode==3 && !s.won && !s.loss) {
    int seconds=(3*DAY*day_scale()-s.tick+29)/30;
    text(242,18,seconds<=60 ? PINK : GOLD,1,"DUSK  %02d:%02d",seconds/60,seconds%60);
  } else if (hudStyle==HUD_TEXT || s.won) {
    text(242,18,TEAL,1,s.won ? "BEACON LIT" : s.seals==4 ? "ALL 4 SEALS" : "SEALS %d/3",s.seals);
  } else {
    text(242,18,TEAL,1,"SEALS");
    for (int i=0;i<4;i++) {
      int x=278+9*i;
      D color=i<s.seals ? GOLD : i==3 ? 0x52667d : 0x6c91a4;
      for(int j=-3;j<=3;j++) {
        int k=3-abs(j);
        box(x-k,21+j,k*2+1,1,color);
        if (k>0) box(x-k+1,21+j,k*2-1,1,i<s.seals ? j<0 ? WHITE : 0xef8a42 : INK);
      }
    }
  }
}
static void vitals(Player *p) {
  Impact h=s.impact[me];
  D age=s.tick-h.hurtTick;
  bool hurt=h.cause && age<20;
  plate(5,4,95,25,hurt ? PINK : 0x66829a);
  if (hudStyle==HUD_TEXT) {
    text(12,9,PINK,1,"HP %2d",p->hp);
    text(12,18,GOLD,1,"FD %2d",p->food);
    for(int i=0;i<10;i++) {
      box(45+i*5,10,4,5,i<p->hp ? PINK : hurt && i<p->hp+h.pain ? WHITE : 0x3e395a);
      box(45+i*5,19,4,5,i<p->food ? GOLD : 0x3e395a);
    }
    return;
  }
  for(int i=0;i<10;i++) {
    int x=13+8*i;
    bool life=i<p->hp,food=i<p->food;
    D heart=life ? (p->hp<4 && s.tick%28<9 ? PINK : 0xfe546b) :
          hurt && i<p->hp+h.pain ? mix(WHITE,0x46304c,age*12) : 0x66425c;
    box(x+1,9,2,1,heart); box(x+4,9,2,1,heart); box(x,10,7,3,heart);
    for(int j=1;j<4;j++) box(x+j,12+j,7-2*j,1,life ? 0xcc3050 : heart);
    if (life) box(x+1,10,2,1,0xffcdc1);
    else if (!hurt || i>=p->hp+h.pain) {
      box(x+1,11,5,1,INK); box(x+2,12,3,1,INK); box(x+3,13,1,1,INK);
    }
    D fill=food ? GOLD : 0x63574e;
    box(x+4,18,2,1,food ? 0x98e773 : fill);
    box(x+3,19,2,1,food ? 0x68b947 : fill);
    box(x+1,20,5,4,fill); box(x,21,7,2,fill);
    box(x+2,24,3,1,food ? 0xfc9034 : fill);
    if (food) box(x+1,21,2,1,WHITE);
    else box(x+2,21,3,2,INK);
  }
}
// One pixel represents 1.875 degrees. Clamp the marker to the rim past
// the visible arc. A point exactly behind the player may turn either way.
static int dial_position(float angle) {
  return 160+(int)roundf(limit(angle*(96/PI),-48,48));
}
static void compass(Player *p) {
  plate(105,4,111,23,0x567488);
  float heading=remainderf(p->yaw,2*PI)*(8/PI);
  int mid=(int)roundf(heading);
  for(int n=mid-5;n<=mid+5;n++) {
    int x=160+(int)roundf((n-heading)*12);
    if (x<110 || x>210) continue;
    int k=(n+16)%16;
    if (k%4==0) text(x-2,8,!k ? GOLD : WHITE,1,"%c","NESW"[k/4]);
    else box(x,12+(k%2)*2,1,4-(k%2)*2,k%2 ? 0x567488 : DIM);
  }
  box(109,17,103,1,0x536983);
  for(int i=0;i<3;i++) box(158+i,16+i,5-2*i,1,GOLD);
  if (!needle.active) return;
  int x=dial_position(needle.angle);
  if (fabsf(needle.angle)>PI/2) {
    int sign=needle.angle<0 ? -1 : 1;
    for(int i=-3;i<=3;i++) box(x+sign*(2-abs(i)),21+i,2,1,needle.color);
  } else for(int i=-3;i<=3;i++) {
    int d=3-abs(i);
    box(x-d,21+i,2*d+1,1,needle.color);
    if (d>0) box(x-d+1,21+i,2*d-1,1,abs(x-160)<4 ? WHITE : INK);
  }
}
static void side_readout(void) {
  char right[48]="";
  int n=0;
  if (client || listenfd>=0) for(int i=0;i<N;i++) n+=s.p[i].active;
  if (n && showfps) snprintf(right,sizeof right,"P%d C%d %d",me,n,min(fps,999));
  else if (n) snprintf(right,sizeof right,"CREW %d  P%d",n,me);
  else if (showfps) snprintf(right,sizeof right,"%d FPS",min(fps,9999));
  if (*right) {
    int row=on_watch() ? 84 : 32;
    plate(246,row,69,13,0x425973);
    text(251,row+3,GOLD,1,"%s",right);
  }
  const Cook *c=s.cook+me;
  if (c->left && !training && !writer.thread && !diskFault) {
    D color=dishes[c->meal-1].color;
    int secs=(c->left+29)/30;
    plate(5,32,68,13,color);
    if (sprintOn) for(int n=0;n<2;n++) for(int j=-3;j<=3;j++)
      box(11+4*n-abs(j),38+j,2,1,TEAL);
    text(sprintOn ? 18 : 10,35,color,1,"%s",((const char *[]){"GROW","MINE","SWIM","GLOW"})[c->meal-1]);
    text(44,35,secs<=15 ? PINK : WHITE,1,"%d:%02d",secs/60,secs%60);
  } else if (sprintOn && !training && !writer.thread && !diskFault) {
    int x=6;
    plate(x,32,27,13,0x358888);
    text(x+5,35,TEAL,1,"RUN");
  }
}
static bool hud_busy(Player *p,int target) {
  int item=p->belt[p->slot],count=p->inv[item];
  bool active=!ribbon.ready || ribbon.hp!=p->hp || ribbon.food!=p->food ||
      ribbon.slot!=p->slot || ribbon.item!=item || ribbon.count!=count ||
      p->hurt || p->mine || p->cool || p->ttl || swing>.05f || equipDip>.04f || target>=0 ||
      s.anglers[me].airUsed || s.anglers[me].timer || builder.on || training ||
      challenging(me) || p->hp<=3 || (p->food<=2 && (s.mode==0 || s.mode==3));
  if (active) ribbon=(HudMemory){s.tick,p->hp,p->food,p->slot,item,count,true};
  return hudStyle!=HUD_QUIET || s.tick-ribbon.last<90;
}
