#pragma once
// The fire's strength, the wave, and where the fire is from here.
static void flame_mark(int x,int y,D rim) {
  box(x-6,y-7,13,14,INK);box(x-5,y-6,11,12,rim);box(x-4,y-5,9,10,INK);
  box(x-2,y,5,4,0xf2641f);box(x-1,y-3,3,6,0xffa032);box(x,y-1,1,4,0xfff3b4);
}
static void fire_marker(Player *cam) {
  if(!raid_lit() || !cam) return;
  Lens l=lens(cam);
  V d=add(add(fire_spot(),v(0,1.4f,0)),mul(l.eye,-1));
  float z=dot(l.forward,d),x=dot(l.right,d),far=sqrtf(dot(d,d));
  if(far<5 || far>90) return;
  bool ahead=z>.3f && fabsf(x)<z*1.45f;
  int px=ahead ? (int)limit(160+focal*x/z,14,305) : x<0 ? 14 : 305;
  flame_mark(px,ahead ? 42 : 112,s.raid.flash>3 ? PINK : 0x6e5440);
  text(px-(far<9.5f ? 6 : 9),ahead ? 51 : 121,s.raid.flash>3 ? PINK : WHITE,1,"%dM",(int)(far+.5f));
}
static bool raid_hud(Player *p) {
  const Raid *r=&s.raid;
  if(!r->phase || aloft(p-s.p) || s.loss) return false;
  if(r->phase==RAID_SET) {
    int sec=(int)(dusk_wait()/30);
    plate(220,4,95,25,0xffa032);
    text(225,8,WHITE,1,"RAID AT DUSK");
    text(225,18,GOLD,1,"%d:%02d",sec/60,sec%60);
    text(253,18,DIM,1,"%s",raidSides[r->side]+4);
    return true;
  }
  if(r->phase==RAID_MEND) {
    int n=wrecks(&s);
    if(!n) return false;
    plate(238,4,77,14,TEAL);
    text(243,8,WHITE,1,"MENDING %2d",n);
    return true;
  }
  int waves=raid_waves(r->held),foes=raiders_up()+r->left;
  D accent=r->flash>3 ? WHITE : 3*r->fire<r->full ? 0xff8863 : 0xffa032;
  plate(220,4,95,25,accent);
  if(r->lull) text(225,8,GOLD,1,"WAVE %d IN %dS",r->wave+1,r->lull/30+1);
  else {
    text(225,8,WHITE,1,"WAVE %d/%d",r->wave,waves);
    box(291,8,7,6,PINK);box(292,10,2,2,INK);box(295,10,2,2,INK);box(292,14,5,1,PINK);
    text(301,8,WHITE,1,"%2d",foes);
  }
  box(226,20,3,5,0xf2641f);box(227,18,2,6,0xffa032);box(227,22,1,2,0xfff3b4);
  box(233,19,77,6,0x46314e);
  box(233,19,(77*r->fire+r->full-1)/max(1,r->full),6,accent);
  return true;
}
static const char *fire_prompt(Player *p,int a) {
  const Raid *r=&s.raid;
  if(a==WATCHFIRE_LIT) return r->phase==RAID_SET ? "LIT   L2 PUT IT OUT" : r->fire>=r->full ? "DEFEND THE FIRE" : p->inv[BOARD] ? "L2 FEED THE FIRE   1 PLANK" : "NEED PLANKS TO FEED IT";
  return !raid_rules() ? "WATCHFIRE" : r->phase==RAID_MEND ? "THE BASE IS MENDING" : r->phase ? "ANOTHER FIRE IS LIT" : "L2 CALL A RAID AT DUSK   4 PLANKS";
}
