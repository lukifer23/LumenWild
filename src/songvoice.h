#pragma once
// The audio callback owns the sequencer. A command copies one complete
// arrangement under the SDL device lock. The painter reads only the beat.
enum { JAM_EDITOR=SONGS+1, RELEASE_SAMPLES=264 };
static const int songTempo[SONG_SPEEDS]={75,90,100,120,150};
static const int songRoot[SONG_KEYS]={62,60,55,57};
static const int songScale[]={0,2,4,7,9,12,14,16};
static int pulse_pair(const Song *a) { return 1323000/songTempo[a->speed]; }
static int pulse_samples(const Song *a,int step) {
  // The short half always completes a full beat, even at 120 BPM.
  int pair=pulse_pair(a),first=(pair*(6+a->swing)+6)/12;
  return step%2 ? pair-first : first;
}
static Part play_pitch(const Song *a,int lane,int pitch,int beat) {
  if(lane==HAND_DRUM) {
    // Kick, low tom, rim, clap, seed, brush, cowbell and a high hat.
    static const int drums[8][5]={
      {45,3740,46,6100,4},{51,2770,54,4800,4},
      {75,1400,24,3580,3},{65,1920,33,2940,7},
      {71,826,20,2900,8},{64,2680,118,2600,7},
      {80,3370,24,2900,5},{86,1200,16,2660,4}
    };
    const int *n=drums[pitch-1];
    return (Part){0,tuning[n[0]],n[1],n[1],n[2],n[3],n[4]};
  }
  int key=songRoot[a->key]+songScale[pitch-1];
  int len=beat*5/4;
  if(lane==CHIME_LEAD) return (Part){0,tuning[key+12],len,len,65,4380,5};
  if(lane==REED_LEAD) return (Part){0,tuning[key],len,len,350,3680,6};
  return (Part){0,tuning[key-24],beat,beat,48,5440,2};
}
typedef struct {
  Song song;
  int source;
  bool play;
  D restart;
} Arrangement;
static struct {
  Arrangement input;
  int remain,step,preview,bank;
  float blend;
  Part parts[PARTS*3+4],release[PARTS*3+4];
  int fade;
} sequencer;
static SDL_atomic_t boxBeat;
static void launch_score(Arrangement a) {
  Arrangement *old=&sequencer.input;
  if(a.source!=old->source || a.play!=old->play || a.restart!=old->restart ||
     (a.source!=JAM_EDITOR && a.song.revision!=old->song.revision)) {
    // A stop or restart releases even a sustained bass note in 12 ms.
    // Do not reuse the old voices under the next bar or click at a cut.
    if(old->source && a.source) {
      memcpy(sequencer.release,sequencer.parts,sizeof sequencer.parts);
      memset(sequencer.parts,0,sizeof sequencer.parts);
      sequencer.fade=RELEASE_SAMPLES;
    }
    sequencer.remain=sequencer.step=0;
    SDL_AtomicSet(&boxBeat,0);
  }
  *old=a;
}
static void advance_song(bool audible) {
  if(!sequencer.input.play) return;
  if(!sequencer.remain) {
    const Song *a=&sequencer.input.song;
    int i=sequencer.step%(16*a->pages);
    int duration=pulse_pair(a);
    if(audible) for(int lane=0;lane<PARTS;lane++) {
      int pitch=pitch_at(a,lane,i);
      if(pitch) sequencer.parts[lane*3+sequencer.bank]=play_pitch(a,lane,pitch,duration);
    }
    sequencer.bank=(sequencer.bank+1)%3;
    SDL_AtomicSet(&boxBeat,i+1);
    sequencer.remain=pulse_samples(a,i);
    sequencer.step=(i+1)%(16*a->pages);
  }
  sequencer.remain--;
}
