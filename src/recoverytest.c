// Reproduce interruptions using files written by the real save path.
#define main lumenwild_entry
#include "main.c"
#undef main

static void interrupted(const char *base) {
  char pending[652];
  assert(openworld(base,1,0,1701)==0 && savegame());
  step();
  D tick=s.tick;
  assert(savegame());
  snprintf(pending,sizeof pending,"%s.new",savefile);
  assert(rename(savefile,pending)==0);
  closeworld();
  strcpy(basepath,base);
  slotinfo();
  assert(occupied==PENDING && info.tick==tick);
  assert(!copy_slot(base,1,2,occupied,preview_sum));
  assert(openworld(base,1,1,1)==1 && !badmain && s.tick==tick);
  assert(access(pending,F_OK)<0 && errno==ENOENT);
  assert(openworld(base,2,1,1)==1 && s.tick==tick);
  // A damaged pending file cannot hide a committed primary or its backup.
  assert(openworld(base,1,1,1)==1);
  FILE *f=fopen(pending,"wb");
  assert(f && fputs("short",f)>=0 && !fclose(f));
  assert(openworld(base,1,1,1)==1 && !badmain && s.tick==tick);
  assert(!unlink(savefile));
  assert(openworld(base,1,1,1)==1 && badmain && s.tick==tick-1);
  assert(!unlink(prev));
  assert(openworld(base,1,1,1)==-1 && !empty_slot(base,1));
  slotinfo();
  assert(occupied<0 && !unlink(pending));
  puts("PASS pending promotion and copy, truncated file, protected slot and backup precedence");
}

static void failed_write(const char *base) {
  assert(openworld(base,3,0,1701)==0 && savegame());
  char pending[652];
  snprintf(pending,sizeof pending,"%s.new",savefile);
  assert(!mkdir(pending,0700));
  step();
  D tick=s.tick;
  openpage(PLAY);
  button(6); choose_row(6);
  assert(page==FAILSAVE && dirty && lockfd>=0);
  State saved;
  assert(loadfile(savefile,&saved)==1 && saved.tick==tick-1);
  button(1);
  assert(page==PAUSED && !rmdir(pending));
  choose_row(6);
  assert(page==TITLE && openworld(base,3,2,0)==1 && s.tick==tick);
  closeworld();
  puts("PASS failed write kept the session and prior save, then save and leave succeeded");
}

static void night_watch(void) {
  generate(1701,0);
  for(int i=0;i<DAY && sun()>=.36f;i++) act_tick((Cmd){.slot=-1});
  assert(sun()<.36f && self()->hp==10);
  for(int i=0;i<300;i++) act_tick((Cmd){.slot=-1});
  assert(self()->hp==10 && !self()->deaths);
  walk_to(65.5f,66.5f); walk_to(65.5f,64.5f);
  walk_to(75.5f,64.5f);
  assert(!nearby(self(),LAMP));
  for(int i=0;i<1300 && self()->hp==10;i++) act_tick((Cmd){.slot=-1});
  assert(self()->hp<10 && self()->food && self()->hurt);
  puts("PASS hearth shelter at night and hostile contact beyond the lit camp");
}
static void crew_motion(void) {
  generate(1701,1);
  await_ground();
  Player *guest=s.p+1;
  *guest=*self();
  Motion track={0};
  assert(!observe(&track,guest));
  int contacts=0;
  for (int i=0;i<24;i++) {
    in[1]=(Cmd){.slot=-1,.dz=-1};
    act_tick((Cmd){.slot=-1});
    contacts+=!!(observe(&track,guest)&STEP_SOUND);
    Motion before=track;
    assert(!observe(&track,guest) && !memcmp(&before,&track,sizeof track));
  }
  assert(contacts>=2 && track.forward<-.8f);
  for (int i=0;i<20;i++) {
    in[1]=(Cmd){.slot=-1};
    act_tick((Cmd){.slot=-1});
    assert(!observe(&track,guest));
  }
  assert(!track.forward && !track.speed);
  in[1]=(Cmd){.slot=-1,.op=RECALL};
  act_tick((Cmd){.slot=-1});
  assert(!observe(&track,guest) && !track.speed);
  guest->active=0;
  assert(!observe(&track,guest) && !track.valid);
  puts("PASS guest reverse stride, contacts, paused frame, idle, recall and departure");
}
int main(int argc,char **argv) {
  assert(argc==2 && !mkdir(argv[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  interrupted(argv[1]);
  failed_write(argv[1]);
  night_watch();
  crew_motion();
}
