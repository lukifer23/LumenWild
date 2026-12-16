#pragma once
// Follow committed moves, including those made by another player.
// A loaded board starts silent even if saved in the middle of a roll.
static D heardSlide[MOON_BOARDS];
static void hush_hollows(void) {
  for(int i=0;i<MOON_BOARDS;i++) heardSlide[i]=s.hollow.game[i].revision;
}
static void floor_feedback(void) {
  if(!s.hollow.built) return;
  int room=page==PLAY || page==MOON_BOARD ? near_moon(self()->pos) : -1;
  for(int id=0;id<MOON_BOARDS;id++) {
    MoonGame b=s.hollow.game[id];
    if(b.revision==heardSlide[id]) continue;
    heardSlide[id]=b.revision;
    if(id!=room || !b.action || s.tick-b.when>6) continue;
    float pitch=(float[]){1.f,1.12246f,1.33484f}[id/3];
    if(b.action==MOON_AGAIN) {
      chime(CHIME_PETAL,.52f,pitch,0);chime(CHIME_PETAL,.62f,.75f*pitch,129);continue;
    }
    chime(CHIME_ROLL,.84f,b.action==MOON_UNDO ? .84f : 1,0);
    cue(FXLatch,.42f,b.action==MOON_UNDO ? .88f : 1.12f,325);
    if(b.petals&~b.before) chime(CHIME_PETAL,.71f,pitch,115);
    if(moon_done(moonMaps+id,b)) {
      chime(CHIME_PETAL,.78f,pitch,350);
      chime(CHIME_PETAL,.65f,pitch*1.25f,505);
      chime(CHIME_PETAL,.69f,pitch*1.5f,672);
      if(moon_stars(&s,id/3)==3) {
        chime(CHIME_WING,.83f,.99f,812);
        chime(CHIME_WING,.63f,1.12f,1040);
      }
    }
  }
}
