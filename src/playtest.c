// Drive the live desktop game loop, including save, quit, resume and exit.
#define LW_PAD_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
static void pad_event(int b, bool down) {
  SDL_Event e = {.type = down ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP};
  e.cbutton.button = b;
  assert(SDL_PushEvent(&e) == 1);
}
static void press(int b) {
  pad_event(b,true);
  SDL_Delay(75);
  pad_event(b,false);
  SDL_Delay(110);
}
static void strafe(SDL_Scancode key, int ms) {
  SDL_Event e = {.key = {.type = SDL_KEYDOWN, .state = SDL_PRESSED}};
  e.key.keysym.scancode = key;
  SDL_PushEvent(&e);
  SDL_Delay(ms);
  e.type = SDL_KEYUP;
  e.key.state = SDL_RELEASED;
  SDL_PushEvent(&e);
}
static void wait_edit(int stage) {
  for (int i=0;i<300 && SDL_AtomicGet(&progress)<stage;i++)
    SDL_Delay(5);
  assert(SDL_AtomicGet(&progress)==stage);
}
static void turn(int x,int y) {
  SDL_Event e={.type=SDL_MOUSEMOTION};
  e.motion.xrel=x;
  e.motion.yrel=y;
  assert(SDL_PushEvent(&e)==1);
  SDL_Delay(160);
}
static void prepare_drill(const char *base) {
  assert(openworld(base,1,0,1701)==0);
  approach_cave();
  walk_to(68.5f,50.5f);
  walk_to(68.5f,43.5f);
  await_ground();
  walk_to(58.5f,43.5f);
  walk_to(58.5f,44.8f);
  for (int x=57;x<=59;x++) harvest(x,7,46,.5f);
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=4});
  walk_to(58.5f,43.5f);
  walk_to(68.5f,43.5f);
  walk_to(78.5f,43.5f);
  walk_to(78.5f,44.8f);
  assert(self()->inv[PICK] && look_at(v(78.5f,7.5f,46.5f)).k==idx(78,7,46));
  assert(savegame());
  closeworld();
}
static int play_session(void *user) {
  (void)user;
  for (int i = 0; i < 1000 && !SDL_AtomicGet(&input_ready); i++)
    SDL_Delay(10);
  assert(SDL_AtomicGet(&input_ready));
  if (drill_run) {
    press(0); press(12); press(12); press(12); press(0);
    SDL_Delay(900);
    for(int i=0;i<3;i++) {
      if(i==1) turn(-177,0);
      if(i==2) { turn(177,0); turn(177,0); }
      pad_event(14,true);
      wait_edit(i+1);
      pad_event(14,false);
      SDL_Delay(650);
    }
    press(6); press(11); press(11); press(11); press(0);
    turn(262,0); turn(262,0);
    strafe(SDL_SCANCODE_D,1110);
    turn(262,0); turn(262,0);
    press(6); press(2);
    strafe(SDL_SCANCODE_D,1770);
    press(0);
    strafe(SDL_SCANCODE_A,1020);
    SDL_Delay(850);
    press(6); press(11); press(0);
    press(11); press(0);
    return 0;
  }
  int keys[] = {0,  12, 12, 12, 12, 0,  4,  14, 1, 2,  14, 1, 6,
                11, 0,  0,  12, 12, 12, 0,  6, 11, 0,  1, 0};
  for (int i = 0; i < LEN(keys); i++) {
    if (i == 6) {
      SDL_Delay(500);
      // Select a wall, then aim south across the open camp apron.
      for (int j = 0; j < 4; j++) {
        SDL_Event shape = {.type = SDL_CONTROLLERBUTTONDOWN};
        shape.cbutton.button = (int[]){6,3,3,1}[j];
        SDL_PushEvent(&shape);
        SDL_Delay(200);
      }
      SDL_Event look = {.type = SDL_MOUSEMOTION};
      look.motion.xrel = 1047;
      look.motion.yrel = 117;
      // Turn in several ticks to respect the one-radian simulation limit.
      look.motion.xrel /= 4;
      look.motion.yrel /= 4;
      for (int j=0; j<4; j++) {
        SDL_PushEvent(&look);
        SDL_Delay(135);
      }
      SDL_Delay(480);
      press(13);
      wait_edit(1);
      SDL_Delay(800);
      // Use the build planner to return from wall to single. Trying
      // the locked lodge first must leave the planner open.
      press(6); press(9);
      for (int j=0;j<WALL+LEN(shapes)-INN;j++) press(11);
      press(0);
      for (int j=INN;j<LEN(shapes);j++) press(12);
      press(0);
      SDL_Delay(320);
      // R1 switches to dirt. SEL+R1 must match the plank in the crosshair
      // before mining it, or the rebuilt wall below will be wrong.
      press(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
      pad_event(4,true);
      press(10);
      pad_event(4,false);
      pad_event(14,true);
      wait_edit(2);
      pad_event(14,false);
      SDL_Delay(1050);
      press(13);
      wait_edit(3);
      SDL_Delay(720);
      press(6); press(2);
      SDL_Delay(450);
      strafe(SDL_SCANCODE_A,680);
      press(0);
      strafe(SDL_SCANCODE_D,1160);
      SDL_Delay(700);
    }
    SDL_Event e = {.type = SDL_CONTROLLERBUTTONDOWN};
    if (keys[i]==4) { press(4); continue; }
    e.cbutton.button = keys[i];
    SDL_PushEvent(&e);
    SDL_Delay(130);
  }
  SDL_Delay(300);
  SDL_Event quit = {.type = SDL_QUIT};
  SDL_PushEvent(&quit);
  return 0;
}
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  drill_run=argc==3 && !strcmp(argv[2],"--motion");
  if ((!drill_run && argc != 2) || mkdir(argv[1], 0700))
    return 2;
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER))
    return 2;
  if (getenv("LW_CAPTURE")) {
    movie = malloc((size_t)RATE*DURATION*FRAME_BYTES);
    assert(movie);
  }
  if (drill_run) prepare_drill(argv[1]);
  input_script = SDL_CreateThread(play_session, "pad", NULL);
  assert(input_script);
  char *args[] = {"lumenwild", "--play", argv[1], NULL};
  int rc = lumenwild_entry(3, args);
  assert(!input_script);
  write_clip(argv[1]);
  if (drill_run) {
    assert(!rc && openworld(argv[1],1,0,1701)==1 && !badmain);
    printf("Reload x %.2f, motor samples %u, hits %u, breaks %u\n",
           self()->pos.x,motorSamples,strikesPlayed,breakCues);
    assert(third && self()->pos.x<64 && self()->pos.z>69 && self()->inv[PICK] && self()->inv[COPPER]==3);
    assert(audio && motorSamples>4000 && strikesPlayed>=3 && breakCues==3);
    closeworld();
    puts("PASS live drill, audio, shoulder walk and reload");
    return 0;
  }
  assert(!rc);
  assert(openworld(argv[1], 1, 0, 1701) == 1 && !badmain);
  assert(!s.pinTime && self()->belt[self()->slot]==BOARD);
  assert(s.deeds[0] == 7 && self()->inv[BOARD] == 10 && emitted >= 117);
  assert(third);
  if (audio) {
    printf("Placement cues %u, mining hits %u, break cues %u\n",placeCues,strikesPlayed,breakCues);
    assert(placeCues == 2 && strikesPlayed >= 1 && breakCues == 1);
    assert(voiceIndex && scored > 90000 && scorePeak > 3000 && sounded > 10000 && fxPeak > 7000);
  }
  audio = 0;
  for (int x = 63; x <= 65; x++)
    for (int y = 18; y <= 19; y++)
      assert(at(x,y,69) == BOARD);
  openpage(PLAY);
  self()->ttl = 0;
  self()->pos = v(64.5f,18.05f,66.5f);
  self()->pitch = -.15f;
  third = 0;
  pattern = WALL;
  paint();
  grab(argv[1],"wall");
  generate(1701,1);
  self()->yaw = PI;
  self()->pitch = -.5f;
  D before = digest(world,SZ);
  paint();
  grab(argv[1],"preview");
  self()->inv[BOARD] = 5;
  paint();
  grab(argv[1],"short");
  assert(digest(world,SZ) == before && self()->inv[BOARD] == 5);
  openpage(BAG);
  button(3);
  assert(self()->inv[cur+1]);
  button(10);
  assert(self()->slot == 1);
  button(0);
  assert(self()->belt[1] == cur+1);
  command(self(), EQUIP, BOARD);
  give(self(), LOG, 5);
  openpage(BOOK);
  button(3);
  assert(self()->inv[BOARD] == 30 && !self()->inv[LOG]);
  pattern = SINGLE;
  closeworld();
  build_camp(argv[1]);
  // Capture both views from one saved position. Neither camera may move the player.
  Player cam, original = *self();
  assert(shoulder_view(&cam, self()));
  assert(trace(eyes(&cam), dir(&cam), 11, true).k == aim(self()).k);
  assert(!memcmp(&original, self(), sizeof original));
  openpage(PLAY);
  self()->ttl = 0;
  third = 0;
  paint();
  grab(argv[1], "built-first");
  third = 1;
  paint();
  grab(argv[1], "built-third");
  // A solid block immediately behind the eye forces a first-person fallback.
  int wall = idx(64, 19, 65);
  U old = world[wall];
  world[wall] = ROCK;
  assert(!shoulder_view(&cam, self()));
  world[wall] = old;
  puts("PASS shoulder view, identical aim, wall fallback, pause toggle");
  slot = 2;
  slotinfo();
  assert(occupied == 1 && info.p[0].inv[BOARD] == 7);
  FILE *broken = fopen(savefile, "ab");
  assert(broken && fputc(1, broken) == 1 && !fclose(broken));
  slotinfo();
  assert(occupied == 2 && info.vault[BOARD] == 7 && s.vault[BOARD] == 0);
  closeworld();
  openpage(CREATE);
  button(2);
  assert(page == COPY_SLOT && destination == 3);
  button(13);
  button(0);
  assert(page == COPY_SLOT && notice[0]);
  button(14);
  int held = copy_lock(basepath, 3);
  assert(held >= 0);
  button(0);
  assert(page == COPY_SLOT && empty_slot(basepath, 3));
  close(held);
  assert(copy_slot(basepath, 2, 3, 2, preview_sum + 1));
  assert(empty_slot(basepath, 3));
  button(14);
  button(13);
  assert(destination == 3 && !notice[0]);
  paint();
  grab(argv[1], "copy-world");
  button(0);
  assert(page == CREATE && slot == 3 && occupied == 1 && info.vault[BOARD] == 7);
  assert(copy_slot(basepath, 3, 2, 1, preview_sum));
  button(2);
  button(1);
  assert(page == CREATE && slot == 3 && empty_slot(basepath, 4));
  button(2);
  button(0);
  assert(slot == 4 && occupied == 1 && info.vault[BOARD] == 7);
  assert(openworld(basepath, 4, 0, 0) == 1 && s.vault[BOARD] == 7);
  s.vault[BOARD] = 0;
  assert(savegame());
  closeworld();
  slot = 2;
  slotinfo();
  assert(occupied == 2 && info.vault[BOARD] == 7);
  puts("PASS primary and fallback world copies, busy and occupied slots, stale preview, independent save");
  char backup[680];
  snprintf(backup, sizeof backup, "%s/isle2.lw.bak", basepath);
  broken = fopen(backup, "ab");
  assert(broken && fputc(1, broken) == 1 && !fclose(broken));
  slotinfo();
  assert(occupied == -1);
  printf("PASS live placement, %u particles, %u sounds, verified backup preview and corruption warning\n", emitted, voiceIndex);
  puts("PASS SDL button events, map and journal, pack, workbench, SEL+R1 plank "
       "match, save, reopen and leave");
  return 0;
}
