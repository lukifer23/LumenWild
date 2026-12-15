#pragma once
// Flat arena for repeatable terrain, contact and mixer tests.
static void face_animal(Player *p,int i) {
  V d=add(add(s.crit[i].pos,v(0,.65f,0)),mul(eyes(p),-1));
  p->yaw=atan2f(d.x,-d.z); p->pitch=atan2f(d.y,hypotf(d.x,d.z));
}
static void pasture_field(void) {
  for(int z=64;z<99;z++) for(int x=40;x<75;x++)
    for(int y=30;y<H;y++) put(x,y,z,y==32 ? GRASS : AIR);
  Player *p=self();
  p->pos=v(57.5f,33,81.25f);
  p->ground=1;p->fly=0;
  s.crit[0].pos=v(57.5f,33,79.5f);
  s.crit[0].a=PI;
  face_animal(p,0);
  refresh_sky();
  assert(paw_focus(p)==0 && valid(&s) && !blocked(p->pos));
}
