#pragma once
// Preserve the travel to each physical end after subtracting a measured
// center. Apply the dead zone to the length, never to each axis separately.
typedef struct { float x,y; } Stick;
static float centered(float value,int zero) {
  if(!zero) return value;
  float start=zero*(1.f/32768);
  return limit((value-start)/(value>=start ? 1-start : 1+start),-1,1);
}
static Stick stick_response(float x,float y,StickProfile v) {
  x=centered(x,v.x);
  y=centered(y,v.y);
  float r=hypotf(x,y),dead=v.dead/100.f;
  if(r<=dead) return (Stick){0};
  float t=limit((r-dead)/(v.full/100.f-dead),0,1);
  float gain=t*((100-v.curve)/100.f+(v.curve/100.f)*t)/r;
  return (Stick){x*gain,y*gain};
}
static Stick response(float x,float y,bool look) {
  return stick_response(x,y,padProfile.stick[look]);
}
static Stick read_stick(int first) {
  return response(axis(first),axis(first+1),first==2);
}
static float menu_axis(int n) {
  StickProfile v=padProfile.stick[0];
  return centered(axis(n),n ? v.y : v.x);
}
// Menus share the D-pad path, including selectors with their own tabs.
// Ignore a walk carried into a menu until the stick comes back to center.
// Lock the dominant axis across a diagonal so a small wobble can't switch
// tabs while scrolling. A new direction is immediate, repeats take longer.
typedef struct {
  int screen,dir,digital;
  D since;
  bool center,release,repeating;
} MenuMotion;
static int menu_direction(float x,float y,int last) {
  float ax=fabsf(x),ay=fabsf(y);
  int hor=x<0 ? 13 : 14,ver=y<0 ? 11 : 12;
  if (last==hor && ax>.38f && ay<ax+.18f) return hor;
  if (last==ver && ay>.38f && ax<ay+.18f) return ver;
  if (ax<.60f && ay<.60f) return 0;
  return ax>ay ? hor : ver;
}
static int menu_motion(MenuMotion *m,int screen,float x,float y,int held,D now,bool fast) {
  if (!screen || screen!=m->screen)
    *m=(MenuMotion){.screen=screen,.center=true,.release=true};
  if (!screen) return 0;
  if (fabsf(x)<.38f && fabsf(y)<.38f) m->center=false;
  if (!held) m->release=false;
  // Keyboard and D-pad down events already issued their first step.
  int d=held ? (m->release ? 0 : held) : m->center ? 0 : menu_direction(x,y,m->dir);
  if (d!=m->dir || held!=m->digital) {
    m->dir=d;
    m->digital=held;
    m->repeating=false;
    m->since=now;
    return held ? 0 : d;
  }
  if (!d || now-m->since<(m->repeating ? (fast ? 50u : 130u) : (fast ? 205u : 330u))) return 0;
  m->since=now;
  m->repeating=true;
  // One deliberate step per toggle. Volume, range and look speed slide.
  if (d>=13 && ((page==MAP_SETUP && cur) ||
      (page==OPTIONS && cur!=1 && cur!=2 && cur!=3 && cur!=6))) return 0;
  return d;
}
static int held_menu_key(const U *k) {
  if (btn(11) || k[SDL_SCANCODE_UP]) return 11;
  if (btn(12) || k[SDL_SCANCODE_DOWN]) return 12;
  if (btn(13) || k[SDL_SCANCODE_LEFT]) return 13;
  if (btn(14) || k[SDL_SCANCODE_RIGHT]) return 14;
  return 0;
}
// Accept a short press from the SDL event stream even when both edges
// arrived between polls. Re-arm only after the trigger is released.
static bool latch_trigger(bool *held,float value) {
  if (value<.24f) *held=false;
  if (*held || value<.44f) return false;
  *held=true;
  return true;
}
// Keep a trigger held across a page change quiet until it releases.
// A resting finger on R2 must never disable Start, the other trigger,
// the menu, or the sticks. Share this latch across SDL edges and polls.
static bool gated_trigger(bool *held,bool *blocked,float value,bool changing) {
  if(value<.24f) *blocked=false;
  else if(changing) *blocked=true;
  if(*blocked) { *held=false;return false; }
  return latch_trigger(held,value);
}
// A press can start with mining and meet an approaching wisp. After a
// creature is acquired, let go before digging or changing creature type.
// The host still checks both the ray and the target on the action tick.
static void start_dig(void) {
  stroke=(Stroke){0};
  next.bits|=DIG;
}
static void guide_strike(Player *p,Cmd *c,int j,bool farWisp,bool padHeld) {
  stroke.following=false;
  if (!(c->bits&DIG)) {
    if (!(c->bits&USE)) stroke=(Stroke){0};
    return;
  }
  if (!stroke.intent) {
    // Summoning leaves the reticle on the altar. In an accepted
    // challenge R2 is a stroke even if the enemy has moved. A deliberate
    // crouch before squeezing keeps excavation available.
    if (challenging(me) && !(c->bits&DOWN)) {
      stroke.intent=WISP_ONLY;
      if (j<0 && s.hunt.age<60 && altar_focus(aim(p))==s.hunt.area-1)
        stroke.target=GUARDIAN+1;
    } else if (companion(j)) stroke.intent=CONTACT_MASK; // Protect the whole hold, including the ground behind it.
    else if (farWisp || (j>=0 && s.crit[j].kind==2)) stroke.intent=WISP_ONLY;
    else if (fight_target(j)) stroke.intent=GRAZER_ONLY;
  }
  c->bits|=stroke.intent;
  if (stroke.intent!=WISP_ONLY) return;
  if (j>=0) stroke.target=s.crit[j].kind==2 ? j+1 : 0;
  if (!stroke.target || !padHeld || manualAim || c->yaw || c->pit) return;
  Mob *m=s.crit+stroke.target-1;
  V eye=eyes(p),d=add(spirit_center(m),mul(eye,-1));
  float side=hypotf(d.x,d.z);
  float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
  float pitch=atan2f(d.y,side)-p->pitch;
  // No lock around a corner, through glass, behind another character,
  // or when the player has started to turn away.
  float reach=s.journey.charm[me].equipped==STAR_ROD ? 12.4f : 4.55f;
  if (m->kind!=2 || !visible_mob(m) || side<.25f || dot(d,d)>reach*reach ||
      fabsf(yaw)>.34f || fabsf(pitch)>.75f || clip_friends(me,eye,d,1)<1 || trace(eye,d,1,BODY_RAY).k>=0) {
    stroke.target=0;
    return;
  }
  for (int i=0;i<M;i++) {
    Mob *other=s.crit+i;
    if (other!=m && visible_mob(other) && target_range(eye,d,other,1)>=0) return;
  }
  stroke.following=true;
  c->yaw=limit(.34f*yaw,-.041f,.041f);
  c->pit=limit(.30f*pitch,-.035f,.035f);
}
#include "shortcuts.h"
static bool sprintMoved;
static bool sprinting(Stick stick) {
  if (!toggleSprint) return btn(7) || selectKey.left;
  if (sprintOn) {
    if (stick.x || stick.y) sprintMoved=true;
    else if (sprintMoved) sprintOn=false;
  }
  return sprintOn;
}
// Test before simulating the next tick. Menus, death and a fresh world
// reset the timer. A co-op host must never pause other people mid-step.
static bool idle_pause(D now,Cmd c) {
  if (page!=PLAY || keepRunning || client || listenfd>=0 || training || down(me) || s.loss) {
    idleTracking=false;
    return false;
  }
  if (!idleTracking || c.bits || c.op || c.slot!=-1 || c.yaw || c.pit || c.dx || c.dz) {
    lastInput=now;
    idleTracking=true;
  }
  if (now-lastInput<45000u) return false;
  if (sky.active) sky.paused=true;
  else openpage(PAUSED);
  if (savefile[0] && dirty) milestone=true;
  if (!sky.active) warn("PAUSED WHILE IDLE   A OR B RESUME");
  freeze=1;
  return true;
}
typedef struct {
  Uint64 deadline, alignAt, earliest;
  int mode;
  bool changed;
} Cadence;
#ifdef TEKKO
#include "scan.h"
#endif
static double display_hz(SDL_Window *win) {
  SDL_DisplayMode mode;
  int id=SDL_GetWindowDisplayIndex(win);
  if(id>=0 && SDL_GetCurrentDisplayMode(id,&mode)==0 && mode.refresh_rate>=40 && mode.refresh_rate<=240) {
#ifdef TEKKO
    // GA36 panel 2 reports 56 Hz through SDL. Its scan counter advances
    // every 18.14 ms. Native sync uses the actual page flip, not a timer.
    if (mode.refresh_rate==55 || mode.refresh_rate==56) return 55.13;
#endif
    return mode.refresh_rate;
  }
#ifdef TEKKO
  return 55.13;
#else
  return 60;
#endif
}
// Full refresh can follow hardware sync directly. Half refresh must
// schedule starts two scans apart even if SDL's vsync returns immediately
// after an idle scan. Include both painting and presenting in the budget.
static bool moving_finder(void);
// Draw the sliding stone, musical cursor and other live panels at
// the chosen gameplay rate. Quiet lists can idle between inputs.
static bool live_scene(void) {
  return page==PLAY || page==PAD || page==STUDIO || page==GUESTBOOK ||
         page==COOKBOOK || page==TIDE_LOG || page==COVE_LOG ||
         page==MOON_BOARD || moving_finder();
}
static bool frame_due(Cadence *c,Uint64 now,Uint64 freq,double hz,bool synced) {
  int mode=live_scene() ? 1+frameRate : 0;
  if (mode!=c->mode) *c=(Cadence){.mode=mode};
  // A quiet menu idles at 20 Hz. An edge or stick repeat should reach
  // the next available presentation, including on software renderers.
  // Preserve the chosen sync limit even with a burst of events.
  if (now<c->deadline && (mode || !c->changed || now<c->earliest)) return false;
  if (!mode) {
    c->earliest=now+(Uint64)(freq*((1+frameRate)/hz));
    if (c->changed) c->deadline=now;
    c->changed=false;
  }
  if (mode==1 && synced) return true;
  double interval=mode ? mode/hz : .05;
  Uint64 period=(Uint64)(freq*interval);
  if (!c->deadline || now-c->deadline>=period) c->deadline=now;
  c->deadline+=period;
#ifdef TEKKO
  if (mode==1+FPS_HALF && synced && now>=c->alignAt && hz==55.13) {
    c->alignAt=now+freq*3;
    c->deadline=align_half_scan(c->deadline,now,period/2,freq);
  }
#endif
  return true;
}

