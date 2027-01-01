// Title shortcuts never replace an existing island. Bookmarks remember
// only local UI preferences. Exercise restart, corruption and locked slots.
#define main lumenwild_entry
#include "main.c"
#undef main
static void preview_shot(const char *name) { paint(); grab(basepath,name); assert(!done); }
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for (int i=0;i<N;i++) peers[i].fd=-1;
  textures(); front(); find_recent();
  assert(!lastIsland);
  button(6); assert(page==TITLE && notice[0]);
  button(10); assert(page==CREATE && slot==1 && !occupied && cur==1);
  button(1); assert(page==TITLE && empty_slot(basepath,1));
  button(10); choose_row(entries()-1);
  assert(page==PLAY && !s.mode && tracking==3 && pinnedRecipe==-1);
  button(12); choose_row(MAKE_DRILL); button(2); button(1);
  assert(pinnedRecipe==MAKE_DRILL);
  button(4); button(13); button(2); button(1);
  assert(page==PLAY && !tracking);
  leave_island();
  lastIsland=0; find_recent();
  assert(lastIsland==1);
  button(10);
  assert(slot==2 && !occupied && cur==1);
  button(14); assert(mode==1);
  choose_row(entries()-1); assert(page==PLAY && !tracking && pinnedRecipe<0);
  button(4); button(2); button(1);
  assert(tracking==TRACK_PLACE+CAMP);
  leave_island();
  lastIsland=0; slot=1; find_recent();
  assert(lastIsland==2);
  preview_shot("title");
  key(SDL_SCANCODE_TAB); assert(page==CREATE && slot==2 && cur==3 && info.mode==1 && !savefile[0]);
  preview_shot("recent");
  button(0); assert(page==PLAY && tracking==TRACK_PLACE+CAMP && pinnedRecipe<0);
  leave_island();
  button(0); button(13); choose_row(entries()-1);
  assert(page==PLAY && slot==1 && pinnedRecipe==MAKE_DRILL && !tracking);
  button(12); assert(cur==MAKE_DRILL); button(1);
  leave_island();
  puts("PASS quick new and resume, cancel, slot preview, two islands and independent pinned route memory");
  Notebook book;
  assert(read_notebook(&book));
  book.island[0].route=255;
  assert(profile_write("journeys",&book,sizeof book));
  assert(!read_notebook(&book));
  button(6); button(0);
  assert(page==PLAY && pinnedRecipe==-1 && tracking==3);
  leave_island();
  assert(read_notebook(&book));
  book.island[0].route=255;
  book.island[0].recipe=250;
  book.hash=digest((const U *)&book,offsetof(Notebook,hash));
  assert(profile_write("journeys",&book,sizeof book));
  button(6); button(0); assert(tracking==3 && pinnedRecipe==-1);
  leave_island();
  char name[680];
  snprintf(name,sizeof name,"%s/isle3.lw.new",basepath);
  FILE *fp=fopen(name,"wx"); assert(fp && !fclose(fp));
  button(10); assert(page==CREATE && slot==4 && !occupied);
  preview_shot("new");
  button(1);
  assert(!access(name,F_OK) && empty_slot(basepath,4));
  puts("PASS damaged notebook and invalid preferences ignored, pending slot skipped without edits");
}
