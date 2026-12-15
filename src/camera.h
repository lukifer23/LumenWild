#pragma once
// Converge continuously as a subject comes into view. Otherwise the
// camera abruptly pivots toward the background on the last pixel of
// each shoulder. A broad turn keeps the orbit following the right stick.
typedef struct { float side,depth; } Framing;
static Framing shoulder_frame(V eye,V forward,float range) {
  Framing frame={0,range};
  int end=M+(harbors() ? SHORES : 0);
  for (int i=0;i<end;i++) {
    Mob *m=i<M ? s.crit+i : s.cloud.guide+(i-M);
    V d=add(m->pos,mul(eye,-1));
    if (fabsf(d.x)>=5.8f || fabsf(d.z)>=5.8f || (i<M && !visible_mob(m))) continue;
    Body b=body(m);
    d.y+=limit(-d.y,b.low+.17f,b.high-.14f);
    float r2=dot(d,d);
    if (r2>33.64f || r2<.01f) continue;
    float r=sqrtf(r2);
    float face=limit((dot(d,forward)/r+.92f)/1.83f,0,1);
    if (!face || trace(eye,d,1,BODY_RAY).k>=0) continue;
    float approach=smooth(limit((3.6f-r)/2.6f,0,1));
    float near=smooth(limit((5.8f-r)/1.3f,0,1));
    frame.side=fmaxf(frame.side,face*approach);
    // Interpolate inverse distances to keep the turn monotonic at close range.
    if (r<range) frame.depth=fminf(frame.depth,range*r/(r+(range-r)*near*face));
  }
  return frame;
}
// The player always aims from eye level. Only the rendering camera moves.
static bool shoulder_view(Player *camera, const Player *player) {
  *camera = *player;
  Player p = *player;
  V origin = eyes(&p), forward = dir(&p);
  V right = v(cosf(p.yaw), 0, sinf(p.yaw));
  // Keep the driver's silhouette low in the middle, so it stays
  // clear of the two sides of a junction. Both modes share the same
  // obstruction sweep, including when backing under a low bridge.
  bool driving=riding(me);
  V heading=v(right.z,0,-right.x);
  // Aiming at a fishing surface needs the near surface, not the sea
  // bed several blocks behind it. Lift the view over the jetty posts.
  Hit aimAt=driving ? (Hit){.k=-1} : aim(&p);
  int id=driving ? -1 : aimed_mob(&p,aimAt);
  int cast=!driving && id<0 ? cast_cell(&p,aimAt) : -1;
  int shell=!driving && id<0 && !builder.on && !draftMode ? turtle_view(&p,me) : -1;
  bool fishing=shell<0 && (cast>=0 || s.anglers[me].timer);
  V offset = driving ? add(mul(heading,-2.96f),v(0,.98f,0)) : add(mul(forward, fishing ? -2.87f : -3.3f),
                 add(mul(right, 1.42f), v(0,fishing ? 1.56f : .69f,0)));
  float range=cast>=0 ? trace(origin,forward,6,false).t : aimAt.t;
  V contact=driving ? origin : aim_spot(&p,aimAt,id>=0 ? s.crit+id : NULL,cast>=0);
  if(shell>=0 && turtle_at(cove_number(p.pos),shell,poseFraction,&contact)) {
    if(!shell) contact.y+=.4f;
    range=dist(origin,contact);
  }
  if (!driving && !fishing && !draftMode && !builder.on && shell<0) {
    Framing frame=shoulder_frame(origin,forward,range);
    offset=add(offset,add(mul(forward,frame.side*2.96f),
                          add(mul(right,frame.side*.90f),v(0,.36f*frame.side,0))));
    range=fmaxf(frame.depth,fminf(range,1.08f));
  }
  float length = sqrtf(dot(offset, offset));
  V ray = mul(offset, 1 / length);
  float reach = length;
  // Sweep the center and four edges so corners and glass stop the camera.
  V edges[] = {v(0,0,0), mul(right,.16f), mul(right,-.16f),
               v(0,.16f,0), v(0,-.16f,0)};
  for (int i = 0; i < LEN(edges); i++) {
    V from = add(origin, edges[i]);
    Hit obstacle = trace(from, ray, length, BODY_RAY);
    if (obstacle.k >= 0)
      reach = fminf(reach, obstacle.t - .22f);
  }
  V target = shell>=0 ? contact : add(origin, mul(forward,range));
  if (driving) {
    target=add(origin,add(mul(heading,1.5f),v(0,-.32f+limit(p.pitch-DRIVER_PITCH,-.8f,.36f),0)));
  }
  for (; reach > (driving ? 1.4f : 1.55f); reach -= .25f) {
    V eye = add(origin, mul(ray, reach));
    if (!finiteV(eye,W) || solid(get(eye)) ||
        (driving && terrain_overlap(eye,(Body){.125f,-.125f,.125f})))
      continue;
    V to = add(target, mul(eye,-1));
    // A shoulder camera above the surface would hide a submerged
    // hatchling and its dive path behind the opaque water plane.
    if(shell>0 && get(origin)==SEA && get(eye)!=SEA) continue;
    if (!driving && (id>=0 || shell>=0 || aimAt.k>=0)) {
      V sight=add(contact,mul(eye,-1));
      // Stop just short of the contact, which can lie on a solid face.
      if (trace(eye,sight,.997f,BODY_RAY).k>=0) continue;
    }
    float distance = sqrtf(dot(to,to));
    Hit sight = trace(eye, mul(to,1/distance), distance, BODY_RAY);
    if (sight.k >= 0 && sight.t < distance - .04f)
      continue;
    camera->pos = add(eye, v(0,-1.57f,0));
    camera->yaw = atan2f(to.x,-to.z);
    camera->pitch = atan2f(to.y,hypotf(to.x,to.z));
    return true;
  }
  return false;
}

