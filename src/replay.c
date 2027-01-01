// Linux QA input for a new --play process with disposable lifecycle saves.
// Only submit SDL events. Check the resulting files after the game exits.
#include <SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static void tap(int button) {
  SDL_Event e={.type=SDL_CONTROLLERBUTTONDOWN};
  e.cbutton.button=button;
  e.cbutton.state=SDL_PRESSED;
  if(SDL_PushEvent(&e)!=1) abort();
  SDL_Delay(85);
  e.type=SDL_CONTROLLERBUTTONUP;
  e.cbutton.state=SDL_RELEASED;
  if(SDL_PushEvent(&e)!=1) abort();
  SDL_Delay(150);
}
static void *replay(void *arg) {
  (void)arg;
  SDL_Delay(2500);
  for(int slot=1;slot<=5;slot++) {
    fprintf(stderr,"Opening lifecycle save %d\n",slot);
    tap(0); // Local World
    if(slot==5) tap(13); // Retry took the first empty slot, 6
    else if(slot>1) tap(14);
    tap(11); tap(0); // Play / Resume
    SDL_Delay(1000);
    if(slot==4) {
      tap(2); // Retry from saved defeat
      tap(0);
      SDL_Delay(1000);
    }
    tap(4); tap(1); // Map and back
    tap(6); tap(2); // Toggle shoulder camera
    tap(0);
    SDL_Delay(950);
    tap(6); tap(11); tap(0); // Save and leave
    SDL_Delay(480);
  }
  if(getenv("LW_OUTCOMES")) {
    // Slot 7 starts one second before expiry. Slot 8 has earned the core
    // and three seals but still needs a use action at the beacon.
    tap(0); tap(14); tap(14); tap(11); tap(0);
    SDL_Delay(2300);
    tap(2); tap(0); // Retry picks slot 9
    SDL_Delay(900);
    tap(6); tap(11); tap(0);
    tap(0); tap(13); tap(11); tap(0);
    SDL_Delay(900);
    tap(13); // Activate beacon
    SDL_Delay(1000);
    tap(6); tap(11); tap(0);
    tap(0); tap(11); tap(0); // Resume the win
    SDL_Delay(900);
    tap(11); // Unlocked flight
    SDL_Delay(1200);
    tap(6); tap(11); tap(0);
    // Use Islands from slot 8. Both retries are occupied so X finds 10.
    tap(0); tap(3); SDL_Delay(700);
    tap(2); tap(10); tap(0); // Page forward to empty slot 19
    tap(14); tap(14); tap(12); tap(12); tap(12); tap(0); // Dusk Rush to Haven
    SDL_Delay(950);
    tap(6); tap(11); tap(0);
    tap(0); tap(3); SDL_Delay(700);
    tap(0); tap(0); // Select and resume the same island
    SDL_Delay(1000);
    tap(6); tap(11); tap(0);
  }
  tap(11); // Exit from title, with no events after shutdown begins
  SDL_Event exit_event={.type=SDL_CONTROLLERBUTTONDOWN};
  exit_event.cbutton.button=0;
  exit_event.cbutton.state=SDL_PRESSED;
  if(SDL_PushEvent(&exit_event)!=1) abort();
  return NULL;
}
__attribute__((constructor)) static void start_replay(void) {
  pthread_t thread;
  if(pthread_create(&thread,NULL,replay,NULL) || pthread_detach(thread)) abort();
}
