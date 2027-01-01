#pragma once
#include "sim.h"
#include <sys/file.h>
#include <stddef.h>
#define PREVIOUS_MAGIC 0x344e574cU
#define GLOW_MAGIC 0x354e574cU
#define ISLAND_MAGIC 0x364e574cU
#define SKY_MAGIC 0x374e574cU
#define COAST_MAGIC 0x384e574cU
#define CHARM_MAGIC 0x394e574cU
#define HUNT_MAGIC 0x414e574cU
#define FIELD_MAGIC 0x424e574cU
#define NAME_MAGIC 0x434e574cU
#define HARBOR_MAGIC 0x444e574cU
#define TIDE_MAGIC 0x454e574cU
#define HERD_MAGIC 0x464e574cU
#define RAIL_MAGIC 0x474e574cU
#define COOK_MAGIC 0x484e574cU
#define TRAIL_MAGIC 0x494e574cU
#define LIGHT_MAGIC 0x4a4e574cU
#define BRACE_MAGIC 0x4b4e574cU
#define SONG_MAGIC 0x4c4e574cU
#define LODGE_MAGIC 0x4d4e574cU
#define RUN_MAGIC 0x4e4e574cU
#define REEF_MAGIC 0x4f4e574cU
#define POST_MAGIC 0x504e574cU
#define MOON_MAGIC 0x514e574cU
#define DARK_MAGIC 0x524e574cU
#define LAND_MAGIC 0x534e574cU
#define UNDER_MAGIC 0x544e574cU
#define MAGIC 0x554e574cU
_Static_assert(offsetof(State,cook)==3220,"preserve v16 body");
_Static_assert(offsetof(State,trails)==3272,"preserve v17 body");
_Static_assert(offsetof(State,railway)==3088,"preserve v15 body");
_Static_assert(offsetof(State,herd)==2848,"preserve v14 body");
_Static_assert(offsetof(State,tides)==2704,"preserve v13 body");
_Static_assert(offsetof(State,cloud)==2516,"preserve v12 body");
_Static_assert(offsetof(State,name)==2500,"preserve v11 body");
_Static_assert(offsetof(State,book)==2488,"preserve v10 body");
_Static_assert(offsetof(State,far)==2196,"preserve v7 body");
#ifdef LW_TEST_PORT
#define PORT LW_TEST_PORT
#else
#define PORT 36470
#endif
_Static_assert(offsetof(State,lightworks)==3276 && offsetof(State,brace)==3280,"preserve v18 and v19 bodies");
_Static_assert(sizeof(Sunbrace)==12 && offsetof(State,songs)==3328,"v20 Sunbraces");
_Static_assert(offsetof(State,guests)==3616,"v21 song book");
_Static_assert(offsetof(State,runs)==3696,"v22 lodge register");
_Static_assert(offsetof(State,reef)==4004,"v23 bell courses");
_Static_assert(offsetof(State,posts)==4080,"v24 turtle coves");
_Static_assert(sizeof(TrailPost)==28 && sizeof(Letter)==32 && offsetof(State,hollow)==4416,"v25 signed posts");
_Static_assert(sizeof(MoonGame)==16 && offsetof(State,wild)==4564,"v26 Moonwing Hollows");
_Static_assert(sizeof(Glob)==28 && sizeof(Wilds)==188 && offsetof(State,land)==4752,"v27 dark creatures");
_Static_assert(sizeof(Land)==12 && offsetof(State,under)==4764,"v28 new shores");
_Static_assert(sizeof(Under)==76 && offsetof(State,raid)==4840,"v29 Underway");
_Static_assert(sizeof(TrapShot)==8 && sizeof(Raid)==436 && sizeof(State)==5276,"v30 night raids");
#define WIRE_REV 53
enum { BASIC_CMD=offsetof(Cmd,surface), QUOTED_CMD=offsetof(Cmd,design),
       BELT_CMD=QUOTED_CMD+8, VISIT_CMD=QUOTED_CMD+sizeof(((Cmd*)0)->meeting), SONG_CMD=QUOTED_CMD+sizeof(Song) };