#include "handblock.h"
// Camera-local geometry for the sleeve, cuff, glove and selected material.
static V lineTip;
// Leave the middle of the screen clear when a grazer looks up at
// the player. Fade by distance and angle instead of snapping when
// the reticle crosses a shoulder. Walls still hide the animal.
static float hand_clearance(Player *p) {
  V eye=eyes(p),forward={0};
  float best=0;
  bool seen=false;
  for(int i=0;i<HERD;i++) if (grazer_id(i)) {
    V d=add(add(s.crit[i].pos,v(0,.72f,0)),mul(eye,-1));
    float range=dot(d,d);
    if (range>15) continue;
    if (!seen) { forward=dir(p); seen=true; }
    float z=dot(d,forward);
    if (z<=0 || z*z<range*.72f) continue;
    float face=limit((z*z/range-.72f)*5,0,1);
    float near=limit((15-range)*.128f,0,1);
    float weight=near*face;
    if (weight>best && trace(eye,d,1,BODY_RAY).k<0) best=weight;
  }
  return best*best*(3-2*best);
}
static void raise_sunbrace(Lens l,Sunbrace b,float bob) {
  float t=unfolding(b);
  if(t<=0) return;
  float swing=t*t*(3-2*t);
  float hit=b.flash ? sinf((BRACE_SPARK-b.flash+poseFraction)*.54f)*b.flash/BRACE_SPARK : 0;
  Joint arm={v(-.222f+.092f*swing,-.391f+.334f*swing+bob-.017f*hit,
              .348f+.035f*swing-.012f*hit),
              v(.98f,0,.199f),v(0,1,0),v(-.199f,0,.98f)};
  arm=bank(arm,-.44f+.555f*swing+.13f*hit);
  cube(l,arm,0,-.127f,-.029f,.139f,.211f,.143f,jacket(s.outfit[me],me));
  cube(l,arm,0,-.084f,-.057f,.142f,.048f,.143f,0xe99b47);
  cube(l,arm,0,0,-.01f,.147f,.147f,.135f,0x20364c);
  Joint plate=bank(pivot(arm,0,.021f,-.089f,.31f),.52f*(1-swing));
  sun_dial(l,plate,b,.124f+.023f*swing,-1,true);
}
static void draw_hand(Player *p) {
  lineTip=v(0,0,0);
  Lens l = {v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,1),NULL};
  Motion m=pose_at(me);
  float time=s.tick+poseFraction-1;
  float walking=m.speed,gait=m.phase,lift=m.landing;
  bool strike=mining && punch;
  float breath = .0035f*sinf(time*.082f);
  float bob = .012f*walking*cosf(gait*2) + breath;
  PadContact pad=s.runs.pad[me];
  if(pad.age && !rawCamera) {
    float beat=(18-pad.age+poseFraction)/18.f;
    float impulse=pad.kind>=MAT_BOUNCE ? .045f : .017f;
    bob-=impulse*sinf(beat*PI*2)*(1-beat);
  }
  float recoil=mining && !punch && p->inv[PICK] ? .009f*swing*cosf(time*2.45f) : 0;
  bob-=m.wing*.041f;
  if(s.brace[me].worn && brace_free(p)) raise_sunbrace(l,s.brace[me],bob);
  if (strike) bob+=.031f*swing-.015f*windup;
  // Let the grip dip below the belt between building and fighting.
  // During combat the weapon stays in hand across misses and turns.
  bool armed=on_watch() && watchRun.draw>=4;
  if(on_watch() && !mining && !p->cool) {
    float t=watchRun.draw*.125f;
    bob-=.19f*(1-fabsf(2*t-1))*(1-swing);
  }
  D since=s.tick-s.impact[me].hurtTick;
  if (s.impact[me].cause && since<8) bob-=.034f*(1-since/8.f);
  float push=swing*(strike ? .115f : mining ? .105f : .072f)-.03f*windup;
  // Alternate the striking arc. Let the wrist drop and roll back after contact.
  float arc=mining ? strokeSide : .55f;
  push+=arc*(.026f*followThrough-.018f*windup);
  bob+=.032f*windup-.027f*followThrough-.17f*equipDip;
  bool dive=get(eyes(p))==SEA;
  float stroke=time*.21f;
  float wave=dive && !mining ? wave_stroke(me) : 0;
  if (dive && !mining) {
    bob+=.038f*cosf(stroke)*(1-wave)+.019f*wave;
    push+=.042f*sinf(stroke)*(1-wave)+.061f*wave;
    recoil+=.052f*sinf(stroke+.6f)*(1-wave)+.087f*wave;
  } else if (get(p->pos)==SEA) bob+=.022f*sinf(stroke);
  Joint arm = {v(.235f + .015f*walking*sinf(gait) - push,
                 -.221f+bob+.073f*swing-.04f*lift,.275f+.068f*swing-.052f*windup+recoil),
               v(.936f,0,.352f),v(0,1,0),v(-.352f,0,.936f)};
  arm = pivot(arm,0,0,0,.23f+(mining ? .06f : .28f)*swing+.22f*windup);
  if (!dive && !mining && !builder.on && !draftMode && !aloft(me) && !s.anglers[me].timer) {
    float lower=hand_clearance(p)*(1-swing);
    arm.pos=add(arm.pos,v(.058f*lower,-.058f*lower,0));
  }
  if (!dive && !mining && p->belt[p->slot]==BUSH) {
    // Bring the berry bunch forward in the palm as the grazer approaches.
    float extend=offering*(1-swing);
    arm.pos=add(arm.pos,v(-.029f*extend,.008f*extend,.092f*extend));
  }
  float roll=arc*(.31f*windup-.28f*swing-.39f*followThrough);
  if (dive && !mining) roll+=.40f*cosf(stroke)*(1-wave)-.27f*wave;
  V right=arm.right;
  arm.right=add(mul(right,cosf(roll)),mul(arm.up,sinf(roll)));
  arm.up=add(mul(arm.up,cosf(roll)),mul(right,-sinf(roll)));
  // Layered canvas sleeve and fingerless climbing glove. The bronze
  // wrist compass echoes the diamond on the court bells.
  D fabric=lit(jacket(s.outfit[me],me),213);
  if(wave>0) cube(l,arm,0,0,-.08f-.081f*wave,.123f,.124f,.042f+.163f*wave,fabric);
  cube(l,arm,0,0,-.008f,.124f,.125f,.17f,fabric);
  cube(l,arm,0,.062f,.019f,.045f,.009f,.116f,lit(fabric,326));
  cube(l,arm,-.062f,.008f,.025f,.007f,.036f,.114f,lit(fabric,161));
  cube(l,arm,0,0,.052f,.132f,.132f,.014f,outfits[s.outfit[me]].scarf);
  if(s.outfit[me]==SHELLBACK) {
    cube(l,arm,0,0,.007f,.129f,.129f,.065f,0x249376);
    for(int side=-1;side<=1;side+=2)
      cube(l,arm,0,0,.006f+.03f*side,.135f,.136f,.008f,0x8dedc7);
    for(int c=0;c<COVES;c++) {
      D hue=home_count(&s,c)==YOUNG ? shellColors[kin_style(c)] : INK;
      float x=(c-1.5f)*.031f;
      cube(l,arm,x,.071f,.007f,.025f,.009f,.034f,0x103850);
      cube(l,arm,x,.078f,.007f,.018f,.007f,.024f,hue);
    }
  }
  if(s.outfit[me]==SKYRUNNER) {
    for(int j=0;j<3;j++) {
      Joint stripe=pivot(arm,0,.067f,.031f-.023f*j,0);
      cube(l,stripe,0,0,0,.13f,.01f,.012f,j==1 ? WHITE : TEAL);
    }
  }
  if(s.outfit[me]==LAMPLIGHTER) {
    D fogglass=lit(TEAL,244+fl(36*sinf(s.tick*.16f)));
    cube(l,arm,0,0,.022f,.132f,.134f,.033f,0x20a08b);
    for(int side=-1;side<=1;side+=2) {
      cube(l,arm,.053f*side,.066f,.017f,.017f,.01f,.098f,GOLD);
      cube(l,arm,0,.07f,.021f*side,.091f,.008f,.011f,fogglass);
    }
    cube(l,arm,-.068f,.003f,.018f,.01f,.062f,.052f,GOLD);
    cube(l,arm,-.074f,.003f,.018f,.007f,.035f,.028f,fogglass);
  }
  if (s.outfit[me]==PASTRY_CHEF) {
    cube(l,arm,0,0,.022f,.13f,.138f,.043f,WHITE);
    for(int i=0;i<4;i++) for(int j=0;j<2;j++)
      cube(l,arm,(i-1.5f)*.032f,.071f,.012f+j*.021f,.032f,.006f,.021f,(i+j)%2 ? WHITE : 0xcd3842);
  }
  cube(l,arm,0,0,.086f,.14f,.146f,.04f,0x19364a);
  cube(l,arm,0,0,.113f,.144f,.15f,.012f,0xda953e);
  Joint dial=pivot(arm,-.013f,.076f,.076f,0);
  cube(l,dial,0,0,0,.077f,.021f,.076f,0x643742);
  cube(l,dial,0,.013f,0,.065f,.012f,.065f,GOLD);
  cube(l,dial,0,.021f,0,.048f,.006f,.048f,INK);
  cube(l,dial,0,.026f,0,.016f,.005f,.035f,TEAL);
  cube(l,dial,0,.026f,0,.036f,.005f,.014f,WHITE);
  if (s.won && stamp_count()==TRIP_COUNT) {
    cube(l,arm,0,0,.086f,.145f,.15f,.044f,0xeda72e);
    cube(l,dial,0,.028f,0,.085f,.009f,.018f,GOLD);
    cube(l,dial,0,.028f,0,.018f,.009f,.085f,GOLD);
    cube(l,dial,0,.032f,0,.041f,.007f,.041f,0xffb444);
    cube(l,dial,0,.036f,0,.024f,.005f,.024f,WHITE);
  }
  cube(l,arm,0,0,.17f,.118f,.116f,.11f,0x713b31);
  cube(l,arm,0,.059f,.16f,.09f,.012f,.054f,0xba6936);
  for(int n=-1;n<=1;n++) {
    cube(l,arm,n*.039f,.027f,.211f,.034f,.069f,.044f,0xe79961);
    cube(l,arm,n*.039f,.06f,.202f,.03f,.012f,.018f,0xffc083);
  }
  cube(l,arm,-.055f,.04f,.175f,.043f,.068f,.065f,0xe39850);
  if (relic_on(me,ECHO)) {
    D trim=s.hunt.relic[me].echo>6 ? WHITE : keepers[ECHO].trim;
    cube(l,arm,0,.068f,.161f,.11f,.016f,.073f,keepers[ECHO].coat);
    for (int i=-1;i<=1;i++)
      cube(l,arm,i*.032f,.078f,.157f,.017f,.009f,.041f-.011f*(i!=0),i ? trim : GOLD);
    cube(l,arm,0,0,.112f,.149f,.155f,.016f,trim);
  }
  if (dive && !mining) {
    float sweep=sinf(stroke)*(1-wave);
    Joint left={v(-.198f-.046f*sweep+.021f*wave,-.18f-.035f*cosf(stroke)*(1-wave),.36f-.09f*sweep+.014f*wave),
                v(.96f,0,-.28f),v(0,1,0),v(.28f,0,.96f)};
    left=pivot(left,0,0,0,.18f-.15f*cosf(stroke)*(1-wave));
    if(wave>0) left=bank(left,.27f*wave);
    cube(l,left,0,0,-.075f,.12f,.12f,.24f,fabric);
    cube(l,left,0,0,.054f,.126f,.125f,.028f,GOLD);
    cube(l,left,0,0,.125f,.119f,.082f,.124f,0x985132);
    cube(l,left,.059f,.015f,.125f,.034f,.046f,.068f,0xe39850);
    for(int n=-1;n<=1;n++)
      cube(l,left,n*.039f,.018f,.195f,.034f,.05f,.04f,0xe79961);
  }
  if (aloft(me)) {
    CloudRun *r=s.cloud.run+me;
    D tint=ports[port_kind(r->isle-1)].trim;
    for (int i=0;i<3;i++)
      cube(l,arm,.035f*(i-1),.069f,.156f,.025f,.014f,.033f,(r->marks&(1<<i)) ? TEAL : tint);
    return;
  }
  int item = p->belt[p->slot];
  Charm *charm=&s.journey.charm[me];
  int aimed=charm->equipped && !armed && !mining && !dive ? attack_target(p,aim(p)) : -1;
  if (item==BEAN && !mining && !dive && s.anglers[me].timer) {
    Joint rod={local_point(arm,.012f,.04f,.214f),v(.976f,0,-.218f),v(0,1,0),v(.218f,0,.976f)};
    lineTip=fish_rod(l,rod,me,1,-.18f*swing+.22f*windup);
  } else if (charm->equipped && (strike || charm->flash || (armed && !mining) || (training && !on_watch() && !arena.ticks) ||
      (!mining && !dive && p->cool && s.impact[me].target) ||
      (aimed>=0 && s.crit[aimed].kind==2))) {
    float active=charm->flash/12.f;
    Joint hold=pivot(arm,0,.035f,.248f,-.25f+.68f*active);
    hold=bank(hold,.24f+.69f*active*strokeSide);
    focus_model(l,hold,charm->equipped,.267f,time*.23f,active);
  } else if (mining && !punch && p->inv[PICK]) {
    cube(l,arm,0,.04f,.25f,.105f,.107f,.22f,0x39445c);
    cube(l,arm,0,.04f,.34f,.12f,.124f,.045f,0xd97441);
    cube(l,arm,0,.04f,.39f,.081f,.081f,.086f,TEAL);
    float turn = time*1.1f;
    for (int i=-1;i<=1;i+=2)
      cube(l,arm,i*.021f*cosf(turn),.04f+i*.021f*sinf(turn),.45f,.027f,.027f,.065f,WHITE);
  } else if (!armed && !mining && (!dive || swing>.01f) && p->inv[item]) {
    Joint prop = pivot(arm,.013f,.082f,.241f,-.32f);
    prop.up=mul(prop.up,.70f);
    prop.right=mul(prop.right,.70f);
    prop.forward=mul(prop.forward,.70f);
    hand_item(l,prop,item);
  }
}

