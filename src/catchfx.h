#pragma once
// The server grants and measures a fish. Listen for that change on
// either side of the link. Never animate a withdrawal as a new catch.
typedef struct {
  Angler prior;
  D born;
  V source,end;
  int kind;
  bool gold,ready,live;
} Landing;
static Landing catchFx[N];
static void splash_line(V spot,int drops,bool gilded) {
  for(int j=0;j<drops;j++) {
    D r=hash(s.tick+j*4607u);
    float angle=r%127*(2*PI/127), speed=.016f+.001f*((r>>7)&63);
    bool gleam=gilded && !(j%3);
    V vel=v(speed*sinf(angle),gleam ? .075f : .087f+.0016f*((r>>13)&63),speed*cosf(angle));
    motes[emitted++%LEN(motes)]=(Mote){spot,vel,s.tick,gleam ? GOLD : (j%2 ? 0x96e9ef : WHITE),gleam};
  }
}
static void fishing_feedback(void) {
  static D seed,tick;
  bool change=page!=PLAY || s.seed!=seed || s.tick-tick>24;
  seed=s.seed; tick=s.tick;
  for(int id=0;id<N;id++) {
    Player *p=s.p+id;
    Landing *fx=catchFx+id;
    Angler ang=s.anglers[id],before=fx->prior;
    bool ready=page==PLAY && present_player(id) && !s.loss && !training && !sky.active;
    if (change || !ready) fx->live=fx->ready=false;
    if (fx->ready) {
      bool hear=me==id;
      if (ang.timer && !before.timer) {
        fx->live=false;
        splash_line(float_pos(ang.cell),9,false);
        if (hear) {
          cue(FXClick,.31f,.85f,0);
          cue(FXWater,.63f,.94f,43);
        }
      }
      if (before.timer>REEL_TICKS && ang.timer && ang.timer<=REEL_TICKS) {
        splash_line(float_pos(ang.cell),12,false);
        if (hear) {
          cue(FXWater,.8f,1.38f,0);
          cue(FXChink,.65f,1.4f,60);
        }
      }
      if (before.timer && !ang.timer && ang.fish>before.fish && s.tides.bag[id].recent) {
        fx->kind=(s.tides.bag[id].recent&~LAND_GOLD)-1;
        fx->gold=(s.tides.bag[id].recent&LAND_GOLD)!=0;
        fx->source=add(float_pos(before.cell),v(0,.244f,0));
        fx->end=add(eyes(p),add(mul(dir(p),.86f),v(-.245f*cosf(p->yaw),-.14f,-.245f*sinf(p->yaw))));
        fx->born=tick; fx->live=true;
        splash_line(fx->source,fx->gold ? 23 : 15,fx->gold);
        if (hear) {
          cue(FXWater,.8f,.83f,0);
          cue(FXClick,.28f,1.19f,56);
          cue(FXClick,.25f,1.46f,88);
          if (fx->gold) {
            cue(FXSetGlass,.58f,1.18f,72);
            cue(FXChink,.61f,1.44f,155);
            cue(FXChink,.47f,1.88f,248);
          }
          cue(FXPack,.57f,1.2f,402);
        }
      } else if (hear && before.timer && !ang.timer) cue(FXBack,.28f,.79f,0);
    }
    fx->ready=ready;
    fx->prior=ang;
  }
}
static void fishing_scene(Player *cam) {
  Lens l=lens(cam);
  for(int id=0;id<N;id++) {
    Landing *fx=catchFx+id;
    if (!fx->live) continue;
    D ticks=s.tick-fx->born;
    if (ticks>=18 || dist(fx->end,eyes(s.p+id))>3.6f) { fx->live=false;continue; }
    float u=(ticks+poseFraction)/18.f;
    V reach=add(fx->end,mul(fx->source,-1));
    V q=add(fx->source,mul(reach,u));
    q.y+=1.86f*u*(1-u);
    if (terrain_overlap(q,(Body){.296f,-.178f,.205f})) { fx->live=false;continue; }
    if (!fish_visible(l,q,16) || dist(l.eye,q)<.5f) continue;
    float yaw=atan2f(reach.x,-reach.z)+.4f+1.65f*u;
    float pitch=atan2f(reach.y+1.86f*(1-2*u),hypotf(reach.x,reach.z)+.1f);
    float size=.46f*(1-smooth(limit((u-.76f)/.24f,0,1)));
    Joint fish=bank(pivot(upright(q,yaw),0,0,0,pitch*.65f),.22f*sinf(11*u));
    actorStep=hd ? 0 : 2;
    specimen(l,fish,fx->kind,u*13,size,true);
    actorStep=0;
  }
}
