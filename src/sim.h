#pragma once
#include "world.h"
typedef struct {
  int out, num, a, na, b, nb;
} Recipe;
enum { KILN_GLASS=16, KILN_BRICK, KILN_MOSAIC };
static const Recipe recipes[] = {
    {BOARD, 5, LOG, 1, 0, 0},        {BLOCK, 4, ROCK, 3, 0, 0},
    {STEPS, 6, BOARD, 2, 0, 0},      {LAMP, 5, COPPER, 1, LOG, 1},
    {PICK, 1, COPPER, 3, BOARD, 4},  {GLASS, 6, SAND, 3, ROCK, 1},
    {BRICK, 5, DIRT, 4, ROCK, 1},    {TILES, 6, BLOCK, 2, GLASS, 1},
    {CHEST, 1, BOARD, 6, COPPER, 1}, {BED, 1, BOARD, 4, WOOL, 2},
    {BOOTS, 1, WOOL, 2, COPPER, 2},  {COAT, 1, WOOL, 4, BOARD, 2},
    {BEAN, 4, BUSH, 1, 0, 0},        {FOOD, 3, FRUIT, 2, BUSH, 1},
    {JADE, 6, STAR, 1, BLOCK, 1},    {CORE, 1, STAR, 3, COPPER, 3},
    [KILN_GLASS]={GLASS, 9, SAND, 3, BOARD, 1},
    [KILN_BRICK]={BRICK, 8, DIRT, 4, BOARD, 1},
    [KILN_MOSAIC]={TILES, 10, BLOCK, 4, GLASS, 2}};
enum { FRIENDS=3 };
static bool recipe_known(int id) {
  return id!=KILN_MOSAIC || s.mode==2 || max(s.trust[0],s.trust[1])>=FRIENDS;
}
enum {
  JUMP = 1,
  DIG = 2,
  USE = 4,
  DOWN = 8,
  ACT = 16,
  FLY = 32,
  SPRINT = 64,
  PING = 128
};
enum { EQUIP = 1, CRAFT, STORE, TAKE, RECALL, CRAFT_FIVE, STORE_ONE, TAKE_ONE };
typedef struct {
  float dx, dz, yaw, pit;
  int bits, slot, op, item;
} Cmd;
static Cmd in[N];
static bool dirty;
static bool milestone;
static const int goals[] = {12, 3, 1, 3, 1, 1};
static const char *quests[] = {"PLACE 12 BLOCKS", "HARVEST 3 SUNFRUIT CROPS",
                               "MAKE A DRILL",    "FIND 3 SKY SEALS",
                               "PLACE A VAULT",   "RESTORE THE BEACON"};
static int badges(void) {
  int n = 0;
  for (int i = 0; i < 6; i++)
    n += s.deeds[i] >= goals[i];
  return n;
}
static void deed(int i) {
  if (s.deeds[i] >= goals[i])
    return;
  if (++s.deeds[i] == goals[i]) {
    int n = badges();
    if (n == 3)
      allmsg("SKY SAIL - HOLD JUMP WHILE FALLING");
    if (n == 6)
      allmsg("ISLE KEEPERS - UP FOR FREE FLIGHT");
  }
}
// A tick can contain a two-cell door removal and a full plan per player.
// Environmental changes run after players and use the remaining space.
enum { PLAN_CELLS=25, TICK_EDITS=N*(PLAN_CELLS+2) };
static int changes[TICK_EDITS], nc;

