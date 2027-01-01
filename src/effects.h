#pragma once
// Local presentation only. Never consume the simulation's random stream.
#include "score.h"
#include "drill.h"
static SDL_AudioDeviceID audio;
static int submerged;
static int breeze, patter, habitat, natureGain;
// A working stage plays the village fair at home. When two music
// boxes overlap, listen to the closest one. Crossing a block boundary
// or rebuilding an instrument invalidates this small neighborhood.
static int activeBox=-1;
static int house_song(Player *p,int fallback) {
  static struct { int cell,width,track,box; D revision; bool unlocked,ready; } a;
  int x=fl(p->pos.x),y=fl(p->pos.y),z=fl(p->pos.z),k=idx(x,y,z);
  bool festival=gift_known(MOON_TART);
  if (!a.ready || a.revision!=terrainRevision || a.cell!=k || a.width!=W || a.unlocked!=festival) {
    int best=100;
    a.track=a.box=-1;
    for(int h=-2;h<=2;h++) for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) {
      int cost=i*i+h*h+j*j;
      if (cost>=best || at(x+i,y+h,z+j)!=MUSIC_ON) continue;
      best=cost;
      a.box=idx(x+i,y+h,z+j);
      a.track=stage_facing(x+i,y+h,z+j)<0 ? CARILLON : FESTIVAL;
    }
    a.ready=true;a.revision=terrainRevision;a.cell=k;a.width=W;a.unlocked=festival;
  }
  activeBox=a.box;
  return a.track<0 ? fallback : a.track;
}
static int landscape(Player *p) {
  V q=p->pos;
  if (q.y<13) return CAVERN;
  if (q.y>=24) return RIDGE;
  if (s.crit[6].kind==FARMER && fabsf(q.z-64)<10) {
    if (fabsf(q.x-43)<10) return WEST;
    if (fabsf(q.x-85)<10) return EAST;
  }
  return nearby(p,SEA) ? COAST : ISLES;
}
// Choose one arrangement without modifying the underlying box or
// interrupting a course, mine cart or guardian score.
static Arrangement song_source(int track) {
  if(page==STUDIO)
    return (Arrangement){*studio_audio(),JAM_EDITOR,studio.listening,studio.replay};
  if(page==PLAY && (track==CARILLON || track==FESTIVAL) &&
     valid_cell(activeBox) && world[activeBox]==MUSIC_ON) {
    int id=box_song(activeBox);
    if(s.songs[id].pages) return (Arrangement){s.songs[id],id+1,true,0};
  }
  return (Arrangement){0};
}
static void soundtrack(void) {
  static int last = -1, night = -1, playing = -1;
  int playingWorld = (page == PLAY || page==MOON_BOARD) && !(sky.active && (sky.paused || sky.over));
  bool atCamp = page==RAIL_BOOK || page==OUTINGS || page==COMPANIONS || page==TIDE_LOG || page==PORT_LOG || page==PLANS || page==PALETTE || page==MY_PLANS ||
                (page==NAME_ENTRY && savefile[0]) || page==FIELD_LENS || page == PAUSED || page==REST || page==GUARDIANS || page == BAG || page == BOOK ||
                page == VAULT || page == GEAR || page==CHARMS || page == STYLE || page == TALK || page==COOKBOOK || page == MAP ||
                (page == OPTIONS && returnto == PAUSED);
  int level = (playingWorld || page==STUDIO) ? music : (atCamp || page == TITLE || page==SKY_MAP) ? (music+1)/2 : 0;
  int dark = sun() < .36f;
  Player *p=self();
  int motor=playingWorld && !s.loss && p->mine && p->inv[PICK] && valid_cell(p->aim) ? sound : 0;
  int load=motor && cost(p,world[p->aim])>=7;
  int wind=0, drops=0, place=ISLES, track=ISLES, volume=0;
  activeBox=-1;
  if (playingWorld) {
    V pos=self()->pos;
    bool outside=outdoors(idx(fl(pos.x),fl(pos.y),fl(pos.z)));
    place=landscape(self());
    track=house_song(self(),place);
    if ((track==WEST || track==EAST) && night_market(track==EAST)) track=FESTIVAL;
    if (under_room(self()->pos)>=0) track=s.under.hp>0 ? s.under.hp*3<s.under.full ? WATCH_DANGER : COURT_SONG : MOON_HALL;
    if (raiding() && dist(self()->pos,fire_spot())<48) track=s.raid.fire*3<s.raid.full ? WATCH_DANGER : COURT_SONG;
    if (challenging(me)) track=COURT_SONG;
    if (riding(me)) track=RAIL_SONG;
    if(on_watch()) {
      bool calm=arena.paused || watchRun.choosing || watch_over();
      track=calm || watchRun.delay ? WATCH_BUILD : watchRun.health<=2 ? WATCH_DANGER : WATCH_PATROL;
      if(calm) level=(music+1)/2;
    }
    volume=(outside || place==CAVERN) ? sound : 0;
    wind=sound*(outside ? (storm() ? 14 : showers() ? 9 : 4) : 1);
    if (sky.active && sky.boost) wind+=sound*8;
    if (aloft(me)) {
      int kind=port_kind(s.cloud.run[me].isle-1);
      track=HARBOR_SONG+kind;
      place=kind==FEN || kind==REEF ? COAST : RIDGE;
      volume=sound/2;
      wind=sound*(kind==GLACIER ? 7 : 4);
    } else if (s.cloud.gust[me]) wind+=sound*6;
    if (showers() && pos.y+1.57f<24) drops=sound*(outside ? (storm()?3:2) : 1);
  }
  if(playingWorld && s.hollow.built && inside_hollow(&s,idx(fl(p->pos.x),fl(p->pos.y),fl(p->pos.z)))) {
    int i=shore_id(fl(p->pos.x),fl(p->pos.z));
    place=CAVERN;
    track=moon_stars(&s,i)==3 ? MOON_CHORUS : MOON_HALL;
    wind=drops=0;
    volume=sound/2;
    activeBox=-1;
  }
  bool dive=playingWorld && get(eyes(self()))==SEA;
  if (dive) { volume=0; wind=0; drops=0; }
  static Arrangement currentSong;
  Arrangement song=song_source(track);
  bool changed=song.source!=currentSong.source || song.play!=currentSong.play ||
               song.restart!=currentSong.restart || memcmp(&song.song,&currentSong.song,sizeof(Song));
  if (!audio || (!changed && motor==motorLevel && load==motorLoad && dive==submerged && place==habitat && track==region && volume==natureGain && wind == breeze && drops==patter && level == last && dark == night && playing == playingWorld))
    return;
  SDL_LockAudioDevice(audio);
  if(changed) {
    launch_score(song);
    currentSong=song;
  }
  motorLevel=motor;
  motorLoad=load;
  submerged=dive;
  habitat=place;
  natureGain=volume;
  region=track;
  breeze = wind;
  patter = drops;
  scoreLevel = last = level;
  afterDark = night = dark;
  inWorld = playing = playingWorld;
  SDL_UnlockAudioDevice(audio);
}
#ifdef LW_PAD_TEST
#ifndef LW_CLIP_SECONDS
#define LW_CLIP_SECONDS 11
#endif
static int16_t recording[22050*LW_CLIP_SECONDS];
static int recorded;
static bool capture;
#endif
#include "foley.h"
#include "resonance.h"
// Slow, filtered gusts. Use a private stream on the audio thread.
static int wind_sample(void) {
  static D noiseState=12741, clock;
  static float air, low, gain, drip, rainGain;
  rainGain+=(patter-rainGain)*.0005f;
  gain += (breeze-gain)*.0005f;
  if (gain<.001f) return 0;
  noiseState = noiseState*1664525u+1013904223u;
  air += ((int)(noiseState>>16)-32768-air)*.067f;
  low += (air-low)*.012f;
  clock += 28009;
  float gust = .7f + .22f*waveTable[clock>>21] + .08f*waveTable[(clock*3)>>21];
  if ((noiseState>>24)<3) drip=.28f+((noiseState>>12)&255)/390.f;
  drip*=.968f;
  float hiss=((int)(noiseState>>16)-32768-air)*(.15f+drip)*rainGain*.0026f;
  return (int)((air-low)*gain*gust*.0016f+hiss);
}
// Phrase timing is in 22.05 kHz samples. Each call has its own pitch contour,
// note spacing and rests. Nothing here touches the island generator.
enum { SONG, TRILL, DROP, GULL, CRICKET, FINCH, CALLS };
static int nature_sample(void) {
  static D rng=7711, phase, pitch, tide;
  static int wait,life,length,kind,noteIndex,notes,base,previous=-1;
  static float wash,gain;
  gain+=(natureGain-gain)*.001f;
  if (gain<.001f) { life=wait=notes=0; return 0; }
  rng=rng*1664525u+1013904223u;
  tide+=44601;
  wash+=((int)(rng>>16)-32768-wash)*.19f;
  float ambient=habitat==COAST ? wash*(.023f+.018f*waveTable[tide>>21]) : 0;
  if (!wait && !life) {
    static const int contour[CALLS][5]={
      {0,4,2,7,4},{0,2,0,2,-3},{0,-5},{0,-3,2},{0,0,1,0,0},{0,-5,-2,-7}
    };
    static const int root[]={82,87,72,76,90,84};
    static const int duration[]={2200,960,4900,6000,580,1460};
    static const int gap[]={720,415,2600,1700,810,1020};
    static const int count[]={4,5,2,3,5,4};
    if (!notes) {
      if (patter && habitat!=CAVERN) return (int)(ambient*gain);
      if (habitat==CAVERN) kind=DROP;
      else if (afterDark) kind=CRICKET;
      else if (habitat==COAST) kind=GULL;
      else {
        int choice=(rng>>16)%3;
        kind=choice==2 ? FINCH : choice;
        if (kind==previous) kind=kind==SONG ? TRILL : kind==TRILL ? FINCH : SONG;
      }
      previous=kind;
      noteIndex=0;
      notes=count[kind]-((rng>>9)&1);
      base=root[kind]+(rng>>24)%5;
    }
    phase=0;
    pitch=tuning[base+contour[kind][noteIndex++]];
    length=life=duration[kind]+(rng>>23)*duration[kind]/2048;
    wait=--notes ? gap[kind]+(int)((rng>>10)&255) :
         kind==CRICKET ? 7800+(int)(rng>>18) : 26000+(int)(rng>>16);
  }
  if (life) {
    int age=length-life;
    float tail=(float)life/length;
    phase+=pitch;
    if (kind==DROP) pitch+=pitch/28000;
    else if (kind==GULL) pitch=age<length/4 ? pitch+pitch/9500 : pitch-pitch/18000;
    else if (kind!=CRICKET) pitch=age<length/3 ? pitch+pitch/5000 : pitch-pitch/9600;
    float voice=waveTable[phase>>21];
    if (kind==GULL) voice+=.31f*waveTable[(phase*2)>>21]+.16f*waveTable[(phase*3)>>21];
    float envelope=tail*tail*fminf(1,age/(kind==CRICKET ? 85.f : 170.f));
    ambient+=voice*envelope*(kind==DROP ? 360 : kind==CRICKET ? 98 : 195);
    life--;
  } else wait--;
  return (int)(ambient*gain);
}
// Crossfade into a one-pole low pass over the first fraction of a dive.
// Only the callback owns the history, including during menu transitions.
static int underwater_mix(int sample) {
  static float amount, low;
  if (!submerged && amount<.0001f) { low=sample; return sample; }
  amount+=((float)submerged-amount)*.0015f;
  low+=((float)sample-low)*.145f;
  return (int)(sample+amount*(low*.88f-sample));
}
static void mix_audio(void *user, Uint8 *stream, int bytes) {
  (void)user;
  int16_t *out = (int16_t *)stream;
  for (int i = 0; i < bytes / 2; i++) {
    int sum = foley_sample()+drill_sample();
    int score = music_sample();
    if (inWorld) {
      scorePeak = max(scorePeak,abs(score));
      fxPeak = max(fxPeak,abs(sum));
      scored += abs(score)>100;
      sounded += abs(sum)>100;
    }
    int mixed = underwater_mix(score + sum + wind_sample() + nature_sample());
    int magnitude = abs(mixed);
    if (magnitude > 24000)
      mixed = (mixed < 0 ? -1 : 1) * (24000 + (magnitude-24000)*8192/(magnitude-24000+8192));
    out[i] = mixed;
#ifdef LW_PAD_TEST
    if (capture && recorded < LEN(recording))
      recording[recorded++] = out[i];
#endif
    if (out[i]) {
      audibleSamples++;
      audioPeak = max(audioPeak, abs(out[i]));
    }
  }
}
typedef struct {
  V start, velocity;
  D born, color;
  bool glow;
} Mote;
static Mote motes[96];
static unsigned emitted, breakCues, placeCues, strikesPlayed;
static bool liveEffects;
static void chips(Player *p, Hit h) {
  V face = add(eyes(p),mul(dir(p),h.t-.06f));
  for (int i=0;i<5;i++) {
    D r=hash(h.k+s.tick+i);
    V velocity=add(mul(dir(p),-.052f),v(((int)(r&63)-32)*.0015f,
                   .04f+((r>>8)&63)*.001f,((int)((r>>16)&63)-32)*.0015f));
    motes[emitted++%LEN(motes)]=(Mote){face,velocity,s.tick,tint[world[h.k]],false};
  }
}
// Visual feedback follows committed cells on the host and on guests.
// A single ascending chord marks a completed build, descending on undo.
static struct {
  D tick,seed;
  int width,n,low,high,cells[TICK_EDITS];
  bool reverse;
} raising;
static void join_raise(int k,bool undo) {
  int y=k/(W*W);
  if (!raising.n || raising.tick!=s.tick || raising.seed!=s.seed || raising.width!=W) {
    raising.n=0; raising.tick=s.tick; raising.width=W; raising.seed=s.seed;
    raising.low=raising.high=y;
    raising.reverse=undo;
  }
  if (raising.n==LEN(raising.cells)) return;
  raising.cells[raising.n++]=k;
  raising.low=min(raising.low,y);
  raising.high=max(raising.high,y);
  if (raising.n==7) {
    cue(undo ? FXRustle : FXDeck,.45f,undo ? 1.32f : .75f,57);
    cue(FXLatch,.38f,undo ? .91f : 1.19f,158);
    cue(undo ? FXSoft : FXSetGlass,.38f,undo ? .64f : 1.46f,302);
  }
}
static void edit_effect(int k, int old, int material) {
  if (!liveEffects || page != PLAY || old == material || (old==SPROUT && material==BLOOM) || (old==BLOOM && material==FRUIT))
    return;
  V center = v(k % W + .5f, k / (W * W) + .5f, k / W % W + .5f);
  if (dist(center, self()->pos) > 12)
    return;
  if((old==DOOR || old==DOOR_TOP) && open_door(material) && vault_at(k)>=0) {
    if(old==DOOR_TOP) return;
    int j=vault_at(k);
    gateFlash[j].tick=s.tick;gateFlash[j].seed=s.seed;gateFlash[j].w=W;
    chime(CHIME_RISE,.83f,(float[]){.88f,1,1.13f}[j],0);
    return;
  }
  if(old==LIGHT_CACHE && material==EMPTY_CACHE) {
    cue(FXLatch,.56f,.93f,0);
    for(int n=0;n<5;n++)
      cue(FXChink,.46f,(float[]){.76f,.95f,1.14f,1.52f,1.9f}[n],72+84*n);
    for(int n=0;n<32;n++) {
      float a=2.4f*n;
      V d=v(cosf(a),0,sinf(a));
      V start=add(center,add(mul(d,.19f+.09f*(n%4)),v(0,.53f,0)));
      V vel=add(mul(d,.023f+.011f*(n%4)),v(0,.11f+.014f*(n%7),0));
      motes[emitted++%LEN(motes)]=(Mote){start,vel,s.tick,n%4 ? n%3 ? GOLD : TEAL : WHITE,true};
    }
    return;
  }
  if(light_part(old) && light_part(material)) {
    bool target=receiver(old),lit=material==SENSOR_ON;
    if(old==SENSOR_WAIT && material==SENSOR) return;
    float strength=limit(1.11f-.065f*dist(center,self()->pos),.14f,1);
    if(target) chime(lit ? CHIME_LINK : CHIME_FADE,.56f*strength,1,0);
    else chime(CHIME_TURN,.61f*strength,.89f+.075f*optic_face(material),0);
    for(int j=0;j<(target && lit ? 12 : 5);j++) {
      float a=target ? 2.4f*j : PI*.5f*optic_face(material)+.19f*(j-2);
      V d=v(sinf(a),0,-cosf(a));
      V start=add(center,mul(d,target ? .66f : .55f));
      V velocity=add(mul(d,.034f+.016f*(j%3)),v(0,.036f+.014f*(j%5),0));
      motes[emitted++%LEN(motes)]=(Mote){start,velocity,s.tick,j%3 ? tint[material] : WHITE,true};
    }
    return;
  }
  if (old==PRISM || old==GLEAM || old==LENS || old==LIGHTHOUSE) {
    bool lamp=old==LIGHTHOUSE,torch=old==LENS || lamp;
    float pitch=material==PRISM ? .69f : 1.16f;
    cue(FXSetGlass,torch ? .62f : .32f,pitch,0);
    if (torch) {
      for(int n=0;n<(lamp ? 6 : 3);n++)
        cue(FXChink,.51f,(float[]){.72f,.91f,1.08f,1.44f,1.62f,1.81f}[n],65+n*128);
      if (lamp) cue(FXCreak,.43f,.72f,0);
    }
    for(int n=0;n<(lamp ? 52 : torch ? 25 : 6);n++) {
      float a=n*2.4f, speed=.03f+.014f*(n%6);
      V radial=v(cosf(a),0,sinf(a));
      V start=add(center,add(mul(radial,.64f),v(0,.31f,0)));
      V velocity=add(mul(radial,speed),v(0,.051f+(n%9)*(lamp ? .024f : .012f),0));
      motes[emitted++%LEN(motes)]=(Mote){start,velocity,s.tick,n%3 ? tint[material] : WHITE,true};
    }
    return;
  }
  if (old==PARCEL && material==LAMP) {
    cue(FXLatch,.54f,1.13f,0);
    cue(FXPack,.58f,.95f,72);
    int notes=parcel_count()+1;
    for(int i=0;i<notes;i++) cue(FXChink,.53f,.93f+.22f*i,160+112*i);
    for(int j=0;j<22;j++) {
      V velocity=v(cosf(j*2.4f)*.061f,.13f+.01f*(j%9),sinf(j*2.4f)*.061f);
      motes[emitted++%LEN(motes)]=(Mote){add(center,v(0,.5f,0)),velocity,s.tick,
                                        j%2 ? GOLD : WHITE,true};
    }
    return;
  }
  if (rune(old) && rune(material)) {
    if (material==AWAKENED) {
      float note=old==CHORD1 ? .86f : old==CHORD2 ? 1.08f : old==CHORD3 ? 1.29f : 1.52f;
      cue(FXChink,.60f,note,0);
      cue(FXSetGlass,.38f,note*1.5f,105);
      if (old==RUNE || old==CHORD3) cue(FXChink,.30f,1.78f,290);
      for(int n=0;n<32;n++) {
        float a=n*2.4f;
        V radial=v(cosf(a),0,sinf(a));
        V pt=add(add(center,mul(radial,.65f)),v(0,.25f,0));
        V velocity=add(mul(radial,.05f),v(0,.045f+.013f*(n%8),0));
        motes[emitted++%LEN(motes)]=(Mote){pt,velocity,s.tick,n%2 ? GOLD : TEAL,true};
      }
    } else if (material==CHORD1) {
      cue(FXSoft,.63f,.87f,0);
      cue(FXLatch,.36f,.64f,90);
    }
    return;
  }
  if (oven(old) && oven(material)) {
    if (material==READY) {
      float gain=.65f*limit(1-dist(center,self()->pos)/15,0,1);
      chime(CHIME_OVEN,gain,1,0);
      if (pie_yield(k)==3) chime(CHIME_OVEN,gain*.74f,1.5f,157);
    }
    if (material==BAKING) cue(FXLatch,.6f,.8f,0);
    if (material==OVEN) cue(FXPack,.62f,1,0);
    return;
  }
  if (bramble(old) && bramble(material)) {
    if (old==RIPE) {
      cue(FXRustle,.57f,1.18f,0);
      cue(FXPack,.38f,1.41f,105);
    }
    return;
  }
  bool removed = material == AIR;
  int m = removed ? old : material;
  bool glow = m == LAMP || m == GLASS || m == BEAM || m == STAR;
  // One impact per tick, even when a whole floor arrives together.
  static D impactTick;
  if (impactTick != s.tick) {
    impactTick = s.tick;
    if (audio && sound) {
      if (removed) breakCues++;
      else placeCues++;
    }
    if (door(old) && door(material))
      cue(open_door(material) ? FXCreak : FXLatch,.75f,1,0);
    else surface(m,removed ? BREAK_UP : PUT_DOWN,1.05f / (1+.062f*dist(center,self()->pos)));
  }
  if (door(old) && door(material)) return;
  int burst=14;
  if (editSpan>6 && (old==AIR || old==SEA || removed) && building_part(m)) {
    join_raise(k,removed);
    burst=max(1,LEN(motes)/editSpan);
  }
  for (int i=0;i<burst;i++) {
    D r = hash(k + i * 113 + s.tick);
    float a = (i+(burst==14 ? 0 : (int)(r%14))) * 2.4f;
    V radial = v(cosf(a), 0, sinf(a));
    V start = add(center, mul(radial, removed ? .16f : .61f));
    start.y += (r & 255) / 256.f - .4f;
    V speed = mul(radial, .028f + (r >> 8 & 63) * .0009f);
    speed.y = .045f + (r >> 16 & 63) * .0016f;
    motes[emitted++ % LEN(motes)] = (Mote){
        start, speed, s.tick, mix(tint[m], glow ? GOLD : WHITE, r & 127), glow};
  }
}
static void draw_motes(Player *p) {
  V o = eyes(p), f = dir(p), rt = v(cosf(p->yaw), 0, sinf(p->yaw)),
    up = v(-sinf(p->yaw) * sinf(p->pitch), cosf(p->pitch),
           cosf(p->yaw) * sinf(p->pitch));
  for (int i = 0; i < LEN(motes); i++) {
    Mote m = motes[i];
    D age = s.tick - m.born;
    if (!m.color || age >= 15)
      continue;
    V a = add(add(m.start, mul(m.velocity, age)), mul(o, -1));
    a.y -= (m.glow ? .002f : .011f) * age * age;
    float z = dot(f, a);
    if (z < .3f)
      continue;
    int x = 160 + focal * dot(rt, a) / z, y = 120 - focal * dot(up, a) / z;
    int radius = min(3, (15 - age) * .38f / z);
    for (int j = max(0, y-radius); j <= min(SH-1, y+radius); j++)
      for (int u = max(0, x-radius); u <= min(SW-1, x+radius); u++)
        if (z < depth[j][u] && (!m.glow || u == x || j == y))
          pixels[j][u] = mix(m.color, pixels[j][u], age * 16);
  }
}

