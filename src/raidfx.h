#pragma once
// Horns, traps and breaking walls, heard from where they happen.
static void raid_feedback(bool playing) {
  static D last;
  static U phase,wave,held,fire,lull,chew[M],life[SHOTS],stun[M];
  const Raid *r=&s.raid;
  if(!r->built || s.tick==last) return;
  last=s.tick;
  V o=self()->pos;
  #define HEAR(q) limit(1.1f-dist(q,o)/22,0,1)
  if(playing) {
    if(r->phase==RAID_SET && !phase) { cue(FXForge,.8f,.8f,0);cue(FXRustle,.8f,.6f,120); }
    if(r->phase==RAID_ON && phase!=RAID_ON) for(int j=0;j<3;j++) cue(FXCreak,1,.36f+.05f*j,j*240);
    if(r->phase==RAID_ON && r->lull && !lull && phase==RAID_ON) { cue(FXCreak,.9f,.42f,0);cue(FXCreak,.9f,.5f,260); }
    if(r->phase==RAID_MEND && phase==RAID_ON) {
      if(r->held>held) for(int j=0;j<4;j++) chime(CHIME_TRAIL,.8f,((float[]){1,1.25f,1.5f,2})[j],j*150);
      else { cue(FXWater,1,.6f,0);cue(FXThud,.9f,.5f,160); }
    }
    if(r->phase==RAID_ON && r->fire<fire) { float n=fmaxf(.25f,HEAR(fire_spot()));cue(FXShatter,.7f*n,.6f,0);cue(FXThud,.7f*n,.8f,20); }
    for(int j=0;j<SHOTS;j++) {
      const TrapShot *f=r->shot+j;
      if(f->life>life[j]) {
        int k=tile_cell(f->tile,W);
        V q=v(k%W+.5f,k/(W*W),k/W%W+.5f);
        float n=HEAR(q);
        if(f->kind==CRUSHER) { cue(FXCreak,.5f*n,.8f,0);cue(FXThud,n,.55f,120);cue(FXRockfall,.6f*n,.7f,140); }
        else if(f->kind==SPIKES) cue(FXChink,.75f*n,1.3f,0);
        else { cue(FXTurn,.6f*n,1.6f,0);cue(FXChip,.5f*n,1.4f,130); }
      }
    }
    if(r->phase==RAID_ON) for(int i=0;i<M;i++) {
      Mob *m=s.crit+i;
      if(!raider(m)) continue;
      float n=HEAR(m->pos);
      bool open=s.wild.breed[i]==RAMMER && s.wild.phase[i]==FOE_OPEN;
      if(open && !stun[i]) { cue(FXRockfall,n,.55f,0);cue(FXThud,n,.45f,10); }
      if(r->chew[i]>chew[i] && r->chew[i]/14!=chew[i]/14 && n>0) {
        cue(FXHard,.6f*n,.75f,0);
        V q=add(m->pos,v(.5f*sinf(m->a),.7f,-.5f*cosf(m->a)));
        for(int j=0;j<5;j++) motes[emitted++%LEN(motes)]=(Mote){q,v(.05f*cosf(j*2.4f+s.tick),.05f+.012f*j,.05f*sinf(j*2.4f+s.tick)),s.tick,j&1 ? 0xc9b59a : 0x8a7a68,false};
      }
    }
  }
  #undef HEAR
  for(int i=0;i<M;i++) { chew[i]=r->chew[i];stun[i]=s.wild.breed[i]==RAMMER && s.wild.phase[i]==FOE_OPEN; }
  for(int j=0;j<SHOTS;j++) life[j]=r->shot[j].life;
  phase=r->phase;wave=r->wave;held=r->held;fire=r->fire;lull=r->lull>0;
  (void)wave;
}
