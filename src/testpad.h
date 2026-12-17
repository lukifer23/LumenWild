#pragma once
// Disposable game-process input only. A desktop SDL build can emulate a
// whole controller. The GA36 build has no virtual driver. Use the gamepad
// it actually opened, supply normalized axes to this test's poll and queue
// both edges inside SDL. Nothing is sent to the OS or the launcher.
static SDL_Joystick *stick;
static void pad_press_edge(int b,bool downEdge) {
  SDL_Event e={0};
  e.cbutton.which=SDL_JoystickInstanceID(stick);
  e.cbutton.button=b;
  e.type=downEdge ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP;
  e.cbutton.state=downEdge ? SDL_PRESSED : SDL_RELEASED;
  assert(SDL_PushEvent(&e)==1);
}
// Run the event routes with only controls available on the handheld.
static void tap(int b) {
  bool modified=b==SDL_CONTROLLER_BUTTON_LEFTSTICK || b==SDL_CONTROLLER_BUTTON_RIGHTSTICK;
  if(modified) {
    pad_press_edge(SDL_CONTROLLER_BUTTON_BACK,true);
    b=b==SDL_CONTROLLER_BUTTON_LEFTSTICK ? SDL_CONTROLLER_BUTTON_LEFTSHOULDER : SDL_CONTROLLER_BUTTON_RIGHTSHOULDER;
  }
  pad_press_edge(b,true);
  pad_press_edge(b,false);
  if(modified) pad_press_edge(SDL_CONTROLLER_BUTTON_BACK,false);
}
static void test_axis(SDL_GameControllerAxis n,Sint16 value) {
#ifdef LW_EVENT_PAD
  if (n>=SDL_CONTROLLER_AXIS_TRIGGERLEFT && value<0) value=0;
  if (eventPadAxes[n]==value) return;
  eventPadAxes[n]=value;
  SDL_Event e={.type=SDL_CONTROLLERAXISMOTION};
  e.caxis.which=SDL_JoystickInstanceID(stick);
  e.caxis.axis=n;
  e.caxis.value=value;
  assert(SDL_PushEvent(&e)==1);
#else
  assert(!SDL_JoystickSetVirtualAxis(stick,n,value));
#endif
}
static void test_pad_init(void) {
  assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER));
#if defined(LW_EVENT_PAD) && !defined(LW_VIRTUAL_SOURCE)
  for(int j=0;!stick && j<SDL_NumJoysticks();j++)
    if(SDL_IsGameController(j)) stick=SDL_JoystickOpen(j);
  puts("QA controller event stream, no virtual driver required");
#else
  int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,6,15,0);
  assert(id>=0 && SDL_IsGameController(id));
  stick=SDL_JoystickOpen(id);
#endif
  assert(stick);
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,-32768);
  SDL_JoystickUpdate();
}
