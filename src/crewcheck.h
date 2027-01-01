#pragma once
// Exercise both graphical roles in separate processes. Drive only the SDL
// queue. Never write to the world, cursor, player, camera or command buffer.
static bool crew_pass;
static void crew_check_frame(void) {
  static D start, last, joinedAt;
  static int action;
  D now=millis();
  if (!start) start=now;
  if (now-start>45000) {
    fprintf(stderr,"Crew timeout at action %d page %d: %s\n",action,page,notice);
    done=1;
    return;
  }
  if (freeze || now-last<145) return;
  enum { LOOK=20, READY, EDITED, LEFT, REOPEN, FINISH };
  static const int hostKeys[]={12,0,12,12,12,12,0,READY,LOOK,LOOK,LOOK,LOOK,
    EDITED,LEFT,6,11,0,0,12,12,12,0,REOPEN,6,11,0,FINISH,11,0};
  static const int guestKeys[]={12,12,0,11,11,0,READY,6,3,3,1,
    LOOK,LOOK,LOOK,LOOK,13,EDITED,4,14,1,6,11,0,FINISH,11,0};
  bool host=crewCheck==1;
  if (action>=(host ? LEN(hostKeys) : LEN(guestKeys))) return;
  int key=host ? hostKeys[action] : guestKeys[action];
  if (crewCheck==3 && action==4) { action++; return; } // last row is USB
  if (key==READY) {
    if (page!=PLAY || !s.p[1].active || (!host && !joined)) return;
    assert(me==!host && s.p[0].active && s.p[1].inv[BOARD]==16);
    if (!joinedAt) joinedAt=now;
    if (now-joinedAt<500) return;
  } else if (key==EDITED || key==REOPEN) {
    if (page!=PLAY || s.p[1].inv[BOARD]!=10 || s.deeds[0]!=6) return;
    assert(s.p[0].inv[BOARD]==16);
    for(int y=18;y<=19;y++) for(int x=64;x<=66;x++) assert(at(x,y,69)==BOARD);
    if (key==REOPEN) assert(!s.p[1].active && !badmain);
    printf("Crew %s %s world %08x guest planks %d\n",host ? "host" : "guest",
           key==EDITED ? "built" : "reopened",digest(world,SZ),s.p[1].inv[BOARD]);
    grab(basepath,key==REOPEN ? "reopened" : "built");
  } else if (key==LEFT) {
    if (s.p[1].active) return;
  } else if (key==FINISH) {
    assert(page==TITLE && !client && listenfd<0);
    crew_pass=true;
  } else if (key==LOOK) {
    SDL_Event e={.type=SDL_MOUSEMOTION};
    e.motion.xrel=262;
    e.motion.yrel=29;
    assert(SDL_PushEvent(&e)==1);
  } else {
    SDL_Event e={.type=SDL_CONTROLLERBUTTONDOWN};
    e.cbutton.button=key;
    assert(SDL_PushEvent(&e)==1);
    e.type=SDL_CONTROLLERBUTTONUP;
    assert(SDL_PushEvent(&e)==1);
  }
  action++;
  last=now;
}
