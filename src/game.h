#pragma once
#define LUMENWILD_VERSION "6.4"
#include "ui.h"
static void night_panel(D now);
#include "effects.h"
static void practice_cue(bool begin,float pitch) { cue(begin ? FXLatch : FXTurn,.52f,pitch,0); }
#include "camera.h"
#include "preview.h"
#include "songactions.h"
#include "songview.h"
#include "guestbook.h"
#include "runcard.h"
#ifdef LW_PAD_TEST
#include "record.h"
static SDL_atomic_t input_ready;
static SDL_Thread *input_script;
#endif
#ifdef LW_DUEL_TEST
static void duel_frame(double hz);
#endif
#ifdef LW_DUO_TEST
static void duo_frame(void);
static void duo_command(Cmd *c);
#endif
static SDL_GameController *pad;
static int btn(int b) { return pad && SDL_GameControllerGetButton(pad, b); }
#ifdef LW_EVENT_PAD
static Sint16 eventPadAxes[6];
#endif
static float axis(int n) {
#ifdef LW_EVENT_PAD
  return eventPadAxes[n] / 32768.f;
#else
  float a = pad ? SDL_GameControllerGetAxis(pad, n) / 32768.f : 0;
  return a;
#endif
}
#include "controls.h"
#include "wingview.h"
#include "channelview.h"
#include "charmfx.h"
#include "watchlight.h"
#include "moonview.h"
#include "orewing.h"
#include "huntfx.h"
#include "gatefx.h"
#include "dawn.h"
static void attach(void) {
  if(padEdit.sampling) center_cancel("PAD CHANGED   CENTER CHECK STOPPED");
  if (pad)
    SDL_GameControllerClose(pad);
  pad = NULL;
  for (int j = 0; !pad && j < SDL_NumJoysticks(); j++)
#if defined(LW_DUEL_TEST) && !defined(LW_EVENT_PAD)
    if (SDL_JoystickIsVirtual(j))
#endif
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
    int across=fl(x),row=fl(z),level=fl(y);
    if (!open_sky(across,level,row) || world[idx(across,level,row)]) continue;
    V d=add(v(x,y,z),mul(l.eye,-1));
    float depthZ=dot(l.forward,d);
    if (depthZ<.6f) continue;
    int u=160+focal*dot(l.right,d)/depthZ, b=120-focal*dot(l.up,d)/depthZ;
    if ((unsigned)u>=SW) continue;
    int length=snow ? 2 : min(12,22/depthZ);
    for (int j=0;j<length;j++) {
      int col=u+(windy ? (int)(j*l.right.x*.28f) : 0);
      if ((unsigned)col<SW && (unsigned)(b+j)<SH && depthZ<depth[b+j][col])
        pixels[b+j][col]=mix(pixels[b+j][col],snow ? WHITE : 0xb9e0ff,snow ? 225 : 128);
    }
  }
}
#include "railguide.h"
#include "cabview.h"
#include "railstage.h"
#include "fieldlens.h"
#include "fieldpages.h"
#include "harbor.h"
#include "register.h"
#include "postdesk.h"
#include "moondesk.h"
#include "postview.h"
#include "beltpage.h"
#include "beltview.h"
#include "renewal.h"
#include "drafting.h"
#include "draftview.h"
#include "draftscene.h"
#include "portlog.h"
#include "portview.h"
#include "portaudio.h"
#include "railaudio.h"
#include "townfx.h"
#include "lodgefx.h"
#include "runfx.h"
#include "shellfx.h"
#include "outtrail.h"
#include "grazerbook.h"
#include "pastureview.h"
#include "covelog.h"
#include "tidebook.h"
#include "catchfx.h"
#include "pasturefx.h"
#include "outings.h"
#include "outingcards.h"
#include "postcards.h"
#include "outingview.h"
#include "cookview.h"
#include "kitmenu.h"
#include "shortcutview.h"
static void tools_panel(void);
static void warden_panel(D beat);
static void paint(void) {
  paintBegan=SDL_GetPerformanceCounter();
  houseBeat.live=false;
  if(kitDesk.open) { kit_panel();return; }
  if(page==MOON_BOARD) {
    // This early panel bypasses the first-person camera. Interpolate
    // from this frame's simulation clock, even while the camera rests.
    poseFraction=liveEffects ? limit(renderFraction,0,1) : 1;
    moon_panel(liveEffects ? millis() : s.tick*33u);return;
  }
  if(page==POST_DESK) { sign_panel();return; }
  if(page==COVE_LOG) { covelog_panel(liveEffects ? (millis()%2880000)/33.3333f : s.tick%86400);return; }
  if(page==COURSE_CARD) { clock_panel();return; }
  if(page==GUESTBOOK) { room_panel(liveEffects ? millis() : s.tick*33u);return; }
  if(page==STUDIO) { music_panel(millis());return; }
  if(page==BELTS) { belt_panel();return; }
  if (page==COOKBOOK) {
    D time=millis();
    if (liveEffects) pan_present(time);
    cook_panel(time);
    return;
  }
  if (page==RAIL_BOOK) { rail_guide();return; }
  if (page==OUTINGS) { outing_panel(liveEffects ? (millis()%2880000)/33.3333f : s.tick%86400); return; }
  if (page==MY_PLANS) { desk_panel(); return; }
  if (page==COMPANIONS) { grazer_panel(liveEffects ? (millis()%2880000)/33.3333f : s.tick%86400); return; }
  if (page==TIDE_LOG) { tide_panel(liveEffects ? (millis()%2880000)/33.3333f : s.tick%86400); return; }
  if (page==PORT_LOG) { port_log(liveEffects ? millis()/33 : s.tick); return; }
  if (page==NAME_ENTRY) { inscription_panel(); return; }
  if (page==CREATE) { world_select(); return; }
  if (page==COPY_SLOT) { copy_panel(); return; }
  if (page==NEW_TRAILS) { trails_panel(); return; }
  if (page==TITLE) { harbor_menu(liveEffects ? millis() : 0); return; }
  if (page==PLAY && on_watch() && watchRun.choosing && !arena.paused) { watch_selector();return; }
  if (page==FIELD_LENS) { field_page(); return; }
  bool external=false;
  if (page==REST) { rest_panel(millis()); return; }
  if (page==GUARDIANS) { hunt_panel(liveEffects ? millis() : s.tick*33); return; }
  if (page==WAYGATES) { gate_panel(); return; }
  if (page==PALETTE) { palette_panel(); return; }
  if (page==CROSSINGS) { crossing_panel(); return; }
  if (page==MAP_SETUP) { setup_panel(); return; }
  if (page==CREW || page==LOST_LINK) { crew_panel(); return; }
  if (page==SKY_MAP) { sky_chart(); return; }
  if (page==PLANS) { plans_panel(); return; }
  if (page==PAD) { pad_panel(); return; }
  if (page==CAMP_TOOLS) { tools_panel();return; }
  if (page==NIGHT_BOOK) { night_panel(liveEffects ? millis() : s.tick*33u);return; }
  if (page==KEEPER_PAGE) { warden_panel(liveEffects ? (millis()%2880000)/33 : s.tick);return; }
  if (page==ISLANDS) { island_library(); return; }
  if (page==MAP && !cur) { chart(); return; }
  poseFraction=page==PLAY && liveEffects && !rawCamera ? limit(renderFraction,0,1) : 1;
  if (page==PLAY) animate_crew();
  // These panels cover the whole screen. No terrain work while browsing.
  if (page==HELP) { guide();return; }
  if (inventory_page()) { inventory_panel(); return; }
  if (page==CHARMS) { charm_panel(liveEffects ? millis() : s.tick*33); return; }
  if (page==GEAR) { gear_panel(); return; }
  if (page==STYLE) { style_panel(); return; }
  if (page==TALK) { conversation(liveEffects ? millis()/33u : s.tick); return; }
  if (page == CONNECT || page == WAITING ||
      (page == OPTIONS && returnto == TITLE)) {
    Player p = {.pos = {65, 28, 77}, .pitch = -.41f, .yaw = -.24f};
    // The menu background is static until the view settings change.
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
    Player pose=page==PLAY && liveEffects ? smooth_view(self(),millis(),renderFraction) : *self();
    Player cam = pose;
    bool rink=page==PLAY && skating(me) && !s.loss && !down(me);
    float normalFocal=focal;
    bool wide=wide_draft();
    if(rink) {
      Tile c=cloud_center(s.cloud.run[me].isle-1);
      cam.pos=v(c.x+.5f,46.23f,c.z+.5f);
      cam.pitch=-PI*.5f; cam.yaw=0;
      set_projection(101.f);
      external=true;
    } else external = (sky.active || (third && s.far.time[me])) ? flight_view(&cam,&pose) : third && shoulder_view(&cam, &pose);
    if (page==PLAY && liveEffects && !external) climb_view(&cam,self(),millis());
    if(page==PLAY && activeBox>=0) music_pose(millis());
    view(&cam);
    if (external)
      explorer(&cam,&pose,me);
    if(page==PLAY && !sky.active && !training) {
      rail_scene(&cam);
      light_scene(lens(&cam),poseFraction);
      if(activeBox>=0) box_performance(lens(&cam));
    }
    if(page==PLAY && riding(me) && !s.loss && !down(me)) {
      draw_motes(&cam);
      if(!external) {
        handStep=hd ? 1 : 2;
        driver_view();
        handStep=0;
      }
      rail_hud();
      return;
    }
    if (page == PLAY && aloft(me) && !s.loss && !down(me)) {
      port_scene(&cam);
      if(!external && !s.cloud.run[me].finished) {
        handStep=hd ? 1 : 2;
        draw_hand(self());
        handStep=0;
      }
      if(rink) set_projection(normalFocal);
      port_hud();
      return;
    }
    if (page == PLAY) {
      rain(&cam);
      beacon_light(&cam);
      if (sky.active) flight_scene(&cam);
      else if (!training && !s.loss && !down(me)) {
        if (s.far.layout) { voyage_scene(&cam);hollow_scene(lens(&cam));wing_scout(lens(&cam)); }
        if(liveEffects && flags.count) post_flourish(lens(&cam),renderFraction);
        pilot_marker(&cam);
        windwake(&cam);
        gate_scene(&cam,liveEffects ? renderFraction : 1);
        if (s.hunt.entered) hunt_scene(&cam,liveEffects ? renderFraction : 1);
        village_marker(&cam);
        if (tracking==LINE_ROUTE && !by_line(self()) && mine_here(self())>=0) mine_lights(&cam,WANT_DEPOT);
        if (tracking==3) mine_lights(&cam,mine_needs(self()));
        if (outing_route(tracking)) mine_lights(&cam,outing_mine(self()));
        if (line_way_out() && !by_line(self())) mine_lights(&cam,WANT_EXIT);
      }
      HudAim focusAim={0};
      if (!sky.active) {
        focusAim=prepare_hud();
        if(needle.race && paw_floor(needle.race)==SPRING_MAT) spring_marker(&cam,needle.race);
        if (needle.guided) walk_lights(lens(&cam),poseFraction);
        if (needle.focus) trail_focus(lens(&cam),needle.focus-1,poseFraction);
        if (liveEffects) trail_sound();
        watch_light(lens(&cam));
        focus_scene(&cam,external,liveEffects ? renderFraction : 1);
      }
      if (liveEffects && raising.n) raise_light(&cam);
      if (liveEffects) { fishing_scene(&cam); grazer_scene(&cam); }
      draw_motes(&cam);
      if (draftMode && !s.loss && !down(me)) draft_scene(&cam);
      else if (!sky.active && !mirror_trial() && (builder.on || (guide_aim(self())<0 && !warden_aim(self())))) preview(&cam);
      if (wide) set_projection(normalFocal);
      if (!sky.active && !external && !down(me) && !wide) {
        if(page==PLAY && !s.loss) wave_wake();
        cinder_view(&cam);
        handStep=hd ? 1 : 2;
        if (s.far.sailing[me] && !mining && swing<.01f && !s.anglers[me].timer) tiller_view();
        else {
          draw_hand(self());
          if (lineTip.z>0) {
            Lens l=lens(&cam);
            V tip=local_point((Joint){l.eye,l.right,l.up,l.forward},lineTip.x,lineTip.y,lineTip.z);
            fishing_line(l,tip,me);
          }
        }
        handStep=0;
      }
      if (sky.active) flight_hud();
      else hud(&cam,external,focusAim);
      return;
    }
  }
  menuart();
}
static void display(SDL_Renderer *r, SDL_Texture *t) {
  crisp_budget();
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
  for (int j=ARBOR;j<PLAN_COUNT-1;j++) menu(1,0,0,0,0);
  menu(0,1,0,0,0);
  assert(cur==DECK);
  menu(0,0,1,0,0);
  assert(page==PLAY && pattern==DECK);
  return done ? 2 : 0;
}
static void escapePlay(void) {
  if (sky.active) {
    if (!sky.over) sky.paused=true;
    next=(Cmd){.slot=-1};
    return;
  }
  if (training) {
    if (!ring_over()) arena.paused=true;
    if (on_watch()) {
      watchRun.mend=false;
      watchRun.look=0;
    }
    next=(Cmd){.slot=-1};
    return;
  }
  if (page==PLAY && (s.loss || down(me))) return;
  if (page == PLAY || page == BOOK || page == BAG || page == VAULT ||
      page == MAP || page==GEAR || page==CHARMS || page==STYLE || page==TALK || page==GUARDIANS || page==FIELD_LENS || page==TIDE_LOG || page==COVE_LOG || page==MOON_BOARD || page==NIGHT_BOOK || page==KEEPER_PAGE || page==POST_DESK || (page==NAME_ENTRY && entry.origin==POST_DESK) || page==COMPANIONS || page==OUTINGS || page==COOKBOOK)
    openpage(PAUSED);
}
// On the GA36 the power key toggles the panel backlight. It does not
// suspend the process or generate SDL_WINDOWEVENT_FOCUS_LOST.
static bool panel_asleep(const char *path) {
  FILE *f=fopen(path,"r");
  if (!f) return false;
  int level=-1;
  bool off=fscanf(f,"%d",&level)==1 && level==0;
  fclose(f);
  return off;
}
static void sleep_controls(bool sleeping) {
  if (sleeping) {
    bool playing=page==PLAY;
    escapePlay();
    next=(Cmd){.slot=-1};
    sprintOn=false;
    stroke=(Stroke){0};
    if (playing && page==PAUSED)
      warn(client || listenfd>=0 ? "CREW STILL PLAYING   A RESUME" : "PAUSED WHEN SCREEN WENT OFF   A RESUME");
    if (!client && savefile[0] && dirty) milestone=true;
  }
  freeze=1;
  if (audio) SDL_PauseAudioDevice(audio,sleeping);
}
#include "railinput.h"
#include "camptools.h"
static void trigger_edge(int t) {
  if (freeze) return;
  consume_select();
  if (page==PAD && !padEdit.open) pad_feedback(15+t,-1);
  if(kitDesk.open) { kit_button(t ? 16 : 15);return; }
  if(page==STUDIO) { studio_history(t);return; }
  if (page==PAUSED && t && tools_available()) { tools_open();return; }
  if(page==PAUSED && !t && !training && !sky.active && !aloft(me) && !riding(me) && !down(me) && !s.loss) {
    post_directory(-1);return;
  }
  if(page==BAG && t) { belt_page();cue(FXPack,.44f,1,0);return; }
  if(page==PLANS) {
    switch_plans(t ? 1 : -1);
    cue(FXTurn,.46f,t ? 1.15f : .9f,0);
    return;
  }
  if(page==COPY_SLOT && !t && info.far.layout && !info.hollow.built) {
    copyHollows=!copyHollows;
    notice[0]=0;
    cue(FXPack,.42f,copyHollows ? 1.2f : .83f,0);
    return;
  }
  if(page==COPY_SLOT && t && hall_choice()) {
    copyHalls=!copyHalls;
    notice[0]=0;
    cue(FXPack,.42f,copyHalls ? 1.18f : .84f,0);
    return;
  }
  if (page==MAP) {
    if(!cur && mineMap && has_halls(&s) && t) {
      if(vaultPage) vaultPage=false; else vault_page();
      freeze=1;
      chime(CHIME_TURN,.43f,vaultPage ? 1.19f : .86f,0);
    } else if (!t) atlas_herd();
    else if (!cur && !mineMap) {
      hideLights=!hideLights;
      chime(hideLights ? CHIME_DROP : CHIME_TRAIL,.38f,hideLights ? .83f : 1.13f,0);
      prefs(true);
      freeze=1;
    }
    return;
  }
  if (page!=PLAY) return;
  if(riding(me)) { cart_key(t ? CART_GO|CART_FAST : CART_BRAKE); return; }
  if (t) start_dig(); else next.bits|=USE;
}
static void interact(void) {
  Player *p=self();
  Hit h=aim(p);
  int target=attack_target(p,h);
  Interaction focus=interaction(p,h,target,target<0 ? cast_cell(p,h) : -1);
  int i=focus.target;
  switch (focus.action) {
  case Y_PILOT: port_open(i,false); break;
  case Y_KEEPER: warden_open(); break;
  case Y_TRADE:
    speaker=i;
    openpage(TALK);
    talkTips=false;
    p->ttl=0;
    list_deals();
    greeting(i);
    break;
  case Y_MOON: moon_open(i);break;
  case Y_SHELL: shell_interact(i);break;
  case Y_POST: begin_sign(i);break;
  case Y_GRAZER: grazer_open(i,false); break;
  case Y_COURSE: clock_open(i);break;
  case Y_ROOM: room_open(i);break;
  case Y_MUSIC: studio_open(i);break;
  case Y_COOK: start_cooking(i); break;
  case Y_TANK: tide_open(-1,i); break;
  case Y_ALTAR: hunt_open(i); break;
  case Y_BOARD:
    next=(Cmd){.slot=-1,.op=BOARD_CART};
    sprintOn=false;
    break;
  case Y_LOG: tide_open(water_kind(i%W,i/W%W,sun()<.36f),-1); break;
  case Y_SNACK: next.bits|=ACT; break;
  }
}
#include "guideaction.h"
static void button(int b) {
  if (page==CAMP_TOOLS) { tools_button(b);return; }
  if (page==NIGHT_BOOK) { night_button(b);return; }
  if (page==KEEPER_PAGE) { warden_button(b);return; }
  if (page==TITLE && b==9) { learn_world();return; }
  if (page==HELP && indexCursor<0 && b==3) {
    GuideLink link=guide_link(cur);
    if (link.label) { guide_action(link,cur);return; }
  }
  if (page==HELP && !cur && indexCursor<0 && can_learn()) {
    if (b==3 || (coach.active && (b==9 || b==10))) {
      int n=coach.stage;
      if (b==3 && n==LESSON_COUNT) n=0;
      if (b!=3) n=max(0,min(LESSON_COUNT-1,n+(b==9 ? -1 : 1)));
      lesson_set(n,b!=3 || !coach.active);
      openpage(PLAY);
      freeze=1;
      if (!coach.active) msg(self(),"LESSONS PAUSED   FIELD GUIDE Y TO RESUME");
      return;
    }
  }
  if(kitDesk.open) { kit_button(b);return; }
  if(page==PLANS && (b==6 || (catalogOrigin>=0 && b!=7))) {
    if(plan_index_button(b)) cue(b==0 ? FXPack : b==1 ? FXBack : FXTurn,.42f,1,0);
    return;
  }
  if(b==7 && (page==PLANS || inventory_page() || (page==MY_PLANS && desk.screen==BROWSE_PLANS))) {
    open_kit();return;
  }
  if(page==MOON_BOARD) { moon_button(b);return; }
  if(page==POST_DESK) { sign_button(b);return; }
  if(page==MAP && !cur && !marking && !mineMap && b==3 && !s.loss && !down(me) &&
     selectedPlace>=POST_ROUTE && selectedPlace<POST_END) {
    post_directory(selectedPlace-POST_ROUTE);return;
  }
  if(page==COVE_LOG) { covelog_button(b);return; }
  if(page==COURSE_CARD) { clock_button(b);return; }
  if(page==GUESTBOOK) { room_button(b);return; }
  if(page==STUDIO) { music_button(b);return; }
  if(page==BELTS) { belt_button(b);return; }
  if(page==MAP && !cur && vaultPage) {
    vault_button(b);
    cue(b==1 ? FXBack : FXTurn,.42f,1,0);
    return;
  }
  if (page==COOKBOOK) { cook_button(b,millis()); return; }
  if (tram_button(b)) return;
  if (page==NAME_ENTRY) { inscription_button(b); return; }
  if (drafting_button(b)) {
    if (page!=MY_PLANS || (!notice[0] && desk.screen==BROWSE_PLANS)) cue(FXTurn,.38f,1.04f,0);
    return;
  }
  if (port_button(b) || outing_button(b)) return;
  if (grazer_button(b) || tide_button(b)) return;
  if (b==4 && page==CREATE && occupied) {
    warn(occupied>0 ? "RENAME VIA START   R1 CREW   SELECT" : "PROTECTED SLOT");
    return;
  }
  if (b==4 && ((page==CREATE && !occupied) || (page==CREW && !client && !copyTo))) { start_inscription(); return; }
  if (page==FIELD_LENS) { lens_button(b); return; }
  if (page==PAUSED && b==7) { open_lens(); return; }
  if (trial_button(b)) return;
  if (page==CROSSINGS) { crossing_button(b); return; }
  if(page==MAP && b==3 && !s.loss &&
      (cur==2 || (!cur && !marking && !mineMap && selectedPlace>=GUEST_ROUTE && selectedPlace<POST_ROUTE))) {
    guest_list(cur==2 ? -1 : selectedPlace-GUEST_ROUTE);
    return;
  }
  if (page==MAP && cur==1 && b==3 && !s.loss) {
    hunt_open(-1);
    cue(FXTurn,.45f,1,0);
    return;
  }
  if (page==GUARDIANS && b==3) {
    hunt_use_relic();
    cue(FXPack,.42f,1,0);
    return;
  }
  if (page==MAP && !cur && s.far.layout && !marking && !mineMap &&
      (b==7 || (b==3 && (selectedPlace==CAMP || (selectedPlace>=OUTLAND && selectedPlace<FISH_ROUTE))))) {
    crossing_open();
    return;
  }
  if (page==MAP_SETUP) { setup_button(b); return; }
  if (page==NEW_TRAILS) { trails_button(b); return; }
  if (page==COPY_SLOT && b==4 && available_trails(&info)) { examine_island();return; }
  if (page==COPY_SLOT && b==6 && extras_choice()) {
    copy_extras();
    notice[0]=0;
    cue(FXPack,.42f,copyDark || copyUnder || copyRaids ? 1.2f : .83f,0);
    return;
  }
  if (page==COPY_SLOT && b==3 && line_choice()) {
    copyLine=!copyLine;
    notice[0]=0;
    cue(FXPack,.42f,1,0);
    return;
  }
  if (page==COPY_SLOT && b==2 && info.far.layout && !info.cloud.site[0]) {
    copyLayout=copyLayout ? 0 : COPY_PORTS;
    notice[0]=0;
    return;
  }
  if (b==2 && ((page==CREATE && !occupied) || (page==COPY_SLOT && !info.far.layout))) {
    start_setup();
    return;
  }
  if (page==WAITING && heldWorld && (b==1 || b==6 || b==4)) {
    if (peers[0].fd>=0) release(peers);
    neterr=0;
    openpage(LOST_LINK);
    return;
  }
  if (page==CREW || page==LOST_LINK) { crew_button(b); return; }
  if (page==PAUSED && b==10) { crew_open(); return; }
  if (page==TITLE && b==3) { trial_map(selectedCourse); return; }
  if (page==SKY_MAP && b==4) { showGhost=!showGhost; return; }
  if (page==SKY_MAP && (b==9 || b==10)) { trial_map(selectedCourse+(b==9 ? -1 : 1)); return; }
  if (page==MAP && cur==3 && b==3 && keeper_available()) {
    fly_circuit(HOME_RUN);
    return;
  }
  if ((page==GEAR || page==CHARMS) && (b==9 || b==10)) {
    menu(0,b==9 ? -1 : 1,0,0,0);
    cue(FXTurn,.48f,1,0);
    return;
  }
  if (page==GEAR && b==3) {
    gearRow=cur;
    outfitTurn=0;
    openpage(STYLE);
    cur=style_row(s.outfit[me]);
    self()->ttl=0;
    return;
  }
  if (page==STYLE && (b==9 || b==10)) {
    outfitTurn=(outfitTurn+(b==9 ? 7 : 1))%8;
    return;
  }
  if (page==OPTIONS && b==3) {
    memset(&padEdit,0,sizeof padEdit);
    padLast=NULL;
    padReturn=cur;
    openpage(PAD);
    return;
  }
  if (page==PAD) {
    if(padEdit.open) { tune_button(b);return; }
    if (b==3) { padEdit.checking=!padEdit.checking; padEdit.note=NULL; padLast=NULL; return; }
    if (padEdit.checking) return;
    if(b==2) { edit_sticks();return; }
    if (b==6 || b==1) { openpage(OPTIONS); cur=padReturn; freeze=1; }
    if (b==0) hurt_sound(false,false);
    return;
  }
  if (page==TITLE && (b==6 || b==10)) { quick_world(b==6); return; }
  if (page==TITLE && b==2) { begin_ring(); return; }
  if (training && ring_button(b)) return;
  if (page==PLAY && s.loss) {
    if (b==6 || (b==2 && !client)) finish_rush(b==2);
    return;
  }
  if (page==PLAY && down(me)) {
    if (b==6) finish_rush(false);
    else if (b==0) { next=(Cmd){.slot=-1,.op=RESPAWN}; freeze=1; }
    return;
  }
  if (builder_button(b)) {
    if (page!=PLAY || !builder.request) cue(FXTurn,.45f,1,0);
    return;
  }
  if (page==MAP && cur==0 && (b==9 || b==10 || b==3 || b==8)) {
    chart_special(b);
    cue(FXTurn,.42f,1,0);
    return;
  }
  if (page==CREATE && b==3) { browse_islands(); return; }
  if ((page==ISLANDS || page==COPY_SLOT) && (b==9 || b==10)) {
    int delta=b==9 ? -ISLAND_ROWS : ISLAND_ROWS;
    if (page==ISLANDS) library_move(delta);
    else { destination=(destination-1+delta+SLOTS)%SLOTS+1; notice[0]=0; }
    return;
  }
  if (page==CREATE && (b==9 || b==10)) {
    slot=adjacent_slot(slot,ISLAND_ROWS);
    openpage(CREATE);
    return;
  }
  if (page != PLAY) {
    if (page==TALK && b==10 && speaker>=6 && speaker<10 && neighbor_on(&s,speaker-6)) {
      visit_friend();
      return;
    }
    if (page==TALK && b==3) {
      talkTips=!talkTips;
      cue(FXTurn,.40f,talkTips ? 1.1f : .85f,0);
      return;
    }
    if (page==TALK && b==0 && !talkTips && dealCount) {
      // Only confirm a sale after the host has actually handed over stock.
      int product=(deals[cur]>>15)&63;
      int before=self()->inv[product];
      talk_menu(0,1,0,0);
      if (client || listenfd>=0) cue(FXClick,.36f,1,0);
      else if (self()->inv[product]>before) {
        cue(FXPack,.51f,1.2f,0);
        cue(FXChink,.47f,1.22f,82);
      } else cue(FXBack,.43f,.72f,0);
      return;
    }
    if (page==PLANS && (b==9 || b==10 || b==3)) {
      if (b==3) plan_supplies();
      else cycle_material(b==9 ? -1 : 1);
      cue(FXTurn,.42f,1,0);
      return;
    }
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
    if (page==PAUSED && b==9) {
      openpage(PLANS);
      cur=pattern;
      cue(FXTurn,.45f,1,0);
      return;
    }
    if (page == PAUSED && b == 3) {
      do pattern=(pattern+1)%LEN(shapes); while (!unlocked(pattern));
      buildTurns=0;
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
    bool wasDozing=dozing;
    menu((b == 12) - (b == 11), (b == 14) - (b == 13), b == 0,
         b == 1 || b == 6 || b == 4, b == 2);
    if (from==REST && page==REST && dozing && !wasDozing) dawn_song();
    else if (b==0 && (from==BOOK || from==GEAR))
      cue(FXForge,.52f,1,0);
    else if (b==2 && from==BOOK)
      cue(FXTurn,.5f,pinnedRecipe<0 ? .8f : 1.15f,0);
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
  case 1:
    // Keep a short B + trigger chord even if both edges land between ticks.
    next.bits |= DOWN;
    if(s.brace[me].worn) next.bits|=BRACE_TAP;
    break;
  case 2:
    openpage(BAG);
    filtered=true;
    inventory_move(0);
    break;
  case 3:
    interact();
    break;
  case 7:
    if (wave_ready(me) || (s.cloud.won && !aloft(me) && !self()->ground && !self()->fly && get(self()->pos)==AIR)) {
      next.bits|=WINDSTEP;
      break;
    }
    if (toggleSprint) { sprintOn=!sprintOn; sprintMoved=false; }
    break;
  case 8:
    if (client || listenfd>=0) next.bits |= PING;
    else if (match_block()) {
      lesson_pass(PICK_LESSON);
      cue(FXClick,.52f,1.3f,0);
    }
    else cue(FXBack,.35f,.8f,0);
    break;
  case 13:
    next.bits |= USE;
    break;
  case 14:
    start_dig();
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
  if(page==BELTS && (k==SDL_SCANCODE_TAB ||
      (rack.page>=BELT_REPLACE && k==SDL_SCANCODE_RETURN))) { button(6);return; }
  if (page==NAME_ENTRY) { inscription_key(k); return; }
  if (page==MY_PLANS && (desk.screen==REPLACE_PLAN || desk.screen==ERASE_PLAN) &&
      k==SDL_SCANCODE_RETURN) { button(6); return; }
  if (page==PLAY && draftMode && (k==SDL_SCANCODE_G || k==SDL_SCANCODE_C ||
      k==SDL_SCANCODE_P || (k>=SDL_SCANCODE_1 && k<=SDL_SCANCODE_8))) {
    if (k==SDL_SCANCODE_G) button(8);
    return;
  }
  if (k==SDL_SCANCODE_ESCAPE && ((on_watch() && watchRun.choosing) ||
      (sky.active && (sky.paused || sky.over)) ||
      (training && (arena.paused || ring_over())))) { button(1); return; }
  if (page==PLAY && (aloft(me) || riding(me)) && (k==SDL_SCANCODE_G || k==SDL_SCANCODE_C || k==SDL_SCANCODE_F)) return;
  if ((training || sky.active) && (k==SDL_SCANCODE_F || k==SDL_SCANCODE_P || k==SDL_SCANCODE_C ||
      k==SDL_SCANCODE_V || (k>=SDL_SCANCODE_1 && k<=SDL_SCANCODE_8))) return;
  if (page==PLAY && down(me) && !training && !s.loss) {
    if (k==SDL_SCANCODE_ESCAPE) button(6);
    if (k==SDL_SCANCODE_SPACE || k==SDL_SCANCODE_RETURN) button(0);
    return;
  }
  switch (k) {
  case SDL_SCANCODE_G:
    if(kitDesk.open) { button(8);break; }
    if (page==PLAY && !client && listenfd<0 && !training && !sky.active && !s.loss) {
      if (builder.on) leave_build(); else open_palette();
    } else if (page==TIDE_LOG || page==COVE_LOG || page==MOON_BOARD || page==POST_DESK || page==PAUSED || page==FIELD_LENS || page==PLANS || page==PALETTE || page==MY_PLANS || page==BELTS) button(8);
    break;
  case SDL_SCANCODE_Z:
  case SDL_SCANCODE_Y:
    if (page==PLAY && builder.on) button(k==SDL_SCANCODE_Z ? 13 : 14);
    break;
  case SDL_SCANCODE_TAB:
    if(on_watch() && !watchRun.choosing) { button(11);break; }
    if (page==TITLE || page==STUDIO || page==GUESTBOOK || page==COURSE_CARD || page==COVE_LOG || page==PLANS || kitDesk.open) button(6);
    else if (page==MAP || page==CROSSINGS) button(8);
    break;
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
  case SDL_SCANCODE_LSHIFT:
    if (page==PLAY && (s.cloud.won || wave_ready(me)) && !aloft(me)) next.bits|=WINDSTEP;
    break;
  case SDL_SCANCODE_LCTRL:
    if (page==PLAY) button(1);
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
    if (page==MAP || page==PAUSED || page==FIELD_LENS || page==PLANS || page==MY_PLANS || inventory_page()) button(7);
    if (page == PLAY)
      next.bits |= FLY;
    break;
  case SDL_SCANCODE_R:
    if (page==PLANS || page==PAUSED || page==STUDIO || page==COPY_SLOT || kitDesk.open) trigger_edge(0);
    if (page==MAP) atlas_herd();
    if (page == PLAY)
      next.bits |= USE;
    break;
  case SDL_SCANCODE_T:
    trigger_edge(1);
    break;
  case SDL_SCANCODE_C:
    if (page == PLAY && !s.loss && !riding(me))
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
    reset_flight();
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
    find_recent();
    load_times();
  }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
#ifdef TEKKO
  // KMSDRM can queue the next scene while this one scans out. Waiting
  // for the flip a second time halves throughput in storms on the A23.
  SDL_SetHint(SDL_HINT_VIDEO_DOUBLE_BUFFER,"0");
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
  printf("Lumenwild " LUMENWILD_VERSION " SDL video=%s renderer=%s\n",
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
  tune_samples();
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
  int lastAir=0;
  D lastStrike = 0;
  bool digging = false, digHeld = false, strafeLeft = false, strafeRight = false;
  int lastPage = TITLE;
  TownEvents townEvents={0};
  GuestEvents guestEvents={0};
  RunEvents runEvents={0};
  ReefEvents reefEvents={0};
  int priorFern=-1;
  int priorSeals=-1, priorWon=-1;
  int priorGlow=-1;
  unsigned phase = 0;
  D last = millis(), counter = last, autosave = last;
  int frames = 0, rel = 0;
  MenuMotion navigation={0};
  bool trigger[2]={0},blockedTrigger[2]={0};
  bool sleeping=false;
#if defined(TEKKO) || defined(LW_PANEL_TEST)
  D checkedPanel=last-250u;
#ifdef LW_PANEL_TEST
  char brightness[650];
  snprintf(brightness,sizeof brightness,"%s/brightness",basepath);
#else
  const char *brightness="/sys/class/backlight/backlight/brightness";
#endif
#else
  (void)panel_asleep;
  (void)sleep_controls;
#endif
  const bool synced=(ri.flags & SDL_RENDERER_PRESENTVSYNC)!=0;
  const double hz=display_hz(win);
  const Uint64 freq=SDL_GetPerformanceFrequency();
  Cadence cadence={0};
  int lastPresented=-1;
  printf("Display %.2f Hz sync %d mode %s\n",hz,synced,frameRate==FPS_HALF ? "half" : "native");
  fflush(stdout);
  while (!done) {
#if defined(TEKKO) || defined(LW_PANEL_TEST)
    if (millis()-checkedPanel>=250u) {
      checkedPanel=millis();
      bool off=panel_asleep(brightness);
      if (off!=sleeping) {
        sleeping=off;
        selectKey=(SelectKey){0};
        sleep_controls(off);
        trigger[0]=trigger[1]=digging=false;
        cadence=(Cadence){0};
      }
    }
#endif
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) {
        attemptExit();
        if (done) break;
      }
      if (sleeping && e.type!=SDL_CONTROLLERDEVICEREMOVED &&
          e.type!=SDL_CONTROLLERDEVICEADDED) continue;
      if (e.type==SDL_CONTROLLERAXISMOTION && e.caxis.axis>=4 && e.caxis.axis<=5 &&
          pad && e.caxis.which==SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))) {
        int t=e.caxis.axis-4;
        if (gated_trigger(&trigger[t],&blockedTrigger[t],e.caxis.value/32768.f,freeze)) {
          cadence.changed=true;
          trigger_edge(t);
        }
      }
      if (e.type == SDL_WINDOWEVENT &&
          e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        if(padEdit.sampling) center_cancel("CENTER CHECK PAUSED   Y RETRY");
        selectKey=(SelectKey){0};
        escapePlay();
        freeze = 1;
      }
      if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad &&
          SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) ==
              e.cdevice.which) {
        selectKey=(SelectKey){0};
        escapePlay();
        attach();
      }
      if (e.type == SDL_CONTROLLERDEVICEADDED && !pad)
        attach();