// The world advances at 30 Hz. Blend only the local view, never the
// position used for collision, interaction, saving or replication.
typedef struct {
  Player from,to;
  D tick,observed;
  bool ready;
  float climb;
  D climbed,phase;
  float shown,catchup;
} CameraTrack;
static CameraTrack cameraTrack;
// A rendered pose may sit on a block edge. Check the actual face, not
// just its material. The same pane can hide a cache or a gate mid-turn.
static bool same_focus(Player *p,Hit a,Player *out) {
  Hit b=aim(out);
  if (a.k!=b.k || a.prev!=b.prev) return false;
  if(lodge_started(&s) && perch_view(p,a,me)!=perch_view(out,b,me)) return false;
  if(in_cove(cove_number(p->pos),p->pos,7) && turtle_view(p,me)!=turtle_view(out,me)) return false;
  int target=aimed_mob(p,a);
  if (target!=aimed_mob(out,b) || strike_contact(p,me,target)!=strike_contact(out,me,target)) return false;
  if (target<0 && (a.t>4 || b.t>4 || (a.k>=0 && !solid(world[a.k]))) &&
      speaker_in_view(p,a,me)!=speaker_in_view(out,b,me)) return false;
  if (guide_in_view(p,me)!=guide_in_view(out,me) || gate_aim(p,a)!=gate_aim(out,b) ||
      cast_cell(p,a)!=cast_cell(out,b)) return false;
  Hit u=build_hit(p,a,pattern),v=build_hit(out,b,pattern);
  return u.k==v.k && u.prev==v.prev;
}
static bool between_views(Player *p,Player *from,float f,Player *result) {
  Player out=*p;
  V delta=add(from->pos,mul(p->pos,-1));
  out.pos=add(p->pos,mul(delta,1-f));
  out.yaw+=remainderf(from->yaw-p->yaw,2*PI)*(1-f);
  out.pitch+=(from->pitch-p->pitch)*(1-f);
  if (blocked(out.pos)) out.pos.y=fmaxf(p->pos.y,from->pos.y);
  if (blocked(out.pos) || get(eyes(&out))!=get(eyes(p))) return false;
  *result=out;
  return true;
}
static Player smooth_view(Player *p,D now,float fraction) {
  CameraTrack *t=&cameraTrack;
  if (!t->ready || s.tick-t->tick>3 || dist(p->pos,t->to.pos)>1.6f) {
    *t=(CameraTrack){.from=*p,.to=*p,.tick=s.tick,.observed=now,.ready=true};
  } else if (s.tick!=t->tick) {
    // A guest sees each update on the first poll after it arrives.
    // Carry sub-tick lateness instead of resetting the clock on every
    // packet. Rebase after a stall or a burst of queued updates.
    D dt=now-t->observed,elapsed=dt*30+t->phase,duration=(s.tick-t->tick)*1000;
    t->phase=client && dt<100 && elapsed>duration ? min(660,elapsed-duration) : 0;
    t->shown=0;
    t->catchup=0;
    t->from=t->to;
    float rise=p->pos.y-t->from.pos.y;
    if (rise>.74f && rise<1.08f && p->ground && t->from.ground && !p->fly && !s.far.sailing[me]) {
      t->climb=rise;
      t->climbed=now;
    } else if (!p->ground || p->fly) t->climb=0;
    t->to=*p;
    t->tick=s.tick;
    t->observed=now;
  }
  if (rawCamera || p->mine || s.loss ||
      (sky.active && (sky.paused || sky.over || (sky.waiting && !island_trial())))) {
    t->from=t->to=*p;
    t->climb=0;
    return *p;
  }
  float frame=limit(client ? (now-t->observed)*.03f+t->phase*.001f : fraction,0,1);
  float f=limit(frame+(1-frame)*t->catchup,t->shown,1);
  Player out;
  bool clear=between_views(p,&t->from,f,&out);
  if (sky.active || riding(me)) return clear ? out : *p;
  t->shown=f;
  Hit a=aim(p);
  if(clear && same_focus(p,a,&out)) return out;
  // A new block may come into focus halfway through a turn. Move only
  // as far as needed to show that contact. Never wind the camera back
  // on a later presentation of this same tick.
  float stop=1;
  Player best=*p;
  for(int i=0;i<7;i++) {
    float mid=.5f*(f+stop);
    if(between_views(p,&t->from,mid,&out) && same_focus(p,a,&out)) { best=out;stop=mid; }
    else f=mid;
  }
  t->shown=stop;
  if(frame<1) t->catchup=(stop-frame)/(1-frame);
  return best;
}
// Ease an automatic step across several presentations. Only the camera
// is lowered. The body is already standing on the new block. Suppress the
// ease when it would show a different interaction, clip cover or enter water.
static void climb_view(Player *cam,Player *p,D now) {
  CameraTrack *t=&cameraTrack;
  if (t->climb<=0 || rawCamera || p->mine || sky.active || builder.on) return;
  D elapsed=now-t->climbed;
  if (elapsed>=148) { t->climb=0; return; }
  Player low=*cam;
  float remaining=1-smooth((elapsed+16)/164.f);
  low.pos.y=p->pos.y-t->climb*remaining;
  V eye=eyes(&low);
  if (get(eye)!=AIR || get(eyes(p))!=AIR || terrain_overlap(eye,(Body){.12f,-.14f,.14f}) ||
      !same_focus(p,aim(p),&low)) {
    t->climb=0;
    return;
  }
  *cam=low;
}
static float renderFraction;
