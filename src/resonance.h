#pragma once
// Render once before the audio callback starts. Even in a crowded fight
// playing a note costs one ordinary mono sample voice.
enum { CHIME_SWEEP, CHIME_CAST, CHIME_BURST, CHIME_SURF, CHIME_READY, CHIME_FIT, CHIME_COUNT };
enum { CHIME_HZ=22050, CHIME_SAMPLES=CHIME_HZ/2 };
static int16_t chimes[CHIME_COUNT][CHIME_SAMPLES];
static void tune_samples(void) {
  for (int i=0;i<CHIME_SAMPLES;i++) {
    float t=i/(float)CHIME_HZ,u=2*PI*t;
    float a=limit(t*500,0,1),release=limit((.5f-t)*40,0,1);
    float tin=a*expf(-9*t);
    float crisp=a*expf(-19*t);
    float grain=(int)(hash(i+7138)&65535)/32768.f-1.f;
    float notes[CHIME_COUNT]={
      tin*(.7f*sinf(523*u)+.41f*sinf(1064*u)+.24f*sinf(1618*u))+
        .13f*grain*crisp,
      a*expf(-13*t)*(.84f*sinf((330+2700*t)*u)+.34f*sinf((660+2500*t)*u)),
      tin*(.64f*sinf(987*u)+.39f*sinf(1480*u))+.34f*grain*crisp,
      a*expf(-8*t)*(.78f*sinf((362-410*t)*u)+.55f*sinf(196*u))+
        .11f*grain*crisp,
      tin*(.59f*sinf(784*u)+.22f*sinf(1175*u)),
      crisp*sinf(392*u)+tin*.6f*sinf(587*u)
    };
    for(int n=0;n<CHIME_COUNT;n++)
      chimes[n][i]=(int16_t)(notes[n]*(14800*release));
  }
}
static void chime(int kind,float gain,float pitch,int delay) {
  if (!audio || !sound) return;
  Voice v={chimes[kind],0,(int)(4096*pitch),(CHIME_SAMPLES-1)*4096,
           (int)(gain*sound*410),delay*22};
  SDL_LockAudioDevice(audio);
  voices[voiceIndex++ % LEN(voices)] = v;
  SDL_UnlockAudioDevice(audio);
}
static void charm_audio(int i,bool audible) {
  static Charm last[N];
  Charm f=s.journey.charm[i],old=last[i];
  last[i]=f;
  if (!audible || !s.p[i].active || !f.known) return;
  float level=i==me ? 1 : .6f*limit(1-dist(self()->pos,s.p[i].pos)/16,0,1);
  if (level<.05f) return;
  if (i==me && f.equipped!=old.equipped) {
    chime(CHIME_FIT,.64f,.93f,0);
    if (f.equipped) chime(CHIME_READY,.44f,.75f+.125f*f.equipped,88);
  }
  if (f.flash>old.flash) {
    if (f.equipped==GALE_BELL) {
      chime(CHIME_SWEEP,level,1,0);
      chime(CHIME_SWEEP,level*.42f,1.49f,68);
    } else if (f.equipped==STAR_ROD)
      chime(CHIME_CAST,level,1,0);
  }
  if (f.burst>old.burst) {
    float far=limit(1-dist(self()->pos,f.spark)/20,0,1);
    chime(CHIME_BURST,far*.87f,1,0);
  }
  if (f.ripple>old.ripple) {
    chime(CHIME_SURF,level,1,0);
    cue(FXWater,.5f*level,1.22f,33);
    chime(CHIME_READY,level*.8f,.73f,71);
  }
  if (i==me && f.equipped==TIDE_WARD && old.guard && !f.guard)
    chime(CHIME_READY,.6f,1,0);
}
