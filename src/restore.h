#pragma once
static D available_trails(const State *t) {
  if (t->court[0] && !t->trails) return 0;
  return ALL_TRAILS & ~home_projects(t);
}
// The first islands grew their cedars immediately in row order. A low
// canopy could cover the next sapling. Keep that order, snow and all,
// to distinguish harvested branches and mined air from natural openings.
static void classic_home(HomeSite *site) {
  D seed=site->state->seed,seq=seed;
  memset(site->blocks,0,HOME_CELLS);
  geology(site->blocks,site->height,seed,VALE,&seq);
  for(int z=3;z<HOME_SIDE-3;z++) for(int x=3;x<HOME_SIDE-3;x++) {
    int h=site->height[x+z*HOME_SIDE],m=site->blocks[home_cell(x,h-1,z)];
    if ((abs(x-64)<6 && abs(z-64)<8) || (m!=GRASS && m!=SNOW && m!=ROSE)) continue;
    D r=noise(x,z,seed+19);
    if (r%39==0) {
      for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) for(int t=-1;t<=1;t++)
        if (abs(a)+abs(b)+abs(t)<=3)
          home_put(site,x+a,h+4+t,z+b,t==1 && m==SNOW ? SNOW : LEAF);
      for(int j=0;j<4;j++) home_put(site,x,h+j,z,LOG);
    } else if (r%46==0) home_put(site,x,h,z,BUSH);
  }
  shrines(site);
}
// A few islands with Fern were made between the arrival of the roads
// and the courts. They have no road flag. On that generation leave a
// discovered causeway in place, including any gaps the crew has made.
static bool classic_roads(const U *data,int w) {
  // A single plank from a player's cabin must not masquerade as four
  // historic roads. Look for repeated three-wide paving on two spurs.
  // Gaps and harvested lamps are common on a lived-in island.
  int spurs=0;
  for(int i=0;i<4;i++) {
    int step=outward(i),rows=0;
    for(int z=64+2*step;z!=pz[i]-3*step;z+=step) {
      for(int y=15;y<34;y++) {
        const U *r=data+px[i]+z*w+y*w*w;
        if((*r==TILES || *r==BOARD) && (r[-1]==BLOCK || r[-1]==BOARD) &&
            (r[1]==BLOCK || r[1]==BOARD)) { rows++;break; }
      }
    }
    if(rows>=6 && ++spurs>=2) return true;
  }
  return false;
}
// Assemble either the historical map or the proposed map, starting
// from the same old geology and vegetation. Mark only the footprint
// of a requested addition, including headroom that must stay clear.
static void home_landmarks(HomeSite *site,D before,D add,bool roads,bool ore) {
  D chosen=before|add;
  D restored=site->state->trails|add;
  if(chosen&ADD_TOWNS) {
    site->owner=add&ADD_TOWNS;
    villages(site,restored&ADD_TOWNS);
  }
  if(chosen&ADD_LAGOON) {
    site->owner=add&ADD_LAGOON;
    lagoon(site);
  }
  if(chosen&ADD_GROVE) {
    site->owner=add&ADD_GROVE;
    grove(site);
  }
  if(roads || (chosen&ADD_COURTS)) {
    site->owner=roads ? 0 : add&ADD_COURTS;
    seal_roads(site);
  }
  if(chosen&ADD_COURTS) {
    site->owner=add&ADD_COURTS;
    for(int i=0;i<4;i++) build_court(site,i,true);
    for(int i=0;i<4;i++) waystation(site,i);
  }
  if(chosen&ADD_ROOSTS) {
    site->owner=add&ADD_ROOSTS;
    carve_roosts(site,ore || (restored&ADD_ROOSTS));
  }
  site->owner=0;
}
enum { TRAIL_COUNT=5 };
_Static_assert(ALL_TRAILS==(1<<TRAIL_COUNT)-1,"one row per project");
typedef struct {
  D blocked;
  U layer[HOME_AREA];
  struct { const char *reason; int cell; } issue[TRAIL_COUNT];
} TrailSurvey;
static void keep_land(TrailSurvey *r,D bits,int cell,const char *reason) {
  for(int i=0;i<TRAIL_COUNT;i++) if(bits&(1u<<i) && !r->issue[i].reason) {
    r->issue[i].cell=cell;
    r->issue[i].reason=reason;
    r->blocked|=1u<<i;
  }
}
static D new_neighbor(const State *t,int id) {
  if(id==FERN) return ADD_GROVE;
  if(id==WEST_MOTH || id==EAST_MOTH) return ADD_ROOSTS;
  if((id>=6 && id<=9) || (id==10 && t->crit[10].kind!=TRADER)) return ADD_TOWNS;
  return 0;
}
// Residents take the same roaming slots as new-world generation. Tame
// grazers and their history always outrank a suggested new landmark.
static void greet_neighbors(State *t,D add,TrailSurvey *r,D arrival[M]) {
  for(int j=0;j<M;j++) {
    D project=new_neighbor(t,j)&add;
    if(!project) continue;
    if(j<HERD && t->herd[j].order) {
      keep_land(r,project,-1,"YOUR GRAZER LIVES HERE");
      continue;
    }
    Mob *m=t->crit+j;
    if(m->kind!=1 || m->hp>3) {
      keep_land(r,project,-1,"RESIDENT LIVES HERE");
      continue;
    }
    arrival[j]=project;
    *m=(Mob){.hp=3,.a=PI};
    if(j==FERN) {
      m->kind=1;m->hp=WAITING_FERN;
      m->pos=v(GROVE_X+.5f,GROVE_Y,TRAIL_HEAD+.5f);
    } else if(project==ADD_ROOSTS) {
      m->kind=MOTH;
      m->pos=v(roost_x(j)+.5f,FLOOR_Y+.25f,FORK_Z+.5f);
    } else if(j==10) {
      m->kind=TRADER;
      m->pos=v(64.5f,18,61.5f);
    } else {
      m->kind=j%2 ? BAKER : FARMER;
      m->pos=v(lane_x(j)+.5f,18,62.5f);
    }
  }
}
typedef struct {
  U before[HOME_CELLS],after[HOME_CELLS],touched[HOME_CELLS];
  int levels[2][HOME_AREA];
} HomeDraft;
static int island_cell(int k,int w) { return w==HOME_SIDE ? k : wide_cell(k); }
// Leave the four original pillars, lamp or collected seal untouched.
// If a crew already claimed a shrine, its new trial starts lit.
static void link_shrines(const U *data,const State *t,HomeDraft *d,TrailSurvey *r) {
  int w=side_of(t),claimed=0;
  for(int i=0;i<4;i++) {
    int k=home_cell(px[i],t->court[i],pz[i]);
    if(data[island_cell(k,w)]==RELIC) continue;
    claimed++;
    for(int n=1;n<=(i==ECHO ? 3 : 1);n++)
      d->after[bell_cell(t,HOME_SIDE,i,n)]=AWAKENED;
  }
  if(claimed!=t->seals) keep_land(r,ADD_COURTS,-1,"CHECK ORIGINAL SEALS");
}
static bool can_perch(const State *t,int j,bool sleeping) {
  const Mob *m=t->crit+j;
  if(m->kind==2) {
    if(j==GUARDIAN && t->hunt.area) return false;
    // Beyond 28 blocks an ordinary wisp is eligible for a natural
    // respawn. Never break a chase or move a wisp into chase range.
    for(int i=0;i<N;i++) if(!sleeping && dist(m->pos,t->p[i].pos)<=28) return false;
    return true;
  }
  return m->kind==1 && m->hp<=3 && (j>=HERD || !t->herd[j].order);
}
static Body crew_body(const State *t,int i) {
  return t->far.sailing[i] ? boardBody : t->railway.cart[i].tie ? cartBody : person;
}
// The work image belongs to this one preview or this one locked copy.
// Every refusal discards it. Never swap the global world, player or W.
static const char *restore_trails(State *t,U *data,D add,TrailSurvey *report) {
  if(!add || (add&~available_trails(t))) return "CHOOSE MISSING TRAILS";
  HomeDraft *d=calloc(1,sizeof *d);
  if(!d) return "NOT ENOUGH MEMORY";
  int w=side_of(t);
  D before=home_projects(t);
  bool roads=(before&ADD_GROVE) && !(t->trails&ADD_GROVE) && classic_roads(data,w);
  State old=*t,proposed=*t;
  HomeSite source={.blocks=d->before,.height=d->levels[0],.state=&old};
  HomeSite proposal={.blocks=d->after,.height=d->levels[1],.state=&proposed,.touch=d->touched};
  classic_home(&source);
  memcpy(d->after,d->before,HOME_CELLS);
  memcpy(proposal.height,source.height,sizeof d->levels[0]);
  home_landmarks(&source,before,0,roads,false);
  home_landmarks(&proposal,before,add,roads,false);
  TrailSurvey r={0};
  if(add&ADD_LAGOON) t->lagoon=1;
  if(add&ADD_COURTS) {
    for(int i=0;i<4;i++) {
      t->court[i]=proposed.court[i];
      t->parcel[i]=island_cell(proposed.parcel[i],w);
    }
    link_shrines(data,t,d,&r);
  }
  bool sleeping=t->won || t->mode==1 || t->mode==2 ||
                sun_at(t->tick/(t->far.rules&LONG_DAYS ? 2 : 1))>=.36f;
  D arrival[M]={0},move[M]={0};
  greet_neighbors(t,add,&r,arrival);
  for(int k=0;k<HOME_CELLS;k++) {
    D project=d->touched[k];
    if(!project) continue;
    int cell=island_cell(k,w),from=data[cell],to=d->after[k];
    if(from==to) continue;
    if(from!=d->before[k]) {
      keep_land(&r,project,k,"EDIT");
      continue;
    }
    int x=k%HOME_SIDE,z=k/HOME_SIDE%HOME_SIDE,y=k/HOME_AREA;
    bool drop=solid(from) && !solid(to);
    for(int i=0;i<N;i++) {
      Player *p=t->p+i;
      Body b=crew_body(t,i);
      if(drop) b.low-=.08f;
      if(in_cell(p->pos,b,x,y,z) ||
         (p->homeX==x && p->homeZ==z && y>=p->homeY-1 && y<=p->homeY+1) ||
         (p->mine && p->aim==cell) || (t->anglers[i].cell==cell && t->anglers[i].timer))
        keep_land(&r,project,k,"CREW");
    }
    for(int j=0;j<M;j++) {
      if(arrival[j]) continue;
      const Mob *m=t->crit+j;
      if(j<HERD && t->herd[j].order) {
        const Bond *b=t->herd+j;
        D tile=paw_id(x,y,z),above=paw_id(x,y+1,z);
        if((tile && (tile==b->home || tile==b->leg || tile==b->scent)) ||
           (above && (above==b->home || above==b->leg || above==b->scent)))
          keep_land(&r,project,k,"FRIEND");
      }
      if(!(drop || solid(to) || to==SEA) ||
         !in_cell(m->pos,(Body){.46f,drop ? -.08f : 0,1.85f},x,y,z)) continue;
      if(can_perch(t,j,sleeping)) move[j]|=project;
      else keep_land(&r,project,k,m->kind==2 ? "SAVE BY DAY" : "RESIDENT");
    }
    if(report) r.layer[k%HOME_AREA]=project;
    data[cell]=to;
  }
  free(d);
  for(int j=0;j<M;j++) if(arrival[j]) {
    const Mob *m=t->crit+j;
    V q=m->pos;
    int k=home_cell(fl(q.x),fl(q.y),fl(q.z));
    int floor=island_cell(k,w)-w*w;
    if(!solid(data[floor]) || data[floor+w*w]!=AIR || data[floor+2*w*w]!=AIR)
      keep_land(&r,arrival[j],k,"PATH");
    for(int i=0;i<LODGERS;i++) if(t->guests[i].desk &&
        overlaps(q,body(m),perch(t->guests[i].desk),perchBody))
      keep_land(&r,arrival[j],k,"LODGE GUEST");
    for(int i=0;i<N;i++) if(overlaps(q,body(m),t->p[i].pos,crew_body(t,i)))
      keep_land(&r,arrival[j],k,"CREW");
    for(int i=0;i<M;i++) if(i!=j && overlaps(q,body(m),t->crit[i].pos,body(t->crit+i))) {
      if(!arrival[i] && can_perch(t,i,sleeping)) move[i]|=arrival[j];
      else keep_land(&r,arrival[j],k,"RESIDENT");
    }
  }
  for(int j=0;j<M;j++) if(move[j] && (!wildlife_perch(t,data,j) || !can_perch(t,j,sleeping)))
    keep_land(&r,move[j],-1,"WILDLIFE NEEDS ROOM");
  if(!valid_rooms(t,(BlockRead){.blocks=data})) keep_land(&r,add,-1,"OCCUPIED LODGE");
  t->trails|=add;
  if(report) *report=r;
  return r.blocked ? "TRAILS BLOCKED   SELECT TO REVIEW" : NULL;
}
