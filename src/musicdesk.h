#pragma once
// The local edit buffer is separate from the shared score until Start.
enum { PIANO_GRID, PIANO_TOOLS, PIANO_EXIT, PIANO_REPLACE, PIANO_HELP, PIANO_CONFLICT, PIANO_SENDING,
       PIANO_CASE, PIANO_PRESS, PIANO_ERASE };
enum { TEMPO_TOOL, KEY_TOOL, SWING_TOOL, SONG_SEED, DOUBLE_PART, CLEAR_PART,
       TRIM_PART, RESET_SONG, SONG_CASE, SONG_HELP, MUSIC_TOOLS };
typedef struct {
  int k,slot,lane,step,pitch,mode,option,pattern;
  int past,future;
  Song draft,original,history[32];
  bool listening;
  D replay,time,review;
  char tip[44];
  D fade;
} MusicDesk;
static MusicDesk studio;
static const char *const recordLabels[SONGS]={"HOME","PLANK","GLASS","BRICK"};