// Rise from the actual altar in camera space. Depth testing keeps the light
// behind buildings and lets the player circle it in flight.
static void beacon_light(Player *cam) {
  if (!s.won || at(64,18,64)!=BEAM) return;
  Lens l=lens(cam);
  for(int i=0;i<180;i++) {
    float t=fmodf(s.tick*.025f+i*.087f,15.f);
    float angle=t*1.85f+s.tick*.04f+(i%2)*PI;
    float spread=.25f+.035f*t;
    V point=v(64.5f+spread*cosf(angle),19+t,64.5f+spread*sinf(angle));
    V d=add(point,mul(l.eye,-1));
    float z=dot(l.forward,d);
    if (z<.4f || z>farclip) continue;
    int x=160+focal*dot(l.right,d)/z,y=120-focal*dot(l.up,d)/z;
    int radius=min(10,2+12/z); // Never a lone pixel.
    for(int b=-radius;b<=radius;b++) for(int a=-radius;a<=radius;a++) {
      int u=x+a,w=y+b,dist=abs(a)+abs(b);
      if ((unsigned)u>=SW || (unsigned)w>=SH || depth[w][u]<=z || dist>radius) continue;
      // Far sparks soften into one column of light.
      int alpha=(int)((1-t/16.f)*limit(14/z,.45f,1)*(dist ? 140.f*(radius-dist)/radius : 245.f));
      pixels[w][u]=mix(pixels[w][u],i%2 ? GOLD : TEAL,alpha);
    }
  }
}
static void seal_chord(int count,bool dawn) {
  if (dawn) {
    const float melody[]={.75f,1.f,1.25f,1.5f,1.875f,1.5f,2.f};
    for(int i=0;i<LEN(melody);i++)
      cue(i%2 ? FXSetGlass : FXChink,.55f,melody[i],i*145);
  } else {
    float key=.72f+.14f*count;
    cue(FXSetGlass,.6f,key,0);
    cue(FXChink,.65f,key*1.5f,155);
  }
}

