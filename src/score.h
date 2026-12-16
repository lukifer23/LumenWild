#pragma once
// "Lantern Paths" — 16 bars in D, eight eighth notes per bar at 100 BPM.
// Only the audio thread advances the score. No allocation or IO in the callback.
enum { EIGHTH = 6615, TABLE = 2048 };
static float waveTable[TABLE];
static D tuning[96];
enum { ISLES, WEST, EAST, CAVERN, COAST, RIDGE, CARILLON, FESTIVAL, COURT_SONG, HARBOR_SONG, RAIL_SONG=HARBOR_SONG+THEMES, WATCH_BUILD, WATCH_PATROL, WATCH_DANGER, MOON_HALL, MOON_CHORUS, REGIONS };
static int region;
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
#include "harborscore.h"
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
  // A second strain answers the original tune after 32 bars.
  static const int answer[8][8]={
    {3,-1,1,2,-1,3,-1,2},{1,-1,-1,3,2,-1,-1,-1},
    {-1,2,3,-1,1,-1,2,3},{2,-1,1,-1,-1,-1,3,-1},
    {1,2,-1,3,-1,2,1,-1},{-1,-1,2,1,3,-1,-1,2},
    {3,-1,2,-1,1,2,-1,3},{1,-1,-1,-1,-1,-1,-1,-1}
  };
  bool second=step>=256, reprise=(step&128)!=0;
  int bar = step / 8 % 16, beat = step % 8;
  // Regional phrases share the island pulse. Change harmony on bar lines,
  // letting sustained notes from the last bar decay through the same room.
  static int scene;
  if (!beat) scene=region;
  // "Glass Garden". Alternating plucked notes and a low sustained
  // fifth. The colony takes the high part after the third floor lights.
  if(scene==MOON_HALL || scene==MOON_CHORUS) {
    static const U rootNote[]={38,38,43,43,35,35,33,33,38,38,42,42,43,40,33,38};
    static const U notes[][8]={
      {74,0,0,76,78,0,0,69}, {71,0,0,0,67,0,69,0},
      {66,0,71,0,0,74,0,0}, {76,0,0,69,0,64,0,0},
      {78,0,76,0,74,0,0,0}, {73,0,0,69,71,0,69,0},
      {67,0,71,0,76,0,0,74}, {0,73,0,69,74,0,0,0}
    };
    int root=rootNote[bar],key=notes[(bar/2+4*reprise)%8][second ? 7-beat : beat];
    bool chorus=scene==MOON_CHORUS;
    if(!beat) {
      note(0,root+12,8*EIGHTH,2240,2200,0);
      note(1,root+19,8*EIGHTH,2550,1320,0);
    }
    if(!(beat&3)) note(2,root+(beat ? 7 : 0),4*EIGHTH,477,1820,1);
    if(key) note(3+beat%4,key,4*EIGHTH,160,3260,5);
    if(beat==2 || beat==6) note(7,root+(beat==2 ? 24 : 19),2*EIGHTH,115,1920,3);
    if(chorus && key) note(8+beat%3,key+12,3*EIGHTH,820,2070,6);
    if(chorus && (beat==1 || beat==5 || beat==7)) note(11,root+31,EIGHTH,108,1220,3);
    return;
  }
  // "Keep the Fire". A hollow fifth answers the struck brass motif.
  // Share one harmony and clock so the preparation, chase and last
  // two lights can change orchestration on any bar without a restart.
  if(scene>=WATCH_BUILD && scene<=WATCH_DANGER) {
    static const U roots[]={47,47,43,45,50,45,43,42,47,50,52,47,43,40,42,47};
    static const U reply[][8]={
      {12,0,19,15,0,14,0,7},{0,12,14,0,19,0,24,0},
      {19,0,0,15,12,0,7,0},{14,12,0,7,0,14,12,0}
    };
    int root=roots[bar],level=scene-WATCH_BUILD;
    int lead=reply[(bar+(reprise ? 2 : 0))%4][second ? 7-beat : beat];
    if(!beat) {
      note(0,root+12,8*EIGHTH,1570,1710,0);
      note(1,root+19,7*EIGHTH,1270,1070,0);
    }
    if(beat==0 || beat==4 || (level && (beat==2 || beat==6)))
      note(2,root+((beat&2) ? 7 : 0),level ? 2*EIGHTH : 4*EIGHTH,115,2670,1);
    if(lead && (level || !(beat&1))) note(3+beat%4,root+lead+(reprise ? 0 : 12),3*EIGHTH,95,3450,5);
    if(level && (beat==0 || beat==3 || beat==5 || beat==7))
      note(7,beat==5 ? 55 : 47,3270,41,1670,4);
    if(level && (beat&1)) note(8,root+19,4080,55,1820,3);
    if(level==2) {
      note(9,root+(beat&1 ? 19 : 12),EIGHTH,49,1810,6);
      if(beat==1 || beat==4 || beat==6) note(10,63,1200,47,690,4);
    }
    return;
  }
  // "Night Mail". Alternating bass and offbeat chords, with a
  // low reed call answered by two little station bells. The second
  // strain runs the call backwards above the same 16-bar changes.
  if(scene==RAIL_SONG) {
    static const U route[]={0,0,3,0,2,5,3,7,4,1,2,3,5,7,0,0};
    static const int call[][8]={
      {1,0,3,2,1,0,2,0}, {3,0,2,1,0,2,3,0},
      {1,2,0,3,2,0,1,0}, {2,1,0,3,0,0,2,1}
    };
    const int *c=chords[route[bar]];
    if (!(beat&1)) {
      note(3,c[0]+(beat&2 ? 7 : 0),2*EIGHTH,100,3140,1);
      note(11,51,3380,63,1350,4);
    } else {
      note(0,c[1],EIGHTH,65,2060,3);
      note(1,c[2],EIGHTH,68,1480,3);
      note(2,c[3],EIGHTH,73,1690,3);
    }
    int degree=call[(bar+(reprise ? 2 : 0))%4][second ? 7-beat : beat];
    if(degree) note(4+step%4,c[degree]+(reprise ? 0 : 12),3*EIGHTH,275,4720,6);
    if(beat==5 || beat==7)
      note(8+step%3,c[beat==5 ? 1 : 3]+(afterDark ? 0 : 12),2*EIGHTH,71,2160,5);
    return;
  }
  if (scene>=HARBOR_SONG) { wind_charts(scene-HARBOR_SONG,step); return; }
  // Circle of Bells. A broken fifth under a three-against-two drum
  // accent. Keep the island tempo so a return to the road is in time.
  if (scene==COURT_SONG) {
    static const U roots[]={47,47,43,45,47,50,43,42,47,47,43,45,50,40,42,47};
    static const U voices[][8]={
      {0,7,12,0,14,12,7,0},{15,14,0,7,12,0,7,15},
      {12,0,7,12,0,19,16,14},{0,12,7,14,16,0,14,7}
    };
    int root=roots[bar],turn=(bar+(second ? 2 : 0))%4;
    int lead=voices[turn][beat];
    if (!beat) {
      note(0,root+12,8*EIGHTH,1750,1730,0);
      note(1,root+19,8*EIGHTH,2450,1030,0);
    }
    if (beat==0 || beat==3 || beat==6) {
      note(3,root+(beat==3 ? 7 : 0),2*EIGHTH,70,3880,1);
      note(11,49,3900,45,3010,4);
    } else if (beat==2 || beat==5 || beat==7) note(11,67,1200,20,1240,4);
    if (lead) note(4+step%4,root+lead+12,3*EIGHTH,215,4620,reprise ? 6 : 2);
    int reply=(int[]){12,7,0,7,19,0,7,14}[beat];
    if (reply) note(8+step%3,root+reply+(afterDark ? 0 : 12),2*EIGHTH,61,2610,5);
    return;
  }
  static const int progress[REGIONS][8]={
    {0}, {3,0,5,7,3,2,7,0}, {0,1,2,3,5,6,7,0},
    {2,5,2,1,3,5,1,2}, {0,3,0,7,2,3,7,0},
    {5,3,2,0,5,1,7,2}, {0,2,3,7,5,3,7,0}, {3,4,2,7,3,5,7,0}
  };
  // Scale degrees index the chord. Negative entries leave space.
  static const int phrase[REGIONS][8]={
    {0}, {1,2,3,-1,2,-1,1,2}, {3,-1,2,1,-1,2,3,-1},
    {1,-1,-1,-1,-1,2,-1,-1}, {2,-1,1,3,-1,-1,2,-1},
    {3,-1,-1,1,-1,3,-1,2}, {1,3,2,3,1,2,3,2}, {3,1,-1,2,3,-1,1,2}
  };
  static const int bridge[16]={9,8,5,7,4,6,1,0,12,13,10,11,8,5,14,15};
  const int *c = chords[second ? bridge[bar] : scene ? progress[scene][bar%8] : bar];
  if (!beat) {
    for (int i = 0; i < 3; i++)
      note(i,c[i+1],8*EIGHTH,3100,1520,0);
  }
  if (!(beat % 4))
    note(3,c[0]+(beat ? 7 : 0),4*EIGHTH,380,2850,1);
  int key = reprise ? (beat==1 || beat==4 || beat==6 ? c[1+(bar+beat)%3]+12 : 0) : melody[bar][beat];
  if (second) {
    int degree=answer[(bar+2*scene)%8][beat];
    if (scene==CAVERN && (beat&1)) degree=-1;
    if (degree>0 && reprise) degree=4-degree;
    key=degree<0 ? 0 : c[degree]+(scene==CAVERN ? 0 : 12);
  } else if (scene) {
    int degree=phrase[scene][beat];
    if (reprise && degree>0 && (bar&1)) degree=4-degree;
    key=degree<0 ? 0 : c[degree]+(scene==CAVERN ? 0 : 12);
    if (scene==CARILLON && beat%3==1) key+=12;
  }
  // A high bell answers the low night melody on the offbeats.
  if (scene==FESTIVAL) {
    if (beat==1 || beat==3 || beat==6)
      note(8+beat%3,c[1+(bar+beat)%3]+12,3*EIGHTH,85,3700,5);
    if (beat==0 || beat==3 || beat==4 || beat==7)
      note(11,beat%4 ? 65 : 48,beat%4 ? 1200 : 3000,45,2100,4);
    if (key) note(4+step%4,key-12,4*EIGHTH,230,5600,6);
    return;
  }
  if (key)
    note(4 + step%4,key - (afterDark ? 12 : 0),4*EIGHTH,scene==RIDGE ? 1700 : 185,scene==CARILLON ? 4200 : 5400,scene==CARILLON ? 5 : second ? 6 : 2);
  if (scene!=CAVERN && (second ? (beat==2 || beat==5 || beat==7) : reprise ? (beat%3==0) : (!afterDark || (beat&1)))) {
    int string = (int[]){1,2,3,2,1,3,2,3}[beat];
    note(8+step%3,c[string]+(afterDark ? 12 : 0),3*EIGHTH,60,2350,3);
  }
  if (!reprise && !afterDark && scene<=EAST && !(beat&1))
    note(11,beat%4 ? 65 : 48,beat%4 ? 1200 : 3000,45,2600,4);
}
#include "songvoice.h"
static float mix_parts(Part *parts,int count) {
  float sum = 0;
  for (int i = 0; i < count; i++) {
    Part *p = parts+i;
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
    case 6: // Soft reed with a breathy onset, less percussive than the pluck.
      amp*=tail*fminf(1,age/1100.f);
      tone+=.18f*waveTable[(a*3)>>21]+.065f*waveTable[(a*5)>>21];
      break;
    case 5:
      amp*=tail*tail*tail;
      tone+=.34f*waveTable[(a*4)>>21]+.17f*waveTable[(a*7)>>21];
      break;
    case 7: { // Three short claps over a soft membrane.
      float air=(hash(age+927)&2047)/1024.f-1.f;
      amp*=tail*tail;
      tone=air*(age<120 || (age>=233 && age<345) || age>=464 ? .88f : .24f)+.25f*fundamental;
      break;
    }
    case 8: {
      float grain=((int)(hash(age)&1023)-(int)(hash(age+1)&1023))/1024.f;
      amp*=tail*tail;
      tone=.87f*grain+.14f*second;
      break;
    }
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
  return sum;
}
static int music_sample(void) {
  static int step, cursor;
  static float room[9137], volume;
  static int tap;
  volume += (scoreLevel / 7.f - volume) * .001f;
  bool custom=sequencer.input.source!=0;
  bool audible=scoreLevel || volume>=.0001f;
  if(custom) advance_song(audible);
  if(!audible) {
    if(sequencer.blend>0) {
      memset(sequencer.parts,0,sizeof sequencer.parts);
      sequencer.blend=0;
      sequencer.fade=0;
    }
    return 0;
  }
  float blend=sequencer.blend;
  bool wasPlaying=blend>0;
  if(custom && blend<1) blend=fminf(blend+.002f,1);
  if(!custom && blend>0) blend=fmaxf(blend-.002f,0);
  // Rejoin the regional score on a fresh beat after a long performance.
  if(blend==1 && sequencer.blend<1) {
    memset(band,0,sizeof band);
    cursor=0;
  }
  sequencer.blend=blend;
  float sum=0;
  if(blend<1) {
    if (!cursor) {
      play_beat(step);
      step = (step+1) % 512;
    }
    cursor = (cursor+1) % EIGHTH;
    sum=mix_parts(band,LEN(band))*(1-blend);
    if(!blend && wasPlaying)
      memset(sequencer.parts,0,sizeof sequencer.parts);
  }
  if(blend>0) sum+=mix_parts(sequencer.parts,LEN(sequencer.parts))*blend;
  if(sequencer.fade) {
    sum+=mix_parts(sequencer.release,LEN(sequencer.release))*blend*(sequencer.fade/(float)RELEASE_SAMPLES);
    sequencer.fade--;
  }
  float echo = room[tap];
  room[tap] = sum + echo*.22f;
  tap = (tap+1) % LEN(room);
  return (int)((sum + echo*.20f)*volume);
}
