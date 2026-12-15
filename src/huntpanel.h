#pragma once
static bool huntFromMap;
static int altar_focus(Hit h) {
  if (training || builder.on || h.k<0 || world[h.k]!=LAMP) return -1;
  for(int i=0;i<4;i++) if (boon(i) && h.k==court_cell(i,0,0,0)) return i;
  return -1;
}
static void hunt_open(int i) {
  huntFromMap=page==MAP;
  openpage(GUARDIANS);
  if (i<0) i=s.hunt.area ? s.hunt.area-1 : court_at(fl(self()->pos.x),fl(self()->pos.z));
  if (i<0) i=tracking>=TRACK_PLACE && tracking<TRACK_PLACE+4 ? tracking-TRACK_PLACE : 0;
  cur=i;
  freeze=1;
}
static void hunt_use_relic(void) {
  if (!(s.hunt.won&(1<<cur))) { warn("CLEAR THIS CHALLENGE TO EARN THE RELIC"); return; }
  sendop(EQUIP_RELIC,cur);
  notice[0]=0;
}
static void hunt_menu(int dy,int dx,int ok,int back,int tab) {
  if (back) {
    openpage(huntFromMap ? MAP : PLAY);
    if (huntFromMap) cur=1;
    freeze=1;
    return;
  }
  if (dy || dx) { cur=(cur+4+(dy ? dy : dx))%4; notice[0]=0; }
  if (tab && s.court[cur]) {
    tracking=TRACK_PLACE+cur;
    openpage(PLAY);
    freeze=1;
    return;
  }
  if (!ok) return;
  bool quit=challenging(me) && s.hunt.area==cur+1;
  if (!quit) {
    if (!s.court[cur]) { warn("START A NEW ISLAND TO FIND THE COURTS"); return; }
    if (!boon(cur)) { warn("TAKE THE SKY SEAL FIRST   X TRACK"); return; }
    if (s.hunt.area && s.hunt.area!=cur+1) { warn("ANOTHER GUARDIAN IS AWAKE"); return; }
    if (s.hunt.roster&(1<<me)) { warn("WAIT FOR THE NEXT ATTEMPT"); return; }
    if (!near_court(self(),cur)) { warn("STAND WITHIN 8 BLOCKS   X TRACK"); return; }
  }
  int action=cur+(quit ? 4 : 0);
  if (tracking==TRACK_PLACE+cur) tracking=0;
  openpage(PLAY);
  sendop(CHALLENGE,action);
  freeze=1;
}
static void hunt_panel(D now) {
  const Keeper *k=keepers+cur;
  D hue=k->glow;
  D record=s.hunt.best[cur];
  bool active=s.hunt.area==cur+1;
  bool in=active && challenging(me);
  box(0,0,SW,SH,0x091423);
  text(12,9,GOLD,2,"GUARDIANS");
  text(173,13,TEAL,1,"RELICS %d/4",__builtin_popcount(s.hunt.won));
  text(267,13,DIM,1,"B BACK");
  panel(10,33,135,122);
  float time=(now%60000)*.03f;
  for(int y=35;y<153;y++) for(int x=12;x<143;x++) {
    int a=x-77,b=y-92;
    int g=max(4,73-(a*a+b*b)/48);
    pixels[y][x]=mix(0x0a1429,hue,g);
    depth[y][x]=100;
  }
  for(int x=-52;x<=52;x++) {
    int height=fl(sqrtf(1-x*x/2704.f)*8);
    box(77+x,138-height,1,2*height+3,INK);
    box(77+x,137-height,1,2*height+1,lit(hue,168));
    if (height>0) box(77+x,138-height,1,2*height-1,0x172b41);
    if (abs(x)<26) box(77+x,136,1,3,INK);
  }
  for (int j=0;j<16;j++) {
    int x=77+fl(57*sinf(j*3.72f+time*.02f)),y=136-(now/39+41*j)%91;
    box(x,y,1+j%2,2+j%2,lit(hue,105+j*10));
  }
  Lens l={v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,-1),NULL};
  float range=cur==PEARL ? 4.84f : cur==ECHO ? 4.07f : 3.52f;
  keeper_model(l,v(-.4256f*range,.134f*range-.874f,-range),
    PI-.394f+.55f*sinf(time*.032f),cur,time,ROAMING,0,0);
  for (int i=0;i<4;i++) {
    int y=34+i*23;
    box(153,y,156,21,i==cur ? 0x294861 : 0x13253a);
    if (i==cur) box(153,y,3,21,hue);
    text(162,y+7,i==cur ? GOLD : WHITE,1,"%s",keepers[i].name);
    text(244,y+7,relic_on(me,i) ? TEAL : DIM,1,"%s",relic_on(me,i) ? "WORN" :
         s.hunt.best[i] ? "STOWED" : s.hunt.area==i+1 ? "AWAKE" : boon(i) ? "READY" : "LOCKED");
  }
  text(155,132,TEAL,1,"%s   %dM",courts[cur],(int)ceilf(dist(self()->pos,altar(cur))));
  if (record) text(155,145,GOLD,1,"BEST %u.%02u S",record/30,record%30*100/30);
  else text(155,145,DIM,1,"%s",s.hunt.entered&(1<<cur) ? "TRY AGAIN" : "LIMIT  2 MINUTES");
  text(-1,163,hue,1,"%s   %s",k->name,k->warning);
  text(-1,177,WHITE,1,"%s   %s",k->prize,k->power);
  const char *hint=!s.court[cur] ? "THIS ISLAND HAS NO GUARDIAN COURTS" :
     !boon(cur) ? trials[cur] : in ? "LEAVE TO END YOUR TURN   KEEP YOUR PACK" :
     peaceful_hunt() ? "3 CHANCES   NO HP LOSS   R2 WHEN OPEN" :
                        "YOU CAN LOSE HP   DODGE THEN R2 WHEN OPEN";
  text(-1,195,notice[0] ? PINK : !peaceful_hunt() && boon(cur) ? GOLD : DIM,1,"%s",notice[0] ? notice : hint);
  box(0,215,320,25,0x152739);
  text(-1,224,WHITE,1,"UP DOWN PICK   A %s   X TRACK%s",
       in ? "LEAVE" : active ? "JOIN" : "BEGIN",
       record ? relic_on(me,cur) ? "   Y STOW" : "   Y WEAR" : "");
}
static void hunt_hud(Player *p) {
  const Hunt *h=&s.hunt;
  int i=h->area-1;
  const Keeper *k=keepers+i;
  Mob *m=s.crit+GUARDIAN;
  bool warn=h->phase==WINDUP,open=h->phase==WEAK,cast=h->phase==RELEASING;
  D accent=warn || cast ? 0xff8863 : open ? GOLD : k->glow;
  plate(220,4,95,25,accent);
  text(225,9,k->glow,1,"%s",k->name);
  text(292,9,WHITE,1,"%3d",m->hp);
  box(225,19,85,6,0x46314e);
  int width=(85*m->hp+h->capacity-1)/h->capacity;
  box(225,19,width,6,m->wait>5 ? WHITE : accent);
  box(225,23,width,2,lit(accent,150));
  int time=(HUNT_LIMIT-h->age+29)/30;
  box(65,49,190,17,cast ? 0x683448 : INK);
  text(71,53,time<16 ? PINK : DIM,1,"%d:%02d",time/60,time%60);
  text(106,53,accent,1,"%s",open ? "OPEN   R2 NOW" : warn || cast ? k->warning :
       dist(altar(i),p->pos)>13 ? "RETURN TO ALTAR" : "R2   GUARDED");
  int total=warn ? charge_time[i] : open ? 40 : cast ? cast_time[i] : 35;
  int fill=188*min(total,h->timer)/total;
  box(66,63,warn ? 188-fill : fill,2,accent);
  if (peaceful_hunt()) for(int j=0;j<3;j++) {
    box(230+j*7,54,5,5,h->vitality[me]>j ? PINK : PURPLE);
    box(231+j*7,54,2,2,h->vitality[me]>j ? WHITE : DIM);
  }
  V target=add(m->pos,mul(p->pos,-1));
  float a=remainderf(atan2f(target.x,-target.z)-p->yaw,2*PI);
  route_mark(a);
  needle.color=accent;
  if (fabsf(a)>.7f) {
    int x=a<0 ? 5 : SW-19;
    box(x,111,14,17,INK);
    for(int n=-5;n<=5;n++)
      box(x+(a<0 ? 3+abs(n) : 8-abs(n)),119+n,3,2,accent);
  }
}
