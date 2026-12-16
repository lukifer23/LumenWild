#pragma once
// Render once before the audio callback starts. Even in a crowded fight
// playing a note costs one ordinary mono sample voice.
enum { CHIME_SWEEP, CHIME_CAST, CHIME_BURST, CHIME_SURF, CHIME_READY, CHIME_FIT, CHIME_ALARM, CHIME_ICE, CHIME_OWL,
       CHIME_SPRAY, CHIME_BARK, CHIME_ARMOR, CHIME_SHUTTER, CHIME_JAY, CHIME_BEE, CHIME_GLINT, CHIME_ENTRY,
       CHIME_SAIL, CHIME_GLASS, CHIME_RINK, CHIME_DIVE, CHIME_STEAM, CHIME_LIGHT,
       CHIME_BLEAT, CHIME_WHISTLE, CHIME_COLLAR,
       CHIME_WHEELS, CHIME_DEPOT, CHIME_PIPE, CHIME_BRAKE,
       CHIME_PUMP, CHIME_DROP, CHIME_OVEN, CHIME_SPOON, CHIME_TRAIL,
       CHIME_TURN, CHIME_LINK, CHIME_FADE, CHIME_RISE, CHIME_GONG, CHIME_SPRING, CHIME_CATCH,
       CHIME_HATCH, CHIME_WAVE, CHIME_PEARL,
       CHIME_GATE, CHIME_CRACK, CHIME_MEND, CHIME_ROLL, CHIME_PETAL, CHIME_WING, CHIME_COUNT };
