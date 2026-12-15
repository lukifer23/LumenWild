#pragma once
// The care window and the world share the same animal. A coat belongs
// to a slot on this island, so naming, trading and copying never reroll it.
static const D ribbons[COLLARS]={0xff5956,0x23dfbc,0x609aff,0xffab28,0xcc7cff,0x8ee844};
typedef struct {
  D wool,curl,hide,patch;
  const char *coat;
} Fleece;
static const Fleece coats[]={
  {0xffe4ba,0xfff6dd,0xc46d42,0xe8a762,"HONEY"},
  {0x7c7185,0xb3a1ae,0x4d3343,0xfcd39d,"PEBBLE"},
  {0xdf9360,0xffc77d,0x88402b,0xffe5bd,"RUSSET"},
  {0xe0f1ef,0xfbffff,0x917477,0xadc5d2,"FROST"},
  {0x996353,0xd4895e,0x63323a,0xffc58b,"CHESTNUT"},
  {0xf8e4e8,0xfff1f0,0xb26979,0xce9288,"BLOSSOM"}
};
static int wool_kind(int id) {
  return fern(id) ? 0 : (hash(s.seed+421u)%LEN(coats)+id*5)%LEN(coats);
}
// Preserve exact positions for the simulation, shots and input. Between
// two observed ticks the body, gaze and stride advance together. Never
// blend a respawn, a skipped update or a change of reticle target.
typedef struct {
  D seed,tick;
  V from,to;
  float turn,yaw,start,phase,walk,prevWalk;
  bool valid;
} PawPose;
static PawPose pawPoses[HERD];
static float grazer_cycle(Lens l,Mob *m,int id) {
  static const Bond wild;
  const Bond *b=companion(id) ? s.herd+id : &wild;
  float phase=b->gait*(2*PI/256);
  float weight=min(b->stride,3)/3.f;
  if ((unsigned)id>=HERD || poseFraction>=1 || fern(id))
    return b->order ? weight*sinf(phase) : !m->wait ? .52f*sinf((m->pos.x+m->pos.z)*5+id) : 0;
  PawPose *g=pawPoses+id;
  if (!g->valid || s.seed!=g->seed || s.tick-g->tick>1 || dist(m->pos,g->to)>.52f) {
    *g=(PawPose){s.seed,s.tick,m->pos,m->pos,m->a,m->a,phase,phase,weight,weight,true};
  } else if (s.tick!=g->tick) {
    float step=hypotf(m->pos.x-g->to.x,m->pos.z-g->to.z);
    g->from=g->to; g->to=m->pos;
    g->turn=g->yaw; g->yaw=m->a;
    g->start=g->phase; g->prevWalk=g->walk;
    g->phase=b->order ? phase : fmodf(g->phase+step*5,2*PI);
    g->walk=b->order ? weight : .56f*g->walk+.44f*limit(step*27,0,.74f);
    g->tick=s.tick;
  }
  float t=1-poseFraction;
  V q=add(m->pos,mul(add(g->from,mul(m->pos,-1)),t));
  Body shape=body(m);
  if (!terrain_overlap(q,shape) &&
      (body_range(l.eye,l.forward,q,shape,4)<0)==(target_range(l.eye,l.forward,m,4)<0))
    m->pos=q;
  m->a+=remainderf(g->turn-g->yaw,2*PI)*t;
  return sinf(g->phase+remainderf(g->start-g->phase,2*PI)*t)*
         (g->walk+(g->prevWalk-g->walk)*t);
}
static void grazer_pose(Lens l,Joint root,Mob m,int id,float beat,int collar,bool portrait,float gait) {
  bool guide=fern(id);
  static const Bond wild;
  const Bond *b=companion(id) ? s.herd+id : &wild;
  int kind=wool_kind(id);
  Fleece f=coats[kind];
  bool far=!portrait && dot(l.forward,add(root.pos,mul(l.eye,-1)))>8;
  bool detail=!far && (portrait || dist(l.eye,root.pos)<5.8f);
  bool digging=!portrait && (guide ? m.hp==LEADING_FERN && m.pos.z<=dig_stop : b->order==POINTING);
  float paw=digging ? .5f+.5f*sinf(beat*.51f) : 0;
  float phase=beat*.102f+id*2;
  float joy=portrait ? .32f : b->joy/60.f;
  float sleep=!portrait && b->order==AT_HOME && !b->stride && sheltered_grazer(id) ?
              limit((.36f-sun())*4,0,1) : 0;
  float cycle=portrait ? 0 : guide ? (m.hp==LEADING_FERN && !m.wait ? sinf(m.pos.z*PI) : 0) : gait;
  bool listening=!portrait && !guide && !digging && sleep==0 && !b->stride && hears_box(m.pos,.68f);
  float bop=listening ? houseBeat.pulse : 0;
  float bob=.038f*fabsf(cycle)+.07f*joy*fabsf(sinf(beat*.36f))+.047f*bop;
  root.pos.y+=bob-.216f*sleep;
  for(int i=-1;i<=1;i+=2) for(int k=-1;k<=1;k+=2) {
    float sweep=-1.19f*k*sleep+.46f*cycle*i*k+(k==1 && i==1 ? paw*1.02f : 0);
    Joint hoof=pivot(root,i*.213f,.364f,k*.264f,sweep);
    cube(l,hoof,0,-.17f,0,.136f,.345f,.145f,detail ? f.hide : 0x503340);
    if (detail) cube(l,hoof,0,-.31f,.009f,.148f,.103f,.166f,0x493038);
  }
  root.pos.y+=(.009f+.009f*sleep)*sinf(phase);
  cube(l,root,0,.567f,-.016f,.652f,.54f,.838f,f.wool);
  cube(l,root,0,.83f,-.052f,.58f,.138f,.71f,f.curl);
  if (!far) {
    cube(l,root,0,.677f,-.22f,.667f,.25f,.225f,f.patch);
    if (detail) {
      cube(l,root,0,.803f,-.252f,.57f,.107f,.27f,f.patch);
      cube(l,root,0,.493f,-.119f,.665f,.148f,.189f,f.patch);
    }
    Joint tail=bank(pivot(root,0,.65f,-.417f,.17f*sinf(phase*2)),(.26f+.69f*joy)*(1-sleep)*sinf(beat*.25f+id));
    cube(l,tail,0,.09f,-.07f,.188f,.221f,.192f,f.curl);
  }
  if (guide || collar>=0) {
    D color=guide ? 0x13b6a5 : ribbons[collar];
    cube(l,root,0,.588f,.259f,.692f,.509f,.157f,color);
    cube(l,root,0,.431f,.409f,.176f,.165f,.096f,guide || grazer_rank(b)>=2 ? GOLD : 0xd3fbff);
    if (detail) {
      cube(l,root,0,.424f,.462f,.044f,.048f,.025f,0x6e3640);
      if (!guide && grazer_rank(b)==3) cube(l,root,0,.61f,.248f,.705f,.464f,.048f,GOLD);
    }
  }
  float nod=digging ? -.81f-.51f*paw : .047f*sinf(phase)+.073f*cycle+.12f*joy;
  if (!portrait && !digging && (!b->order || b->order==AT_HOME || b->order==STAYING) &&
      m.wait && joy<.06f) nod-=.32f-.23f*sinf(beat*.18f);
  if(listening) nod+=.23f*bop-.09f;
  nod+=(-.54f-nod+.05f*sinf(phase))*sleep;
  float reach=.291f;
  if (!portrait && !far) {
    // Tuck the muzzle away from a wall before it crosses the surface.
    for(int i=-1;i<=1;i+=2)
      if (solid(get(local_point(root,i*.183f,.69f,.731f)))) reach=.058f;
  }
  Joint head=bank(pivot(root,0,.766f-(digging?.18f:0),reach,nod),
                  (.032f+joy*.15f)*sinf(phase*.73f));
  cube(l,head,0,0,.16f,.498f,.439f,.372f,f.hide);
  cube(l,head,0,-.097f,.349f,.342f,.17f,.162f,0xffb481);
  cube(l,head,0,.201f,.159f,.512f,.135f,.377f,f.curl);
  if (!far) {
    cube(l,head,0,.149f,.309f,.128f,.134f,.104f,f.curl);
    cube(l,head,0,-.059f,.431f,.12f,.072f,.02f,0x522538);
  }
  if (guide) {
    Joint sprig=pivot(head,0,.25f,.14f,.28f+.11f*sinf(beat*.12f));
    cube(l,sprig,0,.1f,0,.052f,.23f,.054f,0x5b9136);
    cube(l,sprig,-.085f,.14f,0,.16f,.082f,.12f,0x42ce8c);
    cube(l,sprig,.082f,.22f,0,.15f,.086f,.12f,0xbbe644);
  }
  bool blink=sleep>.42f || ((int)beat+id*29+47)%137<4;
  for(int i=-1;i<=1;i+=2) {
    cube(l,head,i*.148f,.051f,.351f,.081f,blink?.022f:.104f,.024f,0x21192f);
    if (detail && !blink) cube(l,head,i*.148f-.012f,.081f,.367f,.034f,.034f,.014f,WHITE);
    if (!far) {
      Joint ear=bank(pivot(head,i*.229f,.11f,.124f,0),i*(.18f+.19f*sinf(phase*1.56f+i)+joy*.33f-.57f*sleep+.36f*bop));
      cube(l,ear,i*.089f,0,0,.192f,.114f,.141f,f.hide);
      if(detail) cube(l,ear,i*.092f,0,.068f,.119f,.058f,.022f,0xff997f);
      if (!guide && kind%2)
        cube(l,bank(head,i*-.22f),i*.139f,.288f,.087f,.095f,.145f,.122f,0xf0c78b);
    }
  }
}
// The owner can identify the mat even when its grazer is following
// someone else. Trim follows the collar. A stitch marks each dawn gift.
static void meadow_mats(Player *cam) {
  for(int i=0;i<HERD;i++) {
    const Bond *b=s.herd+i;
    if (!b->home || paw_floor(b->home)!=WOOL) continue;
    V q=paw_center(b->home);
    Lens l=lens(cam);
    V rel=add(q,mul(l.eye,-1));
    float d=dot(rel,l.forward);
    if (d<-.9f || d>min(14,farclip) || fabsf(dot(rel,l.right))>view_span(d)+1) continue;
    Joint base=upright(q,0);
    D color=ribbons[b->collar];
    actorStep=!hd && d<4 ? 2 : 0;
    if(l.eye.y>q.y) {
      cube(l,base,0,.007f,0,.95f,.014f,.95f,color);
      cube(l,base,0,.018f,0,.76f,.013f,.76f,0xffeabb);
      cube(l,base,0,.029f,0,.43f,.013f,.43f,color);
    }
    for(int k=0;k<4;k++) {
      Joint seam=upright(q,k*.5f*PI);
      if (dot(rel,seam.forward)>-.49f || solid(get(local_point(seam,0,-.17f,.6f)))) continue;
      cube(l,seam,0,-.15f,.504f,.768f,.29f,.032f,color);
      cube(l,seam,0,-.30f,.503f,.688f,.044f,.023f,GOLD);
      if (d<7) for(int j=-1;j<=1;j++)
        cube(l,bank(pivot(seam,j*.191f,-.15f,.527f,0),PI*.25f),0,0,0,.098f,.098f,.019f,
             b->gifts>j+1 ? GOLD : lit(color,135));
    }
    actorStep=0;
  }
}
static void grazer(Player *cam,Mob m,int id) {
  Lens l=lens(cam);
  float gait=grazer_cycle(l,&m,id);
  grazer_pose(l,upright(m.pos,m.a),m,id,s.tick%86400+poseFraction-1,
               companion(id) ? s.herd[id].collar : -1,false,gait);
}