#ifndef LW_PAD_TEST
      // Ignore a disconnected or secondary gamepad, just as for triggers.
      if ((e.type==SDL_CONTROLLERBUTTONUP || e.type==SDL_CONTROLLERBUTTONDOWN) &&
          (pad && e.cbutton.which!=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)))) continue;
#endif
      if (e.type == SDL_CONTROLLERBUTTONUP && e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
        digHeld = false;
      if (e.type == SDL_CONTROLLERBUTTONDOWN && page == PLAY && !freeze && !builder.on && !draftMode && !riding(me) &&
          e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
        digHeld = true;
      if (e.type == SDL_KEYUP || e.type == SDL_KEYDOWN) {
        bool held = e.type == SDL_KEYDOWN && page == PLAY && !freeze;
        if (e.key.keysym.scancode == SDL_SCANCODE_A) strafeLeft = held;
        if (e.key.keysym.scancode == SDL_SCANCODE_D) strafeRight = held;
      }
      if (e.type==SDL_CONTROLLERBUTTONDOWN || e.type==SDL_CONTROLLERBUTTONUP) {
        int action=pad_edge(e.cbutton.button,e.type==SDL_CONTROLLERBUTTONDOWN);
        if (page==PAD && !padEdit.open && !freeze && e.type==SDL_CONTROLLERBUTTONDOWN)
          pad_feedback(e.cbutton.button,action);
        cadence.changed=true;
        if (action>=0) button(action);
      }
      if (e.type == SDL_KEYDOWN && !e.key.repeat && !freeze) {
        cadence.changed=true;
        if (page != PLAY || (on_watch() && watchRun.choosing) || riding(me) ||
            draftMode==BOX_MARK || e.key.keysym.scancode < SDL_SCANCODE_RIGHT ||
            e.key.keysym.scancode > SDL_SCANCODE_UP)
          key(e.key.keysym.scancode);
      }
      if (page==FIELD_LENS && !freeze && film.screen==COMPOSE) {
        if (e.type==SDL_MOUSEMOTION) rotate_lens(e.motion.xrel*.003f,e.motion.yrel*.003f);
        if (e.type==SDL_MOUSEWHEEL) button(e.wheel.y<0 ? 9 : 10);
        if (e.type==SDL_MOUSEBUTTONDOWN && e.button.button==SDL_BUTTON_LEFT) button(0);
      }
      if (e.type == SDL_MOUSEMOTION && page == PLAY && !freeze) {
        next.yaw += e.motion.xrel * .003f;
        next.pit += e.motion.yrel * (invertLook ? .003f : -.003f);
      }
      if (e.type == SDL_MOUSEBUTTONDOWN && page == PLAY && !freeze) {
        if (e.button.button == SDL_BUTTON_RIGHT)
          next.bits |= USE;
        else if (e.button.button==SDL_BUTTON_LEFT)
          trigger_edge(1);
        else if (e.button.button==SDL_BUTTON_MIDDLE) button(8);
      }
      if (e.type == SDL_MOUSEWHEEL && page == PLAY && !freeze)
        button(e.wheel.y < 0 ? 10 : 9);
    }
    if (done) break;
    if (page != PLAY || freeze) {
      cameraTrack.ready=false;
      digHeld = strafeLeft = strafeRight = false;
    }
    bool mouseLook=page==PLAY || (page==FIELD_LENS && film.screen==COMPOSE);
    if (rel != mouseLook) {
      rel = mouseLook;
      SDL_SetRelativeMouseMode(rel);
    }
    const U *k = SDL_GetKeyboardState(NULL);
    if(freeze) for(int t=0;t<2;t++)
      gated_trigger(&trigger[t],&blockedTrigger[t],axis(4+t),true);
    if (freeze && !sleeping && !btn(0) && !btn(1) && !btn(2) && !btn(3) && !btn(4) && !btn(6) &&
        !btn(9) && !btn(10) && !btn(13) && !btn(14) && !k[SDL_SCANCODE_T] && !k[SDL_SCANCODE_R] &&
        !k[SDL_SCANCODE_SPACE] && !k[SDL_SCANCODE_LCTRL] &&
        !k[SDL_SCANCODE_LEFTBRACKET] && !k[SDL_SCANCODE_RIGHTBRACKET] &&
        !(SDL_GetMouseState(NULL,NULL)&(SDL_BUTTON_RMASK|SDL_BUTTON_LMASK)))
      freeze = 0;
#ifdef LW_PAD_TEST
    if (!freeze && page == TITLE)
      SDL_AtomicSet(&input_ready, 1);
#endif
    D now = millis();
    if (page==REST && dozing) rest_action(0,0,now);
    if (page==FIELD_LENS) handle_lens(now,k);
    clockModifier=page==PLAY && !freeze && (btn(1) || k[SDL_SCANCODE_LCTRL]);
    int screen=page+1;
    bool tuning=page==PAD && padEdit.open;
    if(tuning && padEdit.sampling && !sleeping)
      center_read(millis(),pad!=NULL,(int)(axis(2*padEdit.which)*32768),(int)(axis(2*padEdit.which+1)*32768));
    bool selectingWatch=on_watch() && watchRun.choosing && !arena.paused;
    if ((page==PLAY && !selectingWatch) || (page==PAD && (!tuning || padEdit.sampling)) || sleeping || freeze) screen=0;
    else if (kitDesk.open) screen+=100*(1+!!kitDesk.quote);
    else if (catalogOrigin>=0 || indexCursor>=0) screen+=300;
    else if (page==BELTS) screen+=100*rack.page;
    else if (page==POST_DESK) screen+=100*signDesk.mode;
    else if (page==COURSE_CARD) screen+=100*courseCard.tab;
    else if (page==GUESTBOOK) screen+=100*stay.mode;
    else if (page==STUDIO) screen+=100*studio.mode;
    else if (page==FIELD_LENS) screen=film.screen==COMPOSE ? 0 : screen+100*film.screen;
    else if (page==MAP && marking) screen+=100;
    else if (page==NAME_ENTRY && entry.number) screen+=100;
    else if ((page==CREW || page==LOST_LINK) && copyTo) screen+=100;
    int direction=menu_motion(&navigation,screen,tuning ? 0 : menu_axis(0),tuning ? 0 : menu_axis(1),held_menu_key(k),now,
                              page==MAP && !cur && marking);
    if (direction) {
      cadence.changed=true;
      consume_select();
      button(direction);
    }
    for (int t=0;t<2;t++) {
      if (gated_trigger(&trigger[t],&blockedTrigger[t],axis(4+t),freeze)) {
        cadence.changed=true;
        trigger_edge(t);
      }
    }
    pump();
    if (neterr) link_interrupted();
    if (draftMode && !free_to_plan()) {
      draftMode=HAND_FREE;
      builder.on=false;
      end_stroke();
      next=(Cmd){.slot=-1};
      freeze=1;
    }
    if (joined && page == WAITING) {
      resume_combat();
      memset(&journal,0,sizeof journal);
      openpage(PLAY);
      freeze = 1;
    }
    if (now - last > 145)
      last = now - 99;
    while (now - last >= 33 + phase / 2) {
      last += 33 + phase / 2;
      phase = (phase + 1) % 3;
      if (sky.active && (sky.over || sky.paused)) {
        next=(Cmd){.slot=-1};
        idleTracking=false;
        continue;
      }
      if (training && (ring_over() || arena.paused)) {
        next=(Cmd){.slot=-1};
        continue;
      }
      if (!client && listenfd < 0 && ((page != PLAY && !(page==MOON_BOARD && board_live())) ||
          (down(me) && next.op!=RESPAWN && !s.loss))) continue;
      Cmd c = next;
      next = (Cmd){.slot = -1};
      Player *p = self();
      if (down(me) && !s.loss) c=(Cmd){.slot=-1,.op=c.op==RESPAWN ? RESPAWN : 0};
      if (page == PLAY && !freeze && !down(me) && !s.loss) {
        Stick walk=read_stick(0),look=read_stick(2);
        c.dx = limit(walk.x + (strafeRight || k[SDL_SCANCODE_D]) - (strafeLeft || k[SDL_SCANCODE_A]), -1, 1);
        c.dz = limit(-walk.y + k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S], -1, 1);
        float l = sqrtf(c.dx * c.dx + c.dz * c.dz);
        if (l > 1) {
          c.dx /= l;
          c.dz /= l;
        }
        c.yaw = limit(
            c.yaw + (look.x + (!riding(me) && draftMode!=BOX_MARK ? k[SDL_SCANCODE_RIGHT]-k[SDL_SCANCODE_LEFT] : 0)) *
                        .015f * sense,
            -1, 1);
        c.pit = limit(
            c.pit + ((invertLook ? look.y : -look.y) + (!riding(me) && draftMode!=BOX_MARK ? k[SDL_SCANCODE_UP]-k[SDL_SCANCODE_DOWN] : 0)) *
                        .012f * sense,
            -1, 1);
        if (btn(0) || k[SDL_SCANCODE_SPACE])
          c.bits |= JUMP;
        if (btn(1) || k[SDL_SCANCODE_LCTRL])
          c.bits |= DOWN;
        if (sprinting(walk) || k[SDL_SCANCODE_LSHIFT])
          c.bits |= SPRINT;
        if (builder.on && !draftMode) builder.held=trigger[0] || k[SDL_SCANCODE_R] ||
          (SDL_GetMouseState(NULL,NULL)&SDL_BUTTON_RMASK);
        if ((!builder.on && !draftMode && !riding(me) && (digHeld || btn(14))) || trigger[1] || k[SDL_SCANCODE_T] ||
            (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_LMASK))
          c.bits |= DIG;
      }
      if (sky.active) {
        if (freeze) continue;
        if (trigger[0] || btn(13) || k[SDL_SCANCODE_R] ||
            (SDL_GetMouseState(NULL,NULL)&SDL_BUTTON_RMASK)) c.bits|=USE;
        if ((btn(10) && !selectKey.held) || k[SDL_SCANCODE_RIGHTBRACKET]) c.bits|=JUMP;
        if ((btn(9) && !selectKey.held) || k[SDL_SCANCODE_LEFTBRACKET]) c.bits|=DOWN;
        if (idle_pause(now,c)) continue;
        digging=false;
        int events=flight_tick(c);
        if (sky.active) { flight_tail(); flight_feedback(events); }
        continue;
      }
      if (idle_pause(now,c)) continue;
      if(!practice_input(&c)) continue;
      if (page==PLAY && draftMode) draft_action(p,&c);
      cart_controls(&c,trigger[0] || k[SDL_SCANCODE_R] || (SDL_GetMouseState(NULL,NULL)&SDL_BUTTON_RMASK));
      if(c.op==MOON_PLAY) c=(Cmd){.op=MOON_PLAY,.item=c.item,.slot=-1,.surface=c.surface};
      if(c.op==PREPARE_KIT)
        c=(Cmd){.op=PREPARE_KIT,.item=c.item,.slot=-1,.surface=c.surface,.design=c.design};
      if(c.op==HOST_VISIT)
        c=(Cmd){.op=HOST_VISIT,.item=c.item,.slot=-1,.surface=c.surface,.meeting=c.meeting};
      if(c.op==WRITE_SONG)
        c=(Cmd){.op=WRITE_SONG,.item=c.item,.slot=-1,.surface=c.surface,.song=c.song};
      if(c.op==TURTLE_CALL)
        c.bits&=~SHELL_HANDS;
      if(c.op==WEAR_BELT) {
        c.bits&=~(USE|ACT|DIG|CONTACT_MASK|BUILD_MASK|TAP_MASK);
        c.slot=-1;
      }
      if (c.bits&USE) c.bits&=~DIG;
      bool hit = page == PLAY && !aloft(me) && (c.bits & DIG) && guide_aim(p)<0 && !warden_aim(p);
      Hit target=hit ? aim(p) : (Hit){.k=-1};
      if(hit && guest_in_view(p,target)>=0) hit=false;
      int creature=hit ? attack_target(p,target) : -1;
      if(hit && creature<0 && clip_shells(eyes(p),dir(p),target.t)<target.t) hit=false;
      bool farWisp=hit && creature<0 && distant_wisp(p,target);
      if (!aloft(me)) guide_strike(p,&c,creature,farWisp,trigger[1] || digHeld || btn(14));
      if ((c.bits&WISP_ONLY) && (creature<0 || s.crit[creature].kind!=2)) hit=false;
      if ((c.bits&GRAZER_ONLY) && (creature<0 || s.crit[creature].kind!=1)) hit=false;
      bool attacking=hit && (fight_target(creature) || (creature<0 &&
                          (target.k<0 || (training && world[target.k]!=BOARD) || farWisp)));
      bool swung=false;
      if (hit && p->cool<=1 && (fight_target(creature) || !digging || now-lastStrike>=230)) {
        strokeSide=-strokeSide;
        if (attacking) { swing_sound(); swung=true; }
        if (!attacking && target.k>=0 && creature<0 && !dig_limit(p,target.k)) {
          int a = world[target.k];
          if (audio && sound) strikesPlayed++;
          chips(p,target);
          surface(a,STRIKE,p->inv[PICK] ? .38f : .62f);
        }
        punch=attacking;
        struck = lastStrike = now;
      }
      digging = hit;
      bool usePressed=page==PLAY && !aloft(me) && !draftMode && (c.bits&USE);
      // An active reel owns the tap even when the camera is now
      // pointing at an NPC, an oven, a vault or a gate.
      if (usePressed && !s.anglers[me].timer) {
        Hit ray=aim(p),focus=build_hit(p,ray,pattern);
        int npc=aimed_mob(p,focus);
        int guide=guide_aim(p);
        // An animal in front of the reticle shields whatever is behind it
        // from local menus as well as from the host's normal use action.
        if (guest_in_view(p,ray)>=0) {
          c.bits&=~USE;
          msg(p,"Y TALK   LODGE GUEST");
        } else if(npc<0 && clip_shells(eyes(p),dir(p),ray.t)<ray.t) {
          c.bits&=~USE;
          msg(p,"TURTLE   AIM BESIDE IT OR PRESS Y");
        } else if (guide>=0 && !builder.on) {
          c.bits&=~USE;
          port_open(guide,false);
        } else if (rest_use(p,focus,&c,npc)) {
          if (page==REST) cue(FXRustle,.41f,.72f,0);
        } else if (gate_use(p,focus,&c,npc)) {
          if (page==WAYGATES) cue(FXSetGlass,.53f,1.2f,0);
        } else if (npc<0 && focus.k>=0 && world[focus.k]==CHEST && !(c.bits&DOWN) &&
            cast_cell(p,focus)<0) {
          c.bits&=~USE;
          if (nearby(p,CHEST)) {
            openpage(VAULT);
            filtered=true;
            inventory_move(0);
            freeze=1;
            cue(FXLatch,.6f,1,0);
          } else msg(p,"STAND BESIDE THE VAULT");
        } else if (npc>=0 && s.crit[npc].kind>=TRADER)
          cue(FXPack,.55f,1,0);
        else if (focus.k>=0 && world[focus.k]==SHELF)
          cue(FXTurn,.5f,1,0);
      }
      if (usePressed && (c.bits&USE)) placed=now;
      if (page == PLAY && lastPage == PLAY) {
        bool wet=get(p->pos)==SEA;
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
      }
      lastPage = page;

      if ((c.bits & ACT) && (p->food<10 || p->hp<10) && (p->inv[FOOD] || p->inv[FRUIT] || p->inv[BUSH]))
        cue(FXRustle,.45f,1.32f,0);


      if ((c.bits & USE) && !(c.bits & PERSONAL_PLAN))
        c.bits |= plan_bits(pattern,buildTurns);
#ifdef LW_DUO_TEST
      duo_command(&c);
#endif
      quote_use(p,&c);
      if (client)
        transmit(c);
      else {
        in[0] = c;
        unsigned strokes=builder.strokes;
        int cooldown=p->cool,oldSlot=p->slot;
        V before=p->pos;
        step();
        if (coach.active) lesson_tick(c,before,oldSlot);
        // Stick input and follow assistance can put the target on the
        // ray within this very tick. A newly started attack then needs
        // its own swing, even before a travelling spark hits anything.
        if (!swung && p->cool>cooldown && page==PLAY) {
          strokeSide=-strokeSide;
          swing_sound();
          punch=digging=true;
          struck=lastStrike=now;
        }
        if (builder.strokes!=strokes) placed=now;
        if (training) ring_progress();
#ifdef LW_PAD_TEST
        check_edit();
#endif
        broadcast();
      }
    }
    if (savefile[0] || joined) {
      if ((down(me) || s.loss) && page!=PLAY && page!=FAILSAVE && page!=CONFIRM) openpage(PLAY);
    }
    rail_feedback(page==PLAY);
    port_feedback(page==PLAY || client || listenfd>=0);
    gate_feedback(page==PLAY || client || listenfd>=0);
    combat_feedback(page==PLAY || client || listenfd>=0);
    floor_feedback();
    if(page==STUDIO) studio_reply(now);
    if(page==GUESTBOOK) room_reply(now);
    soundtrack();
    if (page==PLAY && priorSeals>=0 && (s.seals>priorSeals || s.won>priorWon))
      seal_chord(s.seals,s.won>priorWon);
    priorSeals=page==PLAY ? s.seals : -1;
    priorWon=s.won;
    fishing_feedback();
    grazer_feedback();
    outing_feedback();
    kit_feedback();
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
    town_feedback(&townEvents);
    lodge_feedback(&guestEvents);
    race_feedback(&runEvents);
    reef_feedback(&reefEvents);
    post_feedback();
    if (finish_write(false)<0) msg(self(),"SAVE FAILED - CHECK FREE SPACE");
    if (savefile[0] && !client && dirty && !writer.thread &&
        (milestone || now - autosave >= 35000)) {
      if (!begin_autosave())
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
    if (sleeping) {
      // Keep networking, checkpoint completion and supervisor exit alive.
      SDL_Delay(client || listenfd>=0 ? 10 : 32);
      continue;
    }
    if (lastPresented!=page) cadence.changed=true;
    if (frame_due(&cadence,SDL_GetPerformanceCounter(),freq,hz,synced)) {
      lastPresented=page;
      if (page == PLAY && !sky.active) {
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
          int id=aimed_mob(self(),h);
          feed=id>=0 && s.crit[id].kind==1 && !s.crit[id].wait &&
               (!companion(id) || s.herd[id].order<SEARCHING);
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
        if (mining && !punch && self()->inv[PICK] && self()->mine) {
          windup=followThrough=0;
          swing=.76f+.04f*sinf(now*.079f);
        }
      }
      renderFraction=since(last)/(33+phase/2);
      if (page!=PLAY) cameraTrack.ready=false;
      paint();
      if (selectKey.held && !selectKey.used && selectKey.origin==page) shortcut_hint();
#ifdef LW_PAD_TEST
      capture_view();
#endif
      display(r, tex0);
      if (crewCheck) crew_check_frame();
#ifdef LW_DUEL_TEST
      duel_frame(hz);
#endif
#ifdef LW_DUO_TEST
      duo_frame();
#endif
      frames++;
    } else
      SDL_Delay(live_scene() || client || listenfd>=0 ? 1 : 5);
  }
  int rc = crewCheck && !crew_pass ? 3 : 0;
  if (!client && savefile[0] && dirty && !savegame()) {
    fprintf(stderr, "Save failed\n");
    rc = 2;
  }
  if (!rc && !remember_route()) fprintf(stderr,"Could not save guide preferences\n");
  if (!flush_times()) fprintf(stderr,"Could not save Sky Trails times\n");
  liveEffects = false;
#ifdef LW_PAD_TEST
  // An event producer must finish before SDL tears down its thread list.
  if (input_script) { SDL_WaitThread(input_script,NULL); input_script=NULL; }
#endif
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
