#pragma once
// Actor positions are feet, except the small hovering moth whose body
// sits one unit above its orbit. Touching a face is not penetration.
typedef struct { float radius,low,high; } Body;
static const Body person={.28f,0,1.74f},boardBody={.47f,-.13f,1.77f};
static const Body cartBody={.375f,0,1.84f};
static const Body guardianBody={.46f,.01f,1.73f};
static const Body perchBody={.39f,0,.96f};
static Body traveler(int id) { return riding(id) ? cartBody : s.far.sailing[id] ? boardBody : person; }
// The copy tools also measure creatures from a world that is not loaded.
// Those are treated as plain spirits. Only slots of the live world count.
static int live_breed(const Mob *m) {
  return m>=s.crit && m<s.crit+M ? s.wild.breed[m-s.crit] : 0;
}
static Body body(const Mob *m) {
  if (m->kind==MOTH) return (Body){.29f,.76f,1.24f};
  if (m->kind==1) return (Body){.40f,0,1.12f};
  if (s.hunt.area && m==s.crit+GUARDIAN) return guardianBody;
  if (m->kind==2 && live_breed(m)==RAMMER) return (Body){.44f,0,1.34f};
  if (m->kind==2) return live_breed(m)==BRUTE ? (Body){.42f,0,1.7f} : (Body){.32f,0,1.16f};
  return (Body){.32f,0,1.82f};
}
// Dawn sends the spirits away for good, unless danger nights are on.
static bool raiding(void) { return s.raid.phase==RAID_ON; }
static bool spirits_gone(void) { return s.won && !raiding() && !(s.wild.rules&DARK_NIGHTS); }
// A burrower can only be seen, hit or touched after it breaks the
// surface. It lives below the ground, so the sun does not matter.
static bool visible_mob(const Mob *m) {
  if (m->hp<=0) return false;
  if (m->kind!=2 || (s.hunt.area && m==s.crit+GUARDIAN)) return true;
  if (raiding()) return true;
  if (spirits_gone() || s.mode==1 || s.mode==2) return false;
  return live_breed(m)==BURROWER ? s.wild.phase[m-s.crit]>1 : sun()<.36f;
}
// Whether any spirit could be about. Each one is still checked itself.
static bool spirits_about(void) {
  return s.hunt.area || raiding() || (!spirits_gone() && s.mode!=1 && s.mode!=2 && (sun()<.36f || (s.wild.rules&DARK_WILDS)));
}
static bool present_player(int j) { return s.p[j].active && !down(j); }
static bool overlaps(V a,Body one,V b,Body two) {
  float r=one.radius+two.radius;
  return fabsf(a.x-b.x)<r && fabsf(a.z-b.z)<r &&
         a.y+one.high>b.y+two.low && a.y+one.low<b.y+two.high;
}
// Inclusive block bounds, exclusive far faces.
static bool in_volume(V a,Body b,int x,int y,int z,int xmax,int ymax,int zmax) {
  return a.x+b.radius>x && a.x-b.radius<xmax+1 && a.z+b.radius>z &&
         a.z-b.radius<zmax+1 && a.y+b.high>y && a.y+b.low<ymax+1;
}
static bool in_cell(V a,Body b,int x,int y,int z) {
  return in_volume(a,b,x,y,z,x,y,z);
}
// The upper face is exclusive. For non-negative coordinates this is
// ceil(edge)-1 without a floating point library call in the inner loop.
static int last_cell(float edge) {
  int n=(int)edge;
  return n-(edge==n);
}
static bool terrain_overlap(V a,Body b) {
  float left=a.x-b.radius,right=a.x+b.radius,near=a.z-b.radius,far=a.z+b.radius;
  float bottom=a.y+b.low,top=a.y+b.high;
  if (left<0 || near<0 || right>W || far>W || bottom<0 || top>H) return true;
  int x0=(int)left,x1=last_cell(right),z0=(int)near,z1=last_cell(far);
  int y1=last_cell(top);
  for(int y=(int)bottom;y<=y1;y++)
    for(int z=z0;z<=z1;z++) for(int x=x0;x<=x1;x++)
      if(solid(world[idx(x,y,z)])) return true;
  return false;
}
// Single-axis moves from a legacy overlap may separate the bodies, but
// cannot push the player further into or through the other traveller.
static bool approaching_body(V from,V q,V other,Body b) {
  if (!overlaps(q,person,other,b)) return false;
  if (!overlaps(from,person,other,b)) return true;
  return (q.x-from.x)*(from.x-other.x)<0 || (q.z-from.z)*(from.z-other.z)<0 ||
         (q.y-from.y)*(from.y+.5f*person.high-other.y-.5f*(b.low+b.high))<0;
}
#include "coves.h"
static bool warden_close(V q) {
  if (!new_land()) return false;
  V a=warden_spot(s.land.style);
  return fabsf(a.x-q.x)<1.2f && fabsf(a.z-q.z)<1.2f && fabsf(a.y-q.y)<3;
}
static const Body wardenBody={.3f,0,1.8f};
static bool actor_collision(V q,Body b,const Player *p,const Mob *m) {
  if(warden_close(q) && overlaps(q,b,warden_spot(s.land.style),wardenBody)) return true;
  if(shell_contact(q,b,NULL)) return true;
  for(int i=0;i<LODGERS;i++) if(s.guests[i].desk &&
      overlaps(q,b,perch(s.guests[i].desk),perchBody)) return true;
  if (harbors() && q.y<18 && q.y>13) {
    int i=shore_id(fl(q.x),fl(q.z));
    if (i>=0) {
      Mob *guide=s.cloud.guide+i;
      if (m!=guide && overlaps(q,b,guide->pos,body(guide))) return true;
    }
  }
  for(int j=0;j<N;j++) if (s.p+j!=p && present_player(j) &&
      overlaps(q,b,s.p[j].pos,traveler(j))) return true;
  for(int j=0;j<M;j++) {
    Mob *other=s.crit+j;
    if (other==m || fabsf(other->pos.x-q.x)>1 || fabsf(other->pos.z-q.z)>1) continue;
    if (visible_mob(other) && overlaps(q,b,other->pos,body(other))) return true;
  }
  return false;
}
static bool player_contact(Player *p,V q) {
  if(warden_close(q) && approaching_body(p->pos,q,warden_spot(s.land.style),wardenBody)) return true;
  if(shell_contact(q,person,&p->pos)) return true;
  for(int i=0;i<LODGERS;i++) if(s.guests[i].desk &&
      approaching_body(p->pos,q,perch(s.guests[i].desk),perchBody)) return true;
  if (harbors() && q.y<18 && q.y>13) {
    int i=shore_id(fl(q.x),fl(q.z));
    if(i>=0) {
      Mob *m=s.cloud.guide+i;
      if (approaching_body(p->pos,q,m->pos,body(m))) return true;
    }
  }
  for(int j=0;j<N;j++) {
    Player *o=&s.p[j];
    if (o!=p && present_player(j) && approaching_body(p->pos,q,o->pos,traveler(j)))
      return true;
  }
  for(int j=0;j<M;j++) {
    Mob *m=s.crit+j;
    if (fabsf(m->pos.x-q.x)>1 || fabsf(m->pos.z-q.z)>1 || !visible_mob(m)) continue;
    Body b=body(m);
    if (approaching_body(p->pos,q,m->pos,b)) return true;
  }
  return false;
}
static bool mob_blocked(Mob *m,V q) {
  if (port_of(&s,fl(q.x),fl(q.y),fl(q.z))>=0) return true;
  Body b=body(m);
  // Wild grazers milling around the roads should leave active puzzles
  // free. After collection the platform can be used as pasture or a home.
  if (m->kind==1 && !fern(m-s.crit)) {
    int x=fl(q.x),z=fl(q.z);
    for (int i=0;i<4;i++) {
      if (s.court[i] && abs(x-px[i])<=4 && abs(z-pz[i])<=12 &&
          (z-pz[i])*outward(i)>=-3 && !boon(i)) return true;
      int k=s.parcel[i];
      if (k && abs(x-k%W)<=2 && abs(z-k/W%W)<=2 && world[k]==PARCEL) return true;
    }
  }
  return terrain_overlap(q,b) || actor_collision(q,b,NULL,m);
}
// Intersect a forward ray with a box, clipped by the nearest terrain
// face. This also covers vertical aim and a ray parallel to a wall.
static float body_range(V eye,V f,V center,Body b,float end) {
  V d=add(center,mul(eye,-1));
  float lo[]={d.x-b.radius,d.y+b.low,d.z-b.radius};
  float hi[]={d.x+b.radius,d.y+b.high,d.z+b.radius};
  float component[]={f.x,f.y,f.z};
  float start=0;
  for(int j=0;j<3;j++) {
    float c=component[j];
    if (fabsf(c)<1e-6f) {
      if (lo[j]>0 || hi[j]<0) return -1;
    } else {
      float a=lo[j]/c,b=hi[j]/c;
      start=fmaxf(start,fminf(a,b));
      end=fminf(end,fmaxf(a,b));
      if (start>=end) return -1;
    }
  }
  return start;
}
static float target_range(V eye,V f,Mob *m,float end) {
  return body_range(eye,f,m->pos,body(m),end);
}
static float clip_players(int owner,V o,V d,float extent) {
  for(int j=0;j<N;j++) if (j!=owner && present_player(j)) {
    float t=body_range(o,d,s.p[j].pos,traveler(j),extent);
    if(t>=0) extent=t;
  }
  return extent;
}
static float clip_dock(V o,V d,float extent,int *guide) {
  if (!harbors()) return extent;
  for(int i=0;i<SHORES;i++) {
    Mob *m=s.cloud.guide+i;
    if (fabsf(m->pos.x-o.x)>fabsf(d.x*extent)+1 || fabsf(m->pos.z-o.z)>fabsf(d.z*extent)+1) continue;
    float t=target_range(o,d,m,extent);
    if (t>=0) { extent=t; if(guide) *guide=i; }
  }
  return extent;
}
static float clip_perch(V o,V d,float extent,int *who) {
  for(int i=0;i<LODGERS;i++) if(s.guests[i].desk) {
    // Feet are narrower than the face. Leave a usable lip to target
    // the furniture beneath a guest, even at arm's length in a lodge.
    V q=perch(s.guests[i].desk);
    float t=body_range(o,d,q,(Body){.25f,0,.245f},extent);
    if(t>=0) { extent=t;if(who) *who=i; }
    t=body_range(o,d,q,(Body){.39f,.245f,perchBody.high},extent);
    if(t>=0) { extent=t;if(who) *who=i; }
  }
  return extent;
}
static float clip_shells(V o,V d,float extent) {
  float end=o.y+d.y*extent;
  if((o.y>=19 && end>=19) || (o.y<=7 && end<=7)) return extent;
  int c=cove_number(o);
  float reach=extent*fmaxf(fabsf(d.x),fmaxf(fabsf(d.y),fabsf(d.z)))+1;
  if(!in_cove(c,o,reach)) return extent;
  for(int j=0;j<=YOUNG;j++) {
    V q;
    if(!turtle_at(c,j,1,&q)) continue;
    float t=body_range(o,d,q,shell_body(j),extent);
    if(t>=0) extent=t;
  }
  return extent;
}
static float clip_friends(int owner,V o,V d,float extent) {
  extent=clip_shells(o,d,extent);
  return clip_perch(o,d,clip_dock(o,d,clip_players(owner,o,d,extent),NULL),NULL);
}
static bool landing(Player *p,int x,int y,int z,V *out) {
  for (int r=0;r<=4;r++) for(int a=-r;a<=r;a++) for(int b=-r;b<=r;b++) {
    if (max(abs(a),abs(b))!=r) continue;
    for(int dy=0;dy<=3;dy++) {
      V q=v(x+a+.5f,y+dy+.05f,z+b+.5f);
      if (!blocked(q) && solid(get(add(q,v(0,-.1f,0)))) && get(q)!=SEA &&
          get(add(q,v(0,1,0)))!=SEA && !actor_collision(q,person,p,NULL)) {
        *out=q;
        return true;
      }
    }
  }
  return false;
}
// Search a small dry landing near the requested bed first. A removed
// floor, a flooded cot or a sealed tower must not trap a returning player.
static V spawn_position(Player *p) {
  for (int pass=0;pass<2;pass++) {
    int x=pass ? 64 : p->homeX, y=pass ? 18 : p->homeY, z=pass ? 66 : p->homeZ;
    if (!pass && (x!=64 || y!=18 || z!=66) && at(x,y-1,z)!=BED) continue;
    V dest;
    if (landing(p,x,y,z,&dest)) return dest;
  }
  for(int r=0;r<64;r++) for(int x=64-r;x<=64+r;x++) for(int side=-1;side<=1;side+=2) {
    int z=64+r*side;
    V q=v(x+.5f,top(x,z)+.05f,z+.5f);
    if (!blocked(q) && get(q)!=SEA && !actor_collision(q,person,p,NULL)) return q;
  }
  return v(64.5f,H-1.9f,66.5f);
}