_Static_assert(BASIC_CMD==32 && QUOTED_CMD==36 && BELT_CMD==44 && VISIT_CMD==44 && SONG_CMD==108 && sizeof(Cmd)==160,"control message sizes");
_Static_assert(offsetof(State,hunt)==2388,"preserve v9 body");
_Static_assert(offsetof(State,journey)==2260,"preserve v8 body");
// A host sends a tick as one message so a guest who takes a copy can
// never capture the first half of a build with the final inventory.
#define WIRE_EDITS TICK_EDITS
_Static_assert(WIRE_EDITS<=255,"edit count byte");
#define CAP (MAX_CELLS * 2 + 16384)
typedef struct {
  D magic, len, sum, type;
} Head;
static U packet[CAP], work[MAX_CELLS];
static D digest(const U *p, int n) {
  D a = 2166136261u;
  while (n--)
    a = (a ^ *p++) * 16777619;
  return a;
}
static int pack(U *to, const U *b, int n) {
  int a = 0;
  for (int i = 0; i < n;) {
    int j = i + 1;
    while (j < n && j - i < 255 && b[i] == b[j])
      j++;
    to[a++] = j - i;
    to[a++] = b[i];
    i = j;
  }
  return a;
}
static bool unpack(U *a, int n, U *out, int len) {
  if (n % 2)
    return false;
  int j = 0;
  for (int i = 0; i < n; i += 2) {
    if (a[i] == 0 || j + a[i] > len)
      return false;
    memset(out + j, a[i + 1], a[i]);
    j += a[i];
  }
  return j == len;
}
static int wrap(int kind, int n) {
  Head h = {MAGIC, n, digest(packet + 16, n), kind};
  memcpy(packet, &h, 16);
  return n + 16;
}
// A saved state is a prefix of State followed by compressed terrain.
// Keep recognition, length and the upgrade archive suffix together.
// Pre-1.8 islands retain an independent copy on their first normal save.
typedef struct { D magic; int bytes; const char *upgrade; } SaveFormat;
static const SaveFormat save_formats[]={
  {PREVIOUS_MAGIC,offsetof(State,trust),NULL},
  {GLOW_MAGIC,    offsetof(State,anglers),NULL},
  {ISLAND_MAGIC,  offsetof(State,court),NULL},
  {SKY_MAGIC,     offsetof(State,far),NULL},
  {COAST_MAGIC,   offsetof(State,journey),NULL},
  {CHARM_MAGIC,   offsetof(State,hunt),"31"},
  {HUNT_MAGIC,    offsetof(State,book),"33"},
  {FIELD_MAGIC,   offsetof(State,name),"34"},
  {NAME_MAGIC,    offsetof(State,cloud),"35"},
  {HARBOR_MAGIC,  offsetof(State,tides),"35"},
  {TIDE_MAGIC,    offsetof(State,herd),"37"},
  {HERD_MAGIC,    offsetof(State,railway),"38"},
  {RAIL_MAGIC,    offsetof(State,cook),"40"},
  {COOK_MAGIC,    offsetof(State,trails),"41"},
  {TRAIL_MAGIC,   offsetof(State,lightworks),"42"},
  {LIGHT_MAGIC,   offsetof(State,brace),"43"},
  {BRACE_MAGIC,   offsetof(State,songs),"45"},
  {SONG_MAGIC,    offsetof(State,guests),"46"},
  {LODGE_MAGIC,   offsetof(State,runs),"47"},
  {RUN_MAGIC,     offsetof(State,reef),"48"},
  {REEF_MAGIC,    offsetof(State,posts),"50"},
  {POST_MAGIC,    offsetof(State,hollow),"51"},
  {MOON_MAGIC,    offsetof(State,wild),"53"},
  {DARK_MAGIC,    offsetof(State,land),"56"},
  {LAND_MAGIC,    offsetof(State,under),"57"},
  {UNDER_MAGIC,   offsetof(State,raid),"58"},
  {MAGIC,         sizeof(State),"61"}
};
static const SaveFormat *save_format(D magic) {
  for(int i=LEN(save_formats)-1;i>=0;i--)
    if(save_formats[i].magic==magic) return save_formats+i;
  return NULL;
}
static int state_size(D magic) {
  const SaveFormat *f=save_format(magic);
  return f ? f->bytes : 0;
}
typedef int (*TerrainEncoder)(U *,const U *,int);
static int encode_checkpoint(U *out,const State *state,const U *blocks,TerrainEncoder encode) {
  // Keep compact saves byte-compatible with 2.0. The worker receives
  // its own state and never reads the current map's dimensions.
  static const Journey empty;
  bool extended=memcmp(&state->journey,&empty,sizeof empty)!=0;
  bool hunt=state->hunt.entered!=0;
  bool fieldwork=studied(&state->book)>0;
  bool recent=state->name[0]!=0;
  bool airborne=state->cloud.site[0]!=0;
  static const Tides noCatch;
  bool angling=memcmp(&state->tides,&noCatch,sizeof noCatch)!=0;
  static const Bond untamed[HERD];
  bool companions=memcmp(state->herd,untamed,sizeof untamed)!=0;
  D magic=state->raid.ready ? MAGIC : state->under.built ? UNDER_MAGIC : state->land.style ? LAND_MAGIC : state->wild.rules ? DARK_MAGIC : state->hollow.built ? MOON_MAGIC : have_posts(state) ? POST_MAGIC : state->reef.visited ? REEF_MAGIC : state->runs.built ? RUN_MAGIC : lodge_started(state) ? LODGE_MAGIC : has_songs(state) ? SONG_MAGIC : has_brace(state) ? BRACE_MAGIC :
          state->lightworks ? LIGHT_MAGIC : state->trails ? TRAIL_MAGIC : dishes_served(state) ? COOK_MAGIC :
          state->railway.kind ? RAIL_MAGIC : companions ? HERD_MAGIC :
          angling ? TIDE_MAGIC : airborne ? HARBOR_MAGIC : recent ? NAME_MAGIC :
          fieldwork ? FIELD_MAGIC : hunt ? HUNT_MAGIC : extended ? CHARM_MAGIC :
          state->far.layout ? COAST_MAGIC : SKY_MAGIC;
  int bytes=state_size(magic);
  memcpy(out+16,state,bytes);
  int n=bytes+encode(out+16+bytes,blocks,volume_of(state));
  Head h={magic,n,digest(out+16,n),10};
  memcpy(out,&h,16);
  return n+16;
}
static int checkpoint_bytes(U *out,const State *state,const U *blocks) {
  return encode_checkpoint(out,state,blocks,pack);
}
static int snapshot(int slot) {
  U *a = packet + 16;
  memcpy(a, &s, sizeof s);
  return wrap(10 + slot, sizeof s + pack(a + sizeof s, world, SZ));
}
static bool finiteV(V p,int width) {
  return p.x >= 0 && p.x < width && p.z >= 0 && p.z < width && p.y >= 0 && p.y < H;
}
static bool valid_brace(const Sunbrace *f) {
  static const Sunbrace empty;
  if(!f->worn) return !memcmp(f,&empty,sizeof *f);
  if(f->worn!=1 || f->reserved || f->perfect>f->catches || f->cool>BRACE_WAIT ||
     f->window>BRACE_OPEN || (f->window && f->cool!=BRACE_WAIT-BRACE_OPEN+f->window) ||
     f->grade>2 || f->flash>BRACE_SPARK || f->target>M) return false;
  if(!f->flash) return !f->grade && !f->target;
  if(f->flash>f->cool || (f->grade==2 && f->flash!=f->cool)) return false;
  return !f->window && f->target && f->grade && f->catches && (f->grade!=2 || f->perfect);
}
static bool valid_ports(const State *t) {
  const Harbors *f=&t->cloud;
  static const Harbors empty;
  if (!f->site[0]) return !memcmp(f,&empty,sizeof *f);
  if (!t->far.layout || t->far.layout>GEOLOGIES || f->won>7) return false;
  for(int i=0;i<SHORES;i++) {
    const Mob *m=f->guide+i;
    if (f->site[i]<1 || f->site[i]>4 || f->best[i]>2592000u+60u*255 || !!(f->won&(1<<i))!=!!f->best[i] ||
        m->kind!=TRADER || m->hp!=3 || !finiteV(m->pos,WIDE_SIDE) || m->pos.y!=16 ||
        !isfinite(m->a) || (unsigned)m->wait>120) return false;
    int x=fl(m->pos.x),z=fl(m->pos.z);
    if (shore_id(x,z)!=i || abs(shore_u(i,x,z)-64)!=2 ||
        shore_d(i,x,z)<10 || shore_d(i,x,z)>16) return false;
  }
  for(int j=0;j<N;j++) {
    const CloudRun *r=f->run+j;
    if(r->reward>3 || r->record>1 || r->returning>1 || (r->returning && !r->slide) || (!r->finished && (r->reward || r->record)) ||
       r->isle>SHORES || r->flying>1 || r->time>2592000u || r->breath>180 || r->wait>45 || r->flash>24 || r->heat>15 || r->marks>7 || r->finished>1 || r->slide>4 ||
       r->dial[0]>3 || r->dial[1]>3 || r->dial[2]>3 ||
       ((r->finished!=0)!=(r->marks==7)) || f->gust[j]>9 || f->spent[j]>65 ||
       ((f->gust[j] || f->spent[j]) && !f->won)) return false;
    if (!r->isle) {
      if (memcmp(r,&empty.run[j],sizeof *r)) return false;
    } else {
      V q=t->p[j].pos;
      if (!finiteV(q,WIDE_SIDE) || !t->p[j].hp || t->p[j].fly || t->far.sailing[j] ||
          (t->hunt.party&(1<<j)) || port_of(t,fl(q.x),fl(q.y),fl(q.z))!=r->isle-1) return false;
      int i=r->isle-1,kind=coast_kind(t->far.layout,i);
      if (r->finished && (!f->best[i] || r->slide || r->heat || r->breath || f->best[i]>course_time(r))) return false;
      if (r->reward>three_count(f->won) || (r->reward && !r->record) ||
          (kind!=GLACIER && r->slide) || (kind!=CINDER_RIFT && r->heat) ||
          (kind!=REEF && r->breath) || f->gust[j]) return false;
      if(kind==GLACIER) {
        Tile c=port_center(i,f->site[i]);
        float u=(q.x-c.x-.5f)*4,w=(q.z-c.z-.5f)*4;
        if(q.y!=SKY_FEET || fabsf(u)>32 || fabsf(w)>32 || fl(u)!=u || fl(w)!=w ||
           (((int)u%16) && !(r->slide==2 || r->slide==4)) ||
           (((int)w%16) && !(r->slide==1 || r->slide==3)) ||
           (!r->slide && rink_stop(ice_layout(t->seed),(int)u/4,(int)w/4))) return false;
      }
    }
  }
  return true;
}
#include "shellsave.h"
static bool valid_wilds(const State *t) {
  const Wilds *w=&t->wild;
  bool raid=t->raid.phase==RAID_ON;
  if (!w->rules && !raid) return !memcmp(w,&(Wilds){0},sizeof *w);
  if (w->rules>7 || (w->rules && !(w->rules&DARK_READY))) return false;
  for(int i=0;i<M;i++) {
    if (w->breed[i]>=BREEDS+raid || w->phase[i]>3 || w->timer[i]>120 || w->clang[i]>10) return false;
    if (w->breed[i] ? t->crit[i].kind!=2 || i==GUARDIAN : w->phase[i] || w->timer[i]) return false;
  }
  for(int i=0;i<N;i++) for(int j=0;j<BREEDS-1;j++) if (w->trophy[i][j]>99) return false;
  for(int j=0;j<GLOBS;j++) {
    const Glob *g=w->glob+j;
    if (g->life>90 || g->by>N || g->spare || (g->life && (g->owner<1 || g->owner>M))) return false;
    if (g->life && (!finiteV(g->pos,side_of(t)) || !isfinite(g->vel.x) || !isfinite(g->vel.y) || !isfinite(g->vel.z))) return false;
  }
  return true;
}
static bool valid_land(const State *t) {
  const Land *a=&t->land;
  if (!a->style) return !memcmp(a,&(Land){0},sizeof *a);
  if (a->style<EMBERFALL || a->style>=LANDS || !t->court[0] || t->trails ||
      a->spare[0] || a->spare[1] || a->spare[2]) return false;
  for(int i=0;i<N;i++) if (a->gift[i]>1 || a->burn[i]>BURN_EVERY) return false;
  return true;
}
static bool valid(State *t) {
  if (!valid_land(t) || !valid_under(t) || !valid_raid(t)) return false;
  if (!valid_ports(t) || !valid_halls(t)) return false;
  if (!name_ok(t->name)) return false;
  for(int i=0;i<STUDIES;i++) if (t->book.best[i]>100) return false;
  const Voyage *f=&t->far;
  unsigned side=side_of(t), volume=volume_of(t);
  const Hunt *h=&t->hunt;
  if (h->entered>15 || (h->won&~h->entered) || h->area>4 ||
      h->roster>=1<<N || (h->party&~h->roster) || (h->struck&~h->party) || h->age>HUNT_LIMIT) return false;
  if (h->area) {
    if (!h->party || !t->court[h->area-1] || !(h->entered&(1<<(h->area-1))) ||
        h->phase<ROAMING || h->phase>WEAK || !h->timer ||
        h->timer>(h->phase==ROAMING ? 35 : h->phase==WINDUP ? charge_time[h->area-1] :
                  h->phase==RELEASING ? cast_time[h->area-1] : 40) ||
        h->capacity!=62+14*(h->area-1)+22*(__builtin_popcount(h->roster)-1) || t->crit[GUARDIAN].kind!=2 ||
        t->crit[GUARDIAN].hp<=0 || t->crit[GUARDIAN].hp>h->capacity ||
        !finiteV(h->mark,side) || !finiteV(h->origin,side)) return false;
  } else if (h->party || h->roster || h->phase || h->timer || h->age || h->capacity) return false;
  for(int i=0;i<4;i++) {
    if (((h->entered&(1<<i)) && !t->court[i]) || h->best[i]>HUNT_LIMIT || (!!h->best[i]!=!!(h->won&(1<<i)))) return false;
  }
  for(int i=0;i<N;i++) {
    const Relics *r=h->relic+i;
    if (h->points[i]>5 || (r->off&~h->won) || r->leap>1 || r->briar>BRIAR_WAIT ||
        r->burst>15 || r->saved>25 || r->bubbles>15 || r->echo>15 || h->vitality[i]>3 ||
        (!!h->vitality[i]!=!!(h->party&(1<<i))))
      return false;
  }
  if (f->layout>GEOLOGIES || f->rules>WORLD_RULES || f->corner>15 ||
      f->visits>7 || f->lights>7 || f->restored>1) return false;
  if (!f->layout && memcmp(f,&(Voyage){0},sizeof *f)) return false;
  for (int i=0;i<SHORES;i++)
    if (f->trials[i]>7 || f->drums[i]>7 ||
        (f->trials[i] && !(f->visits&(1<<i))) ||
        ((f->lights&(1<<i)) && f->trials[i]!=7) ||
        ((f->drums[i]==7)!=!!(f->trials[i]&(1<<PRISMS)))) return false;
  if (f->restored!=(f->lights==7)) return false;
  for (int i=0;i<N;i++)
    if ((t->waypoint[i] && (f->corner&(1<<i))) ||
        f->sailing[i]>1 || f->moored[i]>SHORES || f->gate[i]>=LEN(channel) ||
        f->wake[i]>SKIFF_RAMP || f->boosts[i]>DASH_RECHARGE ||
        (!f->sailing[i] && (f->boosts[i] || f->wake[i] || f->time[i])) ||
        (!f->time[i] && f->gate[i]) || f->time[i]>COUNTDOWN+RACE_CUTOFF ||
        f->best[i]>RACE_CUTOFF) return false;
  for (int i=0;i<4;i++)
    if (t->parcel[i]>=volume || (t->court[i] && (t->court[i]<17 || t->court[i]>(t->land.style==EMBERFALL ? 40 : 33)))) return false;
  for(int i=0;i<SONGS;i++) {
    const Song *a=t->songs+i;
    if(!song_contents(a) || (a->pages && !a->revision)) return false;
  }
  for (int i=0;i<N;i++)
    if ((t->outfit[i]==SHELLBACK && !swimmer_count(t)) ||
        (t->outfit[i]==SKYRUNNER && t->runs.medals!=RUN_RIBBONS) ||
        (t->outfit[i]==INNKEEPER && friends_home(t)!=LODGERS) ||
        !valid_brace(&t->brace[i]) || (t->outfit[i]==DAYBREAK && sunrise_count(t)<SUN_GOAL) ||
        t->fitted[i]>3 || t->waypoint[i]>side*side || t->outfit[i]>=LEN(outfits) ||
        (t->outfit[i]==LAMPLIGHTER && claimed_rooms(t)!=HALLS) ||
        (t->outfit[i]==PASTRY_CHEF && dishes_served(t)!=DISHES) ||
        (t->outfit[i]==MARINER && tide_count(t)<4) || (t->outfit[i]==CONDUCTOR && !line_complete(t)) ||
        t->jump[i].press>4 || t->jump[i].grace>4 || t->jump[i].held>1) return false;
  if ((unsigned)t->lagoon>1 || !valid_trails(t)) return false;
  for (int i=0;i<N;i++) {
    const Charm *c=&t->journey.charm[i];
    if (c->known>7 || c->equipped>=FOCUS_COUNT ||
        (c->equipped && !(c->known&(1<<(c->equipped-1)))) ||
        c->guard>WARD_TICKS || c->flight>SPARK_TICKS || c->target>M ||
        c->flash>12 || c->ripple>15 || c->burst>12 ||
        (c->flight && (!c->target || c->equipped!=STAR_ROD)) ||
        (c->guard && !(c->known&4)) ||
        !finiteV(c->spark,side) || !finiteV(c->tail,side)) return false;
    Impact hit=t->impact[i];
    if (hit.target>M || hit.cause>TRAP || hit.pain>10 || hit.lost>30) return false;
    FallSite site=t->lastFall[i];
    if (site.cause>TRAP || site.x>=side || site.z>=side || site.y>=H) return false;
    Angler a=t->anglers[i];
    if ((unsigned)a.cell>=volume || (unsigned)a.timer>REEL_TICKS+120 ||
        (unsigned)a.fish>99 || (unsigned)a.airUsed>AIR_TICKS) return false;
  }
  for (int i=0;i<2;i++)
    if ((unsigned)t->trust[i]>LEN(projects)) return false;
  if ((unsigned)t->pinX >= side || (unsigned)t->pinZ >= side ||
      (unsigned)t->pinTime > 900)
    return false;
  for (int i = 0; i < 6; i++)
    if ((unsigned)t->deeds[i] > (unsigned)goals[i])
      return false;
  if ((unsigned)t->mode > 3 || (unsigned)t->seals > 4)
    return false;
  for (int j = 0; j < N; j++) {
    Player *p = t->p + j;
    if (!finiteV(p->pos,side) || (unsigned)p->homeX>=side ||
        (unsigned)p->homeZ>=side || (unsigned)p->homeY>=H ||
        !isfinite(p->yaw) || !isfinite(p->pitch) || !isfinite(p->vy) ||
        p->pitch > 1.6 || p->pitch < -1.6 || p->note[43] ||
        (unsigned)p->slot >= 8 || (unsigned)p->hp > 10 ||
        (unsigned)p->food > 10)
      return false;
    for (int i = 0; i < 8; i++)
      if (p->belt[i] >= ITEMS)
        return false;
    for (int i = 0; i < ITEMS; i++)
      if ((unsigned)p->inv[i] > 999 || (unsigned)t->vault[i] > 999)
        return false;
  }
  for (int j = 0; j < M; j++)
    if (!finiteV(t->crit[j].pos,side) || !isfinite(t->crit[j].a) ||
        (t->crit[j].kind<1 || t->crit[j].kind>MOTH ||
         (t->crit[j].kind==MOTH ? ((j!=WEST_MOTH && j!=EAST_MOTH) ||
          (t->crit[j].hp!=3 && t->crit[j].hp!=4)) :
         (t->crit[j].kind>TRADER && (j<6 || j>9)))))
      return false;
  const Mob *guide=t->crit+FERN;
  if (guide->kind==1 && guide->hp>=WAITING_FERN &&
      (guide->hp>FOUND_ORE || guide->pos.x!=GROVE_X+.5f ||
       guide->pos.y!=GROVE_Y || guide->pos.z<dig_stop ||
       guide->pos.z>TRAIL_HEAD+.5f || (unsigned)guide->wait>90)) return false;
  return valid_wilds(t) && valid_moons(t) && valid_posts(t) && valid_families(t) && valid_run_book(t) && valid_lodgers(t) && valid_tides(t) && valid_herd(t) && valid_railway(t) && valid_cooking(t);
}
static bool decode(U *a, int n, State *preview, D magic) {
  State t={0};
  int bytes=state_size(magic);
  if (!bytes || n <= bytes)
    return false;
  memcpy(&t, a, bytes);
  int cells=volume_of(&t);
  if (!valid(&t) || !unpack(a + bytes, n - bytes, work, cells) || !valid_tanks(&t,work) || !valid_line_blocks(&t,work) || !valid_hall_blocks(&t,work) || !valid_under_blocks(&t,work) ||
      !valid_rooms(&t,(BlockRead){.blocks=work}) || !valid_run_tiles(&t,(BlockRead){.blocks=work}) ||
      !valid_coves(&t,(BlockRead){.blocks=work}) || !valid_post_sites(&t,(BlockRead){.blocks=work}) ||
      !valid_hollows(&t,work))
    return false;
  if (t.raid.phase && t.raid.phase<RAID_MEND && work[tile_cell(t.raid.site,side_of(&t))]!=WATCHFIRE_LIT) return false;
  int devices=0;
  for (int i = 0; i < cells; i++)
    if ((moon_tile(work[i]) && !inside_hollow(&t,i)) ||
        (track_block(work[i]) && !t.runs.built) || (raid_part(work[i]) && !t.raid.built) ||
        (work[i]==WATCHFIRE_LIT && !lit_site(&t,i)) ||
        ((work[i]==LIGHT_CACHE || work[i]==EMPTY_CACHE) && (!has_halls(&t) || (i!=vault_prize(0,side_of(&t)) &&
          i!=vault_prize(1,side_of(&t)) && i!=vault_prize(2,side_of(&t))))) ||
        (light_part(work[i]) && (!(t.lightworks&HAS_LIGHTWORKS) || ++devices>LIGHT_LIMIT)) ||
        !valid_block(work[i]) || (rail(work[i]) && !t.railway.kind))
      return false;
  if (preview) {
    *preview = t;
    return true;
  }
  s = t;
  W=side_of(&s);
  memcpy(world, work, cells);
  refresh_sky();
  return true;
}
static char savefile[640], prev[648];
static int badmain;
// Only confirm a checkpoint after the file and its directory reach
// storage. Tokens refer to a particular guest's request, never to a
// previous automatic write that happened to finish on the same frame.
enum { WRITE_BUSY=1, WRITE_FAULT=2 };
typedef struct { D tick,flags,ack[N]; } SaveStamp;
static SaveStamp stamp;
static D requested[N], awaiting;
static void checkpoint_result(bool ok, D tick, const D tokens[N]) {
  stamp.flags=ok ? 0 : WRITE_FAULT;
  if (ok) {
    stamp.tick=tick;
    memcpy(stamp.ack,tokens,sizeof stamp.ack);
  }
}
static bool movedOnLoad;
// An old binary cannot read an upgraded save. Keep the exact validated
// input until the first successful write, independent of .bak rotation.
// Browsing or inspecting an old world must never create a new archive.
typedef struct { U *data; int bytes; char path[680]; } Archive;
static Archive original;
// Only the current writer and the lock holder after it has joined may
// access this header. It describes the last validated disk generation.
static Head committedHeader;
static void release_original(void) {
  free(original.data);
  original.data=NULL;
}
static bool sync_folder(const char *dir) {
  int fd=open(dir,O_RDONLY);
  if (fd<0) return false;
  bool ok=!fsync(fd) || errno==EINVAL;
  close(fd);
  return ok;
}
static bool sync_directory(void) {
  char dir[sizeof savefile];
  strcpy(dir,savefile);
  *strrchr(dir,'/')=0;
  return sync_folder(dir);
}
static bool keep_original(Archive original) {
  if (!original.data) return true;
  FILE *old=fopen(original.path,"rb");
  if (old) {
    U buf[4096];
    bool same=true;
    for (int i=0;i<original.bytes && same;i+=sizeof buf) {
      size_t len=min((int)sizeof buf,original.bytes-i);
      same=fread(buf,1,len,old)==len && !memcmp(buf,original.data+i,len);
    }
    same=same && fgetc(old)==EOF && !ferror(old);
    fclose(old);
    return same && sync_directory();
  }
  if (errno!=ENOENT) return false;
  char tmp[700];
  snprintf(tmp,sizeof tmp,"%s.XXXXXX",original.path);
  int fd=mkstemp(tmp);
  if (fd<0) return false;
  bool ok=write(fd,original.data,original.bytes)==original.bytes && !fsync(fd);
  if (close(fd) || !ok || rename(tmp,original.path)) {
    unlink(tmp);
    return false;
  }
  return sync_directory();
}
static int loadfile(const char *name, State *preview) {
  FILE *f = fopen(name, "rb");
  if (!f)
    return errno == ENOENT ? 0 : -1;
  Head h;
  int ok = fread(&h,1,sizeof h,f)==sizeof h && save_format(h.magic) && h.type==10 &&
           h.len <= CAP - 16 && fread(packet + sizeof h, 1, h.len, f) == h.len &&
           fgetc(f) == EOF && !ferror(f) && digest(packet + sizeof h, h.len) == h.sum &&
           decode(packet + sizeof h, h.len, preview, h.magic);
  // A successful read leaves a complete validated snapshot for slot copies.
  if (ok)
    memcpy(packet, &h, sizeof h);
  fclose(f);
  return ok ? 1 : -1;
}
// A crash can leave a fully flushed .new between the two save renames.
// Prefer the committed primary. Never generate over a lone damaged save.
enum { PRIMARY=1, BACKUP, PENDING };
static const char *save_suffix(int version) {
  return version==PENDING ? ".new" : version==BACKUP ? ".bak" : "";
}
static int read_slot(const char *path,State *preview) {
  int order[]={PRIMARY,PENDING,BACKUP},status=0;
  for(int i=0;i<LEN(order);i++) {
    char file[680];
    snprintf(file,sizeof file,"%s%s",path,save_suffix(order[i]));
    int r=loadfile(file,preview);
    if (r==1) return order[i];
    if (r<0) status=-1;
  }
  return status;
}
// Keep the lock on a stable inode across primary/backup renames.
static int lockfd = -1;
#ifndef HEADLESS
#include <SDL.h>
static int finish_write(bool wait);
static bool diskFault;
static void prime_world(void);
#endif
static void closeworld(void) {
#ifndef HEADLESS
  close_builder();
  finish_write(true);
  diskFault=false;
#endif
  release_original();
  if (lockfd >= 0)
    close(lockfd);
  lockfd = -1;
  savefile[0] = 0;
  dirty = false;
  milestone=false;
}
// A crew member may have built on an absent player's last position.
// Prefer the surrounding floor without healing, changing the cot or
// forgetting why an already defeated player is waiting to respawn.
static bool clear_arrival(int id) {
  Player *p=s.p+id;
  if (down(id) || !blocked(p->pos)) return false;
  V safe;
  if(aloft(id)) {
    CloudRun *r=&s.cloud.run[id];
    if (berth_at(p,r->isle-1,&safe)) {
      port_arrival(p,safe);
      r->slide=r->returning=r->heat=r->breath=0;
      msg(p,"SPOT BLOCKED - BACK ON LAUNCH PAD");
      return true;
    }
    // A damaged launch pad cannot leave an active clock on the ground.
    sail_sky(p,0);
    if(!aloft(id)) return true;
    p->fly=r->flying;
    *r=(CloudRun){0};
    safe=spawn_position(p);
  } else if (!landing(p,fl(p->pos.x),fl(p->pos.y),fl(p->pos.z),&safe))
    safe=spawn_position(p);
  stow_cart(id);
  p->pos=safe;
  p->vy=0;
  p->mine=p->ground=0;
  cut_line(id);
  s.anglers[id].airUsed=0;
  s.jump[id]=(JumpWindow){0};
  msg(p,"SPOT BLOCKED - MOVED TO SAFE GROUND");
  return true;
}
static int open_snapshot(const char *base, int slot, int mode, D seed,
                         int expected, D checksum, bool line) {
  closeworld();
  if (!base[0] || strlen(base) > 590)
    return -1;
  if (mkdir(base, 0700) && errno != EEXIST)
    return -1;
  snprintf(savefile, sizeof savefile, "%s/isle%d.lw", base, slot);
  char lockpath[652];
  snprintf(lockpath, sizeof lockpath, "%s.lock", savefile);
  lockfd = open(lockpath, O_RDWR | O_CREAT | O_NOFOLLOW, 0600);
  if (lockfd < 0 || flock(lockfd, LOCK_EX | LOCK_NB)) {
    int busy = errno == EWOULDBLOCK;
    closeworld();
    return busy ? -2 : -1;
  }
  snprintf(prev, sizeof prev, "%s.bak", savefile);
  int version=read_slot(savefile,NULL);
  // Recheck the displayed generation under the slot lock before any write.
  if (expected>=0 && version>=0) {
    Head h={0};
    if (version) memcpy(&h,packet,sizeof h);
    if (version!=expected || (version && h.sum!=checksum)) {
      closeworld();
      return -3;
    }
  }
  if (version==PENDING) {
    // Promote before savegame can open this sole good copy for writing.
    char pending[652];
    snprintf(pending,sizeof pending,"%s.new",savefile);
    if (rename(pending,savefile)) version=-1;
  }
  if (version<0) {
    closeworld();
    return -1;
  }
  badmain=version==BACKUP;
  int r=version!=0;
  committedHeader=(Head){0};
  if (!r) generate_world(seed,mode,line);
  else {
    Head h;
    memcpy(&h,packet,sizeof h);
    committedHeader=h;
#ifndef HEADLESS
    prime_world();
#endif
    if (h.magic<SKY_MAGIC) {
      original.bytes=sizeof h+h.len;
      original.data=malloc(original.bytes);
      if (!original.data) { closeworld(); return -1; }
      memcpy(original.data,packet,original.bytes);
      snprintf(original.path,sizeof original.path,"%s.pre18-%08x",savefile,h.sum);
    }
  }
  for (int j = 0; j < N; j++) {
    s.p[j].active = !j;
    in[j] = (Cmd){.slot = -1};
  }
  // Offline seats cannot continue a fight or be targeted while their
  // owner plays a local copy. The returning player's own turn survives.
  bool absent=(s.hunt.party&~1)!=0;
  for (int j=1;j<N;j++) {
    if(challenging(j)) leave_hunt(j,NULL);
    if(riding(j)) {
      Cart parked=s.railway.cart[j];
      park_cart(j);
      if(memcmp(&parked,s.railway.cart+j,sizeof parked)) absent=true;
    }
  }
  movedOnLoad=clear_arrival(0);
  dirty = !r || badmain || movedOnLoad || absent;
  stamp=(SaveStamp){.tick=r ? s.tick : 0};
  memset(requested,0,sizeof requested);
  awaiting=0;
  return r;
}
static int openworld(const char *base, int slot, int mode, D seed) {
  return open_snapshot(base,slot,mode,seed,-1,0,false);
}
// An old island can still produce v7 or v8 saves for many sessions.
// Archive the last *committed* file immediately before it first uses an
// extended feature, even after a plain autosave earlier in this session.
static bool archive_upgrade(const char *path,D target) {
  Head h=committedHeader;
  // Tags increase from ASCII 7 through 9 and then A onward. Earlier
  // islands use the pre-1.8 archive retained by open_snapshot.
  if (h.magic<SKY_MAGIC || h.magic>=target) return true;
  const SaveFormat *format=save_format(target);
  if(!format || !format->upgrade) return false;
  FILE *f=fopen(path,"rb");
  if (!f) return false;
  Archive a={.bytes=(int)(sizeof h+h.len)};
  a.data=malloc(a.bytes);
  bool ok=a.data && fread(a.data,1,a.bytes,f)==(size_t)a.bytes &&
          fgetc(f)==EOF && !ferror(f) && !memcmp(a.data,&h,sizeof h) &&
          digest(a.data+sizeof h,h.len)==h.sum;
  fclose(f);
  snprintf(a.path,sizeof a.path,"%s.pre%s-%08x",savefile,format->upgrade,h.sum);
  ok=ok && keep_original(a);
  free(a.data);
  return ok;
}
// Paths and the slot lock stay stable until the single writer has joined.
static int write_checkpoint(const U *data,int n,bool protectBackup) {
  Head writing;
  memcpy(&writing,data,sizeof writing);
  if (!keep_original(original) || ((writing.magic>=CHARM_MAGIC) &&
      !archive_upgrade(protectBackup ? prev : savefile,writing.magic))) return 0;
  char tmp[652];
  snprintf(tmp, sizeof tmp, "%s.new", savefile);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return 0;
  int ok =
      fwrite(data, 1, n, f) == (size_t)n && !fflush(f) && !fsync(fileno(f));
  if (fclose(f) || !ok)
    return 0;
  if (!protectBackup && rename(savefile, prev) && errno != ENOENT)
    return 0;
  if (rename(tmp, savefile))
    return 0;
  committedHeader=writing;
  return sync_directory();
}
#ifndef HEADLESS
// Autosaves only copy changed terrain pages on the main thread. The worker
// owns this image until joined. A nonzero page length holds that many
// compressed bytes. A zero length means the page contains raw voxels.
static struct {
  State state;
  U blocks[MAX_CELLS], bytes[CAP];
  bool protectBackup;
  int stagedBytes;
  uint16_t length[MAX_CELLS/SAVE_PAGE];
  D revision,tokens[N];
  SDL_Thread *thread;
  SDL_atomic_t finished;
} writer;
// Each page is compressed independently, but saves and network copies
// must have the exact byte stream and checksum of a single contiguous run.
// If a run crosses a page edge, restore its 255-byte groups first.
static int append_run(U *out,int n,int count,U material) {
  if (n && out[n-1]==material) {
    int add=min(count,255-out[n-2]);
    out[n-2]+=add;
    count-=add;
  }
  if (count) {
    out[n++]=count;
    out[n++]=material;
  }
  return n;
}
static int stitch_page(U *out,int n,const U *src,int bytes) {
  while (n && bytes && out[n-1]==src[1] && out[n-2]!=255) {
    n=append_run(out,n,src[0],src[1]);
    src+=2;
    bytes-=2;
  }
  memcpy(out+n,src,bytes);
  return n+bytes;
}
// A manual save primes the cache from the authoritative map.
// No allocation or live map access on the worker, even on a failed retry.
// Highly fragmented pages stay raw so the cache never exceeds one world.
static int pack_pages(U *out,const U *blocks,int cells) {
  U scratch[2*SAVE_PAGE];
  int n=0;
  for (int i=0;i<cells/SAVE_PAGE;i++) {
    U *cached=writer.blocks+i*SAVE_PAGE;
    const U *page=cached;
    int bytes=writer.length[i];
    if (blocks!=writer.blocks || !bytes) {
      const U *raw=blocks+i*SAVE_PAGE;
      bytes=pack(scratch,raw,SAVE_PAGE);
      if (bytes<SAVE_PAGE) {
        memcpy(cached,scratch,bytes);
        writer.length[i]=bytes;
      } else {
        if (raw!=cached) memcpy(cached,raw,SAVE_PAGE);
        writer.length[i]=0;
        page=scratch;
      }
    }
    n=stitch_page(out,n,page,bytes);
  }
  return n;
}
// The locked slot has just passed digest, block and length validation.
// Split its existing runs at page boundaries instead of re-encoding the
// entire island on load. A run can straddle at most two pages.
static void prime_world(void) {
  Head h;
  memcpy(&h,packet,sizeof h);
  int page=0,filled=0,n=0;
  U *dest=writer.blocks;
  for(int k=state_size(h.magic);k<(int)h.len;k+=2) {
    int run=packet[sizeof h+k];
    U material=packet[sizeof h+k+1];
    while(run) {
      int take=min(SAVE_PAGE-filled,run);
      if (n<SAVE_PAGE) n=append_run(dest,n,take,material);
      filled+=take;
      run-=take;
      if (filled==SAVE_PAGE) {
        if (n==SAVE_PAGE) {
          memcpy(dest,world+page*SAVE_PAGE,SAVE_PAGE);
          n=0;
        }
        writer.length[page]=n;
        unstaged[page++]=0;
        dest+=SAVE_PAGE;
        filled=n=0;
      }
    }
  }
}
// Coalesce adjacent dirty pages. Clearing a mark after copying is safe on
// failure too, because a retry uses the same complete image.
static void stage_world(void) {
  int pages=SZ/SAVE_PAGE;
  writer.stagedBytes=0;
  writer.revision=terrainRevision;
  for (int i=0;i<pages;) {
    if (!unstaged[i]) { i++; continue; }
    int start=i;
    do unstaged[i++]=0; while (i<pages && unstaged[i]);
    int offset=start*SAVE_PAGE,bytes=(i-start)*SAVE_PAGE;
    memset(writer.length+start,0,(i-start)*sizeof writer.length[0]);
    memcpy(writer.blocks+offset,world+offset,bytes);
    writer.stagedBytes+=bytes;
  }
}
static int run_write(void *unused) {
  (void)unused;
#ifdef TEKKO
  SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
#endif
  int n=encode_checkpoint(writer.bytes,&writer.state,writer.blocks,pack_pages);
  int ok=write_checkpoint(writer.bytes,n,writer.protectBackup);
  SDL_AtomicSet(&writer.finished,1);
  return ok ? 0 : 1;
}
static int finish_write(bool wait) {
  if (!writer.thread || (!wait && !SDL_AtomicGet(&writer.finished))) return 0;
  int failed=1;
  SDL_WaitThread(writer.thread,&failed);
  writer.thread=NULL;
  diskFault=failed!=0;
  checkpoint_result(!failed,writer.state.tick,writer.tokens);
  if (failed) { dirty=true; return -1; }
  release_original();
  badmain=0;
  // Any intervening simulation tick or paused inventory edit stays dirty.
  if (writer.revision==terrainRevision && !memcmp(&s,&writer.state,sizeof s)) dirty=false;
  return 1;
}
#endif
static int savegame(void) {
  if (lockfd < 0 || !savefile[0]) return 0;
#ifndef HEADLESS
  if (finish_write(true)>0 && !dirty && !memcmp(stamp.ack,requested,sizeof requested)) return 1;
  int n=encode_checkpoint(packet,&s,world,pack_pages);
  memset(unstaged,0,SZ/SAVE_PAGE);
#else
  int n=checkpoint_bytes(packet,&s,world);
#endif
  int ok=write_checkpoint(packet,n,badmain);
  checkpoint_result(ok,s.tick,requested);
#ifndef HEADLESS
  diskFault=!ok;
#endif
  if (ok) {
    release_original();
    badmain = 0;
    dirty = 0;
    milestone=false;
  }
  return ok;
}
#ifndef HEADLESS
static int begin_autosave(void) {
  if (writer.thread || lockfd<0 || !savefile[0]) return 0;
  writer.state=s;
  memcpy(writer.tokens,requested,sizeof requested);
  stamp.flags=WRITE_BUSY;
  writer.protectBackup=badmain;
  stage_world();
  SDL_AtomicSet(&writer.finished,0);
  milestone=false;
  writer.thread=SDL_CreateThread(run_write,"checkpoint",NULL);
  return writer.thread ? 1 : savegame();
}
#endif
// Trusted local play: one authoritative simulation, snapshot on admission,
// per-tick changes and a bounded nonblocking queue for each player.
typedef struct {
  int fd, used, start, end, id, waiting;
  D last,askAt,controlsAt;
  int rxCap,txCap;
  U *rx,*tx;
} Peer;
static Peer peers[N];
// Seats 1..3 are host sockets sending the full snapshot. Socket zero is
// a guest receiving one. The other direction carries only short commands.
// Keep the backing storage separate from the small connection state.
enum { COMMAND_QUEUE=65536 };
static U worldQueue[N][CAP],commandQueue[N][COMMAND_QUEUE];
static int listenfd = -1, client, joined, neterr;
// A dropped cable must not discard the last fully received world. Keep
// the guest's seat and recovery image alive until a valid rejoin or exit.
static bool heldWorld,wrongWorld;
static char peerAddress[INET_ADDRSTRLEN];
static int peerPort;
static D millis(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (D)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
static int tcp(int fd) {
  int yes = 1;
  setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
  return fcntl(fd, F_SETFL, O_NONBLOCK);
}
static int listener(int port, const char *ip) {
  int fd = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
  if (fd < 0)
    return -1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(port)};
  if (inet_pton(AF_INET, ip, &a.sin_addr) != 1 ||
      bind(fd, (void *)&a, sizeof a) || listen(fd, 4) || tcp(fd)) {
    close(fd);
    return -1;
  }
  return fd;
}
static void release(Peer *p) {
  if (p->fd >= 0)
    close(p->fd);
  if (!client && p->id > 0) {
    if (challenging(p->id)) leave_hunt(p->id,NULL);
    park_cart(p->id);
    s.p[p->id].active = 0;
    // A departing guest may have just placed a build. Schedule the
    // checkpoint here even for a same-tick replacement or cable drop.
    if (savefile[0]) dirty=milestone=true;
    in[p->id] = (Cmd){.slot = -1};
  }
  p->fd = -1;
  p->id = 0;
  if (client) {
    if (joined) heldWorld=true;
    joined = 0;
    neterr = 1;
  }
}
static void netreset(void) {
  if (listenfd >= 0)
    close(listenfd);
  listenfd = -1;
  // A voluntary departure can race the host's next state. Tell the
  // loopback relay we're finished, then discard any final incoming
  // frames. A close with unread bytes would reset the relay mid-session.
  // Only wait on an established guest, and bound even a continuous stream.
  int fd=peers[0].fd;
  if (client && joined && fd>=0 && !shutdown(fd,SHUT_WR)) {
    D start=millis();
    for (;;) {
      D elapsed=millis()-start;
      struct pollfd input={fd,POLLIN,0};
      if (elapsed>=180 || poll(&input,1,180-elapsed)<=0) break;
      if (recv(fd,peers[0].rx,peers[0].rxCap,0)<=0) break;
    }
  }
  for (int i = 0; i < N; i++)
    if (peers[i].fd >= 0)
      release(peers + i);
  client = joined = neterr = me = 0;
  heldWorld=wrongWorld=false;
}
static void setup(Peer *p, int fd) {
  int i=p-peers;
  p->rx=i ? commandQueue[i] : worldQueue[i];
  p->tx=i ? worldQueue[i] : commandQueue[i];
  p->rxCap=i ? COMMAND_QUEUE : CAP;
  p->txCap=i ? CAP : COMMAND_QUEUE;
  p->used = p->start = p->end = p->waiting = p->id = 0;
  p->fd = fd;
  p->askAt=0;
  p->last = p->controlsAt = millis();
  tcp(fd);
}
static void flushout(Peer *p) {
  if (p->fd < 0 || p->end == p->start)
    return;
  int n = send(p->fd, p->tx + p->start, p->end - p->start, 0);
  if (n > 0) {
    p->start += n;
    if (p->start == p->end)
      p->start = p->end = 0;
  } else if (n == 0 ||
             (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR))
    release(p);
}
static void enqueue(Peer *p, int n) {
  if (p->fd < 0)
    return;
  if (p->end + n > p->txCap && p->start) {
    memmove(p->tx, p->tx + p->start, p->end - p->start);
    p->end -= p->start;
    p->start = 0;
  }
  if (p->end + n > p->txCap) {
    release(p);
    return;
  }
  memcpy(p->tx + p->end, packet, n);
  p->end += n;
  flushout(p);
}
static bool join(const char *ip, int port, int id) {
  if (id<1 || id>=N || port<1 || port>65535) return false;
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0)
    return false;
  struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(port)};
  if (tcp(fd) || inet_pton(AF_INET, ip, &a.sin_addr) != 1 ||
      (connect(fd, (void *)&a, sizeof a) && errno != EINPROGRESS)) {
    close(fd);
    return false;
  }
  setup(peers, fd);
  inet_ntop(AF_INET,&a.sin_addr,peerAddress,sizeof peerAddress);
  peerPort=port;
  wrongWorld=false;
  if (!heldWorld) stamp=(SaveStamp){0};
  awaiting=0;
  client = 1;
  peers->id=peers->waiting=id;
  return true;
}
static void merge(Cmd *d, Cmd c) {
  // A visit, batch of supplies or score is one transaction. A queued aim, use or release cannot
  // replace its contents or move its target in the same tick.
  if(c.op==WRITE_SONG || c.op==HOST_VISIT || c.op==PREPARE_KIT || c.op==MOON_PLAY) { *d=c;return; }
  if(d->op==WRITE_SONG || d->op==HOST_VISIT || d->op==PREPARE_KIT || d->op==MOON_PLAY) return;
  // A release must retain the shortcuts. A second hand action in
  // the same tick cannot reinterpret a layout as a personal build.
  if(c.op==WEAR_BELT || (!c.op && d->op==WEAR_BELT)) {
    if(!c.op) {
      c.op=d->op;
      c.item=d->item;
      memcpy(c.layout,d->layout,sizeof c.layout);
    }
    c.slot=-1;
    int hands=USE|ACT|DIG|(DIG<<TAP_SHIFT)|CONTACT_MASK|BUILD_MASK;
    d->bits&=~hands;
    c.bits&=~hands;
    d->slot=-1;
  }
  int edges = (d->bits | c.bits) & (USE | ACT | FLY | PING | WINDSTEP | SKATE_KEYS | BRACE_TAP);
  // A press and release can arrive together over the cable. Keep the
  // press for one tick, independently of the most recent held state.
  edges |= d->bits & TAP_MASK;
  edges |= (c.bits & (DIG|JUMP)) << TAP_SHIFT;
  if (!(c.bits&DIG) && (d->bits & (DIG<<TAP_SHIFT)))
    edges|=d->bits&CONTACT_MASK;
  if (!(c.bits & USE)) {
    c.bits = (c.bits & ~BUILD_MASK) | (d->bits & BUILD_MASK);
    if(d->bits&(PERSONAL_PLAN|QUOTED_USE)) c.surface=d->surface;
    if(d->bits&PERSONAL_PLAN) c.design=d->design;
  }
  if (c.slot == -1)
    c.slot = d->slot;
  if (c.op==DRIVE_CART && d->op==DRIVE_CART) c.item=combine_cart_keys(d->item,c.item);
  if (!c.op) {
    c.op = d->op;
    c.item = d->item;
  }
  c.yaw += d->yaw;
  c.pit += d->pit;
  c.bits |= edges;
  if(c.op==TURTLE_CALL) c.bits&=~SHELL_HANDS;
  *d = c;
}
// A returning guest can share a swimmer's position or a launch lane.
// Separate them on the same stretch of water. The dry landing search
// below cannot find an adjacent spot in open water.
static bool water_arrival(Player *p,V q,bool boat) {
  Body b=boat ? boardBody : person;
  if(blocked(q) || (boat ? !board_space(p,q) :
     get(q)!=SEA || actor_collision(q,b,p,NULL))) return false;
  // Do not jump a jetty post or slip through the corner of a wall.
  V delta=mul(add(q,mul(p->pos,-1)),.25f);
  for(int n=1;n<4;n++) {
    V step=add(p->pos,mul(delta,n));
    if(terrain_overlap(step,b) || (boat ? !on_water(step) : get(step)!=SEA)) return false;
  }
  // An open column at the former spot must stay open after separating.
  if(!boat) {
    V a=p->pos,d=q;
    for(int n=0;n<POOL_HIGH && get(a)==SEA;n++) {
      a.y++;d.y++;
      if(blocked(a)) break;
      if(blocked(d)) return false;
    }
  }
  return true;
}
// Keep the saved position unless another actor actually occupies it.
static void space_arrival(int id) {
  Player *p=s.p+id;
  if (down(id) || !actor_collision(p->pos,traveler(id),p,NULL)) return;
  if (riding(id)) {
    if(reboard_nearby(id)) return;
    stow_cart(id);
    msg(p,"TRACK BUSY   RETURNED ON FOOT");
    if(!actor_collision(p->pos,person,p,NULL)) return;
  }
  if (aloft(id)) {
    V q;
    if (berth_at(p,s.cloud.run[id].isle-1,&q)) {
      p->pos=q; p->vy=0; p->ground=1; s.cloud.run[id].slide=s.cloud.run[id].returning=0;
      msg(p,"DECK BUSY   REJOINED AT LAUNCH PAD");
      return;
    }
    sail_sky(p,0);
    return;
  }
  const int steps[][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
  bool boat=s.far.sailing[id];
  if(boat || get(p->pos)==SEA) {
    for(int i=0;i<LEN(steps);i++) {
      V q=add(p->pos,v(steps[i][0],0,steps[i][1]));
      if(!water_arrival(p,q,boat)) continue;
      p->pos=q;
      p->vy=0;p->ground=p->mine=0;
      msg(p,boat ? "LANE BUSY   REJOINED BESIDE THE SKIFF" : "SPOT BUSY   REJOINED NEARBY");
      return;
    }
    if(boat) disembark(id);
  }
  for(int i=0;i<LEN(steps);i++) {
    V q=add(p->pos,v(steps[i][0],0,steps[i][1]));
    if (!blocked(q) && !actor_collision(q,person,p,NULL) && solid(get(add(q,v(0,-.1f,0)))) &&
        get(q)!=SEA && get(add(q,v(0,1,0)))!=SEA) {
      p->pos=q;
      if(boat) msg(p,"LANE BUSY   RETURNED ON FOOT");
      return;
    }
  }
  V safe;
  if(landing(p,fl(p->pos.x),fl(p->pos.y),fl(p->pos.z),&safe)) {
    p->pos=safe;
    msg(p,"SPOT BUSY   REJOINED ON SAFE GROUND");
  } else {
    p->pos=spawn_position(p);
    msg(p,"NO ROOM TO REJOIN   BACK AT RESPAWN");
  }
  p->vy=0;p->mine=p->ground=0;
  cut_line(id);
  s.anglers[id].airUsed=0;
  s.jump[id]=(JumpWindow){0};
}
// A guest who leaves and returns at once can knock before the host has read
// the end of the old connection. Free that seat, and never a live one.
#if defined(__linux__) && !defined(POLLRDHUP)
#define POLLRDHUP 0x2000
#endif
static void clear_departed(int id) {
  for(int i=1;i<N;i++) {
    Peer *p=peers+i;
    if(p->fd<0 || p->id!=id) continue;
    struct pollfd f={p->fd,POLLIN,0};
    bool gone=poll(&f,1,0)>0 && (f.revents&(POLLHUP|POLLERR));
#ifdef POLLRDHUP
    f.events=POLLRDHUP;
    gone|=poll(&f,1,0)>0 && (f.revents&POLLRDHUP);
#endif
    U byte;
    if(gone || !recv(p->fd,&byte,1,MSG_PEEK)) release(p);
  }
}
// Short counters from a companion are kept in range instead of refused.
// Saves are left alone, so no island can be locked out by this.
static void settle_counters(State *t) {
  for(int i=0;i<N;i++) {
    Player *p=t->p+i;
    p->mine=min(999,max(0,p->mine));
    p->cool=min(999,max(0,p->cool));
    p->hurt=min(999,max(0,p->hurt));
    p->ttl=min(9999,max(0,p->ttl));
  }
}
static bool handle(Peer *p, int kind, U *a, int n) {
  if (!client) {
    if (!p->id) {
      if (kind != 1 || n != 2 || a[1]!=WIRE_REV || !a[0] || a[0] >= N) return false;
      if (s.p[*a].active) clear_departed(*a);
      if (s.p[*a].active) return false;
      p->id = *a;
      s.p[p->id].active = 1;
      if (clear_arrival(p->id)) dirty=true;
      space_arrival(p->id);
      enqueue(p, snapshot(p->id));
      return true;
    }
    if (kind==SERVE_PACKET) {
      Serving order;
      if (n!=sizeof order) return false;
      memcpy(&order,a,sizeof order);
      if (!order_valid(&order)) return false;
      serve_meal(s.p+p->id,&order);
      return true;
    }
    if (kind==LETTER_PACKET) {
      Letter item;
      if(n!=sizeof item) return false;
      memcpy(&item,a,sizeof item);
      if(!valid_letter(&item)) return false;
      Player *guest=s.p+p->id;
      if(!sign_post(guest,&item)) msg(guest,"SIGN CHANGED   AIM AND TRY AGAIN");
      return true;
    }
    if (kind==PET_NAME_PACKET) {
      if (n!=1+2*ISLE_NAME || a[0]>=HERD || !name_ok((char *)a+1) ||
          !name_ok((char *)a+1+ISLE_NAME) || !a[1+ISLE_NAME]) return false;
      Player *guest=s.p+p->id;
      if (!name_grazer(guest,a[0],(char *)a+1,(char *)a+1+ISLE_NAME))
        msg(guest,"GRAZER MOVED OR CHANGED   TRY AGAIN");
      return true;
    }
    if (kind==4 && n==sizeof(D)) {
      D token;
      memcpy(&token,a,sizeof token);
      if (!token) return false;
      // The UI disables repeat requests. Coalesce duplicate packets.
      if (p->askAt && millis()-p->askAt<2000) return true;
      p->askAt=millis();
      requested[p->id]=token;
      dirty=milestone=true;
      return true;
    }
    if (kind!=2 || (n!=BASIC_CMD && n!=QUOTED_CMD && n!=BELT_CMD && n!=SONG_CMD && n!=sizeof(Cmd))) return false;
    Cmd c={0};
    memcpy(&c,a,n);
    if(c.op==TURTLE_CALL) {
      if(n!=BASIC_CMD || !shell_request(c.item) ||
         (c.bits&SHELL_HANDS)) return false;
    } else if(c.op==MOON_PLAY) {
      if(n!=QUOTED_CMD || c.slot!=-1 || c.bits || c.dx || c.dz || c.yaw || c.pit ||
         !valid_moon_order(c)) return false;
    } else if(c.op==PREPARE_KIT) {
      if(n!=(personal_kit(kit_from(c.item)) ? (int)sizeof c : QUOTED_CMD) ||
         c.slot!=-1 || c.bits || c.dx || c.dz || c.yaw || c.pit ||
         !valid_kit_cmd(c)) return false;
    } else if(c.op==HOST_VISIT) {
      if(n!=VISIT_CMD || c.slot!=-1 || c.bits || c.dx || c.dz || c.yaw || c.pit ||
         !valid_visit(c)) return false;
    } else if(n==SONG_CMD || c.op==WRITE_SONG) {
      if(n!=SONG_CMD || c.op!=WRITE_SONG || c.slot!=-1 || c.bits ||
         c.dx || c.dz || c.yaw || c.pit || !valid_score(c)) return false;
    } else if (n==BELT_CMD || c.op==WEAR_BELT) {
      if(n!=BELT_CMD || c.op!=WEAR_BELT || c.slot!=-1 || !valid_layout(c.layout,c.item) ||
         (c.bits&(USE|ACT|DIG|BUILD_MASK|TAP_MASK|CONTACT_MASK))) return false;
    } else if (c.bits&QUOTED_USE) {
      if (n!=QUOTED_CMD || !(c.bits&USE) || (c.bits&PERSONAL_PLAN)) return false;
    } else if (c.bits&PERSONAL_PLAN) {
      if (n!=sizeof(Cmd) || !(c.bits&USE)) return false;
      Blueprint recipe;
      if (!design_recipe(&c.design,&recipe)) return false;
    } else if (n==QUOTED_CMD) return false;
    if (!(fabsf(c.dx) <= 1.01f && fabsf(c.dz) <= 1.01f && fabsf(c.yaw) <= 4 &&
          fabsf(c.pit) <= 4))
      return false;
    p->controlsAt=millis();
    merge(in + p->id, c);
    return true;
  }
  if (!joined) {
    if (kind<=10 || kind>=10+N) return false;
    // During a retry only replace our guest's last good image after
    // validating the entire snapshot, including its slot and map.
    State next;
    if (!decode(a,n,&next,MAGIC)) return false;
    int seat=kind-10;
    if (seat!=p->id || !next.p[seat].active) return false;
    if (heldWorld && (seat!=me || s.seed!=next.seed || s.mode!=next.mode ||
        s.far.layout!=next.far.layout || s.far.rules!=next.far.rules)) {
      wrongWorld=true;
      return false;
    }
    settle_counters(&next);
    s=next;
    W=side_of(&s);
    memcpy(world,work,SZ);
    refresh_sky();
    me=seat;
    stamp=(SaveStamp){0};
    heldWorld=wrongWorld=false;
    joined = 1;
    return true;
  }
  if (kind != 3 || n < 1)
    return false;
  int count = *a++;
  n--;
  int payload=count*5+sizeof(SaveStamp);
  if (count>WIRE_EDITS || n<=payload) return false;
  State t;
  SaveStamp status;
  memcpy(&status,a+count*5,sizeof status);
  if (status.flags>WRITE_FAULT ||
      !unpack(a+payload,n-payload,(U *)&t,sizeof t) || !valid(&t) || side_of(&t)!=W ||
      t.seed!=s.seed || t.mode!=s.mode || t.far.layout!=s.far.layout ||
      t.far.rules!=s.far.rules || has_line(&t)!=has_line(&s) || t.railway.kind<s.railway.kind || !t.p[me].active) return false;
  settle_counters(&t);
  // Validate every change before applying any of it, including edits
  // from all four players on the same tick.
  for(int j=0;j<SONGS;j++) {
    const Song *old=s.songs+j,*a=t.songs+j;
    if(a->revision<old->revision ||
       (a->revision==old->revision && memcmp(a,old,sizeof *a))) return false;
  }
  for(int j=0;j<LODGERS;j++) {
    const Lodger *b=s.guests+j,*g=t.guests+j;
    if(g->revision<b->revision || g->orders<b->orders ||
       g->orders-b->orders>g->revision-b->revision ||
       (g->revision==b->revision && memcmp(g,b,sizeof *g))) return false;
  }
  if(s.raid.ready!=t.raid.ready || s.raid.built>t.raid.built || s.raid.held>t.raid.held) return false;
  if(s.under.built!=t.under.built || (s.under.opened&~t.under.opened)) return false;
  if((s.lightworks&~t.lightworks)!=0 || has_halls(&s)!=has_halls(&t)) return false;
  for(int j=0;j<N;j++)
    if(t.brace[j].worn<s.brace[j].worn || t.brace[j].catches<s.brace[j].catches ||
       t.brace[j].perfect<s.brace[j].perfect) return false;
  bool hallEdits=false;
  int devices=lightGrid.count;
  bool checkLights=false;
  D indexes[WIRE_EDITS];
  for (int i=0;i<count;i++) {
    memcpy(indexes+i,a+5*i,4);
    if (indexes[i]>=(D)SZ || !valid_block(a[5*i+4]) || (rail(a[5*i+4]) && !t.railway.kind)) return false;
    int k=indexes[i];
    int after=a[5*i+4],before=world[k];
    if(moon_tile(after) || inside_hollow(&s,k)) return false;
    if(!hall_change(k,before,after)) return false;
    if(in_under(k%W,k/(W*W),k/W%W) && under_part(k%W,k/(W*W),k/W%W)<0) return false;
    if(vault_at(k)>=0) hallEdits=true;
    if(track_block(after) && !t.runs.built) return false;
    if(raid_part(after) && (!t.raid.built || (after==WATCHFIRE_LIT && !lit_site(&t,k)))) return false;
    if(light_part(after) && !(t.lightworks&HAS_LIGHTWORKS)) return false;
    // A relay and the door it powers can both change twice in a tick.
    // Check intermediate counts too, before touching the live world.
    if(light_part(after) || light_part(before) || checkLights) {
      checkLights=true;
      for(int j=i-1;j>=0;j--) if(indexes[j]==indexes[i]) { before=a[5*j+4];break; }
      devices+=light_part(after)-light_part(before);
      if(devices>LIGHT_LIMIT) return false;
    }
    if (line_reservation(k%W,k/(W*W),k/W%W) && world[k]!=a[5*i+4]) return false;
  }
  // Supports, occupants and edits may all arrive in the same tick.
  BlockRead pending={world,indexes,a,count};
  if(t.under.built) {
    static int parts[64],n;
    if(!n) for(int y=1;y<=UNDER_TOP;y++) for(int z=UNDER_Z0;z<=UNDER_Z1;z++) for(int x=UNDER_X0;x<=UNDER_X1;x++)
      if(under_part(x,y,z)>=0) parts[n++]=x|z<<8|y<<16;
    for(int i=0;i<n;i++) {
      int x=parts[i]&255,z=parts[i]>>8&255,y=parts[i]>>16;
      if(final_block(pending,idx(x,y,z))!=under_want(&t.under,x,y,z)) return false;
    }
  }
  if(t.raid.phase && t.raid.phase<RAID_MEND && final_block(pending,tile_cell(t.raid.site,W))!=WATCHFIRE_LIT) return false;
  if(has_halls(&t) && (hallEdits || s.lightworks!=t.lightworks)) {
    // Validate the final pair, state and reward before mutating either.
    for(int j=0;j<HALLS;j++) {
      int k=vault_door(j,W),base=room_clear(&t,j) ? OPEN_DOOR : DOOR;
      if(final_block(pending,k)!=base || final_block(pending,k+W*W)!=base+1 ||
         final_block(pending,vault_prize(j,W))!=(room_taken(&t,j) ? EMPTY_CACHE : LIGHT_CACHE)) return false;
      if(room_clear(&t,j) && !room_clear(&s,j)) {
        VaultMap m=vault_map(t.seed,j);
        for(int i=0;i<m.lanes;i++)
          if(final_block(pending,crystal_cell(m.goal[i],W))!=SENSOR_ON) return false;
        for(int i=0;i<m.count;i++)
          if(final_block(pending,crystal_cell(m.mirror[i],W))!=BEND_N+m.mirror[i].aim) return false;
      }
    }
  }
  if((s.runs.built && !t.runs.built) || (s.runs.medals&~t.runs.medals) || !valid_run_tiles(&t,pending) ||
     !moons_continue(&t) || !posts_continue(&t) || !valid_post_sites(&t,pending) ||
     !family_continues(&t) || !valid_coves(&t,pending) ||
     !valid_carriages(&t,pending) || !valid_rooms(&t,pending)) return false;
  for (int j=0;j<TANK_LIMIT;j++) if (t.tides.tank[j]) {
    int k=t.tides.tank[j]&TANK_CELL;
    if (in_halls(k%W,k/(W*W),k/W%W) ||
        final_block(pending,k)!=GLASS || final_block(pending,k-W*W)!=LAMP) return false;
  }
  effect_group(count);
  for (int i=0;i<count;i++) {
    int k=indexes[i];
    edit_effect(k,world[k],a[5*i+4]);
    world[k]=a[5*i+4];
    refresh_column(k);
  }
  effect_group(0);
  s=t;
  stamp=status;
  return true;
}
static void pump(void) {
  if (listenfd >= 0) {
    int fd = accept(listenfd, NULL, NULL);
    if (fd >= 0) {
      int i = 1;
      while (i < N && peers[i].fd >= 0)
        i++;
      if (i == N)
        close(fd);
      else
        setup(peers + i, fd);
    }
  }
  for (int i = 0; i < N; i++) {
    Peer *p = peers + i;
    if (p->fd < 0)
      continue;
    D silent=millis()-p->last;
    if (silent>15000) {
      release(p);
      continue;
    }
    if (p->waiting) {
      struct pollfd f = {p->fd, POLLOUT, 0};
      if (poll(&f, 1, 0) < 1)
        continue;
      packet[16] = p->waiting;
      packet[17]=WIRE_REV;
      enqueue(p, wrap(1, 2));
      p->waiting = 0;
    }
    flushout(p);
    if (p->fd < 0)
      continue;
    // Only a complete control frame proves the driver is still here.
    // A partial packet, name or checkpoint request can't extend a stale
    // movement command. Brake before merging any delayed input so a
    // held throttle alone cannot silently restart the cart.
    if (!client && p->id && millis()-p->controlsAt>250) {
      in[p->id]=(Cmd){.slot=-1};
      if(riding(p->id)) park_cart(p->id);
    }
    int n = recv(p->fd, p->rx + p->used, p->rxCap - p->used, 0);
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) continue;
    if (n <= 0) {
      release(p);
      continue;
    }
    p->used += n;
    p->last = millis();
    int pos = 0;
    while (p->used - pos >= 16) {
      Head h;
      memcpy(&h, p->rx + pos, 16);
      if (h.magic != MAGIC || h.len > (D)p->rxCap - 16) {
        release(p);
        break;
      }
      if ((D)(p->used - pos) < 16 + h.len)
        break;
      U *a = p->rx + pos + 16;
      if (h.sum != digest(a, h.len) || !handle(p, h.type, a, h.len)) {
        release(p);
        break;
      }
      if (p->fd < 0)
        break;
      pos += 16 + h.len;
    }
    if (pos && p->fd >= 0) {
      p->used -= pos;
      memmove(p->rx, p->rx + pos, p->used);
    }
  }
}
static void transmit(Cmd c) {
  if (!joined)
    return;
  int bytes=c.op==MOON_PLAY ? QUOTED_CMD : c.op==PREPARE_KIT ? (personal_kit(kit_from(c.item)) ? (int)sizeof c : QUOTED_CMD) :
            c.op==HOST_VISIT ? VISIT_CMD : c.op==WRITE_SONG ? SONG_CMD : c.op==WEAR_BELT ? BELT_CMD :
            c.bits&PERSONAL_PLAN ? (int)sizeof c : c.bits&QUOTED_USE ? QUOTED_CMD : BASIC_CMD;
  memcpy(packet+16,&c,bytes);
  enqueue(peers,wrap(2,bytes));
}
static int encode_tick(void) {
  U *a=packet+16;
  *a++=nc;
  for (int j=0;j<nc;j++) {
    memcpy(a,changes+j,4);
    a+=4;
    *a++=world[changes[j]];
  }
  memcpy(a,&stamp,sizeof stamp);
  a+=sizeof stamp;
  int n=pack(a,(U *)&s,sizeof s);
  return wrap(3,n+1+5*nc+sizeof stamp);
}
static void broadcast(void) {
  if (listenfd < 0)
    return;
  int n=encode_tick();
  for (int i=1;i<N;i++)
    if (peers[i].id) enqueue(peers+i,n);
}
