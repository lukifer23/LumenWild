#pragma once
// Exercise presentation independently of wall clock delays. Each 30 Hz
// sample is observed at the first presentation at or after its deadline.
static int pan_test(int gap,double hz,float yaw,bool guest) {
  fixture(64);
  Player *p=self();
  for(int x=55;x<=73;x++) for(int z=56;z<=72;z++)
    if(abs(x-64)==gap || abs(z-64)==gap)
      for(int y=18;y<23;y++) put(x,y,z,ROCK);
  refresh_sky();
  client=guest;
  cameraTrack=(CameraTrack){0};
  D epoch=0xfffffe12u;
  D start=s.tick;
  float prev=0;
  int frames=(int)(hz*15),pauses=0,changes=0;
  double error=0;
  for(int i=0;i<=frames;i++) {
    D now=(D)round(1000*i/hz);
    D step=(3*now+2)/100;
    while(s.tick!=start+step) {
      Hit a=aim(p);
      p->yaw=remainderf(p->yaw+yaw,2*PI);
      s.tick++;
      Hit b=aim(p);changes+=a.k!=b.k || a.prev!=b.prev;
    }
    Player save=*p;
    Player out=smooth_view(p,epoch+now,(now-step*100/3)*.03f);
    assert(!memcmp(p,&save,sizeof save));
    Hit a=aim(p),b=aim(&out);
    assert(!blocked(out.pos) && a.k==b.k && a.prev==b.prev && a.side==b.side);
    float amount=remainderf(out.yaw-prev,2*PI)*hz/(30*yaw);
    prev=out.yaw;
    if(i<3) continue;
    assert(amount>=-.001f);
    if(fabsf(amount)<.01f) pauses++;
    error+=(amount-1)*(amount-1);
  }
  client=false;
  double rms=sqrt(error/(frames-2));
  assert(changes>15 && pauses<frames/30);
  if(gap==3 && hz>55 && hz<56) {
    assert(rms<.36 && pauses<4);
    printf("15 s pan %s   %d presentations %d face changes   %d still   %.3f rms\n",
           guest ? "guest" : "local",frames,changes,pauses,rms);
  }
  return frames;
}
static void climb_test(int axis,bool guest) {
  fixture(64);
  // A diagonal flight of stairs, followed by a low lintel. At some
  // angles the wall is visible at eye height only after stepping up.
  for(int x=56;x<=72;x++) for(int z=56;z<=72;z++) {
    int h=max(0,min(4,(x-58)/2));
    for(int k=0;k<h;k++) put(x,18+k,z,BOARD);
    if(axis && z==65) put(x,19+h,z,GLASS);
    if(x==70) put(x,23,z,ROCK);
  }
  refresh_sky();
  client=guest;
  Player *p=self();
  p->pos=v(58.5f,18,59.5f); p->pitch=axis?.12f:0;
  p->yaw=axis?PI*.68f:PI*.5f;
  cameraTrack=(CameraTrack){0};
  D initial=s.tick,last=initial;
  int steps=0;
  V prev=p->pos;
  for(int i=0;i<183;i++) {
    D now=(D)round(i*1000/55.13);
    D n=(3*now+2)/100;
    while(last!=initial+n) {
      float old=p->pos.y;
      walk_or_swim(p,(Cmd){.dz=1,.bits=SPRINT});
      s.tick=++last;
      if(p->pos.y>old+.5f) steps++;
      assert(!blocked(p->pos));
    }
    Player saved=*p;
    Player out=smooth_view(p,now,(now-n*100/3)*.03f);
    assert(!blocked(out.pos));
    climb_view(&out,p,now);
    Hit a=aim(p),b=aim(&out);
    assert(!solid(get(eyes(&out))) && a.k==b.k && a.prev==b.prev && a.side==b.side);
    assert(out.pos.x>prev.x-.0001f && out.pos.z>prev.z-.0001f);
    assert(out.pos.y>prev.y-.0001f);
    assert(!memcmp(&saved,p,sizeof saved));
    prev=out.pos;
  }
  assert(steps==4 && p->pos.y==22 && p->pos.x>69.7f && p->pos.x<70.f);
  client=false;
}
static void view_targets(void) {
  fixture(64);
  Player *p=self();
  p->pitch=-.14f;
  p->yaw=-.12f;
  s.crit[0]=(Mob){.pos=v(64.5f,18,61.5f),.kind=1,.hp=3};
  s.crit[1]=(Mob){.pos=v(65.5f,18,61.5f),.kind=1,.hp=3};
  s.p[1]=*p;s.p[1].pos=v(65.2f,18,63.5f);s.p[1].active=1;
  cameraTrack=(CameraTrack){0};
  int actor=0,occluded=0;
  for(int i=0;i<95;i++) {
    p->yaw=-.31f+.012f*i;
    s.tick++;
    Hit hit=aim(p);
    int target=aimed_mob(p,hit),strike=attack_target(p,hit);
    actor+=target>=0;occluded+=target>=0 && strike<0;
    for(int k=0;k<=4;k++) {
      Player pose=smooth_view(p,17+i*33+k*7,k*.25f);
      int other=aimed_mob(&pose,aim(&pose));
      assert(other==target && strike_contact(&pose,me,other)==strike);
    }
  }
  assert(actor>10 && occluded>3);
  s.p[1].active=0;
  fixture(64);
  for(int x=61;x<=67;x++) for(int z=60;z<64;z++) { put(x,17,z,SEA);put(x,16,z,SEA); }
  refresh_sky();p->belt[p->slot]=BEAN;
  p->pitch=-.56f;p->yaw=-.65f;
  cameraTrack=(CameraTrack){0};
  int casts=0;
  for(int i=0;i<24;i++) {
    p->yaw+=.06f;s.tick++;
    int cell=cast_cell(p,aim(p));
    casts+=cell>=0;
    for(int k=0;k<4;k++) {
      Player pose=smooth_view(p,900+i*33+k*8,k*.25f);
      assert(cast_cell(&pose,aim(&pose))==cell);
    }
  }
  assert(casts>10);
}
static void camera_checks(void) {
  generate(1701,1);
  rawCamera=false;
  int tests=0;
  for(int g=0;g<2;g++){
    tests+=pan_test(3,55.13,.075f,g);
    tests+=pan_test(5,55.13,-.075f,g);
    tests+=pan_test(2,60,-.019f,g);
    tests+=pan_test(3,144,.075f,g);
    tests+=pan_test(2,27.565,.075f,g);
    climb_test(0,g);climb_test(1,g);
  }
  view_targets();
  printf("PASS %d views, monotone turns at four rates, clock wrap, diagonal and straight stairs, held targets, crew obstruction and fishing\n",tests);
}
