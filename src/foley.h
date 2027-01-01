#pragma once
#include "clips.h"
// Keep the sample data in the executable so a launcher or update cannot
// accidentally leave the bank behind. Both targets use little endian PCM.
#ifdef __APPLE__
__asm__(".const\n.p2align 2\n_bankPCM:\n.incbin \"isles.bank\"\n.text");
#else
__asm__(".pushsection .rodata\n.balign 4\nbankPCM:\n.incbin \"isles.bank\"\n.popsection");
#endif
extern const int16_t bankPCM[];
typedef struct {
  const int16_t *pcm;
  int pos, rate, end, gain, delay;
} Voice;
static Voice voices[16];
static unsigned voiceIndex, audibleSamples;
static int audioPeak;
static D foleySeed = 9237881;
static D dice(void) {
  return foleySeed = hash(foleySeed+1);
}
// Draw without replacement. Never repeat the last sound across bag refills.
static int variant(enum Cue group) {
  static D left[FXCount];
  static int last[FXCount];
  int n = groups[group].count;
  if (!left[group]) left[group] = (1u << n)-1;
  int i;
  do i = dice()%n;
  while (!(left[group] & (1u<<i)) || last[group] == i+1);
  left[group] &= ~(1u<<i);
  last[group] = i+1;
  return groups[group].first+i;
}
// Take the next voice if it has finished, then any other idle one. When
// all sixteen are busy, give up the one closest to its end.
static void start_voice(Voice v) {
  SDL_LockAudioDevice(audio);
  int best=voiceIndex++%LEN(voices);
  long least=-1;
  for (int n=0,first=best;n<LEN(voices);n++) {
    int j=(first+n)%LEN(voices);
    Voice *a=voices+j;
    long left=a->pos>=a->end ? 0 : a->delay+(a->end-a->pos)/max(1,a->rate);
    if (least<0 || left<least) { best=j;least=left; }
    if (!left) break;
  }
  voices[best]=v;
  SDL_UnlockAudioDevice(audio);
}
static void cue(enum Cue group, float gain, float speed, int delay) {
  if (!audio || !sound) return;
  int i = variant(group);
  Voice v = {bankPCM+clips[i].start,0,(int)(speed*(3850+dice()%493)),
             (clips[i].length-1)*4096,(int)(gain*sound*(370+dice()%61)),delay*22};
  start_voice(v);
}
static int foley_sample(void) {
  int sum = 0;
  for (int j=0;j<LEN(voices);j++) {
    Voice *v = voices+j;
    if (v->pos >= v->end) continue;
    if (v->delay) { v->delay--; continue; }
    int k = v->pos>>12, f = v->pos & 4095;
    int sample = v->pcm[k] + ((v->pcm[k+1]-v->pcm[k])*f >> 12);
    sum += sample*v->gain >> 12;
    v->pos += v->rate;
  }
  return sum;
}
enum { WALK_ON, STRIKE, BREAK_UP, PUT_DOWN };
static void surface(int m, int action, float level) {
  static const enum Cue sets[][4] = {
    {FXHard,FXChip,FXRockfall,FXSetStone},
    {FXDeck,FXChop,FXSplit,FXNail},
    {FXSoil,FXDig,FXThud,FXDig},
    {FXMeadow,FXRustle,FXRustle,FXThud},
    {FXHard,FXChink,FXShatter,FXSetGlass},
    {FXSnow,FXSoft,FXSnow,FXSoft},
    {FXWater,FXWater,FXWater,FXWater},
    {FXSoft,FXRustle,FXPack,FXSoft},
    {FXHard,FXForge,FXRockfall,FXLatch},
    {FXHard,FXChink,FXShatter,FXForge},
    {FXSoil,FXSoft,FXDig,FXSoil},
    {FXHard,FXChip,FXSplit,FXSetGlass}
  };
  int family = 0;
  switch (m) {
  case MUSIC_BOX: case MUSIC_ON: case CLOCK_BLOCK: case SHELF: case DOOR: case DOOR_TOP: case OPEN_DOOR: case OPEN_TOP:
  case TIDAL_PLANK: case TRELLIS: case BOARD: case LOG: case STEPS: case CHEST: family=1; break;
  case RUN_CLOCK: case RUN_BELL: case RAIL: case SUN_RAIL: case BELL_STOP:
  case SPIKES: case CRUSHER: case DART_N: case DART_E: case DART_S: case DART_W: case WATCHFIRE: case WATCHFIRE_LIT:
  case WICK: case WICK_LIT: case COPPER: case CORE: family=8; break;
  case EMBERSTONE: case STAR: case JADE: case BEAM: case RELIC: family=9; break;
  case ASH: case SAND: family=10; break;
  case BRICK: case TILES: case OVEN: case BAKING: case BROWNING: case READY: family=11; break;
  case PEAT: case MOUND: case DIRT: family=2; break;
  case REEDS: case CANE: case BUD: case RIPE: case LEAF: case GRASS: case ROSE: case SPROUT: case FRUIT: case BUSH: family=3; break;
  case GLASS: case LAMP: case ICE: family=4; break;
  case SNOW: family=5; break;
  case SEA: family=6; break;
  case GLOWCAP: case SPRING_MAT: case BED: case WOOL: family=7; break;
  }
  // Measured so that every material is about equally loud at the same
  // action, and footsteps can be heard over the music.
  static const float even[][4]={
    {1.95f,0.70f,1.16f,1.08f},
    {1.08f,1.53f,1.11f,0.79f},
    {1.23f,0.76f,0.64f,0.72f},
    {1.82f,1.33f,1.51f,0.56f},
    {1.93f,1.29f,1.57f,1.02f},
    {1.00f,1.74f,1.19f,1.12f},
    {0.83f,0.86f,1.00f,0.81f},
    {1.68f,1.35f,1.11f,1.12f},
    {1.95f,1.04f,1.40f,0.72f},
    {1.93f,1.23f,1.57f,1.17f},
    {1.32f,1.91f,0.97f,1.53f},
    {1.93f,0.69f,1.10f,1.45f}
  };
  level*=even[family][action];
  float speed = m==LOG ? .78f : m==SAND ? 1.18f : m==ICE ? .76f : 1;
  // A short aftersound identifies the material through rapid repeated hits.
  static const enum Cue tail[]={FXChip,FXCreak,FXSoil,FXMeadow,FXChink,FXSoft,
      FXWater,FXRustle,FXLatch,FXSetGlass,FXSoil,FXSetStone};
  if (action==STRIKE && (family==8 || family==9 || family==11))
    cue(tail[family],level*.38f,family==9 ? 1.42f : .73f,32+dice()%40);
  if (action == BREAK_UP) {
    cue(tail[family],level*.49f,.82f,45+dice()%78);
    if (!family) speed = .62f;
  } else if (action == PUT_DOWN) {
    cue(m==CHEST ? FXLatch : family>=8 ? tail[family] : FXThud,level*.48f,.81f,27);
    speed *= .86f;
  }
  cue(sets[family][action],level,speed,0);
}
