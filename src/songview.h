#pragma once
static const char *const swingText[3]={"STRAIGHT","SWAY","SWING"};
static const char *const keyText[SONG_KEYS]={"D","C","G","A"};
// With no output device the grid can still be edited. Show a playhead
// using the same pair lengths as the actual sample clock.
static int studio_step(D tick) {
  if(!studio.listening) return -1;
  const Song *a=studio_audio();
  if(audio) {
    int step=SDL_AtomicGet(&boxBeat)-1;
    return step>=0 && step<a->pages*16 ? step : -1;
  }
  uint64_t pos=(uint64_t)(tick-studio.time)*22050/1000;
  int period=pulse_pair(a);
  return 2*(int)((pos/period)%(a->pages*8))+(pos%period>=(unsigned)pulse_samples(a,0));
}
static void pitch_label(char *out,int lane,int pitch,const Song *song) {
  static const char *const drums[]={"KIK","TOM","RIM","CLP","POD","BRU","BEL","HAT"};
  static const char *const names12[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
  if(lane==HAND_DRUM) { strcpy(out,drums[pitch-1]); return; }
  int note=songRoot[song->key]+songScale[pitch-1]+(int[]){12,0,-24}[lane];
  snprintf(out,8,"%s%c",names12[note%12],'0'+note/12-1);
}
static void music_note(int x,int y,int n,D col) {
  box(x+3*n,y,n,7*n,col);
  box(x+4*n,y+n,2*n,n,col);
  box(x+5*n,y+2*n,n,n,col);
  box(x+n,y+5*n,2*n,3*n,col);
  box(x,y+6*n,4*n,n,col);
}
static void record_header(D tick,int step) {
  MusicDesk *d=&studio;
  bool library=d->mode>=PIANO_CASE;
  const Song *a=studio_audio();
  box(0,0,SW,SH,0x0b1728);
  box(0,0,SW,34,0x162a42);
  box(0,34,SW,1,0x405477);
  // Brass clockwork and an inset record with a revolving groove.
  box(8,5,30,25,0x934f38);
  box(8,4,30,2,GOLD);
  box(10,7,26,20,0x351d33);
  for(int y=-9;y<=9;y++) for(int x=-9;x<=9;x++) {
    int r=x*x+y*y;
    if(r<=84) box(23+x,17+y,1,1,r<9 ? GOLD : r<18 ? 0xa34932 :
                  abs(y+x)<3 ? 0x61989d : r<40 || r>65 ? 0x27465b : INK);
  }
  float spin=d->listening ? (tick%1600)*(2*PI/1600) : 2.2f;
  box(22+fl(cosf(spin)*6),16+fl(sinf(spin)*6),2,2,WHITE);
  box(10,9,2,10,0xffcb85);box(11,16,5,3,0xdf954a);
  if(library) text(45,5,GOLD,2,"RECORD CASE");
  else text(45,5,GOLD,2,"%s SONG",recordLabels[d->slot]);
  text(46,23,WHITE,1,"%d BPM   %s   %s",songTempo[a->speed],keyText[a->key],swingText[a->swing]);
  const char *state=d->listening ? "PLAYING" : library ? "DRAFT" : studio_changed() ? "EDITED" : d->original.pages ? "SAVED" : "NEW";
  if(!music || !audio) state="MUTED";
  text(182,9,d->listening ? TEAL : WHITE,1,"%s",state);
  if(library) text(182,22,DIM,1,"%d STEPS",16*a->pages);
  else text(182,22,DIM,1,"PAGE %d/%d",1+d->step/16,a->pages);
  for(int i=0;i<32;i++) {
    int x=245+2*i+i/8;
    int h=1;
    for(int j=0;j<PARTS;j++) if(pitch_at(a,j,i)) h+=4;
    if(i==step) box(x-1,6,3,23,0x775171);
    box(x,27-h,2,h,i==step ? WHITE : i/16==d->step/16 ? TEAL : 0x425777);
  }
}
static void lane_symbol(int x,int y,int lane,D tint) {
  if(lane==CHIME_LEAD) {
    box(x+3,y,3,2,tint);box(x+2,y+2,5,4,tint);box(x+1,y+6,7,1,tint);
    box(x+4,y+8,1,1,tint);
  } else if(lane==REED_LEAD) {
    for(int j=0;j<4;j++) box(x+j*2,y+3-j,1,6+j,tint);
    box(x,y+5,7,1,tint);
  } else if(lane==STRING_LOW) {
    music_note(x,y,1,tint);box(x+6,y,1,8,tint);
  } else {
    box(x,y+2,9,2,tint);box(x+1,y+5,7,3,tint);box(x,y+8,9,1,tint);
  }
}
static void music_grid(int lead,D tick) {
  const MusicDesk *d=&studio;
  int start=d->step&16;
  text(5,43,DIM,1,"L1");
  text(304,43,DIM,1,"R1");
  for(int lane=0;lane<PARTS;lane++) {
    D ink=partColor[lane];
    int x=23+69*lane;
    bool on=lane==d->lane;
    box(x,38,67,16,on ? ink : 0x1b304d);
    lane_symbol(x+6,41,lane,on ? INK : ink);
    text(x+21,43,on ? INK : WHITE,1,"%s",groupNames[lane]);
    if(lead>=0 && pitch_at(&d->draft,lane,lead)) box(x+58,44,4,4,on ? WHITE : ink);
  }
  const Song *a=&d->draft;
  D ink=partColor[d->lane];
  for(int j=0;j<8;j++) {
    int y=68+j*11;
    char note[8];
    pitch_label(note,d->lane,8-j,a);
    bool here=d->pitch==8-j;
    box(5,y,24,10,here ? ink : 0x1a2e44);
    text(8,y+2,here ? INK : DIM,1,"%s",note);
  }
  for(int i=0;i<16;i++) {
    int x=32+17*i;
    int step=start+i,mark=pitch_at(a,d->lane,step);
    bool playing=lead==step,editing=d->step==step;
    if(i%4==0) text(x+4,58,playing ? WHITE : DIM,1,"%d",step/4+1);
    if(playing) box(x,65,16,2,WHITE);
    for(int j=0;j<8;j++) {
      int y=68+j*11;
      D col=i%4 ? (i/4%2 ? 0x172942 : 0x192e48) : 0x233e5b;
      if(playing) col=mix(col,TEAL,64);
      if(editing) col=mix(col,ink,28);
      if(d->pitch==8-j) col=mix(col,ink,24);
      bool cursor=editing && d->pitch==8-j;
      box(x,y,16,10,cursor ? WHITE : col);
      if(cursor) box(x+1,y+1,14,8,INK);
      if(mark==8-j) {
        box(x+2,y+2,12,6,playing ? WHITE : ink);
        box(x+3,y+2,10,1,mix(ink,WHITE,133));
        box(x+3,y+7,10,1,mix(ink,INK,92));
      } else if(cursor) {
        box(x+6,y+4,4,2,ink);box(x+7,y+3,2,4,ink);
      }
    }
    for(int j=0;j<PARTS;j++) {
      int y=161+j*4;
      D color=pitch_at(a,j,step) ? partColor[j] : 0x24364b;
      box(x,y,16,3,playing ? mix(color,WHITE,100) : color);
    }
  }
  for(int j=0;j<PARTS;j++) box(14+(j!=d->lane ? 7 : 0),161+j*4,j==d->lane ? 14 : 7,3,partColor[j]);
  if(lead>=0 && lead/16!=start/16) text(274,58,TEAL,1,"P%d",lead/16+1);
  box(0,181,SW,15,0x172b40);
  if(d->tip[0] && tick-d->fade<2150) text(-1,185,GOLD,1,"%s",d->tip);
  else {
    char note[8];pitch_label(note,d->lane,d->pitch,a);
    text(10,185,ink,1,"%s  %s",groupNames[d->lane],note);
    text(119,185,WHITE,1,"STEP %02d",d->step+1);
    text(202,185,DIM,1,"SELECT %s",a->pages==1 ? "ADD PAGE" : "SWAP PAGE");
  }
  int current=pitch_at(a,d->lane,d->step);
  text(-1,201,WHITE,1,"A %s   X %s   Y TOOLS   START SAVE",
       current==d->pitch ? "REMOVE" : current ? "CHANGE" : "ADD",d->listening ? "STOP" : "PLAY");
  text(-1,214,DIM,1,"D PAD MOVE    L2 UNDO    R2 REDO    B BACK");
  for(int i=0;i<8;i++) box(128+8*i,230,6,2,i<min(d->past,8) ? ink : 0x20354b);
}
static void tool_label(char *out,int i) {
  Song *a=&studio.draft;
  switch(i) {
    case TEMPO_TOOL:snprintf(out,32,"%d BPM",songTempo[a->speed]);break;
    case KEY_TOOL:snprintf(out,32,"%s",keyText[a->key]);break;
    case SWING_TOOL:snprintf(out,32,"%s",swingText[a->swing]);break;
    case SONG_SEED:snprintf(out,32,"%s",songPatterns[studio.pattern].name);break;
    case DOUBLE_PART:snprintf(out,32,"PAGE %d TO %d",1+studio.step/16,2-studio.step/16);break;
    case CLEAR_PART:snprintf(out,32,"%s   PAGE %d",groupNames[studio.lane],1+studio.step/16);break;
    case TRIM_PART:snprintf(out,32,"%s",a->pages==1 ? "NO PAGE 2" : "KEEP PAGE 1");break;
    case RESET_SONG:snprintf(out,32,"ORIGINAL TUNE");break;
    case SONG_CASE:snprintf(out,32,"MY RECORDS");break;
    default:snprintf(out,32,"HOW TO PLAY");break;
  }
}
static void music_tools(void) {
  static const char *const labels[MUSIC_TOOLS]={
    "TEMPO","KEY","RHYTHM","STARTER SONG","COPY PAGE","CLEAR PART",
    "REMOVE PAGE 2","RESET SONG","RECORD CASE","MUSIC BOX GUIDE"
  };
  static const char *const hints[MUSIC_TOOLS]={
    "TEMPO CHANGES ON THE NEXT STEP","ALL THREE MELODIES CHANGE KEY TOGETHER",
    "SWING MAKES EVERY OTHER STEP SHORTER","TRY A SONG THEN EDIT ANY OF ITS PARTS",
    "COPY ALL FOUR PARTS TO THE OTHER PAGE","CLEAR ONE PART ON THE CURRENT PAGE",
    "SHORTEN THE LOOP TO 16 STEPS","RETURN THESE BOXES TO THEIR ORIGINAL MUSIC",
    "KEEP A COPY TO USE ON ANOTHER ISLAND",
    "CHOOSE A SONG WITH THE BLOCK UNDER THE BOX"
  };
  panel(8,40,304,154);
  for(int i=0;i<MUSIC_TOOLS;i++) {
    int y=47+i*15;
    bool on=studio.option==i;
    char name[32];tool_label(name,i);
    if(on) box(13,y-4,294,15,0x294862);
    text(21,y,on ? GOLD : WHITE,1,"%s",labels[i]);
    text(176,y,i==TRIM_PART && studio.draft.pages==1 ? DIM : TEAL,1,"%s",name);
    if(on && i<=SONG_SEED) { text(158,y,GOLD,1,"<");text(292,y,GOLD,1,">"); }
  }
  int i=studio.option;
  text(-1,200,DIM,1,"%s",hints[i]);
  text(-1,216,WHITE,1,"%s    X %s    B GRID",
    i<SONG_SEED ? "LEFT RIGHT CHANGE" : i==SONG_SEED ? "LEFT RIGHT PICK   A TRY" :
    i==SONG_HELP ? "A GUIDE" : "A CHOOSE",studio.listening ? "STOP" : "PLAY");
}
static void music_help(void) {
  panel(6,40,308,193);
  text(-1,50,GOLD,1,"FOUR SONGS ON YOUR ISLAND");
  text(17,70,WHITE,1,"THE BLOCK UNDER THE BOX CHOOSES ITS SONG.");
  text(17,83,TEAL,1,"PLANK   GLASS   BRICK   OR HOME FOR ALL OTHERS");
  text(17,99,DIM,1,"BOXES ON THE SAME BASE SHARE EVERY SAVED EDIT.");
  text(17,112,DIM,1,"YOUR CREW CAN PLAY AND EDIT THEM TOO.");
  text(17,131,WHITE,1,"L2 IN THE WORLD TO LISTEN OR STOP THE BOX.");
  text(17,144,WHITE,1,"A RECEIVER ABOVE IT LETS LIGHT START THE LOOP.");
  text(17,161,DIM,1,"SELECT ADDS PAGE 2 OR SWITCHES PAGES.");
  text(17,174,DIM,1,"A AGAIN ON A NOTE REMOVES IT. L2 UNDO.");
  text(17,187,DIM,1,"EMPTY THE GRID AND SAVE FOR THE ORIGINAL MUSIC.");
  text(-1,211,GOLD,1,"B TOOLS");
}

// Keep the solid instrument inside its block. Small flecks rise above
// the open lid in world space. The same depth buffer tests their edges
// against roofs, players, terrain, beams and anything placed in front.
static void music_pose(D now) {
  houseBeat.live=false;
  int k=activeBox;
  if(page!=PLAY || training || sky.active || !valid_cell(k) || world[k]!=MUSIC_ON ||
     riding(me) || aloft(me) || challenging(me)) return;
  const Song *a=s.songs+box_song(k);
  int beat=SDL_AtomicGet(&boxBeat)-1;
  float t=(s.tick%14400+poseFraction-1)/30.f;
  float fraction=t*(100.f/30.f);
  if(a->pages) {
    static int last=-1,cell=-1;
    static D stamp;
    if(audio && beat>=0 && beat<a->pages*16) {
      if(cell!=k || last!=beat) { stamp=now;cell=k;last=beat; }
      fraction=beat+limit((now-stamp)*22.05f/pulse_samples(a,beat),0,.999f);
    } else {
      float clock=t*22050;
      float pair=pulse_pair(a),split=pulse_samples(a,0);
      float sub=fmodf(clock,pair);
      fraction=2*fl(clock/pair)+(sub<split ? sub/split : 1+(sub-split)/(pair-split));
    }
  }
  houseBeat.step=fraction;
  if(!a->pages) return;
  houseBeat.live=true;
  houseBeat.cell=k;
  houseBeat.center=v(k%W+.5f,k/(W*W)+.74f,k/W%W+.5f);
  houseBeat.sway=sinf(fraction*(PI*.5f));
  houseBeat.pulse=.5f+.5f*cosf(fraction*PI);
}
static void box_performance(Lens l) {
  int k=activeBox;
  if(!valid_cell(k) || world[k]!=MUSIC_ON || riding(me) || aloft(me) || challenging(me)) return;
  int x=k%W,y=k/(W*W),z=k/W%W;
  V q=v(x+.5f,y+1.f,z+.5f);
  V diff=add(q,mul(l.eye,-1));
  float ahead=dot(l.forward,diff);
  if(ahead<.08f || fabsf(dot(l.right,diff))>view_span(ahead)+.9f) return;
  const Song *a=s.songs+box_song(k);
  bool cover=solid(at(x,y+1,z));
  float fraction=houseBeat.step;
  int cursor=fl(fraction);
  float phase=fraction-cursor;
  float turn=(fmodf(fraction,8.f))*PI*.25f;
  if(!cover && l.eye.y>q.y+.015f) {
    // A dark record, rotating grooves and fixed needle.
    int oldStep=actorStep;
    actorStep=hd ? 1 : 2;
    Joint base=upright(q,0);
    cube(l,base,0,.014f,0,.84f,.026f,.84f,0x6f342e);
    for(int j=0;j<2;j++) {
      Joint deck=upright(q,PI*.25f*j);
      cube(l,deck,0,.034f,0,.61f,.021f,.61f,0x15273c);
    }
    Joint record=upright(q,turn);
    cube(l,record,0,.052f,0,.272f,.016f,.272f,0xd88d37);
    cube(l,record,0,.066f,0,.124f,.019f,.124f,TEAL);
    for(int j=0;j<4;j++) {
      Joint head=upright(q,turn+PI*.5f*j);
      int idx=a->pages ? (cursor+16*a->pages)%(16*a->pages) : 0;
      bool struckNote=!a->pages || pitch_at(a,j,idx);
      cube(l,head,0,.049f,.273f,.135f,.01f,.022f,struckNote ? partColor[j] : 0x385269);
      float height=struckNote ? .033f+.028f*(1-phase) : .02f;
      cube(l,base,-.22f+j*.143f,.025f+height*.5f,-.396f,.106f,height,.05f,struckNote ? partColor[j] : 0x49384a);
    }
    cube(l,base,.366f,.052f,.343f,.077f,.076f,.077f,0xffbe61);
    Joint needle=upright(q,.5f);
    needle.pos=local_point(base,.366f,.09f,.343f);
    cube(l,needle,0,0,-.183f,.04f,.035f,.393f,0xf4d27b);
    actorStep=oldStep;
  }
  for(int offset=0;offset<3;offset++) {
    int i=cursor-offset;
    if(i<0 && !a->pages) continue;
    int lane=(i+32)%4,amp=3;
    if(a->pages) {
      int step=(i+16*a->pages)%(16*a->pages);
      amp=0;
      for(int j=0;j<PARTS && !amp;j++) {
        lane=(step+j)%PARTS;
        amp=pitch_at(a,lane,step);
      }
      if(!amp) continue;
    }
    float rise=(phase+offset)/3.f;
    float arc=turn+.29f*offset;
    V p=add(q,v(.30f*sinf(arc),.12f+rise*(.55f+.037f*amp),.30f*cosf(arc)));
    if(cover) {
      if(!receiver(at(x,y+1,z))) continue;
      p.y+=1;
    }
    if(solid(get(p))) continue;
    D ink=partColor[lane];
    float size=.023f*(1-rise*.74f);
    trail_glint(l,p,size*2.5f,ink,114);
    Joint note=bank((Joint){p,l.right,l.up,l.forward},-.12f+.26f*sinf(arc+rise*3.f));
    cube(l,note,0,0,0,2.2f*size,1.6f*size,size,ink);
    cube(l,note,.86f*size,1.42f*size,0,.72f*size,3.65f*size,size,ink);
    cube(l,note,1.7f*size,2.86f*size,0,1.72f*size,.8f*size,size,ink);
  }
}
static void record_case(int step,D now) {
  text(16,43,TEAL,1,"MY RECORDS");
  text(137,43,DIM,1,"DEVICE ONLY   ALL ISLANDS");
  if(!collection.readable) {
    panel(13,74,294,94);
    text(-1,90,GOLD,1,"RECORD CASE UNAVAILABLE");
    text(-1,113,WHITE,1,"CHECK STORAGE OR GAME VERSION");
    text(-1,139,TEAL,1,"B RETURN TO TOOLS");
    return;
  }
  for(int i=0;i<RECORD_SLOTS;i++) {
    const Pressing *r=collection.book.file.item+i;
    const Song *a=&r->tune;
    bool lit=i==collection.row;
    int y=56+17*i;
    box(11,y,298,16,lit ? 0x294961 : i%2 ? 0x112136 : 0x172d44);
    if(lit) box(11,y,3,16,GOLD);
    text(19,y+5,lit ? GOLD : DIM,1,"%02d",i+1);
    if(!a->pages) { text(42,y+5,DIM,1,"EMPTY");continue; }
    text(42,y+5,lit ? GOLD : WHITE,1,"%s",*r->name ? r->name : "UNTITLED");
    text(145,y+5,TEAL,1,"%3d BPM",songTempo[a->speed]);
    for(int j=0;j<16*a->pages;j++) {
      int x=202+3*j+j/8*2;
      if(lit && j==step) box(x,y+1,2,14,WHITE);
      else for(int b=0;b<PARTS;b++) box(x,y+2+3*b,2,2,pitch_at(a,b,j) ? partColor[b] : 0x3a4f64);
    }
  }
  if(studio.tip[0] && now-studio.fade<2700) text(-1,197,GOLD,1,"%s",studio.tip);
  else if(collection.book.recovered) text(-1,197,GOLD,1,"RECOVERED LAST GOOD RECORD CASE");
  else text(-1,197,WHITE,1,"Y STORE DRAFT     SELECT REMOVE RECORD");
  text(-1,216,TEAL,1,"A LOAD INTO EDITOR   X %s    B BACK",studio.listening ? "STOP" : "LISTEN");
  if(studio.mode==PIANO_CASE) return;
  dim(162);panel(15,74,290,94);
  text(-1,86,GOLD,2,"%s RECORD?",studio.mode==PIANO_PRESS ? "REPLACE" : "REMOVE");
  text(-1,111,WHITE,1,"%02d   %s",collection.row+1,*sleeve()->name ? sleeve()->name : "UNTITLED");
  text(-1,128,DIM,1,"THE ISLAND SONG WILL STAY AS IT IS");
  text(-1,148,TEAL,1,studio.mode==PIANO_PRESS ? "A NAME NEW RECORD   B BACK" : "A REMOVE   B BACK");
}
static void music_panel(D tick) {
  int lead=studio_step(tick);
  record_header(tick,lead);
  if(studio.mode>=PIANO_CASE) { record_case(lead,tick);return; }
  switch(studio.mode) {
    case PIANO_GRID:music_grid(lead,tick);return;
    case PIANO_TOOLS:music_tools();return;
    case PIANO_HELP:music_help();return;
  }
  music_grid(lead,tick);
  dim(153);
  panel(16,72,288,95);
  if(studio.mode==PIANO_EXIT) {
    text(-1,88,GOLD,2,"LEAVE SONG?");
    text(-1,116,WHITE,1,"A SAVE AND CLOSE    X DISCARD CHANGES");
    text(-1,143,TEAL,1,"B KEEP EDITING");
  } else if(studio.mode==PIANO_REPLACE) {
    text(-1,88,GOLD,2,"%s",studio.option==CLEAR_PART ? "CLEAR PART?" :
         studio.option==TRIM_PART ? "REMOVE PAGE 2?" :
         studio.option==DOUBLE_PART ? "COPY OVER PAGE?" : "REPLACE SONG?");
    char label[32];tool_label(label,studio.option);
    text(-1,113,TEAL,1,"%s",label);
    text(-1,130,WHITE,1,"A APPLY   B RETURN");
    text(-1,147,DIM,1,"YOU CAN UNDO THIS WITH L2");
  } else if(studio.mode==PIANO_CONFLICT) {
    text(-1,88,GOLD,2,"SONG CHANGED");
    int count;
    reconcile_score(true,&count);
    if(count) {
      text(-1,111,WHITE,1,"COMBINE EDITS   %d OVERLAP%s",count,count==1 ? "" : "S");
      text(-1,125,TEAL,1,"A FAVOR MINE    Y FAVOR THEIRS");
    } else {
      text(-1,111,WHITE,1,"A CREW MEMBER SAVED OTHER EDITS");
      text(-1,125,TEAL,1,"A COMBINE AND REVIEW");
    }
    text(-1,145,WHITE,1,"X LOAD THEIRS   B KEEP MY DRAFT");
  } else {
    text(-1,90,GOLD,2,"SAVING SONG");
    text(-1,124,WHITE,1,"WAITING FOR THE HOST");
  }
}
