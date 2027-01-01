// Play through a new Haven using the normal menus, world and command path.
#define main lumenwild_entry
#include "main.c"
#undef main
static void edge(int b,bool pressed) {
  int action=pad_edge(b,pressed);
  if (action>=0) button(action);
}
static void chord(int shoulder) {
  freeze=0;
  edge(4,true); edge(shoulder,true); edge(shoulder,false); edge(4,false);
}
static void tick_lesson(float x,float yaw,int bits) {
  Player *p=self();
  V start=p->pos;
  int belt=p->slot;
  Cmd c=next; next=(Cmd){.slot=-1};
  c.dx=x;c.yaw=yaw;c.bits|=bits;
  act_tick(c);
  lesson_tick(c,start,belt);
}
static void frame(const char *file) { paint();grab(basepath,file);assert(!done); }
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<sizeof basepath);
  assert(!mkdir(argv[1],0700) || errno==EEXIST);
  strcpy(basepath,argv[1]);
  printf("Screens in %s\n",basepath);fflush(stdout);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();frame("title");
  for(int i=0;i<LESSON_COUNT;i++) {
    assert(strlen(lessons[i].action)<=42 && strlen(lessons[i].hint)<=42);
  }
  button(9);assert(page==CREATE && !occupied && cur==entries()-1 && mode==1);
  frame("learn");button(1);assert(!coach.pending);
  button(9);button(0);assert(page==PLAY && coach.active);
  freeze=0;
  Player *p=self();
  frame("walk");
  tick_lesson(0,0,0);
  assert(coach.stage==WALK_LESSON);
  for(int i=0;i<20;i++) tick_lesson(i<9 ? 1 : -1,0,0);

  assert(coach.stage==LOOK_LESSON);
  tick_lesson(0,.6f,0);button(0);tick_lesson(0,0,0);
  assert(coach.stage==GUARD_LESSON);
  await_ground();
  tick_lesson(1,0,DOWN);
  assert(coach.stage==RUN_LESSON);
  edge(4,true);edge(9,true);
  assert(sprinting((Stick){1,0}) && next.slot==-1);
  edge(4,false);
  assert(sprinting((Stick){1,0}));
  tick_lesson(1,0,SPRINT);
  edge(9,false);
  assert(page==PLAY && !sprinting((Stick){1,0}));
  button(10);tick_lesson(0,0,0);
  assert(coach.stage==PLANK_LESSON);
  button(9);tick_lesson(0,0,0);
  assert(coach.stage==BUILD_LESSON);
  leave_island();button(6);button(0);
  assert(coach.stage==BUILD_LESSON && coach.active);
  freeze=0;
  look_at(v(p->pos.x,17.5f,p->pos.z+2));
  frame("place");
  trigger_edge(0);tick_lesson(0,0,0);
  assert(coach.stage==PICK_LESSON && p->inv[BOARD]==15);
  button(10);tick_lesson(0,0,0);
  chord(10);assert(coach.stage==DIG_LESSON && page==PLAY && p->slot==0 && next.slot==-1);
  for(int i=0;i<30 && coach.stage==DIG_LESSON;i++) tick_lesson(0,0,DIG);
  assert(coach.stage==PACK_LESSON && p->inv[BOARD]==16);
  button(2);frame("pack");button(2);button(1);
  assert(page==PLAY && coach.stage==CRAFT_LESSON);
  button(12);button(0);assert(coach.stage==CRAFT_LESSON);
  for(int j=0;j<LEN(recipes) && recipes[cur].out!=STEPS;j++) button(12);
  frame("craft");button(0);button(1);
  assert(coach.stage==EQUIP_LESSON && p->inv[STEPS]==6);
  button(2);
  for (int j=0;j<ITEMS && cur!=STEPS-1;j++) button(12);
  button(0);button(1);assert(coach.stage==MAP_LESSON && p->belt[p->slot]==STEPS);
  freeze=0;edge(4,true);assert(page==PLAY);edge(4,false);
  assert(page==MAP && coach.stage==ZOOM_LESSON);
  chord(10);assert(chartZoom && coach.stage==JOURNAL_LESSON);
  frame("map");button(14);button(1);
  assert(coach.stage==PLAN_LESSON);
  freeze=0;
  edge(4,true);edge(4,false);assert(page==MAP);
  edge(4,true);edge(10,true);edge(10,false);edge(9,true);edge(9,false);edge(4,false);
  assert(chartZoom && page==MAP);
  chord(9);assert(page==CROSSINGS);
  button(1);if (page==MAP) button(1);
  assert(page==PLAY);
  button(6);chord(10);assert(page==PALETTE);
  button(1);button(1);assert(page==PLAY);
  button(6);button(9);frame("plans");button(1);
  assert(page==PAUSED && coach.stage==LENS_LESSON);
  frame("pause");freeze=0;trigger_edge(1);
  assert(page==CAMP_TOOLS && cur==0);frame("tools");
  button(1);assert(page==PAUSED);chord(9);assert(page==FIELD_LENS);
  assert(coach.stage==PHOTO_LESSON);frame("photo");
  button(0);assert(album[film.cell].status==1);
  button(6);assert(page==PLAY && coach.stage==TALK_LESSON);
  walk_to(65.5f,66.5f);walk_to(65.5f,63.5f);
  look_at(add(s.crit[10].pos,v(0,1,0)));
  button(3);assert(page==TALK && coach.stage==TRIP_LESSON);
  button(1);button(6);button(14);assert(page==OUTINGS);
  button(0);assert(!coach.active && coach.stage==LESSON_COUNT && tracked_trip()>=0);
  leave_island();button(6);button(0);
  assert(!coach.active && coach.stage==LESSON_COUNT);
  button(6);choose_row(2);frame("guide");button(3);
  assert(page==PLAY && coach.active && coach.stage==0);
  button(6);choose_row(2);button(3);assert(!coach.active);
  D hashBefore=digest(world,SZ);
  for(int i=0;i<LEN(campTools);i++) {
    openpage(PAUSED);cur=3;freeze=0;trigger_edge(1);
    assert(page==CAMP_TOOLS);
    for(int j=0;j<i;j++) button(12);
    button(0);assert(page==campTools[i].page);paint();
    assert(hashBefore==digest(world,SZ));
  }
  openpage(OPTIONS);button(3);button(3);
  for(int b=0;b<=14;b++) if(b!=3) button(b);
  assert(page==PAD && padEdit.checking && !padEdit.open);
  freeze=0;trigger_edge(1);assert(!strcmp(padLast,"R2"));frame("buttons");
  button(3);button(1);assert(page==OPTIONS);
  int links=0;
  for (int i=1;i<GUIDE_PAGES;i++) {
    returnto=PAUSED;openpage(HELP);cur=i;
    GuideLink link=guide_link(i);
    if (!link.label) continue;
    button(3);
    assert(page==link.dest);
    if (page==BOOK) assert(cur>=0 && recipes[cur].out==link.row);
    if (page==OUTINGS && link.row>=0) assert(cur==link.row);
    if (i==45) assert(ticket && cur==SALT && seekMoon);
    if (i==30) assert(kitDesk.open && kitDesk.shown.kit.shape==WALL);
    paint();
    assert(hashBefore==digest(world,SZ));
    links++;
  }
  assert(links>=35);
  openpage(PLAY);
  leave_island();
  for (int i=0;i<GUIDE_PAGES;i++) {
    returnto=TITLE;openpage(HELP);cur=i;
    GuideLink link=guide_link(i);
    if (!link.label) continue;
    button(3);assert(page==link.dest);
    if (i==40) assert(on_watch() && watchRun.choosing);
    if (i==26) assert(mirror_trial());
    if (i==0) assert(coach.pending && !occupied && slot!=1);
    paint();
    front();
    links++;
  }
  new_mode(1);
  assert(!s.far.layout && !coach.active);
  lesson_set(MAP_LESSON,true);
  button(4);assert(page==MAP && coach.stage==JOURNAL_LESSON);
  button(1);button(6);choose_row(2);button(9);
  assert(page==PLAY && coach.stage==MAP_LESSON);
  leave_island();
  printf("PASS %d Field Guide activity links\n",links);
  puts("PASS guided Haven, real placement, match, mining, craft, talk, outing and resume");
}