#ifndef HEADLESS
static void edit_effect(int k, int old, int material);
#else
#define edit_effect(k, old, material) ((void)0)
#endif
static bool change(int k, int m) {
  if ((unsigned)k >= SZ || nc == LEN(changes))
    return false;
  edit_effect(k, world[k], m);
  world[k] = m;
  refresh_column(k);
  changes[nc++] = k;
  dirty = true;
  return true;
}
static void give(Player *p, int a, int n) {
  if (a > 0 && a < ITEMS)
    p->inv[a] = min(999, p->inv[a] + n);
}
static bool placeable(int a) {
  return a > 0 && a <= TILES && a != SEA && a != ROOT && a != HEART &&
         a != RELIC && a != BEAM && a != SPROUT && a != FRUIT;
}
static int cost(Player *p, int m) {
  if (s.mode == 2)
    return 3;
  int c = m == ROCK || m == COPPER || m == STAR || m == CHAR || m == BLOCK ? 21
          : m == LOG                                                       ? 14
                                                                           : 7;
  return p->inv[PICK] ? max(3, c / 3) : c;
}
static int nearby(Player *p, int a) {
  for (int x = -3; x <= 3; x++)
    for (int y = -2; y <= 2; y++)
      for (int z = -3; z <= 3; z++)
        if (at(fl(p->pos.x) + x, fl(p->pos.y) + y, fl(p->pos.z) + z) == a)
          return 1;
  return 0;
}
static bool can_pin(int a) {
  return placeable(a) || a==BEAN || a==FOOD || a==FRUIT;
}
static int craft_batches(Player *p,int i,bool kiln) {
  if (!recipe_known(i) || (i>=KILN_GLASS && !kiln)) return 0;
  Recipe r=recipes[i];
  int n=min(5,(999-p->inv[r.out])/r.num);
  if (s.mode!=2) {
    n=min(n,p->inv[r.a]/r.na);
    if (r.nb) n=min(n,p->inv[r.b]/r.nb);
  }
  return n;
}
static void command(Player *p, int op, int a) {
  if (op == RECALL) {
    p->homeX = 64;
    p->homeY = 18;
    p->homeZ = 66;
    int f = p->food, h = p->hp;
    spawn(p);
    s.anglers[p-s.p].airUsed=0;
    s.anglers[p-s.p].timer=0;
    p->hp = h;
    p->food = max(1, f - 2);
    msg(p, "RETURNED TO CAMP");
    return;
  }
  if ((op == CRAFT || op == CRAFT_FIVE) && (unsigned)a < LEN(recipes)) {
    if (!recipe_known(a)) {
      msg(p,"REACH TRUST 3 IN EITHER VILLAGE");
      return;
    }
    if (a>=KILN_GLASS && s.mode!=2 && !nearby(p,OVEN)) {
      msg(p,"NEED AN IDLE OVEN NEARBY");
      return;
    }
    Recipe r = recipes[a];
    if (op == CRAFT_FIVE) {
      int batches = craft_batches(p,a,true);
      if (batches) {
        r.na *= batches;
        r.nb *= batches;
        r.num *= batches;
      }
    }
    if (s.mode != 2 && (p->inv[r.a] < r.na || p->inv[r.b] < r.nb)) {
      msg(p, "NEED MATERIALS");
      return;
    }
    if (p->inv[r.out] + r.num > 999) {
      msg(p, "STACK FULL");
      return;
    }
    if (s.mode != 2) {
      p->inv[r.a] -= r.na;
      p->inv[r.b] -= r.nb;
    }
    give(p, r.out, r.num);
    char made[44];
    snprintf(made, sizeof made, "MADE %d %s", r.num, names[r.out]);
    msg(p, made);
    if (r.out == PICK)
      deed(2);
    p->score += 5 * (r.num / recipes[a].num);
    return;
  }
  if (a <= 0 || a >= ITEMS)
    return;
  if (op == EQUIP && (p->inv[a] || (a==BEAN && s.anglers[p-s.p].fish)) &&
      can_pin(a)) {
    p->belt[p->slot] = a;
    msg(p, names[a]);
  }
  if (op == STORE || op == TAKE || op==STORE_ONE || op==TAKE_ONE) {
    bool store=op==STORE || op==STORE_ONE;
    if (s.mode == 2) {
      msg(p, "CREATIVE - UNLIMITED STOCK");
      return;
    }
    if (!nearby(p, CHEST)) {
      msg(p, "STAND BESIDE A VAULT");
      return;
    }
    int *from = store ? p->inv : s.vault,
        *to = store ? s.vault : p->inv;
    int amount = min(999 - to[a], from[a]);
    if (op==STORE_ONE || op==TAKE_ONE) amount=min(1,amount);
    from[a] -= amount;
    to[a] += amount;
    if (!amount) msg(p,from[a] ? "DESTINATION FULL" : "NOTHING TO MOVE");
    else {
      char note[44];
      snprintf(note,sizeof note,"%s %d %s",store ? "STORED" : "TOOK",amount,names[a]);
      msg(p,note);
    }
  }
}
#include "placement.h"
static int victim(Player *p, float limitD);
#include "harvest.h"
#include "fishing.h"
#include "foraging.h"
static void use_pattern(Player *p, Hit h, int pattern) {
  int k = h.k, a = p->belt[p->slot], m = k < 0 ? 0 : world[k];
  int target=victim(p,fminf(4,h.t));
  if ((target<0 || s.anglers[p-s.p].timer) && fish_action(p,h)) return;
  if (fern(target)) { feed_fern(p,a); return; }
  if (target<0 && bramble(m)) { pick_berries(p,k); return; }
  if (target>=0 && s.crit[target].kind==MOTH) {
    Mob *m=s.crit+target;
    if (bonded(m)) msg(p,glow_rank()==2 ? "BOTH LIT - PIP WANTS SUNSTONE" : "FIND THE OTHER ROOST");
    else if (a!=BUSH || (!p->inv[BUSH] && s.mode!=2)) msg(p,"EQUIP BERRIES AND USE L2");
    else {
      if (s.mode!=2) p->inv[BUSH]--;
      m->hp=4;
      p->score+=50;
      allmsg(glow_rank()==2 ? "TWO MOTHS - CAVE HUNGER HALVED" : "MOTH LIGHT - THE CREW GLOWS BELOW Y13");
    }
    return;
  }
  if (target>=0 && s.crit[target].kind>=TRADER) {
    exchange(p,&s.crit[target],a);
    return;
  }
  if (oven(m)) { bake(p,k); return; }
  if (door(m)) {
    int base=k-((m-DOOR)&1)*W*W;
    if (base<0 || base+W*W>=SZ || world[base]!=(open_door(m)?OPEN_DOOR:DOOR) ||
        world[base+W*W]!=world[base]+1 || nc+2>LEN(changes)) return;
    if (open_door(m)) {
      for (int i=0;i<2;i++) {
        const char *reason=occupied_by(base%W,base/(W*W)+i,base/W%W);
        if (reason) { msg(p,reason); return; }
      }
    }
    int next=open_door(m) ? DOOR : OPEN_DOOR;
    change(base,next);
    change(base+W*W,next+1);
    return;
  }
  if (m==MUSIC_BOX || m==MUSIC_ON) {
    if (nc==LEN(changes)) return;
    change(k,m==MUSIC_ON ? MUSIC_BOX : MUSIC_ON);
    msg(p,m==MUSIC_ON ? "MUSIC BOX CLOSED" : "MUSIC BOX - STAY WITHIN 3 BLOCKS");
    return;
  }
  if (m==CLOCK_BLOCK) {
    char report[44];
    D now=s.tick%DAY, start=rain_start(), minutes=(now*1440/DAY+360)%1440;
    snprintf(report,sizeof report,"%02u:%02u  %s  %s",minutes/60,minutes%60,
             now<start ? "RAIN AHEAD" : showers() ? "RAIN NOW" : "CLEAR",
             market_hours() ? "MARKET OPEN" : now<2100 ? "MARKET AT 10:40" : "MARKET CLOSED");
    msg(p,report);
    return;
  }
  if (m==SHELF) {
    static const char *tips[]={"3 SAND + 1 STONE MAKES 6 GLASS",
      "GABLE - AIM AT CENTER OF NEAR EAVE","GRAZERS TRADE FLEECE FOR BERRIES",
      "4 PLANKS + 2 FLEECE MAKES A COT"};
    msg(p,tips[(s.tick/75)%LEN(tips)]);
    return;
  }
  if (a == BUSH) {
    int j = target;
    if (j >= 0 && s.crit[j].kind == 1) {
      Mob *grazer = s.crit + j;
      if (grazer->wait)
        msg(p, "GRAZER IS RESTING");
      else if (!p->inv[BUSH] || p->inv[WOOL] == 999)
        msg(p, "NEED BERRIES AND FLEECE SPACE");
      else {
        if (s.mode != 2)
          p->inv[BUSH]--;
        give(p, WOOL, 1);
        grazer->wait = 900;
        msg(p, "GRAZER GIFT - FLEECE");
      }
      return;
    }
  }
  if (m == BED) {
    p->homeX = k % W;
    p->homeY = k / (W * W) + 1;
    p->homeZ = k / W % W;
    msg(p, "NEW RESPAWN POINT");
    return;
  }
  if (m == HEART) {
    if (s.seals < 3) {
      msg(p, "FIND 3 SEALS AT GOLD SHRINES");
      return;
    }
    if (!p->inv[CORE]) {
      msg(p, "CRAFT A STAR CORE");
      return;
    }
    if (!change(k, BEAM)) { msg(p,"BUSY - USE AGAIN"); return; }
    if (s.mode != 2)
      p->inv[CORE]--;
    s.won = 1;
    milestone=true;
    s.victoryTicks = 120;
    p->score += 500;
    allmsg("DAWN RESTORED - ISLES UNITED");
    deed(5);
    return;
  }
  if (m == RELIC) {
    if (!change(k, LAMP)) { msg(p,"BUSY - USE AGAIN"); return; }
    s.seals++;
    milestone=true;
    p->score += 100;
    allmsg("SKY SEAL RECOVERED");
    deed(3);
    return;
  }
  if (m == FRUIT) {
    if (nc==LEN(changes)) return;
    if (s.mode != 2 && (p->inv[FRUIT] > 996 || p->inv[BEAN] == 999)) {
      msg(p, "MAKE ROOM FOR FRUIT AND SEED");
      return;
    }
    change(k, AIR);
    give(p, FRUIT, 3);
    give(p, BEAN, 1);
    msg(p, "SUNFRUIT HARVEST");
    deed(1);
    return;
  }
  if (!p->inv[a] && s.mode != 2) {
    msg(p, "EMPTY - OPEN PACK");
    return;
  }
  if (a == FOOD || a == FRUIT || a == BUSH) {
    p->food = min(10, p->food + (a == FOOD ? 8 : 3));
    p->hp = min(10, p->hp + (a == FOOD ? 4 : 1));
  } else {
    Plan plan = plan_build(p, h, pattern);
    if (plan.error) {
      msg(p, plan.error);
      return;
    }
    if (!plan.n || nc + plan.n > LEN(changes))
      return;
    for (int i = 0; i < plan.n; i++) {
      int block=plan.shape>=GARDEN ? plan.blocks[i] :
                plan.shape==CLOCKWORK ? CLOCK_BLOCK : plan.shape==CHIMES ? MUSIC_BOX :
                plan.shape==KILN ? OVEN : plan.shape==ENTRY ? DOOR+i : plan.shape==LIBRARY ? SHELF : plan.item;
      change(plan.cells[i],block);
      deed(0);
    }
    if (a == CHEST || plan.shape==INN) deed(4);
    if (s.mode!=2 && plan.shape>=GARDEN) {
      Blueprint b=blueprint(plan.shape);
      for (int i=1;i<ITEMS;i++) p->inv[i]-=b.cost[i];
    } else if (s.mode!=2) p->inv[a]-=plan.n;
    return;
  }
  if (s.mode != 2)
    p->inv[a]--;
}
static void use(Player *p, Hit h) {
  use_pattern(p,h,SINGLE);
}
static int victim(Player *p, float limitD) {
  V o = eyes(p), f = dir(p);
  int best = -1;
  for (int j = 0; j < M; j++) {
    Mob *m = s.crit + j;
    if (m->hp <= 0 || (m->kind == 2 &&
                       (s.mode == 1 || s.mode == 2 || s.won || sun() >= .36f)))
      continue;
    V d = add(add(m->pos, v(0, m->kind>=TRADER ? 1.f : .55f, 0)), mul(o, -1));
    float t = dot(d, f);
    if (t > 0 && t < limitD && dot(d, d) - t * t < .50f) {
      best = j;
      limitD = t;
    }
  }
  return best;
}
// The strike effect and the authoritative mining rules agree about
// protected foundations, occupied stands and tool requirements.
static const char *dig_limit(Player *p,int k) {
  int a=world[k];
  if (a==ROOT) return "BEDROCK";
  if (a==HEART || a==BEAM || a==RELIC) return "USE THE SHRINE";
  if (a==STAR && !p->inv[PICK]) return "MAKE A DRILL FOR SUNSTONE";
  if (oven(a) && a!=OVEN) return "COLLECT THE PIES FIRST";
  for (int i=0;i<M;i++) {
    Mob *m=s.crit+i;
    if ((fern(i) || (m->kind>=TRADER && m->kind!=MOTH)) &&
        idx(fl(m->pos.x),fl(m->pos.y)-1,fl(m->pos.z))==k)
      return fern(i) ? "FERN IS STANDING HERE" : "TRADER STAND";
  }
  return NULL;
}
static void mine(Player *p, Hit h) {
  int j = victim(p, fminf(4, h.t));
  if (fern(j)) { p->mine=0; msg(p,fern_prompt()); return; }
  if (j>=0 && s.crit[j].kind>=TRADER) {
    p->mine=0;
    msg(p,s.crit[j].kind==MOTH ? "GLOWMOTH - USE L2" : offer(&s.crit[j],p->belt[p->slot]).label);
    return;
  }
  if (j >= 0) {
    p->mine=0;
    if (!p->cool) {
      Mob *m = &s.crit[j];
      p->cool = 10;
      m->hp -= p->inv[PICK] ? 3 : 1;
      m->a = p->yaw;
      m->wait = 8;
      if (m->hp <= 0) {
        give(p, m->kind == 1 ? WOOL : STAR, 2);
        give(p, BUSH, 1);
        p->score += 20;
        m->wait = 1300;
        msg(p, m->kind == 1 ? "FLEECE AND BERRIES" : "DUSK WISP CLEARED");
      }
    }
    return;
  }
  if (h.k < 0) {
    p->mine = 0;
    return;
  }
  int a = world[h.k];
  const char *reason=dig_limit(p,h.k);
  if (reason) {
    p->mine=0;
    msg(p,reason);
    return;
  }
  if (h.k != p->aim) {
    p->mine = 0;
    p->aim = h.k;
  }
  if (++p->mine < cost(p, a))
    return;
  p->mine = 0;
  if (door(a)) {
    int base=h.k-((a-DOOR)&1)*W*W;
    if (base<0 || base+W*W>=SZ || world[base]!=(open_door(a)?OPEN_DOOR:DOOR) ||
        world[base+W*W]!=world[base]+1 || nc+2>LEN(changes)) return;
    if (s.mode!=2 && p->inv[BOARD]>997) { msg(p,"NEED ROOM FOR 2 PLANKS"); return; }
    change(base,AIR);
    change(base+W*W,AIR);
    if (s.mode!=2) give(p,BOARD,2);
    p->score++;
    return;
  }
  if (nc==LEN(changes)) return;
  int drop = bramble(a) ? BUSH : a==MOUND ? DIRT : a==OVEN ? BRICK : a==BLOOM ? BEAN : (a == SHELF || a>=CLOCK_BLOCK) ? BOARD : a == SPROUT ? BEAN : a == GRASS ? DIRT : a;
  int amount = a == BUSH ? 3 : 1;
  if (s.mode != 2 && p->inv[drop] > 999 - amount) {
    msg(p, "PACK FULL - FREE SPACE FIRST");
    return;
  }
  change(h.k, AIR);
  p->score++;
  if (s.mode != 2) {
    give(p, drop, amount);
    if (a == LEAF && rnd() % 3 == 0)
      give(p, BUSH, 1);
  }
}
static void damage(Player *p, int n) {
  if (s.mode == 2 || s.mode == 1 || p->hurt)
    return;
  p->hurt = 34;
  p->hp -= max(1, n - (p->inv[COAT] > 0));
  if (p->hp <= 0) {
    p->deaths++;
    p->score = max(0, p->score - 30);
    spawn(p);
    s.anglers[p-s.p].airUsed=0;
    s.anglers[p-s.p].timer=0;
    msg(p, p->homeY==18 && p->homeX==64 && p->homeZ==66 ?
          "BACK AT CAMP - PACK KEPT" : "BACK AT COT - PACK KEPT");
  }
}
static void player(Player *p, Cmd c) {
  p->hurt = max(0, p->hurt - 1);
  p->ttl = max(0, p->ttl - 1);
  p->cool = max(0, p->cool - 1);
  p->yaw = remainderf(p->yaw + limit(c.yaw, -1, 1), 2 * PI);
  p->pitch = limit(p->pitch + c.pit, -1.54f, 1.54f);
  if ((unsigned)c.slot < 8)
    p->slot = c.slot;
  command(p, c.op, c.item);
  if (c.bits & PING) {
    s.pinX = fl(p->pos.x);
    s.pinZ = fl(p->pos.z);
    s.pinTime = 900;
    char note[44];
    snprintf(note, sizeof note, "P%d RALLY - ATLAS %d %d", (int)(p - s.p),
             s.pinX, s.pinZ);
    allmsg(note);
  }
  if ((c.bits & FLY) && (s.mode == 2 || badges() == 6))
    p->fly = !p->fly;
  float speed =
      (p->inv[BOOTS] ? .166f : .131f) * ((c.bits & SPRINT) ? 1.5f : 1);
  float f = cosf(p->yaw) * speed, r = sinf(p->yaw) * speed;
  float dx = f * c.dx + r * c.dz, dz = r * c.dx - f * c.dz;
  int water = get(p->pos) == SEA, stair = get(p->pos) == STEPS;
  if (p->fly || stair) {
    p->vy = ((!!(c.bits & JUMP)) - (!!(c.bits & DOWN))) * .16f;
    if (stair && c.dz > .25f)
      p->vy = .14f;
  } else if (water)
    p->vy = c.bits & JUMP ? .16f : c.bits & DOWN ? -.14f : -.024f;
  else {
    if (p->ground && (c.bits & JUMP))
      p->vy = p->inv[BOOTS] ? .318f : .265f;
    p->vy = fmaxf(p->vy - .022f, -.63f);
    if ((c.bits & JUMP) && p->vy < -.075f && badges() >= 3) {
      p->vy = -.075f;
      dx *= 1.4f;
      dz *= 1.4f;
    }
  }
  for (int i = 0; i < 2; i++) {
    V a = p->pos;
    if (i)
      a.z += dz;
    else
      a.x += dx;
    if (!blocked(a))
      p->pos = a;
    else if (p->ground || water) {
      a.y = fl(a.y + .12f) + 1.001f;
      if (!blocked(a) && !blocked(v(p->pos.x, a.y, p->pos.z)))
        p->pos = a;
    }
  }
  V q = p->pos;
  q.y += p->vy;
  p->ground = 0;
  if (!blocked(q))
    p->pos = q;
  else {
    if (p->vy < 0) {
      if (p->vy < -.55f && !water && !p->inv[BOOTS])
        damage(p, 2);
      p->ground = 1;
    }
    for (int j = 0; j < 8; j++) {
      q = p->pos;
      q.y += p->vy / 8;
      if (blocked(q))
        break;
      p->pos = q;
    }
    p->vy = 0;
  }
  line_tick(p);
  Hit h = aim(p);
  if (c.bits & DIG)
    mine(p, h);
  else
    p->mine = 0;
  if (c.bits & USE)
    use_pattern(p, h, (c.bits & SHAPE_MASK) >> SHAPE_SHIFT);
  if (c.bits & ACT) {
    int a = p->inv[FOOD] ? FOOD : p->inv[FRUIT] ? FRUIT : BUSH;
    if (p->inv[a]) {
      if (s.mode != 2)
        p->inv[a]--;
      p->food = min(10, p->food + (a == FOOD ? 8 : 4));
      p->hp = min(10, p->hp + (a==FOOD ? 4 : 2));
      msg(p, "PACK SNACK");
    } else
      msg(p, "GATHER BERRY BUSHES");
  }
  Angler *angler=s.anglers+(p-s.p);
  if (get(eyes(p))!=SEA) angler->airUsed=0;
  else if (s.mode==0 || s.mode==3) {
    if (angler->airUsed<AIR_TICKS) angler->airUsed++;
    else if (s.tick%60==0) damage(p,1);
  }
  if (s.mode == 0 || s.mode == 3) {
    if (storm() && s.tick%300==0 && !p->inv[COAT] &&
        outdoors(idx(fl(p->pos.x),fl(p->pos.y),fl(p->pos.z)))) {
      p->food=max(0,p->food-1);
      msg(p,"COLD - FIND COVER OR WEAR A CLOAK");
    }
    if (s.tick % (p->pos.y<13 && glow_rank()==2 ? 2100 : 1050) == 0)
      p->food = max(0, p->food - 1);
    if (s.tick % 135 == 0) {
      if (p->food >= 7 && angler->airUsed<AIR_TICKS)
        p->hp = min(10, p->hp + 1);
      if (!p->food)
        damage(p, 1);
    }

  }
}
static bool hearth_shelter(V pos) {
  return fabsf(pos.x-64.5f)<3.5f && fabsf(pos.z-64.5f)<3.5f &&
         fabsf(pos.y-18)<3 && at(64,18,64)==HEART;
}
static void mobs(void) {
  bool night = sun() < .36f;
  for (int i = 0; i < M; i++) {
    Mob *m = &s.crit[i];
    if (m->kind==MOTH) {
      // Hover near home and turn toward visitors. Never drift through a wall.
      float t=s.tick*.041f+i;
      V q=v(roost_x(i)+.5f+.65f*sinf(t),FLOOR_Y+.3f+.18f*cosf(t*2),
            FORK_Z+.5f+.48f*cosf(t));
      if (!blocked(q)) m->pos=q;
      float nearest=25;
      m->a=t;
      for (int j=0;j<N;j++) if (s.p[j].active) {
        V d=add(s.p[j].pos,mul(m->pos,-1));
        float distance=dot(d,d);
        if (distance<nearest) { nearest=distance; m->a=atan2f(d.x,-d.z); }
      }
      continue;
    }
    int bad = m->kind == 2;
    if (m->hp <= 0) {
      if (--m->wait <= 0) {
        m->hp = 3;
        m->pos.x = 5 + rnd() % 117;
        m->pos.z = 5 + rnd() % 117;
        m->pos.y = top(fl(m->pos.x), fl(m->pos.z));
      }
      continue;
    }
    if (bad && (!night || s.mode == 1 || s.mode == 2 || s.won))
      continue;
    Player *p = NULL;
    float d = 1000;
    for (int j = 0; j < N; j++)
      if (s.p[j].active) {
        // Protected players cannot lure wisps onto the camp spawn or
        // divert them from an exposed teammate.
        if (bad && hearth_shelter(s.p[j].pos)) continue;
        float l = dist(s.p[j].pos, m->pos);
        bool bait = !fern(i) && m->kind==1 && !m->wait && l < 8 &&
                    s.p[j].belt[s.p[j].slot] == BUSH && s.p[j].inv[BUSH];
        bool following = p && !fern(i) && m->kind==1 && !m->wait && d < 8 &&
                         p->belt[p->slot] == BUSH && p->inv[BUSH];
        if ((bait && !following) || (bait == following && l < d)) {
          d = l;
          p = s.p + j;
        }
      }
    if (bad && hearth_shelter(m->pos)) {
      // Drift back out, including wisps already inside a legacy save.
      m->pos.x+=m->pos.x<64.5f ? -.08f : .08f;
      continue;
    }
    if (!p)
      continue;
    if (fern(i)) { guide_step(m,p,d); continue; }
    if (m->wait > 0)
      m->wait--;
    if (m->kind>TRADER) { workday(m,i,p,d); continue; }
    if (m->kind==TRADER) {
      m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
      continue;
    }
    if (bad && s.tick % 300 == (D)i * 5 && d > 28) {
      float a = (rnd() % 628) * .01f;
      m->pos.x = limit(p->pos.x + cosf(a) * 15, 1, 126);
      m->pos.z = limit(p->pos.z + sinf(a) * 15, 1, 126);
      m->pos.y = top(fl(m->pos.x), fl(m->pos.z));
      continue;
    }
    bool lure = !bad && !m->wait && d < 8 &&
                p->belt[p->slot] == BUSH && p->inv[BUSH];
    if (lure && d < 1.8f)
      continue;
    if (lure || (bad && d < 24))
      m->a = atan2f(p->pos.x - m->pos.x, m->pos.z - p->pos.z);
    else if (rnd() % 77 == 0)
      m->a += rnd() % 61 * .09f;
    if (bad && d < 1.18f && !m->wait) {
      if (!nearby(p, LAMP))
        damage(p, 2);
      m->wait = 35;
    }
    float sp = bad ? .064f : .023f;
    V q = add(m->pos, v(sinf(m->a) * sp, 0, -cosf(m->a) * sp));
    if (bad && hearth_shelter(q)) continue;
    if (q.x < 1 || q.z < 1 || q.x >= 127 || q.z >= 127) {
      m->a += PI;
      continue;
    }
    if (!bad && !solid(get(add(q, v(0,-.1f,0)))) &&
        !solid(get(add(q, v(0,-1.1f,0)))) &&
        solid(get(add(m->pos,v(0,-.1f,0))))) {
      m->a += 1.8f;
      continue;
    }
    if (solid(get(q)))
      q.y += 1;
    if (q.y > H - 1)
      continue;
    if (!solid(get(add(q, v(0, -.05f, 0)))))
      q.y -= .08f;
    if (solid(get(q)) || get(q) == SEA) {
      m->a += 1.8f;
      continue;
    }
    m->pos = q;
  }
}
static void step(void) {
  nc = 0;
  if (s.loss)
    return;
  s.tick++;
  if (s.pinTime > 0)
    s.pinTime--;
  if (s.victoryTicks > 0)
    s.victoryTicks--;
  if (s.tick % DAY == 0) {
    s.days++;
    if (s.mode == 3 && !s.won && s.days >= 3) {
      s.loss = 1;
      milestone=true;
      dirty = true;
      return;
    }
  }
  for (int j = 0; j < N; j++)
    if (s.p[j].active) {
      player(s.p + j, in[j]);
      in[j].bits &= ~(USE | ACT | FLY | PING | SHAPE_MASK);
      in[j].op = 0;
      in[j].yaw = in[j].pit = 0;
    }
  mobs();
  tend_world();
  dirty = true;
}
