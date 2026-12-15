#pragma once
#include "songpatterns.h"
static const char *const groupNames[PARTS]={"BELLS","REED","BASS","DRUMS"};
static const D partColor[PARTS]={GOLD,TEAL,0x98b3ff,0xff8299};
static void studio_tip(const char *msg) {
  snprintf(studio.tip,sizeof studio.tip,"%s",msg);
  studio.fade=millis();
}
static Song blank_song(D revision) {
  return (Song){.revision=revision,.pages=1,.speed=2};
}
static void studio_open(int k) {
  openpage(STUDIO);
  int id=box_song(k);
  Song current=s.songs[id];
  studio=(MusicDesk){.k=k,.slot=id,.pitch=1,.pattern=id,
                     .draft=current.pages ? current : blank_song(current.revision),.original=current};
  if(!current.pages) studio_tip("Y TOOLS   TRY A STARTER SONG");
  cue(FXLatch,.42f,1.45f,0);
  freeze=1;
}
// Blank means use the original island or festival soundtrack.
static Song final_song(void) {
  return music_written(&studio.draft) ? studio.draft : (Song){.revision=studio.original.revision};
}
static bool studio_changed(void) {
  Song a=final_song();
  return memcmp(&a,&studio.original,sizeof a)!=0;
}
static void audition_pitch(int pitch) {
  if(!audio || !music || !pitch || studio.listening) return;
  Song *song=&studio.draft;
  Part n=play_pitch(song,studio.lane,pitch,min(9000,pulse_pair(song)));
  SDL_LockAudioDevice(audio);
  int i=PARTS*3+sequencer.preview;
  sequencer.preview=(sequencer.preview+1)%4;
  sequencer.parts[i]=n;
  SDL_UnlockAudioDevice(audio);
}
static void studio_play(bool on) {
  studio.listening=on;
  studio.time=millis();
  studio.replay++;
  if(!on) cue(FXTurn,.25f,.75f,0);
  else if(!music || !audio) studio_tip("MUTED   CHECK MUSIC IN SETTINGS");
  else studio.tip[0]=0;
}
static void studio_close(void) {
  openpage(PLAY);
  freeze=1;
  cue(FXBack,.32f,1.1f,0);
}
static void studio_conflict(void);
static void studio_save(void) {
  if(!studio_changed()) { studio_close();return; }
  if(s.songs[studio.slot].revision!=studio.original.revision) {
    studio_conflict();
    return;
  }
  Song a=final_song();
  Cmd edit={.op=WRITE_SONG,.item=studio.slot,.surface=studio.k,.slot=-1,.song=a};
  if(!valid_score(edit) || !can_compose(self(),aim(self())) ||
     aim(self()).k!=studio.k || box_song(studio.k)!=studio.slot) {
    studio.mode=PIANO_GRID;
    studio_tip("CANNOT SAVE   CHECK THE BOX AND FLOOR");
    return;
  }
  if(client || listenfd>=0) {
    if(next.op) { studio_tip("BUSY   TRY START AGAIN"); return; }
    studio.mode=PIANO_SENDING;
    studio_play(false);
    next=edit;
    return;
  }
  inscribe(self(),edit);
  if(s.songs[studio.slot].revision==a.revision) {
    studio.mode=PIANO_GRID;
    studio_tip("CANNOT SAVE   TRY AGAIN");
    return;
  }
  dirty=true;
  studio_close();
}
static void studio_reply(D now) {
  if(studio.mode!=PIANO_SENDING) return;
  Song a=final_song();
  Song live=s.songs[studio.slot];
  if(live.revision!=a.revision) {
    a.revision++;
    if(!memcmp(&a,&live,sizeof a)) studio_close();
    else studio_conflict();
  } else if(now-studio.time>=2200) {
    studio.mode=PIANO_GRID;
    studio_tip("SAVE NOT CONFIRMED   TRY START AGAIN");
  }
}
// A bounded undo stack stores whole operations. In particular a paste
// or reset followed by Undo restores every lane and the tempo together.
static void studio_edit(Song updated) {
  MusicDesk *d=&studio;
  if(!memcmp(&d->draft,&updated,sizeof updated)) return;
  if(d->past==LEN(d->history)) {
    d->past--;
    memmove(d->history,d->history+1,d->past*sizeof(Song));
  }
  d->history[d->past++]=d->draft;
  d->future=0;
  d->draft=updated;
  d->tip[0]=0;
}
// Reconcile at note granularity, not byte granularity. Two people can
// write adjacent eighth notes even though both pitches occupy one byte.
// An overlapping edit always requires an explicit choice. Neither option
// writes to the island until the player reviews the grid and presses Start.
static int reconcile_field(int before,int mine,int theirs,bool local,int *clashes) {
  if(before==mine) return theirs;
  if(before==theirs || mine==theirs) return mine;
  (*clashes)++;
  return local ? mine : theirs;
}
static Song reconcile_score(bool local,int *clashes) {
  Song old=studio.original,live=s.songs[studio.slot],mine=studio.draft;
  if(!old.pages) old=blank_song(old.revision);
  if(!live.pages) live=blank_song(live.revision);
  Song out={.revision=live.revision};
  *clashes=0;
  out.pages=reconcile_field(old.pages,mine.pages,live.pages,local,clashes);
  out.speed=reconcile_field(old.speed,mine.speed,live.speed,local,clashes);
  out.key=reconcile_field(old.key,mine.key,live.key,local,clashes);
  out.swing=reconcile_field(old.swing,mine.swing,live.swing,local,clashes);
  for(int j=0;j<PARTS;j++) for(int i=0;i<SONG_STEPS;i++) {
    int n=reconcile_field(pitch_at(&old,j,i),pitch_at(&mine,j,i),pitch_at(&live,j,i),local,clashes);
    if(n && i>=16) out.pages=2;
    set_pitch(&out,j,i,n);
  }
  return out;
}
static void studio_conflict(void) {
  studio.mode=PIANO_CONFLICT;
  studio.review=s.songs[studio.slot].revision;
  studio_play(false);
}
static void reconcile_button(int b) {
  MusicDesk *d=&studio;
  if(b==1) { d->mode=PIANO_GRID;return; }
  if(b!=0 && b!=2 && b!=3) return;
  if(d->review!=s.songs[d->slot].revision) {
    studio_conflict();
    return;
  }
  int count;
  Song combined=reconcile_score(b==0,&count);
  d->original=s.songs[d->slot];
  if(b==2) combined=d->original.pages ? d->original : blank_song(d->review);
  d->draft.revision=d->review;
  for(int i=0;i<d->past+d->future;i++) d->history[i].revision=d->review;
  studio_edit(combined);
  if(combined.pages==1) d->step%=16;
  d->mode=PIANO_GRID;
  studio_tip(b==2 ? "LOADED CREW SONG   L2 UNDO" :
             studio_changed() ? "COMBINED   X LISTEN   START TO SAVE" : "ALL CHANGES ALREADY SAVED");
}
static void studio_history(int redo) {
  MusicDesk *d=&studio;
  if(d->mode!=PIANO_GRID) return;
  if(!(redo ? d->future : d->past)) {
    studio_tip(redo ? "NOTHING TO REDO" : "NOTHING TO UNDO");
    return;
  }
  Song *p=d->history+(redo ? d->past : d->past-1);
  Song old=*p;*p=d->draft;d->draft=old;
  d->past+=redo ? 1 : -1;
  d->future+=redo ? -1 : 1;
  if(d->draft.pages==1) d->step%=16;
  studio_tip(redo ? "REDONE" : "UNDONE");
  cue(FXTurn,.3f,redo ? 1.21f : .78f,0);
}
static void studio_tool(int dir,bool confirm) {
  MusicDesk *d=&studio;
  Song a=d->draft;
  int current=d->step/16;
  int other=1-current;
  d->tip[0]=0;
  switch(d->option) {
    case TEMPO_TOOL:a.speed=(a.speed+dir+SONG_SPEEDS)%SONG_SPEEDS;break;
    case KEY_TOOL:a.key=(a.key+dir+SONG_KEYS)%SONG_KEYS;break;
    case SWING_TOOL:a.swing=(a.swing+dir+SONG_SWINGS)%SONG_SWINGS;break;
    case SONG_SEED:
      if(dir) { d->pattern=(d->pattern+dir+LEN(songPatterns))%LEN(songPatterns);return; }
      if(!confirm && music_written(&a)) { d->mode=PIANO_REPLACE;return; }
      a=song_example(d->pattern,d->original.revision);
      d->step=d->lane=0;d->pitch=1;
      break;
    case DOUBLE_PART:
      if(dir) return;
      if(!confirm && a.pages==2) { d->mode=PIANO_REPLACE;return; }
      a.pages=2;
      for(int j=0;j<PARTS;j++)
        memcpy(a.notes[j]+8*other,a.notes[j]+8*current,8);
      d->step=16*other;
      break;
    case CLEAR_PART:
      if(dir) return;
      if(!confirm) { d->mode=PIANO_REPLACE;return; }
      memset(a.notes[d->lane]+8*current,0,8);
      break;
    case TRIM_PART:
      if(dir || a.pages==1) return;
      if(!confirm) { d->mode=PIANO_REPLACE;return; }
      a.pages=1;d->step%=16;
      for(int j=0;j<PARTS;j++) memset(a.notes[j]+8,0,8);
      break;
    case RESET_SONG:
      if(dir) return;
      if(!confirm) { d->mode=PIANO_REPLACE;return; }
      a=blank_song(d->original.revision);d->step=0;d->pitch=1;
      studio_play(false);
      break;
    case SONG_CASE:
      if(!dir) {
        if(d->listening) studio_play(false);
        collection.readable=read_records(&collection.book);
        d->mode=PIANO_CASE;
      }
      return;
    case SONG_HELP:
      if(!dir) d->mode=PIANO_HELP;
      return;
  }
  studio_edit(a);
  if(!dir) d->mode=PIANO_GRID;
  if(d->option==SONG_SEED) studio_play(true);
  else if(d->option==RESET_SONG) studio_tip("START TO RESTORE THE ORIGINAL TUNE");
  else if(d->option==KEY_TOOL) audition_pitch(d->pitch);
}
static void title_record(void);
static void store_record(const char *title) {
  Pressing r={0};
  if(title) {
    r.tune=studio.draft;
    r.tune.revision=0;
    memcpy(r.name,title,ISLE_NAME);
  }
  const char *err=press_record(&collection.book,collection.row,&r);
  studio.mode=PIANO_CASE;
  studio_tip(err ? err : title ? "SAVED TO CASE   ALL YOUR ISLANDS" : "RECORD REMOVED");
  cue(err ? FXBack : FXLatch,.36f,err ? .83f : 1.4f,0);
}
static void record_button(int b) {
  MusicDesk *d=&studio;
  if(d->mode!=PIANO_CASE) {
    if(b==1) d->mode=PIANO_CASE;
    if(b!=0) return;
    if(d->mode==PIANO_ERASE) store_record(NULL);
    else { d->mode=PIANO_CASE;title_record(); }
    return;
  }
  if(b==1) {
    if(d->listening) studio_play(false);
    d->mode=PIANO_TOOLS;d->tip[0]=0;
    return;
  }
  if(!collection.readable) return;
  const Pressing *r=sleeve();
  if(b==2) {
    if(r->tune.pages) studio_play(!d->listening);
    else studio_tip("EMPTY SLOT   Y STORE YOUR SONG");
    return;
  }
  if(b!=11 && b!=12 && b!=4 && b!=0 && b!=3) return;
  if(d->listening) studio_play(false);
  d->tip[0]=0;
  if(b==11 || b==12) {
    collection.row=(collection.row+(b==12 ? 1 : RECORD_SLOTS-1))%RECORD_SLOTS;
    return;
  }
  if(b==3) {
    if(!music_written(&d->draft)) studio_tip("FIRST ADD A NOTE OR TRY A STARTER");
    else if(r->tune.pages) d->mode=PIANO_PRESS;
    else title_record();
  } else if(!r->tune.pages) studio_tip("EMPTY SLOT   Y STORE YOUR SONG");
  else if(b==4) d->mode=PIANO_ERASE;
  else {
    Song a=r->tune;
    a.revision=d->original.revision;
    studio_edit(a);
    d->step=d->lane=0;d->pitch=1;
    d->mode=PIANO_GRID;
    studio_play(true);
    studio_tip("IN EDITOR   START SAVES TO ISLAND");
  }
}
static void music_button(int b) {
  MusicDesk *d=&studio;
  if(d->mode==PIANO_SENDING) return;
  if(d->mode>=PIANO_CASE) { record_button(b);return; }
  if(d->mode==PIANO_EXIT) {
    if(b==0 || b==6) studio_save();
    else if(b==2) studio_close();
    else if(b==1) d->mode=PIANO_GRID;
    return;
  }
  if(d->mode==PIANO_CONFLICT) { reconcile_button(b);return; }
  if(d->mode==PIANO_HELP) { if(b==0 || b==1 || b==3) d->mode=PIANO_TOOLS;return; }
  if(d->mode==PIANO_REPLACE) {
    if(b==0) studio_tool(0,true);
    if(b==1) d->mode=PIANO_TOOLS;
    return;
  }
  if(b==2) { studio_play(!d->listening);return; }
  int dy=(b==12)-(b==11),dx=(b==14)-(b==13);
  if(d->mode==PIANO_TOOLS) {
    if(dy) d->option=(d->option+dy+MUSIC_TOOLS)%MUSIC_TOOLS;
    if(dx || b==0) studio_tool(dx,false);
    if(b==1 || b==3) { d->mode=PIANO_GRID;d->tip[0]=0; }
    return;
  }
  d->tip[0]=0;
  if(b==1) {
    if(studio_changed()) { d->mode=PIANO_EXIT;studio_play(false); }
    else studio_close();
    return;
  }
  if(b==6) { studio_save();return; }
  if(b==3) { d->mode=PIANO_TOOLS;return; }
  if(dx) d->step=(d->step+dx+16*d->draft.pages)%(16*d->draft.pages);
  if(dy) d->pitch=1+(d->pitch-1-dy+8)%8;
  if(b==9 || b==10) {
    d->lane=(d->lane+(b==9 ? PARTS-1 : 1))%PARTS;
    cue(FXTurn,.33f,1+.08f*d->lane,0);
  }
  if(b==4) {
    if(d->draft.pages==1) {
      Song longer=d->draft;
      longer.pages=2;
      studio_edit(longer);
      studio_tip("ADDED PAGE 2   SELECT TO SWITCH");
    }
    d->step^=16;
  }
  if(b==0) {
    Song a=d->draft;
    int pitch=pitch_at(&a,d->lane,d->step)==d->pitch ? 0 : d->pitch;
    set_pitch(&a,d->lane,d->step,pitch);
    studio_edit(a);
    if(pitch) audition_pitch(pitch);
    else cue(FXBack,.22f,1.65f,0);
  }
}
