// Render every bar through the game's mixer with all effect voices silent.
#define main lumenwild_entry
#include "main.c"
#undef main
int main(int argc, char **argv) {
  FILE *file = argc == 2 ? fopen(argv[1],"wb") : NULL;
  assert(argc == 1 || file);
  tune();
  int16_t samples[EIGHTH];
  D checksums[2][2] = {{0}};
  for (int night=0;night<=1;night++) {
    scoreLevel = 7;
    afterDark = night;
    for (int beat=0;beat<512;beat++) {
      mix_audio(NULL,(Uint8 *)samples,sizeof samples);
      int peak = 0;
      for (int i=0;i<EIGHTH;i++)
        peak = max(peak,abs(samples[i]));
      assert(peak > 600 && peak < 32767);
      checksums[night][beat/256] ^= digest((U *)samples,sizeof samples);
      if (file)
        assert(fwrite(samples,1,sizeof samples,file)==sizeof samples);
    }
  }
  for (int i=0;i<2;i++) {
    assert(checksums[0][i]!=checksums[1][i]);
    assert(checksums[i][0]!=checksums[i][1]);
  }
  D tracks[REGIONS]={0};
  for (region=0;region<REGIONS;region++) {
    afterDark=region==FESTIVAL;
    for (int beat=0;beat<64;beat++) {
      mix_audio(NULL,(Uint8 *)samples,sizeof samples);
      int peak=0;
      for (int i=0;i<EIGHTH;i++) peak=max(peak,abs(samples[i]));
      assert(peak>500 && peak<32767);
      tracks[region]^=digest((U *)samples,sizeof samples);
      if (file) assert(fwrite(samples,1,sizeof samples,file)==sizeof samples);
    }
    for (int j=0;j<region;j++) assert(tracks[j]!=tracks[region]);
  }
  region=ISLES;
  printf("PASS %d score arrangements, 64 beats each\n",REGIONS);
  scoreLevel = 0;
  for (int i=0;i<3;i++)
    mix_audio(NULL,(Uint8 *)samples,sizeof samples);
  for (int i=0;i<EIGHTH;i++)
    assert(samples[i]==0);
  if (file)
    assert(!fclose(file));
  puts("PASS 64 bars each of day and night music, no silent beats, mute fade");
  return 0;
}