static void skiff_audio(void) {
  static int dash,gate,beat;
  static D last,seed;
  static bool riding,running;
  Voyage *f=&s.far;
  int tick=f->time[me],count=tick && tick<=COUNTDOWN ? 1+(COUNTDOWN-tick)/30 : 0;
  if (seed!=s.seed || s.tick-last>8) { riding=running=false; beat=-1; dash=gate=0; }
  if (f->sailing[me]) {
    if (!riding) cue(FXWater,.60f,.93f,0);
    if (f->boosts[me]>dash) {
      cue(FXRustle,.58f,1.42f,0);
      cue(FXWater,.62f,1.73f,32);
    } else if (f->wake[me] && s.tick/17!=last/17) cue(FXWater,.22f,.91f+s.tick%7*.05f,0);
    if (tick && count!=beat && (count || beat>0))
      cue(FXChink,.63f,count ? .79f : 1.54f,0);
    if (tick && f->gate[me]>gate) {
      cue(FXChink,.52f,1+f->gate[me]*.033f,0);
      cue(FXPack,.38f,1.6f,74);
    }
    if (!tick && running && gate==LEN(channel)-1)
      for(int i=0;i<5;i++) cue(FXChink,.66f,.76f+.24f*i,130*i);
  } else if (riding) cue(FXWater,.65f,.73f,18);
  riding=f->sailing[me]; running=tick!=0;
  beat=count; gate=f->gate[me]; dash=f->boosts[me];
  last=s.tick; seed=s.seed;
}
static void animate_crew(void) {
  if (liveEffects && s.far.layout) skiff_audio();
  static D lastWarning,warningSeed;
  static int lastEnemy=-1;
  if(liveEffects && sun()<.36f && !s.loss) {
    int j=wisp_threat(self(),true);
    if(j>=0 && (s.seed!=warningSeed || s.tick-lastWarning>=24 ||
                (j!=lastEnemy && s.tick-lastWarning>=7))) {
      cue(FXCreak,.36f,1.7f,0);
      cue(FXChink,.31f,.62f,82);
      lastWarning=s.tick;warningSeed=s.seed;lastEnemy=j;
    }
  }
  for (int i=0;i<N;i++) {
    Player *p=&s.p[i];
    Motion *m=&motion[i];
    if (m->tick!=s.tick || !m->valid) lastMotion[i]=*m;
    int events=observe(m,p);
    if (!events || !liveEffects || s.loss || riding(i)) continue;
    float volume=i==me ? 1.f : .6f*limit(1-dist(p->pos,self()->pos)/10,0,1);
    if (volume<.04f) continue;
    int floor=get(add(p->pos,v(0,-.1f,0)));
    if (events&LAND_SOUND) {
      surface(floor,WALK_ON,volume*(.33f+.32f*m->landing));
      cue(FXThud,.29f*volume*m->landing,.85f,24);
    } else if (events&SPLASH_SOUND) cue(FXWater,.68f*volume,.95f,0);
    else if ((events&STEP_SOUND) && get(eyes(p))!=SEA)
      surface(m->wet ? SEA : floor,WALK_ON,volume*(.25f+.14f*m->speed));
    if (events&JUMP_SOUND) cue(FXRustle,.34f*volume,1.2f,0);
    if (events&SAIL_SOUND) {
      cue(FXRustle,.58f*volume,.72f,0);
      cue(FXCreak,.32f*volume,1.36f,65);
    }
  }
}

