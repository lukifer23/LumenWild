#pragma once
// Drive the paused mixer directly, independent of the frame rate.
static void wing_cues(void) {
  assert(!SDL_Init(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=mix_audio};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
  assert(audio);sound=6;
  tune_samples();
  memset(voices,0,sizeof voices);
  stand_at(2,moon_center(8),6,114);
  MoonGame *b=s.hollow.game+8;
  hush_hollows();
  unsigned count=voiceIndex;
  floor_feedback();assert(voiceIndex==count);
  act_tick(moon_order(8,MOON_AGAIN));
  floor_feedback();assert(voiceIndex==count+2);
  int peak=0,notes=0;
  for(int j=0;j<moonMaps[8].par;j++) {
    moon_wait();act_tick(best_moon(8));
    count=voiceIndex;
    floor_feedback();floor_feedback();
    unsigned n=voiceIndex-count;
    int flowers=!!(b->petals&~b->before);
    assert(n==2u+flowers+(moon_done(moonMaps+8,*b) ? 5 : 0));
    notes+=n;
    int16_t block[8820];
    mix_audio(NULL,(Uint8*)block,sizeof block);
    for(int j=0;j<LEN(block);j++) peak=max(peak,abs(block[j]));
  }
  count=voiceIndex;
  floor_feedback();assert(count==voiceIndex);
  assert(peak>900 && peak<32767);
  moon_wait();act_tick(moon_order(8,MOON_AGAIN));
  hush_hollows();floor_feedback();assert(count==voiceIndex);
  moon_wait();act_tick(best_moon(8));
  stand_at(2,64,6,114);floor_feedback();assert(count==voiceIndex);
  stand_at(2,moon_center(8),6,114);floor_feedback();assert(count==voiceIndex);
  SDL_CloseAudioDevice(audio);audio=0;SDL_Quit();
  printf("PASS %d live roll, flower and rescue sounds, peak %d, other floors and restored moves quiet\n",notes,peak);
}

// Carve an isolated test pocket on the home island. The actual scout
// must require a clear face. It can't see through a transparent tile.
static void scout_checks(void) {
  int x=43,z=58,y=11;
  Player *p=self();
  for(int xx=x-9;xx<=x+9;xx++) for(int zz=z-9;zz<=z+9;zz++)
    for(int yy=5;yy<18;yy++) put(xx,yy,zz,yy==10 || yy==16 || abs(xx-x)>7 || abs(zz-z)>7 ? ROCK : AIR);
  p->pos=v(x+.5f,y,z+.5f);p->yaw=PI*.5f;p->pitch=0;
  p->cool=p->mine=0;p->ttl=0;
  int k=idx(x+4,12,z),glass=idx(x+1,12,z),star=idx(x,12,z-4);
  V eye=eyes(p);
  assert(wings(&s)==3 && exposed_ore(eye,3).vein<0);
  world[k]=COPPER;
  assert(exposed_ore(eye,0).vein<0 && exposed_ore(eye,1).vein==k);
  world[star]=STAR;
  assert(exposed_ore(eye,1).vein==k && exposed_ore(eye,2).vein==star);
  world[glass]=GLASS;
  assert(exposed_ore(eye,1).vein<0);
  world[glass]=ROCK;
  assert(exposed_ore(eye,1).vein<0);
  world[glass]=AIR;
  put(x,12,z,SEA);
  assert(exposed_ore(eye,3).vein<0);
  put(x,12,z,AIR);
  p->inv[PICK]=0;
  assert(dig_limit(p,star) && !dig_limit(p,k));
  world[star]=AIR;
  p->pitch=-.047f;
  s.tick+=20;paint();s.tick+=18;
  moon_shot("i-scout");
  hideLights=true;moon_shot("j-no-scout");hideLights=false;
  int tests=0;
  for(int n=0;n<2;n++) {
    p->inv[PICK]=n;
    int materials[]={COPPER,CHAR,STAR,ROCK,BLOCK,LOG,DIRT};
    for(int j=0;j<LEN(materials);j++) {
      int m=materials[j];
      U best=s.hollow.game[8].best;
      s.hollow.game[8].best=0;
      int before=cost(p,m);
      s.hollow.game[8].best=best;
      int fast=cost(p,m);
      assert(fast==(j<4 ? max(2,(before+1)/2) : before));
      if(!n && m==STAR) continue;
      int stock=p->inv[m];world[k]=m;
      for(int t=0;t<fast;t++) {
        Hit h=aim(p);
        assert(h.k==k && world[k]==m && p->inv[m]==stock);
        mine(p,h);
      }
      assert(world[k]==AIR && p->inv[m]==stock+1);
      tests++;
    }
  }
  printf("PASS copper and sunstone ranks, glass, rock, sea, drill and %d timed one-drop harvests\n",tests);
}
