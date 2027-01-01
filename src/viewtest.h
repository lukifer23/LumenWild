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
    assert(!blocked(out.pos));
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
    assert(rms<.05 && !pauses); // A change of target never shows.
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
    assert(!solid(get(eyes(&out))));
    assert(out.pos.x>prev.x-.0001f && out.pos.z>prev.z-.0001f);
    assert(out.pos.y>prev.y-.0001f);
    assert(!memcmp(&saved,p,sizeof saved));
    prev=out.pos;
  }
  assert(steps==4 && p->pos.y==22 && p->pos.x>69.7f && p->pos.x<70.f);
  client=false;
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
  printf("PASS %d views, monotone turns at four rates, clock wrap, diagonal and straight stairs, held targets, crew obstruction and fishing\n",tests);
}
