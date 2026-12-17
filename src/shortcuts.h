#pragma once
// Resolve Select on release. Use edges, not the polled state, so a whole
// chord between frames still produces one action and never a belt change.
typedef struct {
  bool held,used,left;
  int origin;
} SelectKey;
static SelectKey selectKey;
static void consume_select(void) {
  if (selectKey.held) selectKey.used=true;
}
// Keep the last physical press visible on the test page, even if both
// edges arrived between presents. Stick clicks are optional aliases.
static const char *padLast;
static void pad_feedback(int physical,int action) {
  static const char *const labels[]={"A","B","X","Y","SELECT",NULL,"START",NULL,NULL,
    "L1","R1","UP","DOWN","LEFT","RIGHT","L2","R2"};
  if (action==SDL_CONTROLLER_BUTTON_LEFTSTICK) padLast="SELECT + L1   SPRINT";
  else if (action==SDL_CONTROLLER_BUTTON_RIGHTSTICK)
    padLast=client || listenfd>=0 ? "SELECT + R1   RALLY" : "SELECT + R1   MATCH";
  else if ((unsigned)physical<LEN(labels)) padLast=labels[physical];
}
static int pad_edge(int b,bool pressed) {
  SelectKey *k=&selectKey;
  if (!pressed) {
    if (b==SDL_CONTROLLER_BUTTON_LEFTSHOULDER) k->left=false;
    if (b!=SDL_CONTROLLER_BUTTON_BACK) return -1;
    bool tap=k->held && !k->used && k->origin==page && !freeze;
    // Free the left thumb for steering as soon as L1 is down.
    *k=(SelectKey){.left=k->left};
    return tap ? SDL_CONTROLLER_BUTTON_BACK : -1;
  }
  if (freeze) return -1;
  if (b==SDL_CONTROLLER_BUTTON_BACK) {
    *k=(SelectKey){.held=true,.origin=page};
    return -1;
  }
  if (k->held) {
    // One shortcut per hold. A press that opened a second screen must
    // never become the first command on that screen.
    if ((k->used || k->origin!=page) &&
        (b==SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b==SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) return -1;
    k->used=true;
    if (b==SDL_CONTROLLER_BUTTON_LEFTSHOULDER) {
      k->left=page==PLAY && !sky.active && !riding(me);
      return SDL_CONTROLLER_BUTTON_LEFTSTICK;
    }
    if (b==SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) return SDL_CONTROLLER_BUTTON_RIGHTSTICK;
  }
  return b;
}
