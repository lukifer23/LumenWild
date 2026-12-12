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
static void cue(enum Cue group, float gain, float speed, int delay) {
  if (!audio || !sound) return;
  int i = variant(group);
  Voice v = {bankPCM+clips[i].start,0,(int)(speed*(3850+dice()%493)),
             (clips[i].length-1)*4096,(int)(gain*sound*(370+dice()%61)),delay*22};
  SDL_LockAudioDevice(audio);
  voices[voiceIndex++ % LEN(voices)] = v;
  SDL_UnlockAudioDevice(audio);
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
    {FXSoft,FXRustle,FXPack,FXSoft}
  };
  int family = 0;
  switch (m) {
  case MUSIC_BOX: case MUSIC_ON: case CLOCK_BLOCK: case SHELF: case DOOR: case DOOR_TOP: case OPEN_DOOR: case OPEN_TOP:
  case BOARD: case LOG: case STEPS: case CHEST: family=1; break;
  case DIRT: case SAND: family=2; break;
  case LEAF: case GRASS: case ROSE: case SPROUT: case FRUIT: case BUSH: family=3; break;
  case GLASS: case LAMP: case STAR: case ICE: case BEAM: family=4; break;
  case SNOW: family=5; break;
  case SEA: family=6; break;
  case BED: case WOOL: family=7; break;
  }
  float speed = m==LOG ? .78f : m==SAND ? 1.18f : m==ICE ? .76f : 1;
  if (action == BREAK_UP) {
    cue(family==1 ? FXCreak : family==0 ? FXChip : FXDig,level*.49f,.82f,45+dice()%78);
    if (!family) speed = .62f;
  } else if (action == PUT_DOWN) {
    cue(m==CHEST ? FXLatch : FXThud,level*.48f,.81f,27);
    speed *= .86f;
  }
  cue(sets[family][action],level,speed,0);
}
