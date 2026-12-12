#pragma once
// "Lantern Paths" — 16 bars in D, eight eighth notes per bar at 100 BPM.
// Only the audio thread advances the score. No allocation or IO in the callback.
enum { EIGHTH = 6615, TABLE = 2048 };
static float waveTable[TABLE];
static D tuning[96];
static int scoreLevel, afterDark, inWorld;
static int scorePeak, fxPeak;
static unsigned scored, sounded;
static void tune(void) {
  for (int i = 0; i < TABLE; i++)
    waveTable[i] = sinf(2 * PI * i / TABLE);
  for (int i = 0; i < LEN(tuning); i++)
    tuning[i] = (D)(4294967296.0 * 440 * exp2((i - 69) / 12.) / 22050);
}
typedef struct {
  D phase, pitch;
  int left, length, attack;
  float gain;
  int timbre;
} Part;
static Part band[12];
static void note(int voice, int key, int length, int attack, int gain, int timbre) {
  band[voice] = (Part){0,tuning[key],length,length,attack,gain,timbre};
}
static void play_beat(int step) {
  static const int chords[][4] = {
    {50,62,66,69}, {45,61,64,69}, {47,59,62,66}, {43,59,62,67},
    {50,57,62,66}, {40,59,64,67}, {43,59,62,67}, {45,57,61,64},
    {47,59,62,66}, {43,59,62,67}, {50,62,66,69}, {45,61,64,69},
    {40,59,64,67}, {43,59,62,67}, {45,57,61,64}, {50,57,62,66}
  };
  static const int melody[][8] = {
    {74,0,78,81,0,78,76,0},{73,0,0,69,76,0,0,0},
    {71,74,0,78,0,81,78,0},{79,0,0,0,74,0,71,0},
    {69,0,74,76,78,0,0,74},{76,0,71,0,67,0,0,0},
    {67,71,74,0,79,0,78,0},{76,0,0,73,69,0,0,0},
    {78,0,81,0,83,0,81,78},{79,0,74,0,71,0,0,0},
    {74,0,0,78,81,0,86,0},{85,0,81,0,76,0,0,0},
    {79,0,76,0,71,0,74,76},{79,0,0,74,71,0,69,0},
    {73,0,76,0,81,0,78,76},{74,0,0,0,0,0,69,0}
  };
  bool reprise = step >= 128;
  int bar = step / 8 % 16, beat = step % 8;
  const int *c = chords[bar];
  if (!beat) {
    for (int i = 0; i < 3; i++)
      note(i,c[i+1],8*EIGHTH,3100,1520,0);
  }
  if (!(beat % 4))
    note(3,c[0]+(beat ? 7 : 0),4*EIGHTH,380,2850,1);
  int key = reprise ? (beat==1 || beat==4 || beat==6 ? c[1+(bar+beat)%3]+12 : 0) : melody[bar][beat];
  if (key)
    note(4 + step%4,key - (afterDark ? 12 : 0),4*EIGHTH,185,5400,2);
  if (reprise ? (beat%3==0) : (!afterDark || (beat&1))) {
    int string = (int[]){1,2,3,2,1,3,2,3}[beat];
    note(8+step%3,c[string]+(afterDark ? 12 : 0),3*EIGHTH,60,2350,3);
  }
  if (!reprise && !afterDark && !(beat&1))
    note(11,beat%4 ? 65 : 48,beat%4 ? 1200 : 3000,45,2600,4);
}
static int music_sample(void) {
  static int step, cursor;
  static float room[9137], volume;
  static int tap;
  volume += (scoreLevel / 7.f - volume) * .001f;
  if (!scoreLevel && volume < .0001f)
    return 0;
  if (!cursor) {
    play_beat(step);
    step = (step+1) % 256;
  }
  cursor = (cursor+1) % EIGHTH;
  float sum = 0;
  for (int i = 0; i < LEN(band); i++) {
    Part *p = band+i;
    if (!p->left)
      continue;
    int age = p->length - p->left;
    float tail = p->left / (float)p->length;
    float amp = fminf(1, age / (float)p->attack);
    D a = p->phase;
    float fundamental = waveTable[a >> 21], second = waveTable[(a*2) >> 21];
    float tone = fundamental;
    switch (p->timbre) {
    case 0: amp *= fminf(1,tail*4); tone += .15f*second; break;
    case 1: amp *= tail; tone += .52f*second; break;
    case 2: amp *= tail*tail; tone += .25f*second + .12f*waveTable[(a*3)>>21]; break;
    case 3: amp *= tail*tail*tail; tone += .35f*waveTable[(a*3)>>21]; break;
    case 4:
      amp *= tail*tail;
      tone = p->length == 1200 ? (hash(age)&1023)/512.f-1 : fundamental;
      p->pitch -= p->pitch / 2400;
      break;
    }
    sum += p->gain * amp * tone;
    p->phase += p->pitch;
    p->left--;
  }
  float echo = room[tap];
  room[tap] = sum + echo*.22f;
  tap = (tap+1) % LEN(room);
  return (int)((sum + echo*.20f)*volume);
}
