// Report the first SDL game controller, just as attach() does in the game.
// Check all bindings used by play and menus without requesting input focus.
#include <SDL.h>
#include <stdio.h>
int main(int argc,char **argv) {
  (void)argc; (void)argv;
  if(SDL_Init(SDL_INIT_GAMECONTROLLER)) {
    fprintf(stderr,"%s\n",SDL_GetError());
    return 2;
  }
  SDL_GameController *pad=NULL;
  for(int j=0;!pad && j<SDL_NumJoysticks();j++)
    if(SDL_IsGameController(j)) pad=SDL_GameControllerOpen(j);
  if(!pad) {
    fprintf(stderr,"No recognized game controller\n");
    SDL_Quit();
    return 2;
  }
  char *mapping=SDL_GameControllerMapping(pad);
  printf("%s\n",mapping ? mapping : SDL_GameControllerName(pad));
  SDL_free(mapping);
  int missing=0;
  for(int i=SDL_CONTROLLER_BUTTON_A;i<=SDL_CONTROLLER_BUTTON_DPAD_RIGHT;i++) {
    if(i==SDL_CONTROLLER_BUTTON_GUIDE || i==SDL_CONTROLLER_BUTTON_LEFTSTICK ||
       i==SDL_CONTROLLER_BUTTON_RIGHTSTICK) continue;
    if(SDL_GameControllerGetBindForButton(pad,i).bindType==SDL_CONTROLLER_BINDTYPE_NONE) {
      printf("Missing %s\n",SDL_GameControllerGetStringForButton(i));
      missing++;
    }
  }
  SDL_GameControllerUpdate();
  for(int i=0;i<SDL_CONTROLLER_AXIS_MAX;i++) {
    const char *name=SDL_GameControllerGetStringForAxis(i);
    if(SDL_GameControllerGetBindForAxis(pad,i).bindType==SDL_CONTROLLER_BINDTYPE_NONE) {
      printf("Missing %s\n",name);
      missing++;
    } else printf("%s %.3f\n",name,SDL_GameControllerGetAxis(pad,i)/32768.f);
  }
  SDL_GameControllerClose(pad);
  SDL_Quit();
  printf("%d missing game bindings\n",missing);
  return !!missing;
}
