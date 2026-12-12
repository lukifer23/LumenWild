#pragma once
#include "ui.h"
#include "effects.h"
#include "camera.h"
#include "preview.h"
#ifdef LW_PAD_TEST
#include "record.h"
static SDL_atomic_t input_ready;
#endif
static SDL_GameController *pad;
static int btn(int b) { return pad && SDL_GameControllerGetButton(pad, b); }
static float axis(int n) {
  float a = pad ? SDL_GameControllerGetAxis(pad, n) / 32768.f : 0;
  return fabsf(a) < .2f ? 0 : a;
}
static void attach(void) {
  if (pad)
    SDL_GameControllerClose(pad);
  pad = NULL;
  for (int j = 0; !pad && j < SDL_NumJoysticks(); j++)
    if (SDL_IsGameController(j))
      pad = SDL_GameControllerOpen(j);
  freeze = 1;
}
// Project falling drops in world space so overhangs and walls shelter the player.
static void rain(Player *cam) {
  if (!showers()) return;
  Lens l=lens(cam);
  bool snow=l.eye.y>=24;
  bool windy=storm();
  float drift=sinf(s.tick*.045f);
  for (int i=0;i<(windy ? 425 : 280);i++) {
    D r=hash(i+123);
    float x=fl(l.eye.x)-5+(r&1023)*.01074f;
    float z=fl(l.eye.z)-5+((r>>10)&1023)*.01074f;
    float y=fl(l.eye.y)-3+(((r>>20)-s.tick*(snow ? 27 : 141))&4095)/512.f;
    if (snow) x+=.23f*sinf(i+s.tick*.063f);
    if (windy) x+=drift*.4f-(y-l.eye.y)*.28f;
    if (!inside(fl(x),fl(y),fl(z))) continue;
    int k=idx(fl(x),fl(y),fl(z));
    if (world[k] || !outdoors(k)) continue;
    V d=add(v(x,y,z),mul(l.eye,-1));
    float depthZ=dot(l.forward,d);
    if (depthZ<.6f) continue;
    int u=160+195*dot(l.right,d)/depthZ, b=120-195*dot(l.up,d)/depthZ;
    if ((unsigned)u>=SW) continue;
    int length=snow ? 2 : min(12,22/depthZ);
    for (int j=0;j<length;j++) {
      int col=u+(windy ? (int)(j*l.right.x*.28f) : 0);
      if ((unsigned)col<SW && (unsigned)(b+j)<SH && depthZ<depth[b+j][col])
        pixels[b+j][col]=mix(pixels[b+j][col],snow ? WHITE : 0xb9e0ff,snow ? 225 : 128);
    }
  }
}
static void paint(void) {
  // These panels cover the whole screen. No terrain work while browsing.
  if (inventory_page()) { inventory_panel(); return; }
  if (page == TITLE || page == CREATE || page == COPY_SLOT || page == CONNECT || page == WAITING ||
      ((page == HELP || page == OPTIONS) && returnto == TITLE)) {
    Player p = {.pos = {65, 28, 77}, .pitch = -.41f, .yaw = -.24f};
    // The title panorama is static until the view settings change.
    static D panorama[SH][SW];
    static int cached_detail = -1, cached_range;
    if (cached_detail != hd || cached_range != farclip) {
      view(&p);
      memcpy(panorama, pixels, sizeof pixels);
      cached_detail = hd;
      cached_range = farclip;
    } else
      memcpy(pixels, panorama, sizeof pixels);
  } else {
    Player cam = *self();
    bool external = third && shoulder_view(&cam, self());
    view(&cam);
    if (external)
      explorer(&cam,self(),me);
    if (page == PLAY) {
      rain(&cam);
      beacon_light(&cam);
      draw_motes(&cam);
      preview(&cam);
      if (!external)
        draw_hand(self());
    }
  }
  if (page == PLAY) {
    hud();
  }
  else
    menuart();
}
static void display(SDL_Renderer *r, SDL_Texture *t) {
  SDL_UpdateTexture(t, NULL, pixels, 320 * 4);
  SDL_RenderClear(r);
  SDL_RenderCopy(r, t, NULL, NULL);
  SDL_RenderPresent(r);
}
static void grab(const char *dir, const char *file) {
  SDL_Surface *sfc = SDL_CreateRGBSurfaceWithFormatFrom(
      pixels, 320, 240, 32, 1280, SDL_PIXELFORMAT_RGB888);
  char a[1024];
  snprintf(a, sizeof a, "%s/%s.bmp", dir, file);
  if (!sfc || SDL_SaveBMP(sfc, a))
    done = 1;
  SDL_FreeSurface(sfc);
}
#include "profile.h"
static int verify(SDL_Renderer *r, SDL_Texture *tex0, const char *dir) {
  if (mkdir(dir, 0700))
    return 2;
  Uint64 start = SDL_GetPerformanceCounter();
  generate(1701, 0);
  double generation_ms = elapsed_ms(start, SDL_GetPerformanceCounter());
  if (profile_route(r, tex0, dir, generation_ms))
    return 2;
  for (int j = 0; j < 2; j++) {
    hd = j;
    openpage(PLAY);
    D t = millis();
    D times[180], peak = 0;
    for (int i = 0; i < 180; i++) {
      D t0 = millis();
      self()->yaw = i * PI / 90;
      paint();
      display(r, tex0);
      times[i] = millis() - t0;
      if (times[i] > peak)
        peak = times[i];
      SDL_PumpEvents();
      if (done || SDL_QuitRequested())
        return 2;
    }
    printf("Detail %d, 180 presents, %u ms (includes vsync if enabled)\n", j,
           millis() - t);
    for (int i = 1; i < 180; i++) {
      int k = i;
      D a = times[i];
      while (k && times[k - 1] > a) {
        times[k] = times[k - 1];
        k--;
      }
      times[k] = a;
    }
    printf("median=%u p95=%u peak=%u ms\n", times[89], times[170], peak);
    char path[1024];
    snprintf(path, sizeof path, "%s/detail%d.txt", dir, j);
    FILE *f = fopen(path, "w");
    if (!f)
      return 2;
    fprintf(f, "threads %d median %u p95 %u peak %u ms\n", worker ? 2 : 1,
            times[89], times[170], peak);
    fclose(f);
  }
  openpage(BOOK);
  give(self(), LOG, 1);
  menu(0, 0, 1, 0, 0);
  assert(self()->inv[BOARD] == 21);
  menu(0, -1, 0, 0, 0);
  assert(page == BAG);
  cur = LAMP - 1;
  menu(0, 0, 1, 0, 0);
  assert(self()->belt[0] == LAMP);
  menu(0, 0, 0, 1, 0);
  assert(page == PLAY);
  puts("PASS menu craft, equip and back");
  generate(1701, 0);
  self()->yaw = 0;
  self()->hurt = 0;
  savefile[0] = 0;
  int list[] = {TITLE, CREATE, PLAY, BAG,     BOOK,
                MAP,   PAUSED, HELP, CONNECT, OPTIONS};
  const char *name[] = {"title", "world", "camp",  "pack", "recipes",
                        "map",   "pause", "guide", "join", "options"};
  for (int i = 0; i < LEN(list); i++) {
    openpage(list[i]);
    paint();
    display(r, tex0);
    grab(dir, name[i]);
  }
  openpage(PLAY);
  s.tick = 7800;
  paint();
  grab(dir, "night");
  openpage(MAP);
  cur = 1;
  paint();
  grab(dir, "journal");
  openpage(PLAY);
  s.won = 1;
  s.victoryTicks = 99;
  paint();
  grab(dir, "won");
  s.won = 0;
  s.victoryTicks = 0;
  s.tick = 1450;
  self()->pos = v(68, 25, 66);
  self()->yaw = -1.8f;
  self()->pitch = -.3f;
  hd = 0;
  paint();
  grab(dir, "vista");
  hd=1;
  self()->pos=v(85.5f,18,70.5f);
  self()->yaw=0;
  self()->pitch=0;
  s.tick=rain_start()+350;
  paint(); grab(dir,"storm");
  self()->pos.y=24;
  self()->pitch=-.55f;
  paint(); grab(dir,"snow");
  s.tick=rain_start()+1200;
  paint(); grab(dir,"mist");
  openpage(HELP); cur=2;
  paint(); grab(dir,"farm-guide");
  openpage(MAP); cur=2;
  paint(); grab(dir,"projects");
  menu(0,0,0,0,1);
  assert(tracking==1);
  openpage(PLAY);
  paint(); grab(dir,"trail");
  tracking=0;
  openpage(PLANS);
  cur=INN;
  paint(); grab(dir,"plans");
  menu(0,0,1,0,0);
  assert(page==PLANS && notice[0]);
  menu(1,0,0,0,0);
  assert(cur==PAVILION);
  menu(1,0,0,0,0);
  assert(cur==GREENHOUSE);
  menu(1,0,0,0,0);
  assert(cur==ARBOR);
  menu(0,0,1,0,0);
  assert(page==PLAY && pattern==ARBOR);
  openpage(PLANS);
  cur=pattern;
  menu(0,1,0,0,0);
  assert(cur==DECK);
  menu(0,0,1,0,0);
  assert(page==PLAY && pattern==DECK);
  return done ? 2 : 0;
}
static void escapePlay(void) {
  if (page == PLAY || page == BOOK || page == BAG || page == VAULT ||
      page == MAP)
    openpage(PAUSED);
}
static void button(int b) {
  if (page==PLAY && s.loss) {
    if (b==6 || (b==2 && !client)) finish_rush(b==2);
    return;
  }
  if (page==CREATE && (b==9 || b==10)) {
    slot=(slot-1+SLOTS/2)%SLOTS+1;
    openpage(CREATE);
    return;
  }
  if (page != PLAY) {
    if (inventory_page() && b==4) {
      filtered=!filtered;
      inventory_move(0);
      cue(FXTurn,.42f,filtered ? 1.22f : .9f,0);
      return;
    }
    if (page==VAULT && (b==9 || b==10)) {
      if (inventory_move(0)) {
        sendop(b==9 ? STORE_ONE : TAKE_ONE,cur+1);
        cue(FXLatch,.42f,b==9 ? .82f : 1.21f,0);
      }
      return;
    }
    if (page==PAUSED && (b==9 || b==10)) {
      openpage(PLANS);
      cur=pattern;
      cue(FXTurn,.45f,1,0);
      return;
    }
    if (page == PAUSED && b == 3) {
      do pattern=(pattern+1)%LEN(shapes); while (!unlocked(pattern));
      cue(FXTurn,.45f,1,0);
      return;
    }
    if (page == BAG && (b == 9 || b == 10)) {
      int slot = (self()->slot + (b == 9 ? 7 : 1)) % 8;
      if (client || listenfd >= 0)
        next.slot = slot;
      else {
        self()->slot = slot;
        dirty = true;
      }
      self()->ttl = 0;
      cue(FXClick,.35f,1,0);
      return;
    }
    if (b == 3 && (page == BAG || page == VAULT || page == BOOK)) {
      if (!inventory_move(0)) return;
      if (page == BAG) {
        for (int i = 0; i < entries(); i++) {
          cur = nav(1);
          if (stocked(cur+1))
            break;
        }
      } else if (page == VAULT)
        sendop(TAKE,cur + 1);
      else
        sendop(CRAFT_FIVE,cur);
      cue(page==BOOK ? FXForge : page==VAULT ? FXLatch : FXPack,.5f,1,0);
      return;
    }
    if (page == OPTIONS && cur == 3 && b == 2) {
      surface(BOARD,PUT_DOWN,1);
      warn(!audio ? "AUDIO UNAVAILABLE" : !sound ? "MUTED" : "TEST PLANK");
      return;
    }
    int from = page;
    menu((b == 12) - (b == 11), (b == 14) - (b == 13), b == 0,
         b == 1 || b == 6 || b == 4, b == 2);
    if (b==0 && from==BOOK)
      cue(FXForge,.52f,1,0);
    else if (b==0 && from==VAULT)
      cue(FXLatch,.5f,1,0);
    else
      cue(b==0 ? FXPack : b==1 ? FXBack : FXClick,.38f,1,0);
    return;
  }
  switch (b) {
  case 6:
    openpage(PAUSED);
    break;
  case 4:
    returnto = PLAY;
    openpage(MAP);
    break;
  case 0:
    next.bits |= JUMP;
    break;
  case 2:
    openpage(BAG);
    break;
  case 3:
    next.bits |= ACT;
    break;
  case 8:
    next.bits |= PING;
    break;
  case 13:
    next.bits |= USE;
    break;
  case 14:
    next.bits |= DIG;
    break;
  case 9:
  case 10:
    next.slot =
        ((next.slot == -1 ? self()->slot : next.slot) + (b == 9 ? 7 : 1)) % 8;
    break;
  case 11:
    next.bits |= FLY;
    break;
  case 12:
    openpage(BOOK);
    break;
  }
}
static void key(SDL_Scancode k) {
  switch (k) {
  case SDL_SCANCODE_LEFTBRACKET:
  case SDL_SCANCODE_RIGHTBRACKET:
    button(k == SDL_SCANCODE_LEFTBRACKET ? 9 : 10);
    break;
  case SDL_SCANCODE_V:
    if (page == PLAY) {
      third = !third;
      prefs(true);
    }
    break;
  case SDL_SCANCODE_P:
    if (page == PLAY)
      next.bits |= PING;
    break;
  case SDL_SCANCODE_UP:
    button(11);
    break;
  case SDL_SCANCODE_DOWN:
    button(12);
    break;
  case SDL_SCANCODE_LEFT:
    button(13);
    break;
  case SDL_SCANCODE_RIGHT:
    button(14);
    break;
  case SDL_SCANCODE_ESCAPE:
    button(page == PLAY ? 6 : 1);
    break;
  case SDL_SCANCODE_RETURN:
  case SDL_SCANCODE_SPACE:
    button(0);
    break;
  case SDL_SCANCODE_E:
    button(2);
    break;
  case SDL_SCANCODE_Q:
    button(3);
    break;
  case SDL_SCANCODE_M:
    button(4);
    break;
  case SDL_SCANCODE_F:
    if (page == PLAY)
      next.bits |= FLY;
    break;
  case SDL_SCANCODE_R:
    if (page == PLAY)
      next.bits |= USE;
    break;
  case SDL_SCANCODE_C:
    if (page == PLAY && !s.loss)
      openpage(BOOK);
    break;
  default:
    if (page == PLAY && k >= SDL_SCANCODE_1 && k <= SDL_SCANCODE_8)
      next.slot = k - SDL_SCANCODE_1;
    break;
  }
}
static void attemptExit(void) {
  if (!client && dirty && savefile[0] && !savegame()) {
    openpage(FAILSAVE);
    return;
  }
  done = 1;
}
#include "crewcheck.h"
static int game(int argc, char **argv) {
  if (argc==3) {
    crewCheck=!strcmp(argv[1],"--check-host") ? 1 : !strcmp(argv[1],"--check-guest") ? 2 :
              !strcmp(argv[1],"--check-usb") ? 3 : 0;
    if (crewCheck) {
      if (strlen(argv[2])>565 || mkdir(argv[2],0700)) return 2;
      memcpy(addr,(int[]){127,0,0,1},sizeof addr);
    }
  }
  bool test = argc == 3 && !strcmp(argv[1], "--verify");
  if (argc > 1 && !test && !crewCheck && strcmp(argv[1], "--play")) {
    fprintf(stderr, "--play [save-dir] or --verify NEW_DIR\n");
    return 2;
  }
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) {
    puts(SDL_GetError());
    return 2;
  }
  if (!test) {
    if (argc >= 3) {
      if (strlen(argv[2]) > 565)
        return 2;
      strcpy(basepath, argv[2]);
    } else {
      char *d = SDL_GetPrefPath("Lumenwild", "Isles");
      if (!d || strlen(d) > 565)
        return 2;
      strcpy(basepath, d);
      SDL_free(d);
    }
    prefs(false);
  }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
