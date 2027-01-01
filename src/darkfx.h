#pragma once
// Each creature sounds different before it strikes, so a warning still
// reaches a player who is looking the other way.
static void dark_feedback(bool playing) {
  static U phases[M],clangs[M],lives[GLOBS];
  for(int i=0;i<M;i++) {
    int phase=s.wild.phase[i],clang=s.wild.clang[i],b=s.wild.breed[i];
    float near=playing && b && s.crit[i].hp>0 ? limit(1-dist(s.crit[i].pos,self()->pos)/14,0,1) : 0;
    if(near>0 && phase!=phases[i]) {
      if(phase==FOE_WARN) {
        cue(b==BURROWER ? FXSoil : b==SPITTER ? FXWater : FXCreak,.95f*near,b>=BRUTE ? .62f : .8f,0);
        cue(b==BURROWER ? FXDig : b==SPITTER ? FXRustle : FXHard,.7f*near,b>=BRUTE ? .6f : 1.1f,190);
      } else if(phase==FOE_HIT) {
        cue(b==BRUTE ? FXRockfall : FXDig,near,b==BRUTE ? .7f : b==RAMMER ? .6f : 1.2f,0);
        cue(FXThud,near,.66f,30);
      }
    }
    if(near>0 && clang>clangs[i]) { cue(FXSetStone,.8f*near,1.5f,0);cue(FXChink,.6f*near,.72f,25); }
    phases[i]=phase;clangs[i]=clang;
  }
  for(int j=0;j<GLOBS;j++) {
    Glob *g=s.wild.glob+j;
    float near=playing ? limit(1-dist(g->pos,self()->pos)/14,0,1) : 0;
    if(near>0 && g->life>lives[j]) cue(FXShatter,.35f*near,.6f,0);
    if(near>0 && !g->life && lives[j]) {
      cue(FXWater,.7f*near,1.3f,0);
      for(int k=0;k<9;k++) motes[emitted++%LEN(motes)]=(Mote){g->pos,v(cosf(k*2.4f)*.05f,.05f+.01f*(k%4),sinf(k*2.4f)*.05f),s.tick,k%2 ? 0xc8ff6a : 0x7cc43a,true};
    }
    lives[j]=g->life;
  }
}
