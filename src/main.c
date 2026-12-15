#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "io.h"
#undef NDEBUG
#include <assert.h>
#include "buildtest.h"
#include "copy.h"
#include "cabin.h"
static volatile sig_atomic_t done;
static void stop(int sig) {
  (void)sig;
  done = 1;
}
static void waitms(int n) {
  struct timespec ts = {0, 1000000 * n};
  nanosleep(&ts, NULL);
}
static int tests(const char *base) {
  if (mkdir(base, 0700))
    return 2;
  assert(openworld(base, 1, 0, 8917) == 0);
  Player *p = self();
  assert(!blocked(p->pos));
  assert(world[idx(64, 18, 64)] == HEART);
  D h = digest(world, SZ);
  generate(8917, 0);
  assert(h == digest(world, SZ));
  for (int i = 0; i < 30; i++)
    step();
  assert(p->ground);
  p->yaw = 1.57f;
  p->pitch = -.76f;
  Hit a = aim(p);
  assert(a.k >= 0 && a.prev >= 0);
  int count = p->inv[BOARD];
  use(p, a);
  assert(world[a.prev] == BOARD && p->inv[BOARD] == count - 1);
  in[0].bits = DIG;
  for (int i = 0; i < 14; i++)
    step();
  in[0].bits = 0;
  assert(p->inv[BOARD] == count);
  in[0].bits = PING;
  step();
  assert(s.pinTime == 900);
  step();
  assert(s.pinTime == 899);
  assert(savegame());
  D checksum = digest(world, SZ);
  step();
  assert(savegame());
  FILE *f = fopen(savefile, "wb");
  assert(f);
  fputs("torn", f);
  fclose(f);
  assert(openworld(base, 1, 0, 1) == 1 && !s.won &&
         checksum == digest(world, SZ) && badmain);
  for (int i = 0; i < 4; i++) {
    generate(239 + i, i);
    in[0].bits = SPRINT | DIG | JUMP;
    in[0].dz = 1;
    for (int j = 0; j < DAY * 3; j++) {
      in[0].yaw = .009f;
      step();
      if (j % 100 == 0) {
        assert(valid(&s));
        assert(snapshot(0) < CAP);
      }
    }
    assert(s.loss == (i == 3));
  }
  generate(1701, 1);
  s.crit[0].kind = MOTH;
  assert(!valid(&s));
  s.crit[0].kind = 1;
  int pane = idx(64, 20, 65), wall = pane - W;
  world[pane] = GLASS;
  world[wall] = ROCK;
  V eye = v(64.5f, 20.5f, 66.5f), forward = v(0, 0, -1);
  assert(trace(eye, forward, 6, false).k == wall);
  assert(trace(eye, forward, 6, true).k == pane);
  eye.x = 64.02f;
  assert(trace(eye, forward, 6, false).k == pane);
  assert(solid(GLASS));
  world[pane] = FRUIT;
  p->inv[BEAN] = 999;
  use(p, (Hit){.k = pane});
  assert(world[pane] == FRUIT && !p->inv[FRUIT]);
  p->inv[BEAN]--;
  use(p, (Hit){.k = pane});
  assert(!world[pane] && p->inv[FRUIT] == 3 && p->inv[BEAN] == 999);
  build_camp(base);
  grazer_test();
  pattern_tests(base);
  settlement_tests(base);
  harvest_tests(base);
  project_tests(base);
  site_tests(base);
  generate(1701,0);
  s.crit[WEST_MOTH].hp=5;
  assert(!valid(&s));
  s.crit[WEST_MOTH].hp=4;
  for (int i=0;i<4;i++) {
    s.crit[EAST_MOTH].hp=i ? 4 : 3;
    self()->pos=i==3 ? v(64.5f,18,66.5f) : v(68.5f,7,43.5f);
    self()->food=9;
    s.tick=i==2 ? 2099 : 1049;
    in[0]=(Cmd){.slot=-1};
    step();
    assert(self()->food==(i==1 ? 9 : 8));
  }
  puts("PASS cave hunger before and after bonding, surface hunger and invalid moth state");
  generate(1701, 3);
  s.tick = DAY * 3 - 1;
  s.days = 2;
  in[0] = (Cmd){.bits = PING};
  step();
  assert(s.loss && !s.pinTime);
  puts("PASS creature validation, glass sight and targeting, full harvest, dusk cutoff");
  printf("PASS seeded worlds, walking, placement and dig, ping, "
         "corrupt-save fallback, 4 x 3 days. state=%zu cmd=%zu\n",
         sizeof s, sizeof(Cmd));
  return 0;
}
static int serve(const char *base, int slot, int mode, D seed, const char *ip,
                 int port,int layout,int rules) {
  listenfd = listener(port, ip);
  if (listenfd < 0) {
    perror("listen");
    return 3;
  }
  int opened = open_snapshot(base,slot,mode,seed,-1,0,true);
  if (opened < 0 || (!opened && layout && !expand_world(layout,rules)) || (!opened && !savegame())) {
    fprintf(stderr, "%s\n", opened == -2 ? "Save slot already open" : "Cannot open or save world");
    return 2;
  }
  stow_cart(0);
  s.p[0].active = 0;
  printf("Lumenwild server %s:%d seed %u mode %d\n", ip, port, s.seed, s.mode);
  fflush(stdout);
  unsigned phase = 0;
  D t = millis(), saved = t;
  int old = 0;
  while (!done) {
    pump();
    int n = 0;
    for (int i = 1; i < N; i++)
      n += s.p[i].active;
    if (n != old) {
      printf("players=%d\n", n);
      fflush(stdout);
      if (n < old && !savegame())
        perror("save");
      old = n;
    }
    if (millis() - t >= 33 + phase / 2) {
      t += 33 + phase / 2;
      phase = (phase + 1) % 3;
      if (millis() - t > 120)
        t = millis();
      if (n) {
        step();
        broadcast();
      }
    }
    if (dirty && (milestone || millis() - saved > 30000)) {
      milestone=false;
      if (!savegame())
        perror("save");
      saved = millis();
    }
    waitms(2);
  }
  return !dirty || savegame() ? 0 : 4;
}
static int probe(const char *ip, int port, int id, bool inspect) {
  if (!join(ip, port, id))
    return 2;
  D start = millis(), last = start, firsttick = 0;
  int frames = 0, seen = 0, boards = 0;
  D init = 0;
  while (!done && millis() - start < 16000) {
    pump();
    if (neterr)
      return 3;
    if (joined && millis() - last >= 33) {
      last = millis();
      int n = 0;
      for (int j = 1; j < N; j++)
        n += s.p[j].active;
      seen = max(seen, n);
      if (!frames) {
        init = digest(world, SZ);
        boards = self()->inv[BOARD];
        if (inspect) {
          printf("peer %d world %08x inventory %08x\n", me, init,
                 digest((U *)self()->inv, sizeof self()->inv));
          return 0;
        }
        firsttick = s.tick;
      }
      // Make a different number of seed batches per guest. A full player
      // cannot eat berries, so snacks cannot distinguish fresh inventories.
      bool seeds = frames >= 20 && frames < 20 + id * 6 && (frames - 20) % 6 == 0;
      // Aim at distinct floor tiles from the actual arrival positions.
      // The host may move a late joiner sideways to clear another player.
      Player *p=self();
      V d=add(v(60.5f+2*id,17.99f,70.5f),mul(eyes(p),-1));
      float turn=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
      float tilt=atan2f(d.y,hypotf(d.x,d.z))-p->pitch;
      transmit((Cmd){
          .slot = 0,
          .yaw=frames<=12 && frames%3==0 ? limit(turn,-1,1) : 0,
          .pit=frames<=12 && frames%3==0 ? limit(tilt,-1,1) : 0,
          .dx=frames>24 ? (id-2)*.6f : 0,
          .op=seeds ? CRAFT : 0, .item=12,
          .bits = frames == 18 ? USE | ((id == 2 ? WALL : id == 1 ? CHIMES : SINGLE) << SHAPE_SHIFT) : 0});
      if (++frames == 90) {
        printf(
            "peer %d saw %d guests, world %08x -> %08x, boards %d, initial boards %d, tick %u inventory %08x\n",
            me, seen, init, digest(world, SZ), self()->inv[BOARD], boards, s.tick,
            digest((U *)self()->inv, sizeof self()->inv));
        if (at(62,18,70)!=MUSIC_BOX || at(66,18,70)!=BOARD) return 5;
        if (self()->inv[BUSH]!=4-id || self()->inv[BEAN]!=2+4*id) return 5;
        for(int x=63;x<=65;x++) for(int y=18;y<=19;y++)
          if(at(x,y,70)!=BOARD) return 5;
        return s.tick > firsttick + 30 && digest(world, SZ) != init ? 0 : 4;
      }
    }
    waitms(1);
  }
  return 5;
}
#ifndef HEADLESS
#include "game.h"
#include "paneltest.h"
static void grove_panels(const char *base) {
  assert(!strcmp(saved_area(&s),"GROVE"));
  openpage(HELP);
  button(13);
  assert(cur==GUIDE_PAGES-1);
  paint(); grab(base,"grove-guide");
  button(14);
  assert(cur==0);
  openpage(MAP);
  paint(); grab(base,"grove-map");
  openpage(PLANS);
  for (int i=ARBOR;i<PLAN_COUNT;i++) button(11);
  assert(cur==ARBOR);
  paint(); grab(base,"arbor-plan");
  openpage(PLAY);
}
static void fair_panels(const char *base) {
  openpage(BOOK);
  for (int n=0;cur!=KILN_MOSAIC && n<LEN(recipes);n++) button(11);
  assert(cur==KILN_MOSAIC);
  paint(); grab(base,"mosaic");
  button(4);
  assert(filtered && cur==KILN_MOSAIC);
  button(0);
  openpage(MAP);
  cur=2;
  paint(); grab(base,"commission");
  openpage(PLAY);
}
static void cabin_view(const char *base,const char *name) {
  textures();
  hd=1;
  openpage(PLAY);
  paint();
  grab(base,name);
}
#endif
#ifndef HEADLESS
#include "expedition.h"
#include "lifecycle.h"
#endif
int main(int argc, char **argv) {
  signal(SIGPIPE, SIG_IGN);
  signal(SIGTERM, stop);
  signal(SIGINT, stop);
  for (int i = 0; i < N; i++)
    peers[i].fd = -1;
#ifndef HEADLESS
  if (argc==3 && !strcmp(argv[1],"--lifecycle")) {
    if (mkdir(argv[2],0700)) return 2;
    lifecycle(argv[2]);
    return 0;
  }
  if (argc==3 && !strcmp(argv[1],"--expedition")) {
    if (mkdir(argv[2],0700)) return 2;
    expedition(argv[2]);
    return 0;
  }
  if (argc==3 && !strcmp(argv[1], "--panels")) {
    if (mkdir(argv[2],0700)) return 2;
    panel_test(argv[2]);
    return 0;
  }
#endif
  if (argc==3 && !strcmp(argv[1], "--grove")) {
    if (mkdir(argv[2],0700)) return 2;
    grove_route(argv[2]);
    return 0;
  }
  if (argc==3 && !strcmp(argv[1], "--fair")) {
    if (mkdir(argv[2],0700)) return 2;
    fair_route(argv[2]);
    return 0;
  }
  if (argc==3 && !strcmp(argv[1], "--courtyard")) {
    if (mkdir(argv[2],0700)) return 2;
    courtyard(argv[2]);
    return 0;
  }
  if (argc==3 && !strcmp(argv[1], "--lagoon")) {
    if (mkdir(argv[2],0700)) return 2;
    lagoon_route(argv[2]);
    return 0;
  }
  if (argc==3 && !strcmp(argv[1], "--glowdeep")) {
    if (mkdir(argv[2],0700)) return 2;
    glow_route(argv[2]);
    return 0;
  }
  if (argc==3 && !strcmp(argv[1], "--homestead")) {
    if (mkdir(argv[2],0700)) return 2;
    homestead(argv[2]);
    hamlet(argv[2]);
    return 0;
  }
  if (argc == 3 && !strcmp(argv[1], "--crossing")) {
    if (mkdir(argv[2],0700)) return 2;
    crossing(argv[2]);
    return 0;
  }
  if (argc == 3 && !strcmp(argv[1], "--village")) {
    if (mkdir(argv[2],0700)) return 2;
    village_route(argv[2]);
    return 0;
  }
  if (argc == 3 && !strcmp(argv[1], "--lodge")) {
    if (mkdir(argv[2],0700)) return 2;
    lodge(argv[2]);
    return 0;
  }
  if (argc == 3 && !strcmp(argv[1], "--cabin")) {
    if (mkdir(argv[2],0700)) return 2;
    cabin(argv[2]);
    return 0;
  }
  if (argc == 3 && !strcmp(argv[1], "--workshop")) {
    // A new directory only. Import the finished island into an unused slot.
    if (mkdir(argv[2], 0700))
      return 2;
    build_camp(argv[2]);
    Player *p = self();
    s.mode = 1;
    give(p, BOARD, 25);
    give(p, LOG, 12);
    give(p, ROCK, 16);
    give(p, GLASS, 12);
    give(p, LAMP, 5);
    give(p, COPPER, 6);
    command(p, STORE, COPPER);
    command(p, EQUIP, BOARD);
    p->pitch = -.22f;
    if (!savegame() || openworld(argv[2], 2, 0, 1) != 1 || badmain ||
        self()->inv[BOARD] != 32 || s.vault[COPPER] != 6 ||
        at(64,19,69) != CHEST || self()->belt[0] != BOARD)
      return 3;
    puts("PASS workshop reloaded with 32 planks and six copper in the vault");
    return 0;
  }
  if (argc == 3 && !strcmp(argv[1], "--test"))
    return tests(argv[2]);
  if (argc >= 3 && !strcmp(argv[1], "--server")) {
    int m = argc > 4 ? atoi(argv[4]) : 0;
    int layout=argc>6 ? atoi(argv[6]) : 0, rules=argc>7 ? atoi(argv[7]) : 0;
    if ((unsigned)m > 3 || (unsigned)layout>GEOLOGIES || (rules&~WORLD_RULES) ||
        (!layout && rules) || ((rules&TOUGH_NIGHTS) && (m==1 || m==2)))
      return 2;
    return serve(argv[2], 1, m, argc > 3 ? strtoul(argv[3], NULL, 10) : 1701,
                 argc > 5 ? argv[5] : "127.0.0.1", PORT,layout,rules);
  }
  if (argc >= 4 && (!strcmp(argv[1], "--probe") || !strcmp(argv[1], "--inspect"))) {
    int rc=probe(argv[2], argc > 4 ? atoi(argv[4]) : PORT, atoi(argv[3]),
                 !strcmp(argv[1], "--inspect"));
    netreset();
    return rc;
  }
#ifndef HEADLESS
  return game(argc, argv);
#else
  puts("Usage: --server NEW_SAVE_DIR [seed] [mode 0-3] [bind IPv4] [layout 0-6] [rules 0-15] or --test "
       "NEW_DIR");
  return 1;
#endif
}
