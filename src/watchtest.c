// Exercise Lantern Watch through normal game commands and isolated profiles.
#define main lumenwild_entry
#include "main.c"
#undef main
static void photo(const char *name) {
  paint();
  grab(basepath,name);
}
static void advance_watch(Cmd c) {
  if(!practice_input(&c)) return;
  quote_use(self(),&c);
  in[me]=c;
  step();
  ring_progress();
  combat_feedback(true);
  assert(!terrain_overlap(self()->pos,person));
  for(int j=FIRST_WISP;guard_row(j);j++) {
    Mob *m=s.crit+j;
    if(m->hp) assert(!mob_blocked(m,m->pos) && get(m->pos)!=SEA);
  }
}
static void maps(void) {
  front();
  button(2);
  assert(training && !on_watch());
  photo("ring");
  button(3);
  assert(on_watch() && watchRun.choosing && !arena.ticks);
  for(int i=0;i<4;i++) {
    assert(watchRun.site==i);
    char name[24];snprintf(name,sizeof name,"map-%d",i);
    photo(name);
    button(14);button(10);
  }
  button(0);
  assert(on_watch() && !watchRun.choosing && watchRun.delay==270 && watchRun.focus==GALE_BELL);
  photo("prep");
  button(6);
  assert(arena.paused);
  photo("pause");
  D before=s.tick;
  for(int t=0;t<300;t++) advance_watch((Cmd){.slot=-1,.bits=DIG});
  assert(!arena.ticks && s.tick==before);
  button(0);
  button(11);
  assert(!arena.paused && watchRun.delay==1);
  advance_watch((Cmd){.slot=-1});
  photo("first");
  while(!watch_over()) {
    advance_watch((Cmd){.slot=-1});
    if(watchRun.elapsed==140) photo("flare");
    if(watchRun.elapsed==198) photo("siege");
  }
  photo("loss");
  assert(!watchRun.won);
  printf("PASS Watch, maps and charms, pause, early start, idle loss in %d ticks, %d HP %d flame\n",
        watchRun.elapsed,self()->hp,watchRun.health);
  button(3);assert(watchRun.choosing);
  button(2);assert(training && !on_watch());
  button(1);button(6);button(1);assert(page==TITLE && !training && !savefile[0]);
}
#include "watchpath.h"
#include "watchsavecheck.h"
#include "watchbounds.h"
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  maps();
  defend_all();
  watch_warning();
  watch_controls();
  watch_entries();
  watch_walls();
  watch_records();
}