// A grazer standing on the edge of a high bank can block the top of
// an auto-step without touching the player on the lower stair. Check
// the same raised body as the player solver. A solid ceiling between
// the two floors still separates the travellers.
static bool grazer_over_step(const Mob *m,const Player *p) {
  if (m->kind!=1 || !p->ground || m->pos.y-p->pos.y<1.5f ||
      m->pos.y-p->pos.y>=2.75f) return false;
  V up=p->pos;
  up.y=fl(up.y+.12f)+1.001f;
  Body b=body(m);
  float x=m->pos.x-up.x,z=m->pos.z-up.z;
  if (fabsf(x)>.94f || fabsf(z)>.94f || blocked(up)) return false;
  if (overlaps(up,person,m->pos,b)) return true;
  // The body at rest can be clear by a fraction of a tile, yet the
  // raised end of the next stride can be occupied. Match the two
  // horizontal axes of walk_or_swim, including the fastest boot stride.
  V q=p->pos;
  if (fabsf(x)>fabsf(z)) q.x+=copysignf(.25f,x);
  else q.z+=copysignf(.25f,z);
  if (!blocked(q)) return false;
  q.y=up.y;
  return overlaps(q,person,m->pos,b) && !blocked(q);
}
static bool worker_tile(int x,int z) {
  return solid(at(x,17,z)) && !door(at(x,17,z)) &&
         (at(x,18,z)==AIR || open_door(at(x,18,z))) &&
         (at(x,19,z)==AIR || open_door(at(x,19,z)));
}
static bool lane_walker(const Mob *m) { return m->kind==FARMER || m->kind==BAKER; }
static bool on_lane(int id,V q) {
  return fabsf(q.x-lane_x(id)-.5f)<=2 && q.z>=62.5f && q.z<=71.5f;
}
static bool lane_support(Mob *m,V q,bool edge) {
  if (mob_blocked(m,q)) return false;
  if (lane_walker(m)) {
    float r=body(m).radius;
    for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2)
      if(!worker_tile(fl(q.x+r*a),fl(q.z+r*b))) return false;
    return true;
  }
  if(get(q)!=AIR) return false;
  q.y-=.1f;
  return solid(get(q)) || (edge && terrain_overlap(q,body(m)));
}
static V lane_offset(V q,bool across,float delta) {
  if(across) q.x+=delta;else q.z+=delta;
  return q;
}
// Check the whole sidestep. A plank, crop or another traveller beside
// the path should never cause the resident to turn back at every tick.
static bool passing_space(Mob *m,Player *p,V from,bool across,float step,bool edge) {
  for(int n=1;n<=21;n++) {
    V q=lane_offset(from,across,n*step);
    if(lane_walker(m) && !on_lane(m-s.crit,q)) return false;
    if(!lane_support(m,q,edge)) return false;
    if(fabsf(across ? q.x-p->pos.x : q.z-p->pos.z)>.79f) return true;
  }
  return false;
}
// In a narrow hall back up to the nearest passing place in the
// direction the explorer is walking. Never force someone down a blind
// alley. Recheck the doors and bodies on every step so closing a gap,
// removing the floor or another player arriving can stop the retreat.
static bool step_aside(Mob *m,Player *p,bool across,float forward) {
  if(!lane_walker(m) || fabsf(forward)<.05f) return false;
  int id=m-s.crit;
  float along=across ? m->pos.z : m->pos.x;
  float direction=forward>0 ? 1 : -1;
  float next=fl(along)+.5f;
  if((next-along)*direction<.001f) next+=direction;
  float checked=0;
  for(int i=0;i<5;i++,next+=direction) {
    float distance=direction*(next-along);
    V test=lane_offset(m->pos,!across,next-along);
    if(!on_lane(id,test)) break;
    // Quarter-block samples cover both sides of each grid line and
    // every intervening body, even when the lane starts off center.
    do {
      checked=fminf(checked+.25f,distance);
      if(!lane_support(m,lane_offset(m->pos,!across,direction*checked),false)) return false;
    } while(checked<distance);
    if(!passing_space(m,p,test,across,.085f,false) &&
       !passing_space(m,p,test,across,-.085f,false)) continue;
    V q=lane_offset(m->pos,!across,direction*fminf(.083f,distance));
    if(!lane_support(m,q,false)) return false;
    m->a=atan2f(p->pos.x-q.x,q.z-p->pos.z);
    m->pos=q;
    return true;
  }
  return false;
}
// When a traveller actually walks towards a resident, clear a narrow
// lane across their path. Never shove a villager through a wall or into
// water, another actor, a trench or an unwalkable part of the gardens.
static bool yield_path(Mob *m,int id,Player *p,float dx,float dz) {
  float sn=sinf(p->yaw),cs=cosf(p->yaw);
  float vx=cs*dx+sn*dz,vz=sn*dx-cs*dz;
  float x=m->pos.x-p->pos.x,z=m->pos.z-p->pos.z;
  if (fabsf(vx)+fabsf(vz)<.05f) return false;
  bool high=grazer_over_step(m,p);
  // A grazer that already straddles a stair may slide back to
  // safety on its planted hooves. Do not push one off flat ground.
  bool edge=high || (m->kind==1 && !solid(get(add(m->pos,v(0,-.1f,0)))));
  // On a descent a foot can land on the back of an animal whose
  // centre has already passed behind the player. It has to sidestep
  // before the player can drop low enough to clear the tunnel roof.
  bool under=m->kind==1 && p->ground && fabsf(p->pos.y-m->pos.y-body(m).high)<.003f &&
             overlaps(add(p->pos,v(0,-.004f,0)),person,m->pos,body(m));
  if (!high && !under && x*vx+z*vz<-.01f) {
    // At a corner the shoulder can still be touching ours after its
    // centre is behind us. Check a slide on either axis, as the player
    // solver would, before deciding that we have passed one another.
    V q=p->pos;
    Body b=body(m);
    if (!approaching_body(q,add(q,v(.25f*vx,0,0)),m->pos,b) &&
        !approaching_body(q,add(q,v(0,0,.25f*vz)),m->pos,b)) return false;
  }
  bool across=fabsf(vz)>fabsf(vx);
  float d=across ? x : z;
  if (fabsf(d)>.79f) return false;
  float step=d>0 ? .085f : -.085f;
  for (int pass=0;pass<2;pass++,step=-step) {
    if(!passing_space(m,p,m->pos,across,step,edge)) continue;
    V q=lane_offset(m->pos,across,step);
    if(m->kind>=TRADER && !on_lane(id,q)) continue;
    m->a=atan2f(-x,z);
    m->pos=q;
    return true;
  }
  if(lane_walker(m) && x*vx+z*vz>0) return step_aside(m,p,across,across ? vz : vx);
  // Single-width bridges still exist in older islands and player builds.
  // Walk to the next passing place without going over an edge.
  if (m->kind==1 && !fern(id)) {
    V q=m->pos;
    if (across) q.z+=copysignf(.096f,vz);
    else q.x+=copysignf(.096f,vx);
    if (!mob_blocked(m,q) && get(q)==AIR && solid(get(add(q,v(0,-.1f,0))))) {
      m->a=atan2f(q.x-m->pos.x,m->pos.z-q.z);
      m->pos=q;
      return true;
    }
  }
  return false;
}
