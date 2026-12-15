#pragma once
// Clamp respawns to the centre of a real dry tile. A roof at the build
// ceiling is not a legal spawn. Try other columns before giving up.
static bool settle_mob(Mob *m,int x,int z) {
  if ((unsigned)x>=(unsigned)W || (unsigned)z>=(unsigned)W) return false;
  V q=v(x+.5f,top(x,z)+.001f,z+.5f);
  if (get(q)!=AIR || mob_blocked(m,q) || hearth_shelter(q)) return false;
  if (m->kind==1 && !natural_floor(paw_floor(paw_under(q)))) return false;
  m->pos=q;
  return true;
}
static bool relocate(Mob *m,int x,int z) {
  for (int n=0;n<24;n++) {
    D r=noise(x,z,s.seed+n);
    if (settle_mob(m,n ? 2+(int)(r%124) : x,n ? 2+(int)((r>>8)%124) : z)) return true;
  }
  return false;
}
// At generation time the original terrain heights are still available.
// Search outwards from each grazing ground, below high cedar crowns.
// Keep an open route to the first player's path. None of this consumes
// the simulation RNG, moves a saved animal or modifies the landscape.
static bool meadow_start(Mob *m) {
  V from=m->pos;
  int a=fl(from.x),b=fl(from.z);
  for(int d=0;d<=8;d++) for(int dz=d;dz>=-d;dz--)
    for(int dx=-d;dx<=d;dx++) {
      if (max(abs(dx),abs(dz))!=d) continue;
      int x=a+dx,z=b+dz;
      if (!inside(x,0,z)) continue;
      int y=ground[x+z*W];
      V q=v(x+.5f,y,z+.5f);
      if (dist(s.p[0].pos,q)>17 || hearth_shelter(q) || get(q)!=AIR ||
          !natural_floor(at(x,y-1,z)) || !paw_free(m,q)) continue;
      m->pos=q;
      if (paw_route(m,LEADING,s.p[0].pos,false)) return true;
    }
  m->pos=from;
  return false;
}
// Resolve seed-dependent overlaps after all fixed characters have homes.
// A lake bed is solid, but its first open voxel can be underwater.
static void settle_wildlife(void) {
  for (int i=0;i<M;i++) {
    Mob *m=&s.crit[i];
    if (m->kind>2 || fern(i)) continue;
    if (i<3 && m->kind==1 && meadow_start(m)) continue;
    if (get(m->pos)!=SEA && !mob_blocked(m,m->pos)) continue;
    if (!relocate(m,fl(m->pos.x),fl(m->pos.z))) { m->hp=0; m->wait=60; }
  }
}
static int wisp_beat(int i) { return (s.tick+i*17)%54; }
static bool wisp_flare(int i) {
  int beat=wisp_beat(i);
  // If the recovery ends by contact, give the full warning even
  // when a hit has just interrupted this wisp's approach.
  return !guardian_id(i) && beat>=40 && s.crit[i].wait<=54-beat;
}
static bool can_reach(Mob *m,Player *p) {
  V from=add(m->pos,v(0,.62f,0)),to=add(p->pos,v(0,.8f,0));
  V delta=add(to,mul(from,-1));
  return trace(from,delta,1,BODY_RAY).k<0;
}
static void haunt(Mob *m,int i,Player *p,float d) {
  int beat=wisp_beat(i);
  if (d<1.27f && beat==0 && !m->wait && wisp_lane(i,p)) {
    if (!nearby(p,LAMP)) {
      if(turn_wisp(p,i)) return;
      damage(p,s.far.rules&TOUGH_NIGHTS ? 3 : 2,WISP);
    }
    m->wait=32;
  }
  // Amber wisps accelerate after a pause. Violet wisps weave, then
  // approach directly. All have a bright warning before contact.
  float speed=i%2 ? .068f : beat<12 ? .027f : .084f;
  float heading=m->a;
  if (m->wait>19 && d<3) heading+=PI;
  else if (d<1.05f) speed=0;
  else if (d>3 && i%2) heading+=.43f*sinf(.09f*s.tick+i);
  if (wisp_flare(i) && d<2.5f) speed*=.4f;
  V q=m->pos;
  // Resolve each component independently. A blocked side cannot
  // suppress vertical motion, or slide diagonally through a corner.
  float dy=limit(p->pos.y+.12f-q.y,-.08f,.08f);
  V up=add(q,v(0,dy,0));
  if(!mob_blocked(m,up) && get(up)!=SEA && !hearth_shelter(up)) q=up;
  V a=add(q,v(sinf(heading)*speed,0,0));
  if(!mob_blocked(m,a) && get(a)!=SEA && !hearth_shelter(a)) q=a;
  V b=add(q,v(0,0,-cosf(heading)*speed));
  if(!mob_blocked(m,b) && get(b)!=SEA && !hearth_shelter(b)) q=b;
  if (d>1.5f && q.x==m->pos.x && q.z==m->pos.z && speed>0) {
    V rise=add(m->pos,v(0,.09f,0));
    if (rise.y<p->pos.y+2 && get(rise)!=SEA && !mob_blocked(m,rise) && !hearth_shelter(rise)) q=rise;
  }
  m->pos=q;
}
