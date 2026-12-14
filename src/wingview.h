#pragma once
static void time_label(int x,int y,D c,int ticks) {
  int hundredths=(ticks*100+15)/30;
  text(x,y,c,1,"%d:%02d.%02d",hundredths/6000,hundredths/100%60,hundredths%100);
}
// The little star matches the one on the island seals. Keep the outline
// and highlight at single-pixel width at handheld resolution.
static void medal_art(int x,int y,int rank) {
  D c=metal[rank];
  for (int side=-1;side<=1;side+=2) for (int i=0;i<12;i++) {
    int left=x+side*(7+i/3)-3;
    box(left-1,y+6+i,8,1,INK);
    box(left,y+6+i,6,1,side<0 ? 0xc84057 : 0xf3685b);
    box(left+2,y+6+i,2,1,GOLD);
  }
  for (int j=-11;j<=11;j++) {
    int w=min(11,16-abs(j));
    box(x-w-1,y+j,2*w+3,1,INK);
    box(x-w,y+j,2*w+1,1,j<0 ? 0xfff5db : lit(c,130));
    if (abs(j)<10) box(x-w+2,y+j,2*w-3,1,c);
    if (abs(j)<8) {
      int d=abs(j)<3 ? 6-2*abs(j) : 1;
      box(x-d,y+j,d*2+1,1,lit(c,134));
      box(x-d,y+j-1,d*2+1,1,WHITE);
    }
  }
}
static void sky_chart(void) {
  int id=selectedCourse;
  const Circuit *route=circuits+id;
  int best=best_ticks(id),rank=flight_rank(id,best);
  box(0,0,SW,SH,0x091423);
  text(12,10,GOLD,2,"SKY TRAILS");
  text(202,13,TEAL,1,"<   COURSE %d/4   >",id+1);
  panel(10,35,138,138);
  int style=terrain_style(&s);
  for(int z=0;z<HOME_SIDE;z++) for(int x=0;x<HOME_SIDE;x++) {
    int i=x+z*W,h=skyline[i],west=x ? skyline[i-1] : h,north=z ? skyline[i-W] : h;
    D c=h ? terrain_tint(style,world[i+(h-1)*W*W]) : INK;
    pixels[40+z][15+x]=lit(c,173+min(64,max(-72,18*(2*h-west-north))));
  }
  for (int i=1;i<=route->gates;i++) {
    const U *a=route->path[i-1],*b=route->path[i];
    int n=max(abs(a[0]-b[0]),abs(a[2]-b[2]));
    for (int j=0;j<n;j++) {
      int x=15+a[0]+(b[0]-a[0])*j/n,z=40+a[2]+(b[2]-a[2])*j/n;
      if (!(j%3)) box(x-1,z-1,3,3,INK);
      if (j%3==1) box(x-1,z-1,2,2,WHITE);
    }
  }
  for (int i=route->gates-1;i>=0;i--) {
    const U *a=route->path[i];
    int x=15+a[0],z=40+a[2],w=i ? 3 : 5;
    box(x-w,z-w,w*2+1,w*2+1,INK);
    box(x-w+1,z-w+1,w*2-1,w*2-1,i ? route->color : GOLD);
    box(x-1,z-1,3,3,i ? INK : WHITE);
  }
  text(159,40,route->color,1,"%s",route->name);
  text(159,55,WHITE,1,"%s",route->feature);
  text(159,69,DIM,1,"%s   %d GATES",island_name(s.seed),route->gates);
  box(159,83,148,1,0x364a65);
  text(159,93,GOLD,1,"GOLD    %d SEC",route->gold);
  text(159,105,metal[2],1,"SILVER  %d SEC",route->silver);
  text(159,117,metal[1],1,"BRONZE  FINISH");
  box(159,132,148,1,0x364a65);
  text(159,142,metal[rank],1,"%s",medals[rank]);
  if (best) time_label(247,142,WHITE,best);
  text(159,154,TEAL,1,"X HEIGHT ASSIST   %s",assistFlight ? "ON" : "OFF");
  if (best) text(159,166,0xa6baff,1,"SELECT GHOST      %s",showGhost ? "ON" : "OFF");
  box(10,182,300,15,0x21354d);
  text(-1,186,WHITE,1,"A FLY   LEFT RIGHT COURSE   B TITLE");
  text(-1,205,TEAL,1,"R2 BOOST   L2 BRAKE   R1 RISE   L1 DIVE");
  text(-1,221,notice[0] ? PINK : DIM,1,"%s",notice[0] ? notice :
       wings_won()==TOUR_COUNT ? "PRISM WINGS EARNED   NO ISLAND SLOT USED" :
       "FINISH ALL FOUR FOR PRISM WINGS   NO SLOT USED");
}
// The chase camera stays centred so a ring is aligned with the pilot.
// Sweep the camera from the head and shorten its boom at a roof or wall.
static bool flight_view(Player *cam,Player *pose) {
  bool skiff=s.far.sailing[me] && !sky.active;
  float yaw=pose->yaw,tilt=skiff ? limit(pose->pitch,-.46f,.16f) : pose->pitch;
  V o=eyes(pose),back=v(-sinf(yaw),0,cosf(yaw));
  V ray=add(mul(back,cosf(tilt-.28f)),v(0,-sinf(tilt-.28f),0));
  float reach=skiff ? 5.55f : 4.65f+pilotBoost*.6f;
  for (int i=-1;i<=1;i++) {
    V edge=add(o,v(i*.19f*back.z,0,-i*.19f*back.x));
    Hit h=trace(edge,ray,reach,BODY_RAY);
    if (h.k>=0) reach=fminf(reach,h.t-.28f);
  }
  if (reach<1.6f) return false;
  V q=add(o,mul(ray,reach));
  if (solid(get(q)) || !inside(fl(q.x),fl(q.y),fl(q.z))) return false;
  *cam=*pose;
  cam->pos=add(q,v(0,-1.57f,0));
  cam->pitch=tilt-(skiff ? .23f : .12f);
  return true;
}
static void gate_model(Lens l,int index) {
  const Circuit *r=circuits+sky.course;
  SkyGate g=sky.gates[index];
  V d=add(g.center,mul(l.eye,-1));
  float z=dot(d,l.forward);
  if (z< -4 || z>farclip+3 || fabsf(dot(d,l.right))>z+6) return;
  bool next=index==sky.next;
  int bars=next ? 24 : 16;
  D color=!next ? 0x4cbcb9 : index==r->gates ? 0xff9564 : GOLD;
  float phase=s.tick*.114f;
  Joint rotor=upright(g.center,atan2f(g.normal.x,-g.normal.z));
  float radius=r->radius+(next ? .16f : .09f);
  float length=2*radius*tanf(PI/bars);
  for(int j=0;j<bars;j++) {
    Joint joint=bank(rotor,2*PI*j/bars);
    bool pulse=next && (j+(int)(s.tick/3))%8==0;
    D c=pulse ? WHITE : j%4==0 ? (next ? r->color : TEAL) : color;
    cube(l,joint,radius,0,0,next ? .32f : .17f,length*.98f,next ? .36f : .16f,c);
    if (next && !(j%6)) {
      Joint tip=joint;
      cube(l,tip,radius+.21f,0,0,.31f,.59f,.45f,0x884733);
      cube(l,tip,radius+.36f,0,0,.24f,.36f,.48f,WHITE);
    }
  }
  if (next) {
    for (int j=0;j<8;j++) {
      Joint glint=bank(rotor,PI*j*.25f+phase*.35f);
      mine_spark(l,local_point(glint,radius+.51f+.16f*sinf(phase+j),0,0),GOLD,3,.01f);
    }
  }
}
static void flight_feedback(int events) {
  if (events&GATE_THRUST) cue(FXRustle,.4f,1.5f,0);
  if (events&GATE_BUMP) cue(FXThud,.5f,.73f,0);
  if (events&GATE_TIMEOUT) { cue(FXBack,.6f,.75f,0); return; }
  if (events&GATE_LAUNCH) {
    cue(FXChink,.56f,1.05f,0);
    cue(FXSetGlass,.45f,1.5f,95);
  }
  if (!(events&GATE_POINT)) return;
  if (events&GATE_WIN) seal_chord(0,true);
  else {
    float note=((float[]){1.f,1.125f,1.26f,1.5f,1.68f,1.5f})[sky.next%6];
    cue(FXChink,.50f,note,0);
    cue(FXSetGlass,.32f,note*1.21f,76);
  }
  V pos=pilot_center(self());
  for(int j=0;j<28;j++) {
    float a=j*2*PI/28;
    V u=v(cosf(a)*cosf(self()->yaw),sinf(a),cosf(a)*sinf(self()->yaw));
    V start=add(pos,mul(u,.88f));
    V d=add(mul(u,.071f+.025f*(j%3)),mul(sky.speed,.73f));
    motes[emitted++%LEN(motes)]=(Mote){start,d,s.tick,j%2 ? GOLD : TEAL,true};
  }
}
// Tail history is sampled in the simulation loop, not on every display
// refresh. A trail curves with the pilot's last half second of movement.
static void flight_tail(void) {
  Player *p=self();
  Joint j=bank(upright(add(p->pos,v(0,1.32f,0)),p->yaw),pilotBank);
  for (int i=0;i<2;i++)
    sky.tail[i][sky.trail%TAIL_POINTS]=local_point(j,i ? 1.63f : -1.63f,0,-.56f);
  if (++sky.trail>=TAIL_POINTS*2) sky.trail-=TAIL_POINTS;
}
// A small folded kite follows the player's fastest flight. Leave the
// central view unobstructed when the pilot is level with the ghost.
static void ghost_kite(Lens l) {
  int id=sky.course;
  if (id>=TOUR_COUNT || !showGhost || sky.waiting || sky.over ||
      !best_ticks(id) || sky.ticks>best_ticks(id)) return;
  float t=sky.ticks-(rawCamera || !liveEffects || sky.paused ? 0 : 1-limit(renderFraction,0,1));
  V pt=replay_pos(id,t),to=add(pt,mul(l.eye,-1));
  if (dot(to,l.forward)<4 || dot(to,to)>farclip*farclip ||
      dist(pt,pilot_center(self()))<1.5f) return;
  V d=add(replay_pos(id,t+2),mul(replay_pos(id,t-2),-1));
  float yaw=fabsf(d.x)+fabsf(d.z)<.01f ? 0 : atan2f(d.x,-d.z);
  Joint j=pivot(upright(pt,yaw),0,0,0,atan2f(d.y,fmaxf(.1f,hypotf(d.x,d.z))));
  cube(l,j,0,0,0,.14f,.14f,.67f,WHITE);
  for (int side=-1;side<=1;side+=2) {
    Joint wing=bank(j,side*(.15f+.16f*sinf(t*.4f)));
    for (int i=0;i<4;i++)
      cube(l,wing,side*(.135f+.18f*i),.05f,.06f-.085f*i,.19f,.07f,.52f-.088f*i,
           i==3 ? WHITE : i==2 ? 0x8374fa : 0xa6baff);
  }
  for (int i=1;i<=7;i++)
    mine_spark(l,replay_pos(id,t-2*i),0x9287ff,i<4 ? 2 : 1,0);
}
static void flight_scene(Player *cam) {
  Lens l=lens(cam);
  const Circuit *r=circuits+sky.course;
  if (!sky.over) {
    if (sky.next<r->gates) gate_model(l,sky.next+1);
    gate_model(l,sky.next);
    ghost_kite(l);
  }
  if (pilotBoost<.05f || sky.over) return;
  for (int i=0;i<2;i++) {
    Corner last={0};
    for (int j=0;j<min(sky.trail,TAIL_POINTS);j++) {
      V pos=sky.tail[i][(sky.trail-1-j)%TAIL_POINTS];
      V d=add(pos,mul(l.eye,-1));
      float z=dot(d,l.forward);
      if (z<1.2f) break;
      Corner c={160+195*dot(l.right,d)/z,120-195*dot(l.up,d)/z,z};
      if (j) preview_edge(last,c,j<4 ? WHITE : r->color);
      last=c;
    }
  }
}
static void flight_card(void) {
  int id=sky.course;
  const Circuit *r=circuits+id;
  int rank=sky.lap.split[r->gates-1] ? flight_rank(id,sky.ticks) : 0;
  dim(150);
  panel(20,30,280,178);
  text(-1,43,TEAL,1,"%s",r->name);
  if (rank) {
    medal_art(57,61,rank);
    medal_art(263,61,rank);
  }
  text(-1,63,rank ? metal[rank] : GOLD,2,"%s",sky.paused ? "PAUSED" : rank ? medals[rank] : "TIME UP");
  int count=rank ? r->gates : max(0,sky.next-1);
  text(53,91,WHITE,1,"GATES %d/%d",count,r->gates);
  time_label(209,91,WHITE,sky.ticks);
  if (sky.writeFailed) text(-1,110,PINK,1,"BEST NOT SAVED   X RETRY SAVE");
  else if (sky.paused) text(-1,110,TEAL,1,"X RESTART   A RESUME");
  else if (sky.record) text(-1,110,GOLD,1,"NEW PERSONAL BEST");
  else if (best_ticks(id)) {
    text(88,110,GOLD,1,"PERSONAL BEST");
    time_label(187,110,GOLD,best_ticks(id));
  } else text(-1,110,DIM,1,"X FACES THE NEXT GATE IN FLIGHT");
  if (sky.paused) text(-1,128,DIM,1,"R1 OR A RISE   L1 OR B DIVE   Y ASSIST");
  else if (island_trial()) text(-1,128,TEAL,1,"UP TO LAND AFTER LEAVING");
  else if (wings_won()==TOUR_COUNT) text(-1,128,TEAL,1,"PRISM WINGS EARNED");
  else text(-1,128,TEAL,1,"PRISM WINGS   %d OF 4 COURSES",wings_won());
  box(34,149,252,1,0x314461);
  if (sky.paused) {
    if (!island_trial() && best_ticks(id)) text(-1,161,0xa6baff,1,"SELECT   BEST FLIGHT GHOST %s",showGhost ? "ON" : "OFF");
    else text(-1,161,WHITE,1,"R2 BOOST   L2 BRAKE   X IN AIR TO AIM");
  } else
    text(-1,161,WHITE,1,"%s",island_trial() ? "A FLY ANOTHER LAP" : "A RETRY   Y NEXT COURSE");
  text(-1,183,DIM,1,"%s",island_trial() ? "B BACK TO YOUR ISLAND" : "B COURSES");
}
static void flight_hud(void) {
  if (sky.over || sky.paused) { flight_card(); return; }
  const Circuit *r=circuits+sky.course;
  Player *p=self();
  V d=gate_delta(p);
  float angle=gate_angle(p,d);
  panel(6,6,88,27);
  text(12,11,GOLD,1,sky.next ? "GATE %02d / %02d" : "START GATE",sky.next,r->gates);
  for (int i=1;i<=r->gates;i++)
    box(12+(i-1)*75/r->gates,23,75/r->gates-1,4,i<sky.next ? TEAL : i==sky.next ? GOLD : 0x3b5271);
  panel(223,6,90,27);
  time_label(232,11,WHITE,sky.ticks);
  if (sky.ticks<=30*r->gold) text(232,22,GOLD,1,"GOLD  %d SEC",r->gold);
  else if (sky.ticks<=30*r->silver) text(232,22,metal[2],1,"SILVER %d SEC",r->silver);
  else text(232,22,metal[1],1,"BRONZE FINISH");
  box(105,7,110,25,INK);
  const char *turn=fabsf(angle)<.20f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  text(112,12,TEAL,1,"%s %d",turn,(int)ceilf(sqrtf(dot(d,d))));
  text(175,12,WHITE,1,"%s",fabsf(d.y)<1.6f ? "LEVEL" : d.y>0 ? "RISE" : "DIVE");
  box(111,25,98,2,0x506584);
  box(158+(int)(48*angle/PI),24,5,4,GOLD);
  if (sky.waiting) {
    box(36,43,248,26,INK);
    if (island_trial()) {
      text(-1,48,GOLD,1,"FLY THROUGH THE CAMP GATE TO START");
      text(-1,58,WHITE,1,"X FACE GATE   R1 RISE   L1 DIVE");
    } else {
      text(-1,48,GOLD,1,"R2 BOOST TO START     L2 BRAKE");
      text(-1,58,WHITE,1,"LEFT STICK MOVE   RIGHT STICK STEER");
    }
  } else if (sky.impact || sky.flash) {
    box(107,42,106,14,INK);
    if (sky.impact) text(-1,46,PINK,1,"OBSTACLE   R1 UP");
    else if (sky.delta)
      text(-1,46,sky.delta<0 ? TEAL : GOLD,1,"%s %d.%02d SEC",sky.delta<0 ? "AHEAD" : "BEHIND",
        abs(sky.delta)/30,(abs(sky.delta)%30)*100/30);
    else text(-1,46,TEAL,1,"%s",sky.next==1 ? "GO" : "GATE CLEAR");
  }
  if (island_trial()) {
    box(6,39,27,24,INK);
    text(8,42,PINK,1,"H %d",p->hp);
    text(8,53,GOLD,1,"F %d",p->food);
  }
  if (showfps) text(265,41,GOLD,1,"%d FPS",fps);
  if (sky.ticks>FLIGHT_LIMIT-300) {
    box(108,63,104,13,INK);
    text(-1,66,PINK,1,"%d SEC LEFT",(FLIGHT_LIMIT-sky.ticks+29)/30);
  }
  if (sky.waiting || sky.ticks<105) {
    box(16,207,288,30,INK);
    text(-1,212,WHITE,1,"R1 OR A RISE   L1 OR B DIVE   X FACE GATE");
    text(-1,225,TEAL,1,"Y HEIGHT ASSIST %s    START PAUSE",sky.assist ? "ON" : "OFF");
  } else {
    box(7,217,85,16,INK);
    text(12,222,sky.boost ? GOLD : WHITE,1,"%s %02d M/S",sky.boost ? "BOOST" : "GLIDE",
         (int)roundf(sqrtf(dot(sky.speed,sky.speed))*30));
    box(224,217,89,16,INK);
    text(230,222,TEAL,1,"Y ASSIST %s",sky.assist ? "ON" : "OFF");
  }
}