enum { CHIME_HZ=22050, CHIME_SAMPLES=CHIME_HZ/2 };
static int16_t chimes[CHIME_COUNT][CHIME_SAMPLES];
static void tune_samples(void) {
  for (int i=0;i<CHIME_SAMPLES;i++) {
    float t=i/(float)CHIME_HZ,u=2*PI*t;
    float a=limit(t*500,0,1),release=limit((.5f-t)*40,0,1);
    float tin=a*expf(-9*t);
    float crisp=a*expf(-19*t);
    float grain=(int)(hash(i+7138)&65535)/32768.f-1.f;
    float lift=sinf(2*PI*t)*a;
    // A single pitched throat with a fluttering vowel. The three
    // partials bend together so coats can have different voices.
    float throat=(236+130*t-253*t*t)*u+1.56f*sinf(8*u);
    float call=expf(-8*fabsf(t-.145f))*(.88f+.12f*sinf(9*u));
    float steam=limit(t*23,0,1)*limit((.42f-t)*10,0,1);
    float pipe=(439-19*expf(-48*t))*u+.22f*sinf(6*u);
    float rail=a*expf(-41*t);
    float answer=fmaxf(0,t-.106f);
    float notes[CHIME_COUNT]={
      tin*(.7f*sinf(523*u)+.41f*sinf(1064*u)+.24f*sinf(1618*u))+
        .13f*grain*crisp,
      a*expf(-13*t)*(.84f*sinf((330+2700*t)*u)+.34f*sinf((660+2500*t)*u)),
      tin*(.64f*sinf(987*u)+.39f*sinf(1480*u))+.34f*grain*crisp,
      a*expf(-8*t)*(.78f*sinf((362-410*t)*u)+.55f*sinf(196*u))+
        .11f*grain*crisp,
      tin*(.59f*sinf(784*u)+.22f*sinf(1175*u)),
      crisp*sinf(392*u)+tin*.6f*sinf(587*u),
      // A rising fifth, followed on release by the court's own voice.
      a*expf(-5*t)*(.77f*sinf((293+229*t)*u)+.44f*sinf((440+344*t)*u)),
      tin*(.72f*sinf(1174*u)+.39f*sinf((1811-385*t)*u))+.36f*crisp*grain,
      a*expf(-6*t)*(.71f*sinf((587-652*t)*u)+.4f*sinf((293-321*t)*u)),
      a*expf(-7*t)*(.53f*grain+.5f*sinf(533*u+4*sinf(56*u))+.23f*sinf(314*u)),
      crisp*(.58f*grain+.45f*sinf(211*u))+tin*.72f*sinf((155-84*t)*u),
      crisp*(.75f*sinf(312*u)+.52f*sinf(781*u)+.26f*grain),
      // Two short, damped curtain snaps with different pitches.
      (.52f*grain+.41f*sinf(813*u))*crisp*expf(-95*t)+
          (.45f*grain+.32f*sinf(406*u))*expf(-96*fabsf(t-.068f)),
      a*(.7f*expf(-19*fabsf(t-.093f))+.64f*expf(-29*fabsf(t-.284f)))*
          sinf((1904-535*t)*u+13*sinf(36*t)),
      a*.45f*expf(-9*fabsf(t-.17f))*(sinf(182*u+3*sinf(28*t))+.49f*sinf(369*u+4*sinf(26*t))),
      tin*(.61f*sinf(1280*u)+.33f*sinf(1920*u))+.18f*crisp*sinf(2300*u),
      a*expf(-6*t)*(.5f*sinf(659*u)+.36f*sinf(988*u)+.27f*sinf(1318*u)),
      // Wind in the rigging, rotating lens, steel runner, air pocket,
      // furnace valve and the rising pair of harmonics on a pickup.
      lift*(.34f*sinf((142+320*t)*u)+.23f*sinf((284+640*t)*u)+.33f*grain),
      tin*(.53f*sinf(659*u)+.30f*sinf(1296*u)+.21f*sinf(1978*u))+.15f*grain*crisp,
      lift*grain*(.41f+.18f*sinf(67*u))+.22f*crisp*sinf((925-520*t)*u),
      tin*(.64f*sinf((245+1860*t)*u)+.27f*sinf((161+1260*t)*u+1.3f)),
      a*expf(-5*t)*(.57f*grain+.38f*sinf(164*u)+.18f*sinf((245-109*t)*u)),
      a*expf(-5*t)*(.58f*sinf(587.33f*u)+.28f*sinf(1174.66f*u)+.15f*sinf(1766*u)),
      a*call*(.25f*sinf(throat)+.62f*sinf(2*throat)+.27f*sinf(3*throat)+.047f*grain),
      // A two-part shepherd's whistle, then a small hammered brass bell.
      a*(.72f*expf(-27*fabsf(t-.067f))*sinf((833+537*t)*u)+
         .78f*expf(-16*fabsf(t-.223f))*sinf((1373-380*t)*u+.33f*sinf(7*u))),
      tin*(.59f*sinf(928*u)+.31f*sinf(1434*u))+
          crisp*(.27f*sinf(2258*u)+.15f*sinf(3117*u)+.11f*grain),
      // Steel on cedar, struck bell, a two-pipe steam whistle and
      // the brief rising scrape as the brake shoes engage.
      rail*(.37f*grain+.51f*sinf(491*u)+.32f*sinf(1258*u))+
        crisp*(.52f*sinf((194-86*t)*u)+.39f*sinf(117*u)),
      a*expf(-5.9f*t)*(.61f*sinf(587.33f*u)+.3f*sinf(1186*u))+
        crisp*(.22f*sinf(1548*u)+.17f*sinf(2381*u)+.18f*grain),
      steam*(.53f*sinf(pipe)+.31f*sinf(pipe*1.335f)+.13f*sinf(pipe*2.007f)+.087f*grain),
      tin*(.22f*sinf((532+531*t)*u+1.1f*sinf(67*u))+.42f*grain+
           .25f*sinf((239+332*t)*u)),
      // A wooden hub, a rising bubble, oven brass and a spoon on
      // earthenware. Short envelopes leave room for the village score.
      steam*(.36f*grain+.4f*sinf((168+21*t)*u+1.63f*sinf(7*u)))+
        rail*(.31f*sinf(273*u)+.37f*sinf(99*u)),
      a*expf(-23*t)*(.77f*sinf((544+2068*t)*u)+.26f*sinf((1091+3392*t)*u)),
      a*expf(-6*t)*(.54f*sinf(659.25f*u)+.32f*sinf(1323*u)+.14f*sinf(1933*u))+
        rail*(.19f*grain+.18f*sinf(2345*u)),
      tin*(.61f*sinf(329.63f*u)+.12f*sinf(668*u))+
        crisp*(.36f*sinf(1118*u)+.16f*sinf(1581*u)+.24f*grain),
      // A hollow D, then a lighter answering A with a soft breath.
      a*expf(-10*t)*(.66f*sinf(587.33f*u)+.18f*sinf(1188*u))+
        limit(answer*93,0,1)*expf(-8*answer)*(.52f*sinf(880*u)+
          .19f*sinf((1767-28*answer)*u)+.046f*grain),
      // A ceramic ratchet, a pair of crystal tines when light arrives
      // and a muted falling note when the circuit goes dark.
      rail*(.49f*grain+.64f*sinf(257*u))+crisp*(.52f*sinf(784*u)+.33f*sinf(1631*u)),
      a*expf(-7*t)*(.57f*sinf(783.99f*u)+.27f*sinf(1579*u))+
        limit(answer*96,0,1)*expf(-6*answer)*(.55f*sinf(1174.66f*u)+.14f*sinf(2360*u)),
      tin*(.64f*sinf((493.88f-307*t)*u)+.31f*sinf((998-615*t)*u))+.11f*grain*rail,
      // A low gear engages and gives way to three ringing bars. Each
      // chamber transposes the same interval as its gate rises.
      steam*(.27f*sinf((122+53*t)*u+.62f*sinf(19*u))+.065f*grain)+
        tin*(.55f*sinf(293.66f*u)+.15f*sinf(599*u))+
        limit(answer*71,0,1)*expf(-6*answer)*(.37f*sinf(440*u)+.13f*sinf(887*u))+
        limit((t-.216f)*69,0,1)*expf(-7*fmaxf(0,t-.216f))*(.39f*sinf(587.33f*u)+.10f*sinf(1185*u)),
      // The race uses a struck G, a stretched spring and a padded
      // landing. All three are rendered once, before opening the mixer.
      a*expf(-5.6f*t)*(.52f*sinf(392*u)+.18f*sinf(788.3f*u))+
        crisp*(.30f*sinf(1083*u)+.19f*sinf(1651*u)+.14f*grain),
      a*expf(-8*t)*(.70f*sinf((146+613*t)*u+1.65f*sinf(16*u)*expf(-7*t))+
        .27f*sinf((292+1225*t)*u))+.38f*rail*sinf(149*u),
      crisp*(.47f*grain+.52f*sinf((174-310*t)*u))+
        tin*(.53f*sinf(101*u)+.20f*sinf(209*u)),
      // A two-part chirrup, the rush of water over a passing fin and
      // a hollow struck shell with a soft octave above it.
      a*expf(-16*fabsf(t-.064f))*.72f*sinf((608+708*t)*u+.34f*sinf(21*u))+
        limit(answer*94,0,1)*expf(-17*fabsf(answer-.067f))*.69f*sinf((924-246*answer)*u),
      steam*(.21f*grain+.34f*sinf((157+418*t)*u+.82f*sinf(58*u))+
        .24f*sinf((116+231*t)*u))+.44f*tin*sinf((330+2630*t)*u),
      a*expf(-6.7f*t)*(.67f*sinf(523.25f*u)+.18f*sinf(1049.6f*u)+
        .086f*sinf(1579.1f*u))+crisp*(.3f*sinf(2151*u)+.083f*grain),
      // Gate horn, a damaged bell losing its pitch, two rising tones
      // on a bright struck rim. Keep the first attack soft on headphones.
      a*expf(-5*t)*(.72f*sinf(246.94f*u+.43f*sinf(495*u))+
        .27f*sinf(371*u))+.19f*crisp*grain,
      a*expf(-6*t)*(.62f*sinf((363-287*t)*u)+.31f*sinf((614-471*t)*u))+
        crisp*(.22f*grain+.26f*sinf((828-553*t)*u)),
      tin*(.49f*sinf(493.88f*u)+.29f*sinf(996*u))+
        limit(answer*150,0,1)*expf(-9*fabsf(answer))*(.63f*sinf(739.99f*u)+.14f*sinf(1484*u)),
      // A wooden bead under glass. The taps slow and separate as it rolls.
      tin*(.57f*sinf((236-84*t)*u)+.21f*sinf(628*u))+
        lift*(.54f+.38f*sinf((27-20*t)*u))*(.37f*grain+.36f*sinf((292+160*t)*u)),
      // The flower has a bright porcelain attack and a slower octave.
      tin*(.68f*sinf(587.33f*u)+.18f*sinf(1774*u))+
        .32f*lift*sinf(1174.66f*u)*expf(-3*t),
      // Two short fluttering phrases, with a falling tail.
      crisp*(.24f*grain+.5f*sinf(923*u))+
        lift*(.38f+.19f*cosf(13*u))*sinf((650+660*t-1030*t*t)*u+.7f*sinf(18*u))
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
