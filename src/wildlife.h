#pragma once
// Clamp respawns to the centre of a real dry tile. A roof at the build
// ceiling is not a legal spawn. Try other columns before giving up.
static bool settle_mob(Mob *m,int x,int z) {
  if ((unsigned)x>=(unsigned)W || (unsigned)z>=(unsigned)W) return false;
  V q=v(x+.5f,top(x,z)+.001f,z+.5f);
  if (get(q)!=AIR || mob_blocked(m,q) || hearth_shelter(q)) return false;
  if (m->kind==1 && !natural_floor(paw_floor(paw_under(q)))) return false;
  // Never let a wisp materialize in striking range, even if a second
  // explorer stands directly on the requested column.
  if (m->kind==2) for(int j=0;j<N;j++) if(present_player(j) && dist(q,s.p[j].pos)<5) return false;
  m->pos=q;
  return true;
}
static int island_origin(int axis) { return W>HOME_SIDE && axis>=HOME_SIDE ? HOME_SIDE : 0; }
static bool relocate(Mob *m,int x,int z) {
  if(settle_mob(m,x,z)) return true;
  // Each shore occupies one HOME_SIDE square. Try this island first,
  // then the whole archipelago if every local candidate was unsuitable.
  int ox=island_origin(x),oz=island_origin(z);
  int attempts=W==HOME_SIDE ? 24 : 32;
  for (int n=1;n<attempts;n++) {
    D r=noise(x,z,s.seed+n);
    int span=(n<24 ? HOME_SIDE : W)-4;
    if(settle_mob(m,(n<24 ? ox : 0)+2+(int)(r%span),
                    (n<24 ? oz : 0)+2+(int)((r>>8)%span))) return true;
  }
  return false;
}
static void return_wild(Mob *m) {
  // Two draws as on the original island. Keep the caller's RNG
  // sequence even if a column requires further deterministic probes.
  int x=island_origin(fl(m->pos.x))+5+rnd()%(HOME_SIDE-11);
  int z=island_origin(fl(m->pos.z))+5+rnd()%(HOME_SIDE-11);
  if (relocate(m,x,z)) { m->hp=3;m->wait=m->kind==2 ? 16 : 0; }
  else m->wait=60;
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
  if (s.wild.breed[i]) return s.crit[i].hp>0 && strike_left(i)<=14;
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
static bool wisp_clear(Mob *m,V q) {
  return get(q)!=SEA && !hearth_shelter(q) && !mob_blocked(m,q);
}
// Look only along the face we actually touched. Re-evaluate next tick,
// so closing a door or putting a block in a gap needs no path reset.
// A probe suggests a direction. Every real move still fits the entire
// wisp body, including against travelers and other creatures.
static bool skirt_wall(Mob *m,V q,V goal,bool across,float delta,float speed,V *out) {
  int sign=delta<0 ? -1 : 1;
  float along=across ? q.x : q.z,side=across ? q.z : q.x;
  float toward=(across ? goal.x : goal.z)-along;
  if (toward*sign<.9f || fabsf(delta)<.0001f) return false;
  V step=across ? v(sign,0,0) : v(0,0,sign);
  V edge=across ? v(0,0,1) : v(1,0,0);
  Body shape=body(m);
  V touch=add(q,mul(step,fabsf(delta)));
  if (!terrain_overlap(touch,shape)) return false;
  V row=add(q,mul(step,(fl(along)+.5f-along)*sign+1));
  // A one-block lip used to defeat the vertical correction when a
  // violet wisp could still weave sideways. Rise off the old height.
  V lift=add(m->pos,v(0,.09f,0));
  if (lift.y<goal.y+2 && !terrain_overlap(add(row,v(0,1.01f,0)),shape)
      && wisp_clear(m,lift)) {
    V over=add(lift,mul(step,speed));
    *out=wisp_clear(m,over) ? over : lift;
    return true;
  }
  float best=100;
  for(int dir=-1;dir<=1;dir+=2) {
    V slide=add(q,mul(edge,dir*speed));
    if(!wisp_clear(m,slide)) continue;
    for(int k=0;k<=4;k++) {
      float offset=fl(side)+.5f+dir*k-side;
      if (dir*offset<=0) continue;
      V approach=add(q,mul(edge,offset));
      if (terrain_overlap(approach,shape) || get(approach)==SEA || hearth_shelter(approach)) break;
      V gap=add(row,mul(edge,offset));
      if (!wisp_clear(m,gap)) continue;
      // Inside a narrow passage, the way back may be a fraction
      // nearer. Favor a way out on the target's side if both fit.
      float cost=.55f*fabsf(offset)+dist(gap,goal);
      if(cost<best) { best=cost;*out=slide; }
      break;
    }
  }
  return best<100;
}
static void drift_wisp(Mob *m,int i,V target,float d) {
  int beat=wisp_beat(i);
  // Ember wisps accelerate after a pause. Violet wisps weave, then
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
  float dy=limit(target.y+.12f-q.y,-.08f,.08f);
  V up=add(q,v(0,dy,0));
  if(wisp_clear(m,up)) q=up;
  V start=q;
  float dx=sinf(heading)*speed,dz=-cosf(heading)*speed;
  V a=add(q,v(dx,0,0));
  bool moveX=wisp_clear(m,a);
  if(moveX) q=a;
  V b=add(q,v(0,0,dz));
  bool moveZ=wisp_clear(m,b);
  if(moveZ) q=b;
  if ((!moveX || !moveZ) && d<14 && d>1.45f && m->wait<=19 && speed>0 &&
      ((!moveX && skirt_wall(m,start,target,true,dx,speed,&q)) ||
       (!moveZ && skirt_wall(m,start,target,false,dz,speed,&q)))) {
    m->pos=q;
    return;
  }
  if (d>1.5f && q.x==m->pos.x && q.z==m->pos.z && speed>0) {
    V rise=add(m->pos,v(0,.09f,0));
    if (rise.y<target.y+2 && get(rise)!=SEA && !mob_blocked(m,rise) && !hearth_shelter(rise)) q=rise;
  }
  m->pos=q;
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
  drift_wisp(m,i,p->pos,d);
}