// Inspect the SDL mapping actually opened on this handheld. This panel
// reads controls without moving a player or issuing world commands.
#include "tuning.h"
static int padReturn;
static void pad_panel(void) {
  if(padEdit.open) {
    tuning_panel(millis(),axis(2*padEdit.which),axis(2*padEdit.which+1),pad!=NULL);
    return;
  }
  box(0,0,SW,SH,0x091423);
  text(14,10,GOLD,2,"CONTROLLER");
  text(216,14,pad ? TEAL : PINK,1,"%s",pad ? "PAD CONNECTED" : "NO PAD FOUND");
  for (int j=0;j<2;j++) {
    int x=12+j*151,y=36;
    panel(x,y,145,81);
    text(x+9,y+8,GOLD,1,"%s",j ? "RIGHT  LOOK" : "LEFT   MOVE");
    float rx=axis(2*j),ry=axis(2*j+1);
    Stick move=read_stick(2*j);
    int u=x+34,v=y+48;
    box(u-23,v-23,47,47,0x203850);
    box(u-23,v,47,1,0x466280); box(u,v-23,1,47,0x466280);
    box(u-3,v-3,7,7,0x091423);
    box(u-2+21*rx,v-2+21*ry,5,5,move.x || move.y ? TEAL : WHITE);
    text(x+67,y+27,WHITE,1,"X %4d%%",(int)roundf(rx*100));
    text(x+67,y+40,WHITE,1,"Y %4d%%",(int)roundf(ry*100));
    text(x+67,y+57,(btn(j+7) || (selectKey.held && btn(j+9))) ? GOLD : DIM,1,"%s",j ?
         (client || listenfd>=0 ? "SEL+R1 RALLY" : "SEL+R1 MATCH") : "SEL+L1 SPRINT");
    float fire=limit(axis(4+j),0,1);
    D c=fire>=.44f ? GOLD : TEAL;
    text(x+2,126,WHITE,1,"%s",j ? "R2 ATTACK / MINE" : "L2 USE / PLACE");
    bool mapped=pad && SDL_GameControllerGetBindForAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT+j).bindType!=SDL_CONTROLLER_BINDTYPE_NONE;
    if (mapped) text(x+113,126,c,1,"%3d%%",(int)roundf(100*fire));
    else text(x+113,126,PINK,1,"NONE");
    box(x+2,139,139,6,0x294459);
    box(x+2,139,(int)(139*fire),6,c);
    box(x+63,137,1,10,WHITE);
  }
  const int buttons[]={0,1,2,3,9,10,4,11,12,13,14,6};
  const char *names[]={"A JUMP","B GUARD","X PACK","Y TALK","L1 PREV","R1 NEXT","SELECT MAP",
                       "UP FLY","DOWN CRAFT","LEFT USE","RIGHT MINE","START MENU"};
  for (int i=0;i<LEN(buttons);i++) {
    int x=12+i%4*75,y=154+i/4*15;
    bool on=btn(buttons[i]);
    box(x,y,70,13,on ? TEAL : 0x203850);
    text(x+4,y+3,on ? INK : WHITE,1,"%s",names[i]);
  }
  if (padLast && !padEdit.note) text(-1,205,GOLD,1,"LAST PRESS   %s",padLast);
  else text(-1,205,padEdit.note ? GOLD : DIM,1,"%s",padEdit.note ? padEdit.note : "HOLD SELECT THEN PRESS L1 OR R1");
  if (padEdit.checking) text(-1,222,TEAL,1,"PRESS ONE BUTTON AT A TIME   Y END TEST");
  else text(-1,222,!audio || !sound ? PINK : TEAL,1,"Y TEST   X TUNE STICKS   %s   B BACK",
            !audio ? "NO AUDIO" : !sound ? "SFX MUTED" : "A SOUND");
}
