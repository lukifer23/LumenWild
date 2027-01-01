#pragma once
static bool hearth_shelter(V pos);
static bool glance(Player *p,int i);
static bool reward_foe(Player *p,Mob *m);
// R2 has its own reach. L2, trading and picking blocks continue to use
// their ordinary short, exact rays. Friendly explorers block the beam.
static int strike_contact(Player *p,int id,int j) {
  if (j>=0) {
    V o=eyes(p),d=dir(p);
    if (clip_friends(id,o,d,4)<4) {
      float t=target_range(o,d,s.crit+j,4);
      if (t<0 || clip_friends(id,o,d,t)<t) return -1;
    }
    return j;
  }
  if (s.journey.charm[id].equipped!=STAR_ROD || !spirits_about()) return -1;
  V o=eyes(p),d=dir(p);
  float stop=trace(o,d,SPARK_RANGE,BODY_RAY).t;
  j=victim(p,clip_friends(id,o,d,stop));
  return j>=0 && s.crit[j].kind==2 ? j : -1;
}
static int attack_target(Player *p,Hit hit) {
  return strike_contact(p,p-s.p,aimed_mob(p,hit));
}
static void reward_spirit(Player *p,Mob *m) {
  if (raid_spoils(p,m)) return;
  if (m->kind==2 && reward_foe(p,m)) return;
  int drop=m->kind==1 ? WOOL : STAR;
  int old=p->inv[drop],berries=p->inv[BUSH];
  give(p,drop,2);
  give(p,BUSH,1);
  p->score+=20;
  m->wait=1300;
  char reward[44];
  int n=p->inv[drop]-old;
  bool fruit=p->inv[BUSH]>berries;
  if (n) snprintf(reward,sizeof reward,"+20 SCORE   +%d %s%s",n,names[drop],fruit ? "   +1 BERRY" : "");
  else snprintf(reward,sizeof reward,"+20 SCORE   %s",fruit ? "+1 BERRY" : "PACK FULL");
  msg(p,reward);
}
static bool push_blocked(Mob *m,V q) {
  return mob_blocked(m,q) || get(q)==SEA || (m->kind==2 && hearth_shelter(q));
}
static void land_blow(Player *p,int j,int points,int push,float angle) {
  Mob *m=&s.crit[j];
  if (!visible_mob(m) || m->kind>2 || fern(j) || companion(j)) return;
  if (guardian_id(j)) {
    if (!challenging(p-s.p) || !in_arena(p)) { msg(p,"JOIN FROM THE GUARDIAN JOURNAL"); return; }
    if (s.hunt.phase==WEAK) points++;
    else points=1;
    s.hunt.points[p-s.p]=min(m->hp,points);
    push=0;
  }
  if (m->kind==2 && !guardian_id(j)) {
    if (glance(p,j)) return;
    if (gifted(p-s.p,EMBERFALL)) points++;
    if (s.wild.breed[j]==BRUTE) push=0;
  }
  Impact *hit=&s.impact[p-s.p];
  hit->target=j+1;
  hit->hitTick=s.tick;
  m->hp=max(0,m->hp-points);
  if (on_watch() && guard_row(j)) watchRun.taunt[j-FIRST_WISP]=72;
  if (!guardian_id(j)) m->a=angle;
  m->wait=8;
  V move=v(.105f*sinf(angle),0,-.105f*cosf(angle));
  for (int n=0;n<push;n++) {
    V q=add(m->pos,move);
    // The endpoints can straddle a corner while both are clear.
    // The horizontal step is narrower than any collider. Its two
    // other corners complete the swept box for this short impulse.
    if (push_blocked(m,q) || ((q.x!=m->pos.x && q.z!=m->pos.z) &&
        (push_blocked(m,v(q.x,q.y,m->pos.z)) || push_blocked(m,v(m->pos.x,q.y,q.z))))) break;
    m->pos=q;
  }
  if (m->hp<=0) {
    if (guardian_id(j)) hunt_finished();
    else reward_spirit(p,m);
  }
}
static V spirit_center(Mob *m) { return add(m->pos,v(0,guardian_id(GUARDIAN) && m==s.crit+GUARDIAN ? .91f : .68f,0)); }
// Stop at the first surface or body. A new wall, player or resident
// entering a flight path after launch can intercept a travelling spark.
static float light_path(int owner,V eye,V delta,int skip,float end,int *contact) {
  float limitD=clip_friends(owner,eye,delta,trace(eye,delta,end,BODY_RAY).t);
  *contact=-1;
  if (limitD<=0) return 0;
  for (int j=0;j<M;j++) {
    Mob *m=&s.crit[j];
    if (j==skip || !visible_mob(m)) continue;
    float t=target_range(eye,delta,m,limitD);
    if (t<0) continue;
    limitD=t;
    *contact=j;
  }
  return limitD;
}
// Recovery is shared by the authoritative action and both combat meters.
// The Bell, Rod and Echo upgrades only affect spirits.
static int strike_period(int id,bool spirit) {
  if (!spirit) return 10;
  int skill=s.journey.charm[id].equipped;
  return skill==STAR_ROD ? 15 : skill==GALE_BELL ? 13 : relic_on(id,ECHO) ? 7 : 10;
}
static void spirit_strike(Player *p,int target) {
  int id=p-s.p;
  Charm *f=s.journey.charm+id;
  bool spirit=s.crit[target].kind==2;
  int skill=spirit ? f->equipped : PLAIN;
  int period=strike_period(id,spirit);
  if (skill==STAR_ROD) {
    if (f->flight) return;
    if (!strncmp(p->note,"SPARK ",6)) p->ttl=0;
    f->spark=f->tail=eyes(p);
    f->target=target+1;
    f->flight=SPARK_TICKS;
    f->burst=0;
    f->flash=12;
    p->cool=period;
    return;
  }
  p->cool=period;
  if (skill==GALE_BELL) {
    f->flash=12;
    V o=eyes(p),forward=dir(p);
    // Decide the full fan before moving any creature. A second target
    // behind the first one or around a corner stays out of reach.
    int caught[M],n=0;
    for (int j=0;j<M;j++) {
      Mob *m=&s.crit[j];
      if (target==j || m->kind!=2 || !visible_mob(m)) continue;
      V d=add(spirit_center(m),mul(o,-1));
      float ds=dot(d,d),ahead=dot(d,forward);
      if (ds>16 || ahead<=0 || ahead*ahead<.32f*ds) continue;
      int who;
      if (light_path(id,o,d,j,1,&who)>=1) caught[n++]=j;
    }
    for(int k=0;k<n;k++) {
      V d=add(s.crit[caught[k]].pos,mul(p->pos,-1));
      land_blow(p,caught[k],2,9,atan2f(d.x,-d.z));
    }
    land_blow(p,target,2,9,p->yaw);
    if (n) {
      char note[44];
      snprintf(note,sizeof note,"GALE BELL   %d WISPS HIT",n+1);
      msg(p,note);
    }
    return;
  }
  bool echo=relic_on(id,ECHO) && spirit;
  if (echo) s.hunt.relic[id].echo=12;
  land_blow(p,target,(p->inv[PICK] ? 3 : 1)+echo,4,p->yaw);
}
static bool repel(Player *p) {
  Charm *f=&s.journey.charm[p-s.p];
  if (f->equipped!=TIDE_WARD || f->guard) return false;
  f->guard=WARD_TICKS;
  f->ripple=15;
  p->hurt=14;
  msg(p,"TIDE WARD   HIT BLOCKED");
  return true;
}
static void charm_tick(Player *p) {
  int id=p-s.p;
  Charm *f=&s.journey.charm[id];
  if (!f->known) return;
  if (f->guard) f->guard--;
  if (f->flash) f->flash--;
  if (f->ripple) f->ripple--;
  if (f->burst) f->burst--;
  if (!f->flight) return;
  Mob *m=&s.crit[f->target-1];
  if (m->kind!=2 || !visible_mob(m)) { f->flight=0; f->burst=8; return; }
  V d=add(spirit_center(m),mul(f->spark,-1));
  float length=sqrtf(dot(d,d));
  float step=length>.76f ? .76f/length : 1;
  int who;
  float advance=light_path(id,f->spark,d,-1,step,&who);
  f->tail=f->spark;
  f->spark=add(f->spark,mul(d,advance));
  f->flight--;
  if (who>=0 || advance<step || !f->flight) {
    f->burst=12;
    f->flight=0;
    if (who>=0 && s.crit[who].kind==2) land_blow(p,who,2,3,atan2f(d.x,-d.z));
    else if (who>=0) msg(p,"SPARK STOPPED   FRIEND IN THE WAY");
    else msg(p,"SPARK FIZZLED");
  }
}