#ifdef TEKKO
  int flags = SDL_WINDOW_FULLSCREEN_DESKTOP;
#else
  int flags = SDL_WINDOW_RESIZABLE;
#endif
  SDL_Window *win =
      SDL_CreateWindow("Lumenwild | The Lantern Isles", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, 640, 480, flags);
  if (!win) {
    puts(SDL_GetError());
    return 2;
  }
  SDL_Renderer *r = SDL_CreateRenderer(
      win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!r)
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
  if (!r) {
    puts(SDL_GetError());
    return 2;
  }
  SDL_RendererInfo ri;
  SDL_GetRendererInfo(r, &ri);
  printf("Lumenwild 1.5 SDL video=%s renderer=%s\n",
         SDL_GetCurrentVideoDriver(), ri.name);
  SDL_RenderSetLogicalSize(r, 320, 240);
  SDL_ShowCursor(0);
  SDL_Texture *tex0 = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB888,
                                        SDL_TEXTUREACCESS_STREAMING, 320, 240);
  if (!tex0) {
    puts(SDL_GetError());
    return 2;
  }
  tune();
  foleySeed ^= (D)SDL_GetPerformanceCounter();
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    SDL_AudioSpec spec = {
        .freq = 22050, .format = AUDIO_S16SYS, .channels = 1, .samples = 512, .callback = mix_audio};
    audio = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
    if (audio)
      SDL_PauseAudioDevice(audio, 0);
  }
  printf("audio=%s device=%s\n", SDL_GetCurrentAudioDriver() ?
         SDL_GetCurrentAudioDriver() : "none", audio ? "open" : "unavailable");
  textures();
  front();
  attach();
  start_worker();
  printf("terrain threads=%d, input=%s\n", 1 + !!worker,
         pad ? SDL_GameControllerName(pad) : "keyboard");
  if (test) {
    int rc = verify(r, tex0, argv[2]);
    stop_worker();
    SDL_Quit();
    return rc;
  }
  liveEffects = true;
  float stride = 0;
  int grounded = 0, lastAir=0;
  D lastStrike = 0;
  bool digging = false, digHeld = false, strafeLeft = false, strafeRight = false;
  V lastPos = self()->pos;
  int lastPage = TITLE, priorTrust[2]={-1,-1};
  int priorFern=-1;
  int priorSeals=-1, priorWon=-1;
  int priorGlow=-1, priorLine=-1, priorFish=-1;
  unsigned phase = 0;
  D last = millis(), counter = last, shown = 0, autosave = last, repeat = 0;
  int frames = 0, prior = 0, trigger = 0, pausedctl = 0, rel = 0;
  while (!done) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT)
        attemptExit();
      if (e.type == SDL_WINDOWEVENT &&
          e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        escapePlay();
        freeze = 1;
      }
      if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad &&
          SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) ==
              e.cdevice.which) {
        escapePlay();
        attach();
      }
      if (e.type == SDL_CONTROLLERDEVICEADDED && !pad)
        attach();
      if (e.type == SDL_CONTROLLERBUTTONUP && e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
        digHeld = false;
      if (e.type == SDL_CONTROLLERBUTTONDOWN && page == PLAY && !freeze &&
          e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
        digHeld = true;
      if (e.type == SDL_KEYUP || e.type == SDL_KEYDOWN) {
        bool held = e.type == SDL_KEYDOWN && page == PLAY && !freeze;
        if (e.key.keysym.scancode == SDL_SCANCODE_A) strafeLeft = held;
        if (e.key.keysym.scancode == SDL_SCANCODE_D) strafeRight = held;
      }
      if (e.type == SDL_CONTROLLERBUTTONDOWN && !freeze)
        button(e.cbutton.button);
      if (e.type == SDL_KEYDOWN && !e.key.repeat) {
        if (page != PLAY || e.key.keysym.scancode < SDL_SCANCODE_RIGHT ||
            e.key.keysym.scancode > SDL_SCANCODE_UP)
          key(e.key.keysym.scancode);
      }
      if (e.type == SDL_MOUSEMOTION && page == PLAY) {
        next.yaw += e.motion.xrel * .003f;
        next.pit -= e.motion.yrel * .003f;
      }
      if (e.type == SDL_MOUSEBUTTONDOWN && page == PLAY) {
        if (e.button.button == SDL_BUTTON_RIGHT)
          next.bits |= USE;
        else
          next.bits |= DIG;
      }
      if (e.type == SDL_MOUSEWHEEL && page == PLAY)
        button(e.wheel.y < 0 ? 10 : 9);
    }
    if (page != PLAY || freeze)
      digHeld = strafeLeft = strafeRight = false;
    if (rel != (page == PLAY)) {
      rel = page == PLAY;
      SDL_SetRelativeMouseMode(rel);
    }
    if (freeze && !btn(0) && !btn(1) && !btn(2) && !btn(6) && axis(4) < .2f &&
        axis(5) < .2f)
      freeze = 0;
#ifdef LW_PAD_TEST
    if (!freeze && page == TITLE)
      SDL_AtomicSet(&input_ready, 1);
#endif
    const U *k = SDL_GetKeyboardState(NULL);
    int navx = (axis(0) > .6f) - (axis(0) < -.6f),
        navy = (axis(1) > .6f) - (axis(1) < -.6f);
    int move = (navx + navy * 3);
    D now = millis();
    soundtrack();
    if (page != PLAY && !freeze && move &&
        (move != prior || now - repeat > 190)) {
      menu(navy, navy ? 0 : navx, 0, 0, 0);
      repeat = now;
    }
    prior = move;
    if (axis(4) > .4f) {
      if (!trigger && page == PLAY && !freeze)
        next.bits |= USE;
      trigger = 1;
    } else
      trigger = 0;
    pump();
    if (neterr) {
      front();
      warn("LINK LOST OR SLOT IN USE");
    }
    if (joined && page == WAITING) {
      openpage(PLAY);
      freeze = 1;
    }
    if (now - last > 145)
      last = now - 99;
    while (now - last >= 33 + phase / 2) {
      last += 33 + phase / 2;
      phase = (phase + 1) % 3;
      if (!client && listenfd < 0 && page != PLAY)
        continue;
      Cmd c = next;
      next = (Cmd){.slot = -1};
      Player *p = self();
      if (page == PLAY && !freeze) {
        c.dx = limit(axis(0) + (strafeRight || k[SDL_SCANCODE_D]) - (strafeLeft || k[SDL_SCANCODE_A]), -1, 1);
        c.dz = limit(-axis(1) + k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S], -1, 1);
        float l = sqrtf(c.dx * c.dx + c.dz * c.dz);
        if (l > 1) {
          c.dx /= l;
          c.dz /= l;
        }
        c.yaw = limit(
            c.yaw + (axis(2) + k[SDL_SCANCODE_RIGHT] - k[SDL_SCANCODE_LEFT]) *
                        .015f * sense,
            -1, 1);
        c.pit = limit(
            c.pit + (-axis(3) + k[SDL_SCANCODE_UP] - k[SDL_SCANCODE_DOWN]) *
                        .012f * sense,
            -1, 1);
        if (btn(0) || k[SDL_SCANCODE_SPACE])
          c.bits |= JUMP;
        if (btn(1) || k[SDL_SCANCODE_LCTRL])
          c.bits |= DOWN;
        if (btn(7) || k[SDL_SCANCODE_LSHIFT])
          c.bits |= SPRINT;
        if (digHeld || btn(14) || axis(5) > .4f || k[SDL_SCANCODE_T] ||
            (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_LMASK))
          c.bits |= DIG;
      }
      bool hit = page == PLAY && (c.bits & DIG);
      if (hit && (!digging || now-lastStrike >= 210)) {
        Hit target = aim(p);
        strokeSide=-strokeSide;
        if (target.k >= 0 && victim(p,fminf(4,target.t))<0) {
          int a = world[target.k];
          if (audio && sound) strikesPlayed++;
          chips(p,target);
          surface(a,STRIKE,.62f);
        }
        struck = lastStrike = now;
      }
      digging = hit;
      if (page == PLAY && (c.bits & USE)) {
        placed = now;
        Hit focus=aim(p);
        int npc=victim(p,fminf(4,focus.t));
        if (npc>=0 && s.crit[npc].kind>=TRADER)
          cue(FXPack,.55f,1,0);
        else if (focus.k>=0 && world[focus.k]==SHELF)
          cue(FXTurn,.5f,1,0);
      }
      if (page == PLAY && lastPage == PLAY) {
        V delta = add(p->pos, mul(lastPos, -1));
        float moved = hypotf(delta.x,delta.z);
        if (moved > .6f) moved = 0;
        walking += .36f*(limit(moved*8,0,1)-walking);
        gait = fmodf(gait + moved * (PI/1.45f),2*PI);
        bool wet = get(p->pos) == SEA;
        if (!grounded && p->ground && !wet) {
          surface(get(add(p->pos,v(0,-.1f,0))),WALK_ON,.65f);
          cue(FXThud,.3f,.85f,24);
          lift = 1;
        }
        grounded = p->ground;
        if (wet != (get(lastPos) == SEA))
          cue(FXWater,.68f,.95f,0);
        int air=s.anglers[me].airUsed;
        if (air>=270 && lastAir<270) {
          cue(FXChink,.57f,.83f,0);
          cue(FXChink,.62f,1.23f,195);
        }
        lastAir=air;
        if (wet && get(eyes(p))==SEA && s.tick%51==0) {
          cue(FXWater,.36f,.70f,0);
          cue(FXWater,.20f,1.34f,95);
        }
        if (p->ground || wet) {
          stride += moved;
          if (stride > 1.45f) {
            stride -= 1.45f;
            int floor = get(add(p->pos, v(0, -.1f, 0)));
            if (!wet || get(eyes(p))!=SEA)
              surface(wet ? SEA : floor,WALK_ON,.32f+.12f*walking);
          }
        }
      }
      lastPos = p->pos;
      lastPage = page;

      if ((c.bits & JUMP) && p->ground)
        cue(FXRustle,.34f,1.2f,0);
      if ((c.bits & ACT) && (p->inv[FOOD] || p->inv[FRUIT] || p->inv[BUSH]))
        cue(FXRustle,.45f,1.32f,0);
      if (p->hurt > pausedctl)
        cue(FXBruise,.93f,.89f,0);
      pausedctl = p->hurt;

      if (c.bits & USE)
        c.bits |= pattern << SHAPE_SHIFT;
      if (client)
        transmit(c);
      else {
        in[0] = c;
        step();
#ifdef LW_PAD_TEST
        check_edit();
#endif
        broadcast();
      }
    }
    if (page==PLAY && priorSeals>=0 && (s.seals>priorSeals || s.won>priorWon))
      seal_chord(s.seals,s.won>priorWon);
    priorSeals=page==PLAY ? s.seals : -1;
    priorWon=s.won;
    Angler ang=s.anglers[me];
    if (page==PLAY && priorLine>=0) {
      if (!priorLine && ang.timer) cue(FXWater,.65f,.92f,0);
      if (priorLine>REEL_TICKS && ang.timer && ang.timer<=REEL_TICKS) {
        cue(FXWater,.8f,1.38f,0);
        cue(FXChink,.65f,1.4f,60);
      }
      if (ang.fish>priorFish) {
        cue(FXWater,.8f,.83f,0);
        cue(FXPack,.65f,1.2f,120);
      }
    }
    priorLine=page==PLAY ? ang.timer : -1;
    priorFish=ang.fish;
    int glow=bonded(s.crit+WEST_MOTH) | (bonded(s.crit+EAST_MOTH)<<1);
    if (page==PLAY && priorGlow>=0 && (glow & ~priorGlow)) {
      cue(FXChink,.46f,1.17f,0);
      cue(FXSetGlass,.54f,1.46f,140);
      if (glow==3) cue(FXChink,.45f,1.76f,290);
      for (int j=0;j<2;j++) if ((glow & ~priorGlow) & (1<<j)) {
        V pos=add(s.crit[WEST_MOTH+j].pos,v(0,1,0));
        for (int i=0;i<24;i++) {
          float a=i*2.4f;
          V speed=v(.07f*cosf(a),.02f+.012f*(i%8),.07f*sinf(a));
          motes[emitted++%LEN(motes)]=(Mote){pos,speed,s.tick,i%2 ? GOLD : TEAL,true};
        }
      }
    }
    priorGlow=page==PLAY ? glow : -1;
    int stage=fern(FERN) ? s.crit[FERN].hp : 0;
    if (page==PLAY && priorFern>=WAITING_FERN && stage>priorFern &&
        dist(self()->pos,s.crit[FERN].pos)<12) {
      cue(FXRustle,.45f,.89f,0);
      cue(FXChink,.39f,stage==FOUND_ORE ? 1.55f : .94f,125);
      if (stage==FOUND_ORE) cue(FXChink,.34f,1.92f,320);
    }
    priorFern=page==PLAY ? stage : -1;
    // React to authoritative progress only, including jobs done by a guest.
    for (int town=0;town<2;town++) {
      int rank=s.trust[town];
      if (page==PLAY && priorTrust[town]>=0 && rank>priorTrust[town]) {
        const Project *job=&projects[rank-1];
        V pos=s.crit[6+2*town+(job->role==BAKER)].pos;
        cue(FXForge,.32f,.8f,0);
        cue(FXChink,.5f,1.f,90);
        if (rank>=FRIENDS) cue(FXChink,.56f,1.44f,230);
        if (rank==LEN(projects)) {
          cue(FXSetGlass,.49f,1.62f,350);
          cue(FXChink,.44f,1.92f,530);
        }
        for (int i=0;i<24;i++) {
          float a=i*2.4f;
          V velocity=v(.063f*cosf(a),.08f+.009f*(i%9),.063f*sinf(a));
          motes[emitted++%LEN(motes)]=(Mote){add(pos,v(0,1.9f,0)),velocity,s.tick,i%2 ? GOLD : TEAL,true};
        }
      }
      priorTrust[town]=page==PLAY ? rank : -1;
    }
    if (savefile[0] && !client && dirty && (milestone || now - autosave >= 35000)) {
      milestone=false;
      if (!savegame())
        msg(self(), "SAVE FAILED - CHECK FREE SPACE");
      autosave = now;
    }
    if (now - counter >= 1000) {
      if (getenv("LW_FRAME_LOG"))
        printf("page %d presents %d elapsed %u ms\n", page, frames, now-counter);
      fps = frames;
      frames = 0;
      counter = now;
    }
    // Vsync already paces the accelerated renderer. Bound software fallback.
    D interval = page != PLAY ? 50 : (ri.flags & SDL_RENDERER_PRESENTVSYNC) ? 0 : 16;
    if (now - shown >= interval) {
      shown = now;
      if (page == PLAY) {
        mining = digging || (struck && now-struck < 210 && now-struck < now-placed);
        D start = mining ? struck : placed;
        float phase = !start ? 1 : limit((now-start)/(mining ? 210.f : 270.f),0,1);
        // Quick extension, a brief impact and slower recovery.
        static int priorItem=-1;
        int item=self()->belt[self()->slot];
        if (item!=priorItem) { equipDip=1; priorItem=item; }
        static D lastPose;
        float elapsed=limit((now-lastPose)*.001f,0,.12f);
        lastPose=now;
        bool feed=false;
        if (item==BUSH && self()->inv[BUSH] && !mining) {
          Hit h=aim(self());
          int id=victim(self(),fminf(4,h.t));
          feed=id>=0 && s.crit[id].kind==1;
        }
        offering+=((float)feed-offering)*(1-expf(-10.f*elapsed));
        if (equipDip>0) equipDip*=expf(-17.f*elapsed);
        windup=phase<.22f ? sinf(phase*PI/.22f) : 0;
        float recovery=limit((phase-.48f)/.52f,0,1);
        followThrough=4*recovery*(1-recovery);
        phase=fmaxf(0,(phase-.16f)/.84f);
        float contact = mining ? .29f : .38f;
        float t = phase < contact ? phase/contact : (1-phase)/(1-contact);
        swing = t*t*(3-2*t);
        lift *= expf(-13.f*elapsed);
      }
      paint();
#ifdef LW_PAD_TEST
      capture_view();
#endif
      display(r, tex0);
      if (crewCheck) crew_check_frame();
      frames++;
    } else
      SDL_Delay(1);
  }
  int rc = crewCheck && !crew_pass ? 3 : 0;
  if (!client && savefile[0] && dirty && !savegame()) {
    fprintf(stderr, "Save failed\n");
    rc = 2;
  }
  liveEffects = false;
  stop_worker();
  netreset();
  closeworld();
  if (audio) {
    SDL_CloseAudioDevice(audio);
    printf("Gameplay score %u samples peak %d, FX %u samples peak %d\n",scored,scorePeak,sounded,fxPeak);
    printf("Audio output %u nonzero samples, peak %d\n", audibleSamples, audioPeak);
  }
  if (pad)
    SDL_GameControllerClose(pad);
  SDL_DestroyTexture(tex0);
  SDL_DestroyRenderer(r);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return rc;
}