// Short resident motifs share the gameplay sound bank. The samples and
// pitch variation are independent of terrain and simulation randomness.
static void greeting(int id) {
  int n=id>=6 && id<=9 ? id-6 : 4;
  enum Cue texture=((enum Cue[]){FXSoft,FXDeck,FXRustle,FXSetGlass,FXTurn})[n];
  float root=((float[]){.91f,.75f,1.15f,1.32f,1.05f})[n];
  cue(texture,.40f,1.12f,0);
  cue(FXChink,.34f,root,50);
  cue(FXChink,.27f,root*(n%2 ? .84f : 1.26f),160);
}
static D lastHit[N],lastPain;
static int braceCues,returnCues;
static void brace_feedback(int i,bool playing) {
  static Sunbrace prior[N];
  Sunbrace f=s.brace[i],old=prior[i];
  prior[i]=f;
  if(!playing || !f.worn) return;
  float vol=i==me ? 1 : .58f*limit(1-dist(s.p[i].pos,self()->pos)/10,0,1);
  if(vol<=0) return;
  if(f.window>old.window) {
    braceCues++;
    cue(FXLatch,.40f*vol,1.41f,0);
    chime(CHIME_GLINT,.38f*vol,1.09f,27);
  }
  if(f.flash && (f.flash>old.flash || f.catches!=old.catches)) {
    returnCues++;
    chime(CHIME_ARMOR,.58f*vol,1.54f,0);
    chime(CHIME_GLINT,.55f*vol,1.24f,42);
    if(f.grade==2) {
      chime(CHIME_GLINT,.66f*vol,1.55f,124);
      chime(CHIME_GLINT,.58f*vol,1.86f,204);
    }
  }
}
static unsigned hitCues,hurtCues,swingCues;
static void swing_sound(void) {
  cue(FXRustle,.57f,1.64f,0);
  cue(FXSoft,.42f,.78f,22);
  swingCues++;
}
static void hurt_sound(bool water,bool defeat) {
  cue(FXBruise,1.25f,.94f,0);
  cue(water ? FXWater : FXThud,.87f,.64f,53);
  if (defeat) {
    cue(FXChink,.65f,.94f,205);
    cue(FXChink,.59f,.73f,405);
    cue(FXChink,.54f,.53f,605);
  }
}
// Arm once out on the road. Passing in and out of interaction range,
// opening a menu or drawing a second frame on the same tick is silent.
static void trail_sound(void) {
  static struct { D seed,tick,heard; int target,seat; bool armed; } trip;
  if(!tracking || hideLights || s.loss || down(me) || training || challenging(me)) {
    trip.target=0;
    return;
  }
  if(trip.seed!=s.seed || me!=trip.seat || tracking!=trip.target || s.tick-trip.tick>60) {
    trip.seed=s.seed;trip.seat=me;trip.target=tracking;
    trip.heard=s.tick-120;trip.armed=false;
  }
  trip.tick=s.tick;
  if(needle.guided && walkRoute.count-walkRoute.at>9) trip.armed=true;
  if(trip.armed && needle.arriving) {
    if(s.tick-trip.heard>=90) {
      chime(CHIME_TRAIL,.47f,1,0);
      trip.heard=s.tick;
    }
    trip.armed=false;
  }
}
#include "huntmusic.h"
// Check at most twice a second, outside the mixer. Keep creature calls
// quiet, distance-based, and inaudible behind a closed wall.
static void garden_calls(void) {
  static D lastTick,lastCall;
  if (!audio || !sound || page!=PLAY || training || sky.active || storm() ||
      challenging(me) || s.tick-lastTick<15 || s.tick-lastCall<90) return;
  lastTick=s.tick;
  V eye=eyes(self());
  if (get(eye)==SEA) return;
  look_for_nests(eye);
  for(int i=0;i<roost.n;i++) {
    Perch a=roost.sites[i];
    bool jay=a.kind==STUDY_JAY,bee=a.kind==STUDY_BEE;
    V d=add(v(a.x+.5f,a.y+.49f,a.z+.5f),mul(eye,-1));
    float range=bee ? 4 : jay ? 10 : 6,dd=dot(d,d);
    if (dd>=range*range || (a.seed+s.tick/15)%9 || trace(eye,d,1,BODY_RAY).k>=0) continue;
    float vol=(1-sqrtf(dd)/range)*(bee ? .38f : .25f);
    int call=jay ? CHIME_JAY : bee ? CHIME_BEE : CHIME_GLINT;
    chime(call,vol,.9f+.035f*((a.seed>>9)&7),0);
    if (jay) chime(call,vol*.8f,1.15f,332);
    lastCall=s.tick;
    return;
  }
}
// Adopt saved/host state before accepting input. The last swing, hit
// and hurt indicators can still be visible without replaying their sound
// or carrying particles across islands with the same world clock.
#include "moonfx.h"
static void resume_combat(void) {
  hush_hollows();
  memset(motes,0,sizeof motes);
  memset(wispPoses,0,sizeof wispPoses);
  watch_wisps(true);
  for (int i=0;i<N;i++) {
    charm_audio(i,false);
    brace_feedback(i,false);
    lastHit[i]=s.impact[i].hitTick;
  }
  lastPain=s.impact[me].hurtTick;
}
static void hit_sparks(Mob *m) {
  for(int j=0;j<(m->hp<=0 ? 26 : 12);j++) {
    float a=2.4f*j;
    V vel=v(cosf(a)*.08f,.09f+.019f*(j%5),sinf(a)*.08f);
    motes[emitted++%LEN(motes)]=(Mote){add(m->pos,v(0,.72f,0)),vel,s.tick,
        j%2 ? GOLD : m->kind==2 ? 0xd795ff : WHITE,true};
  }
}
#include "watchfx.h"
#include "darkfx.h"
#include "landfx.h"
#include "underfx.h"
#include "raidfx.h"
static void combat_feedback(bool playing) {
  dark_feedback(playing);
  land_feedback(playing);
  under_feedback(playing);
  raid_feedback(playing);
  watch_feedback();
  garden_calls();
  unsigned others=watch_wisps(playing && !sky.active);
  if (others) {
    float volume=0;
    int hits=0;
    for (int j=0;j<M;j++) if (others & (1u<<j)) {
      Mob *m=s.crit+j;
      float gain=limit(1-dist(m->pos,self()->pos)/10,0,1);
      if (!gain) continue;
      hit_sparks(m);
      volume=fmaxf(gain,volume);
      hits++;
    }
    // One answering overtone for the whole fan. A crowded room
    // shouldn't steal voices from a hurt cue or clip the mixer.
    if (hits) cue(FXChink,.44f*volume,1.54f+.11f*min(3,hits),82);
  }
  court_feedback(playing);
  for(int i=0;i<N;i++) {
    charm_audio(i,playing || page==CHARMS);
    brace_feedback(i,playing);
    Impact h=s.impact[i];
    if (playing && h.target && h.hitTick!=lastHit[i] && s.tick-h.hitTick<12) {
      Mob *m=&s.crit[h.target-1];
      float vol=i==me ? 1.f : .65f*limit(1-dist(m->pos,self()->pos)/10,0,1);
      if (vol>0) {
        hitCues++;
        bool wisp=m->kind==2;
        cue(FXThud,.88f*vol,1.24f,22);
        if (guardian_id(h.target-1) && s.hunt.points[i]==1)
          chime(CHIME_ARMOR,.49f*vol,1.14f,39);
        else cue(wisp ? FXShatter : FXPack,.53f*vol,wisp ? 1.38f : .87f,54);
        if (m->hp<=0) {
          cue(FXChink,.61f*vol,1.26f,115);
          cue(FXChink,.43f*vol,1.67f,226);
        }
        hit_sparks(m);
      }
    }
    lastHit[i]=h.hitTick;
  }
  Impact h=s.impact[me];
  if (playing && h.cause && h.hurtTick!=lastPain && s.tick-h.hurtTick<12) {
    hurtCues++;
    hurt_sound(h.cause==DROWN,down(me));
  }
  lastPain=h.hurtTick;
}
