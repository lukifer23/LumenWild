#pragma once
// Floor types are deliberately exact. A plain site keeps the home
// track, and replacing just its foundation can switch songs.
static int box_song(int k) {
  int base=k<W*W ? AIR : world[k-W*W];
  return base==BOARD ? PLANK_SONG : base==GLASS ? GLASS_SONG :
         base==BRICK ? BRICK_SONG : HOME_SONG;
}
static bool at_box(Player *p,int k) {
  int i=p-s.p;
  return valid_cell(k) && (world[k]==MUSIC_BOX || world[k]==MUSIC_ON) &&
         !aloft(i) && !riding(i) && !s.far.sailing[i] && !s.far.time[i] &&
         !s.anglers[i].timer && p->hp>0 && !s.loss;
}
static bool can_compose(Player *p,Hit h) {
  return at_box(p,h.k) && !training && !challenging(p-s.p) && !design_obscured(p,h) &&
         guide_aim(p)<0;
}
static bool valid_score(Cmd c) {
  return (unsigned)c.item<SONGS && c.surface<(D)SZ && c.song.revision<UINT32_MAX &&
         song_contents(&c.song);
}
static void inscribe(Player *p,Cmd c) {
  if(!valid_score(c)) { msg(p,"CHECK THE SCORE");return; }
  int k=(int)c.surface;
  Hit h=aim(p);
  if(!can_compose(p,h) || h.k!=k || box_song(k)!=c.item) {
    msg(p,"BOX MOVED   SCORE NOT SAVED");return;
  }
  Song *slot=&s.songs[c.item];
  if(slot->revision!=c.song.revision) {
    msg(p,"SONG CHANGED   OPEN THE BOX AGAIN");return;
  }
  *slot=c.song;
  slot->revision++;
  milestone=true;
  msg(p,!slot->pages ? "ORIGINAL MUSIC RESTORED" :
        world[k]==MUSIC_ON ? "SONG SAVED   LISTEN NEARBY" :
        light_control(k) ? "SONG SAVED   LIGHT THE RECEIVER" : "SONG SAVED   L2 PLAY THE BOX");
}
