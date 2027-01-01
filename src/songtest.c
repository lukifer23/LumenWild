// Real building and playback plus malformed saves, commands and conflict
// checks. Every world, recording and controller belongs to this test.
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main

static int song_fixture(int file) {
  assert(!open_snapshot(basepath,file,1,1701,0,0,true));
  openpage(PLAY);
  Player *p=self();
  assert(p->inv[BOARD]==16);
  walk_to(64.5f,67.5f);
  look_at(v(64.5f,17.99f,65.5f));
  assert(p->belt[p->slot]==BOARD);
  use_shape(CHIMES,1);
  int k=idx(64,18,65);
  assert(world[k]==MUSIC_BOX && p->inv[BOARD]==15 && box_song(k)==HOME_SONG);
  Hit h=look_at(v(64.5f,18.49f,65.5f));
  assert(h.k==k && can_compose(p,h) && interaction(p,h,-1,-1).action==Y_MUSIC);
  return k;
}
static void score_panel(const char *name) {
  paint();grab(basepath,name);
}
static void editor_checks(void) {
  int k=song_fixture(1);
  Player *p=self();
  // Test the old L2 action before recording anything.
  use_shape(SINGLE,1);
  assert(world[k]==MUSIC_ON && house_song(p,ISLES)==CARILLON);
  assert(!song_source(CARILLON).source);
  assert(savegame() && committedHeader.magic==LIGHT_MAGIC);
  Head prior=committedHeader;
  button(3);freeze=0;
  assert(page==STUDIO && !studio_changed() && !studio.listening);
  score_panel("start");
  button(0);
  assert(pitch_at(&studio.draft,0,0)==1);
  button(11);button(0);
  assert(pitch_at(&studio.draft,0,0)==2 && studio_changed());
  trigger_edge(0);assert(pitch_at(&studio.draft,0,0)==1);
  trigger_edge(1);assert(pitch_at(&studio.draft,0,0)==2);
  button(0);
  assert(!studio_changed());
  button(3);assert(studio.mode==PIANO_TOOLS);
  button(12);button(12);button(12);
  score_panel("tools");
  button(0);
  assert(studio.listening && studio.mode==PIANO_GRID && studio.draft.pages==2);
  Song example=song_example(0,0);
  assert(!memcmp(&studio.draft,&example,sizeof example));
  music_panel(studio.time+1230);grab(basepath,"pattern");
  button(4);button(10);button(10);button(10);
  assert(studio.lane==HAND_DRUM && studio.step==16);
  button(12);button(14);button(0);
  assert(pitch_at(&studio.draft,HAND_DRUM,17)==8);
  button(3);button(12);button(0);assert(studio.mode==PIANO_REPLACE);
  Song prev=studio.draft;
  button(1);assert(!memcmp(&prev,&studio.draft,sizeof prev));
  button(0);button(0);
  assert(dirty==false && pitch_at(&studio.draft,HAND_DRUM,1)==8);
  for(int j=0;j<PARTS;j++) assert(!memcmp(studio.draft.notes[j],studio.draft.notes[j]+8,8));
  trigger_edge(0);
  assert(!memcmp(&studio.draft,&prev,sizeof prev));
  button(1);assert(studio.mode==PIANO_EXIT);
  score_panel("leave");
  button(1);assert(studio.mode==PIANO_GRID);
  key(SDL_SCANCODE_TAB);
  assert(page==PLAY && dirty && milestone && p->inv[BOARD]==15 && has_songs(&s));
  prev.revision++;
  assert(!memcmp(&prev,&s.songs[0],sizeof prev));
  assert(begin_autosave() && finish_write(true)==1 && committedHeader.magic==SONG_MAGIC);
  char archive[720];snprintf(archive,sizeof archive,"%s.pre46-%08x",savefile,prior.sum);
  State older;
  assert(loadfile(archive,&older)==1 && !memcmp(packet,&prior,sizeof prior) && !has_songs(&older));
  assert(openworld(basepath,1,0,0)==1 && !memcmp(&prev,&s.songs[0],sizeof prev));
  assert(world[k]==MUSIC_ON && box_song(k)==HOME_SONG);
  soundtrack();Arrangement a=song_source(house_song(p,ISLES));
  assert(a.play && a.source==HOME_SONG+1 && a.song.pages==2);
  p->ttl=0;score_panel("listen");
  // Editing does not change the installed arrangement on cancel.
  freeze=0;button(3);assert(page==STUDIO);
  for(int i=0;i<40;i++) { button(14);button(0); }
  assert(studio_changed() && studio.past==32);
  for(int i=0;i<36;i++) studio_history(0);
  assert(!studio.past && studio.future==32);
  for(int i=0;i<36;i++) studio_history(1);
  assert(studio.past==32 && !studio.future);
  button(1);button(2);
  assert(page==PLAY && !memcmp(&prev,&s.songs[0],sizeof prev));
  freeze=0;button(3);button(3);button(11);button(0);
  assert(studio.mode==PIANO_HELP);score_panel("guide");
  button(1);button(11);button(11);button(0);button(0);
  assert(studio_changed() && !music_written(&studio.draft));
  button(6);
  assert(page==PLAY && !s.songs[0].pages && s.songs[0].revision==2);
  assert(!song_source(house_song(p,ISLES)).source && savegame());
  assert(openworld(basepath,1,0,0)==1 && !s.songs[0].pages && s.songs[0].revision==2);
  closeworld();
  puts("PASS first plank, L2 default, editor, 32 undos and redos, two pages, v19 backup, live save, listen, discard and reset");
}
static void performance_checks(void) {
  int k=song_fixture(2),floor=k-W*W;
  Player *p=self();
  s.brace[0].worn=1;
  assert(savegame() && committedHeader.magic==BRACE_MAGIC);
  use_shape(SINGLE,1);
  assert(world[k]==MUSIC_ON);
  int original=world[floor];
  for(int i=0;i<SONGS;i++) {
    int base=(int[]){original,BOARD,GLASS,BRICK}[i];
    if(i) assert(change(floor,base));
    assert(box_song(k)==i);
    Cmd c={.op=WRITE_SONG,.item=i,.slot=-1,.surface=k,.song=song_example(i,0)};
    assert(valid_score(c) && can_compose(p,aim(p)));
    inscribe(p,c);
    assert(s.songs[i].revision==1 && valid(&s));
    soundtrack();
    Arrangement a=song_source(house_song(p,ISLES));
    assert(a.source==i+1 && a.play && !memcmp(&a.song,s.songs+i,sizeof(Song)));
    assert(!song_source(RAIL_SONG).source && !song_source(COURT_SONG).source);
    assert(!song_source(HARBOR_SONG+2).source);
    inscribe(p,c);assert(s.songs[i].revision==1 && strstr(p->note,"CHANGED"));
    if(i==GLASS_SONG) {
      paint();grab(basepath,"glass");
      D sums[3];
      for(int j=0;j<3;j++) {
        for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
          depth[y][x]=j ? 0.f : 55.f;
          pixels[y][x]=0x132530;
        }
        if(j==2) assert(change(k+W*W,ROCK));
        D before=digest((U*)pixels,sizeof pixels);
        if(j==2) for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) depth[y][x]=55.f;
        music_pose(4500);box_performance(lens(p));
        sums[j]=digest((U*)pixels,sizeof pixels);
        assert((sums[j]!=before)==(j==0) && actorStep==0);
      }
      assert(change(k+W*W,AIR));
    }
  }
  assert(savegame() && committedHeader.magic==SONG_MAGIC);
  State saved=s;
  assert(openworld(basepath,2,0,0)==1 && !memcmp(s.songs,saved.songs,sizeof s.songs));
  soundtrack();
  assert(activeBox==k && song_source(CARILLON).source==BRICK_SONG+1);
  V home=p->pos;
  p->pos.z+=5;soundtrack();assert(activeBox<0 && !song_source(ISLES).source);
  p->pos=home;
  assert(change(k+1,MUSIC_ON) && change(floor+1,BOARD));
  p->pos=v(65.5f,18.05f,67.5f);soundtrack();
  assert(activeBox==k+1 && song_source(CARILLON).source==PLANK_SONG+1);
  assert(change(k+1,MUSIC_BOX));soundtrack();
  assert(activeBox==k && song_source(CARILLON).source==BRICK_SONG+1);
  p->pos=home;
  use_shape(SINGLE,1);
  assert(world[k]==MUSIC_BOX && house_song(p,ISLES)==ISLES);
  assert(change(k+W*W,SENSOR));
  assert(change(k+W*W-3,SUN_E));drive_receivers();
  assert(world[k]==MUSIC_ON && world[k+W*W]==SENSOR_ON);
  soundtrack();assert(song_source(CARILLON).source==BRICK_SONG+1);
  assert(change(k+W*W-2,ROCK));drive_receivers();
  assert(world[k]==MUSIC_BOX && !song_source(CARILLON).source);
  closeworld();
  puts("PASS four floors and tracks, v20 upgrade, nearest box, range, cover, wall depth, course priority and a real receiver");
}
static void open_case(void) {
  button(3);assert(studio.mode==PIANO_TOOLS);
  for(int i=0;i<MUSIC_TOOLS && studio.option!=SONG_CASE;i++) button(11);
  button(0);
  assert(studio.mode==PIANO_CASE && collection.readable);
}
static void record_checks(void) {
  int k=song_fixture(3);
  RecordBook stale;
  assert(read_records(&stale) && stale.source==-1);
  button(3);freeze=0;
  open_case();button(3);
  assert(page==STUDIO && *studio.tip);
  button(1);button(1);button(0);
  Song one=studio.draft;
  open_case();button(3);
  assert(page==NAME_ENTRY && entry.origin==STUDIO);
  key(SDL_SCANCODE_P);key(SDL_SCANCODE_1);button(6);
  assert(page==STUDIO && studio.mode==PIANO_CASE && !strcmp(sleeve()->name,"P1"));
  assert(collection.book.file.revision==1 && !memcmp(&sleeve()->tune,&one,sizeof one));
  RecordBook fresh;
  assert(press_record(&stale,1,sleeve()) && read_records(&fresh));
  assert(fresh.file.revision==1);
  button(1);button(1);
  button(14);button(11);button(0);Song two=studio.draft;
  open_case();
  button(2);
  assert(studio.listening && !memcmp(studio_audio(),&one,sizeof one));
  Arrangement a=song_source(ISLES);
  assert(a.play && a.source==JAM_EDITOR && !memcmp(&a.song,&one,sizeof one));
  assert(!memcmp(&studio.draft,&two,sizeof two));
  button(3);assert(studio.mode==PIANO_PRESS && !studio.listening);
  button(1);button(4);assert(studio.mode==PIANO_ERASE);
  button(1);button(12);button(3);button(1);
  assert(page==STUDIO && studio.mode==PIANO_CASE && !sleeve()->tune.pages);
  button(3);button(6);assert(!sleeve()->name[0] && !memcmp(&two,&sleeve()->tune,sizeof two));
  button(11);button(0);assert(studio.listening && !memcmp(&studio.draft,&one,sizeof one));
  trigger_edge(0);assert(!memcmp(&studio.draft,&two,sizeof two));
  // Preserve work even if a crew member breaks the box during editing.
  assert(change(k,AIR));
  button(6);assert(page==STUDIO && studio_changed() && !has_songs(&s));
  open_case();button(3);button(0);key(SDL_SCANCODE_Q);button(6);
  assert(!strcmp(sleeve()->name,"Q") && !memcmp(&two,&sleeve()->tune,sizeof two));
  assert(!has_songs(&s));
  button(1);button(1);button(1);button(2);
  assert(page==PLAY);closeworld();
  song_fixture(4);
  button(3);freeze=0;open_case();
  button(0);button(6);
  assert(page==PLAY && s.songs->revision==1 && !s.songs->swing);
  two.revision=1;
  assert(!memcmp(&two,s.songs,sizeof two) && savegame());
  freeze=0;button(3);open_case();button(4);button(0);
  assert(!sleeve()->tune.pages && !memcmp(&two,s.songs,sizeof two));
  assert(read_records(&fresh) && !fresh.file.item[0].tune.pages && fresh.file.revision==4);
  button(1);button(1);button(1);closeworld();
  for(int i=0;i<RECORD_SLOTS;i++) {
    Pressing r={.tune=song_example(i%4,0)};
    snprintf(r.name,sizeof r.name,"TEST %d",i);
    assert(!press_record(&fresh,i,&r));
  }
  assert(read_records(&stale) && !memcmp(&fresh.file,&stale.file,sizeof fresh.file));
  char filename[680];
  snprintf(filename,sizeof filename,"%s/%s",basepath,discFiles[fresh.source]);
  assert(!truncate(filename,105));
  assert(read_records(&stale) && stale.recovered && stale.file.revision+1==fresh.file.revision);
  assert(press_record(&fresh,7,&fresh.file.item[7]));
  assert(!press_record(&stale,7,&fresh.file.item[7]));
  assert(!memcmp(&stale.file,&fresh.file,sizeof fresh.file));
  RecordFile newer=fresh.file;
  newer.version+=1<<24;
  newer.sum=record_sum(&newer);
  assert(profile_write(discFiles[fresh.source],&newer,sizeof newer));
  assert(!read_records(&stale) && press_record(&fresh,0,&fresh.file.item[0]));
  assert(!unlink(filename) && !symlink("does-not-exist",filename));
  assert(!read_records(&stale) && press_record(&fresh,0,&fresh.file.item[0]));
  assert(!unlink(filename));
  assert(read_records(&stale) && stale.file.revision+1==fresh.file.revision);
  puts("PASS eight local records, name, listen, erase, lost box, cross-island copy, stale, torn, future and unavailable revisions");
}
static void audio_checks(void) {
  // Exercise all 60 combinations at their exact 22050 Hz sample counts.
  // Use the silent path for the long timing sweep, then render every
  // part, the four starter loops and the densest possible arrangement.
  int combinations=0,total=0;
  scoreLevel=0;
  for(int bpm=0;bpm<SONG_SPEEDS;bpm++) for(int feel=0;feel<SONG_SWINGS;feel++)
    for(int key=0;key<SONG_KEYS;key++) {
      Song a=song_example(0,0);a.speed=bpm;a.swing=feel;a.key=key;
      assert(song_contents(&a));
      launch_score((Arrangement){a,JAM_EDITOR,true,++combinations});
      int elapsed=0;
      for(int i=0;i<33;i++) {
        assert(SDL_AtomicGet(&boxBeat)==i);
        assert(!sequencer.remain && !music_sample());
        assert(SDL_AtomicGet(&boxBeat)==i%32+1);
        int duration=sequencer.remain+1;
        assert(duration==pulse_samples(&a,i));
        if(i%2==0) assert(12*duration-6<=pulse_pair(&a)*(6+feel) &&
                          12*duration+6>=pulse_pair(&a)*(6+feel));
        for(int j=1;j<duration;j++) assert(!music_sample());
        elapsed+=duration;
        if(i%2) assert(elapsed*songTempo[bpm]==(i+1)/2*60*22050);
      }
      total+=elapsed;
    }
  assert(combinations==60);
  D heard[PARTS*8]={0};
  for(int lane=0;lane<PARTS;lane++) for(int n=1;n<=8;n++) {
    Song a=blank_song(0);
    Part part=play_pitch(&a,lane,n,pulse_pair(&a));
    int peak=0,i=8*lane+n-1;
    int16_t voice[4096]={0};
    for(int j=0;j<LEN(voice);j++) {
      float sample=mix_parts(&part,1);
      assert(isfinite(sample) && fabsf(sample)<12000);
      voice[j]=(int16_t)sample;
      peak=max(peak,abs(voice[j]));
    }
    assert(peak>700);
    heard[i]=digest((const U*)voice,sizeof voice);
    for(int j=0;j<i;j++) assert(heard[i]!=heard[j]);
  }
  scoreLevel=7;
  D hashes[5]={0};
  int highest=0;
  for(int i=0;i<5;i++) {
    Song a=song_example(i%4,0);
    if(i==4) {
      a.speed=4;a.swing=2;
      for(int j=0;j<PARTS;j++) for(int k=0;k<32;k++) set_pitch(&a,j,k,(j+k)%8+1);
    }
    launch_score((Arrangement){a,JAM_EDITOR,true,100+i});
    int16_t samples[12000];
    int soundCount=0;
    for(int k=0;k<32;k++) {
      int count=pulse_samples(&a,k);assert(count<=LEN(samples));
      mix_audio(NULL,(U*)samples,2*count);
      for(int j=0;j<count;j++) {
        highest=max(highest,abs(samples[j]));
        soundCount+=abs(samples[j])>250;
      }
      hashes[i]=hash(hashes[i]^digest((U*)samples,count*2));
      assert(!sequencer.remain && SDL_AtomicGet(&boxBeat)==k+1);
    }
    assert(soundCount>22050);
    for(int j=0;j<i;j++) assert(hashes[i]!=hashes[j]);
  }
  assert(highest<24000 && highest>6400);
  // Changing a note under the moving playhead preserves the clock.
  for(int i=0;i<550;i++) music_sample();
  Arrangement edit=sequencer.input;
  set_pitch(&edit.song,1,2,2);
  int left=sequencer.remain;
  launch_score(edit);assert(sequencer.remain==left && left>0);
  edit.play=false;launch_score(edit);
  assert(!SDL_AtomicGet(&boxBeat) && sequencer.fade==RELEASE_SAMPLES);
  for(int i=0;i<RELEASE_SAMPLES;i++) music_sample();
  assert(!sequencer.fade && !sequencer.remain);
  for(int j=0;j<LEN(sequencer.parts);j++) assert(!sequencer.parts[j].left);
  launch_score((Arrangement){0});
  int peak=0;
  for(int i=0;i<22050;i++) peak=max(peak,abs(music_sample()));
  assert(peak>1000 && !sequencer.blend);
  scoreLevel=0;
  for(int i=0;i<22050;i++) music_sample();
  assert(!music_sample());
  printf("PASS 60 clocks, %d muted samples, 32 voices, 4 distinct songs, 128 notes, peak %d, live edit, stop and return\n",total,highest);
}
static void score_wire(void) {
  int k=song_fixture(5);
  Player *p=self();
  Cmd c={.op=WRITE_SONG,.surface=k,.slot=-1,.song=song_example(3,0)};
  Peer guest={.fd=-1,.id=1};
  for(int n=0;n<=(int)sizeof(Cmd);n++) if(n!=SONG_CMD)
    assert(!handle(&guest,2,(U*)&c,n));
  for(int i=0;i<14;i++) {
    Cmd bad=c;
    switch(i) {
      case 0:bad.item=-1;break;
      case 1:bad.item=SONGS;break;
      case 2:bad.surface=SZ;break;
      case 3:bad.surface=UINT32_MAX;break;
      case 4:bad.bits=USE;break;
      case 5:bad.slot=0;break;
      case 6:bad.song.revision=UINT32_MAX;break;
      case 7:bad.yaw=NAN;break;
      case 8:bad.dx=.5f;break;
      case 9:bad.op=WEAR_BELT;break;
      case 10:bad.song.pages=0;break;
      case 11:bad.song.pages=1;break;
      case 12:bad.song=blank_song(0);break;
      case 13:bad.op=0;break;
    }
    assert(!handle(&guest,2,(U*)&bad,SONG_CMD));
  }
  for(int byte=0;byte<256;byte++) {
    Song a=c.song;a.pages=byte;
    assert(song_contents(&a)==(byte==2));
    a=c.song;a.swing=byte;assert(song_contents(&a)==(byte<SONG_SWINGS));
    a=c.song;a.speed=byte;assert(song_contents(&a)==(byte<SONG_SPEEDS));
    a=c.song;a.key=byte;assert(song_contents(&a)==(byte<SONG_KEYS));
    for(int j=0;j<PARTS;j++) for(int h=0;h<SONG_STEPS/2;h++) {
      Cmd test=c;test.song.notes[j][h]=byte;
      assert(valid_score(test)==((byte&15)<=8 && byte/16<=8));
      if(!valid_score(test)) assert(!handle(&guest,2,(U*)&test,SONG_CMD));
    }
  }
  Cmd attack={.bits=USE|DIG|BRACE_TAP|QUOTED_USE,.slot=2,.yaw=.4f,.surface=k};
  for(int first=0;first<2;first++) {
    in[1]=(Cmd){.slot=-1};
    if(first) merge(in+1,attack);
    assert(handle(&guest,2,(U*)&c,SONG_CMD));
    if(!first) merge(in+1,attack);
    merge(in+1,(Cmd){.slot=-1});
    assert(in[1].op==WRITE_SONG && !in[1].bits && !in[1].yaw && in[1].slot==-1 &&
           !memcmp(&c.song,&in[1].song,sizeof c.song));
  }
  in[1]=(Cmd){.slot=-1};
  c.surface=k+1;inscribe(p,c);assert(!has_songs(&s));c.surface=k;
  c.item=1;inscribe(p,c);assert(!has_songs(&s));c.item=0;
  s.anglers[0].timer=20;inscribe(p,c);assert(!has_songs(&s));s.anglers[0].timer=0;
  assert(change(k+W,ROCK));inscribe(p,c);assert(!has_songs(&s));
  assert(change(k+W,AIR));
  int hp=p->hp;p->hp=0;inscribe(p,c);assert(!has_songs(&s));p->hp=hp;
  assert(can_compose(p,aim(p)));
  s.p[1].pos=v(64.5f,18.01f,66.5f);
  s.p[1].active=1;
  inscribe(p,c);assert(!has_songs(&s));
  s.p[1].pos.x+=2;
  assert(can_compose(p,aim(p)));
  inscribe(p,c);
  assert(has_songs(&s));
  assert(valid(&s));
  nc=0;
  State before=s;
  client=joined=me=1;
  for(int trial=0;trial<5;trial++) {
    s.songs[0]=song_example(2,2);
    if(!trial) s.songs[0]=(Song){0};
    if(trial==1) s.songs[0].revision=1;
    if(trial==2) s.songs[0].notes[0][0]=0x09;
    if(trial==3) s.songs[0].revision=0;
    State sent=s;
    int bytes=encode_tick();s=before;
    assert(handle(&guest,3,packet+16,bytes-16)==(trial==4));
    assert(!memcmp(&s,trial==4 ? &sent : &before,sizeof s));
  }
  client=joined=me=0;
  s=before;s.p[1].active=0;
  assert(savegame());
  // The file checksum alone cannot bless an invalid score.
  for(int i=0;i<4;i++) {
    State damaged=s,decoded;
    Song *a=damaged.songs;
    if(i==0) a->speed=255;
    if(i==1) a->notes[3][15]=0xf0;
    if(i==2) a->pages=1;
    if(i==3) a->revision=0;
    int n=checkpoint_bytes(packet,&damaged,world);
    Head head;memcpy(&head,packet,sizeof head);
    assert(head.magic==SONG_MAGIC && !decode(packet+16,n-16,&decoded,SONG_MAGIC));
  }
  closeworld();
  puts("PASS compact song wire, 16384 note bytes, command guards, coalescing, wall and player state, checksummed damage and tick rollback");
}
static void collaboration_checks(void) {
  int k=song_fixture(6);
  button(3);freeze=0;
  button(0);button(4);button(11);button(0);
  assert(studio_changed() && studio.draft.pages==2);
  Song mine=studio.draft;
  Song their=blank_song(1);
  set_pitch(&their,0,0,6);set_pitch(&their,0,1,8);
  s.songs[0]=their;
  button(6);assert(studio.mode==PIANO_CONFLICT);
  int count;
  Song favorMine=reconcile_score(true,&count);
  assert(count==1 && pitch_at(&favorMine,0,0)==1 && pitch_at(&favorMine,0,1)==8 && favorMine.pages==2);
  Song favorCrew=reconcile_score(false,&count);
  assert(count==1 && pitch_at(&favorCrew,0,0)==6 && pitch_at(&favorCrew,0,16)==2);
  score_panel("overlap");
  // A third contributor changes the arrangement during review.
  s.songs[0].revision++;
  s.songs[0].speed=4;button(0);
  assert(studio.mode==PIANO_CONFLICT && studio.review==2 && !memcmp(&studio.draft,&mine,sizeof mine));
  button(3);assert(studio.mode==PIANO_GRID && studio.draft.speed==4 && studio.draft.revision==2);
  assert(!memcmp(&studio.draft.notes,&favorCrew.notes,sizeof favorCrew.notes));
  trigger_edge(0);mine.revision=2;assert(!memcmp(&studio.draft,&mine,sizeof mine));
  trigger_edge(1);
  button(6);assert(page==PLAY && s.songs->revision==3 && s.songs->speed==4);
  freeze=0;button(3);freeze=0;button(11);button(0);
  assert(studio_changed());
  s.songs[0]=(Song){.revision=4};
  button(6);assert(studio.mode==PIANO_CONFLICT);
  button(2);assert(!studio_changed() && !music_written(&studio.draft));
  trigger_edge(0);assert(studio.draft.revision==4 && studio_changed());
  // A delayed response times out with the draft intact.
  studio.mode=PIANO_SENDING;studio.time=UINT32_MAX-1200;
  studio_reply(600);assert(studio.mode==PIANO_SENDING);
  studio_reply(1000);assert(studio.mode==PIANO_GRID && studio_changed());
  assert(change(k-W*W,BRICK));button(6);
  assert(studio.mode==PIANO_GRID && studio_changed() && !s.songs[BRICK_SONG].pages);
  assert(change(k-W*W,ROCK));button(6);
  assert(page==PLAY && s.songs->revision==5 && valid(&s));
  closeworld();
  puts("PASS overlapping pitches, both priorities, late third edit, undo reload, timeout across wrap, changed foundation");
}
static void audience_checks(void) {
  int k=song_fixture(7);use_shape(SINGLE,1);soundtrack();
  assert(activeBox==k && world[k]==MUSIC_ON);
  music_pose(0);assert(!houseBeat.live);
  s.songs[0]=song_example(2,1);
  Mob *pip=s.crit+10,*pet=s.crit;
  pip->pos=v(63.02f,18.01f,64.5f);pip->wait=0;
  pet->pos=v(65.8f,18.01f,64.8f);
  pet->a=-2.f;pet->wait=20;
  assert(pip->kind==TRADER && pet->kind==1);
  self()->pitch=-.21f;
  State keep=s;
  for(int i=0;i<8;i++) {
    s.tick=keep.tick+i*3;poseFraction=1;
    paint();
    assert(houseBeat.live && hears_box(pip->pos,1.08f) && hears_box(pet->pos,.68f));
    if(i==1) grab(basepath,"audience");
    assert(!hears_box(v(64.5f,18.01f,60.5f),1.f));
    assert(!memcmp(keep.crit,s.crit,sizeof s.crit) && !memcmp(keep.p,s.p,sizeof s.p));
  }
  V q=v(62.5f,18.01f,65.5f);
  assert(hears_box(q,1.08f) && change(k-1,ROCK));
  assert(!hears_box(q,1.08f));
  assert(change(k-1,OPEN_DOOR) && hears_box(q,1.08f));
  assert(change(k-1,AIR) && change(k,MUSIC_BOX));
  soundtrack();music_pose(0);
  assert(!houseBeat.live && !hears_box(pet->pos,.68f));
  closeworld();
  puts("PASS tempo-driven audience, positions untouched, range, solid wall, open door and power off");
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<sizeof basepath && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();tune();front();
  editor_checks();
  performance_checks();
  record_checks();
  audio_checks();
  score_wire();
  collaboration_checks();
  audience_checks();
  return 0;
}
