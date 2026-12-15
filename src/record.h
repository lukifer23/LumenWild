#pragma once
// Test executable only. Sample the rendered framebuffer against the audio
// cursor without writing to storage on either the render or mixer thread.
static SDL_atomic_t progress;
static bool drill_run;
static U *movie;
static int frame_count;
enum { RATE = 15, DURATION = LW_CLIP_SECONDS, FRAME_BYTES = SW*SH*2 };
static void capture_view(void) {
  if (!audio || !movie)
    return;
  SDL_LockAudioDevice(audio);
#ifdef LW_RECORD_COPY
  if(page==CREATE) capture=true;
#endif
  if (page == PLAY)
    capture = true;
  int frames = recorded * RATE / 22050;
  SDL_UnlockAudioDevice(audio);
  while (frame_count < frames && frame_count < RATE*DURATION) {
    uint16_t *next_pixel = (uint16_t *)(movie+FRAME_BYTES*frame_count++);
    for (int y=0;y<SH;y++)
      for (int x=0;x<SW;x++) {
        D c = pixels[y][x];
        *next_pixel++ = ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 31);
      }
  }
}
static void write_clip(const char *directory) {
  if (!movie)
    return;
  char path[768];
  snprintf(path,sizeof path,"%s/view.raw",directory);
  FILE *f = fopen(path,"wb");
  assert(f && fwrite(movie,FRAME_BYTES,frame_count,f)==(size_t)frame_count);
  assert(!fclose(f));
  free(movie);
  movie = NULL;
  snprintf(path,sizeof path,"%s/mix.raw",directory);
  f = fopen(path,"wb");
  int n = min(recorded,frame_count*22050/RATE);
  assert(f && fwrite(recording,sizeof(int16_t),n,f)==(size_t)n);
  assert(!fclose(f));
}
static void check_edit(void) {
  int stage = SDL_AtomicGet(&progress);
  if (page != PLAY || !nc || stage >= 3)
    return;
  if (drill_run) {
    int x=(int[]){78,79,77}[stage];
    printf("LIVE drill tick %u copper %d expected x %d\n",s.tick,self()->inv[COPPER],x);
    assert(nc==1 && !at(x,7,46) && self()->inv[COPPER]==stage+1);
    SDL_AtomicSet(&progress,stage+1);
    return;
  }
  int expected[] = {10,11,10};
  int cell = idx(64,18,69);
  assert(nc == (stage == 0 ? 6 : 1));
  assert(world[cell] == (stage == 1 ? AIR : BOARD));
  assert(self()->inv[BOARD] == expected[stage]);
  printf("LIVE %s tick %u, center %s, planks %d\n",
         (const char *[]){"build","mine","rebuild"}[stage],
         s.tick,names[world[cell]],self()->inv[BOARD]);
  SDL_AtomicSet(&progress,stage+1);
}
