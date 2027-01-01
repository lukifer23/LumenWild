// Title art, selector, name pad, exact seeds and all save transitions.
// All worlds and the intentionally damaged files are in a new directory.
#define main lumenwild_entry
#include "main.c"
#undef main
static void type_name(const char *word) {
  for (;*word;word++) {
    if (*word==' ') { button(3); continue; }
    int i=strchr(nameKeys,*word)-nameKeys;
    while (entry.letter/10!=i/10) button(12);
    while (entry.letter%10!=i%10) button(14);
    button(0);
  }
}
static void frame(const char *name) {
  paint();
  grab(basepath,name);
}
static void title_draft(void) {
  D old=digest(world,SZ);
  State home=s;
  frame("inlet");
  D first=digest((const U *)pixels,sizeof pixels);
  for(int i=1;i<=132;i++) harbor_menu(i*1337u);
  assert(digest((const U *)pixels,sizeof pixels)!=first);
  assert(old==digest(world,SZ) && !memcmp(&s,&home,sizeof s));
  paint();
  assert(digest((const U *)pixels,sizeof pixels)==first);
  button(0); assert(page==CREATE && !occupied);
  D original=seed;
  button(4); type_name("DONT KEEP");
  button(10); button(2); button(1);
  assert(!*newName && seed==original && page==CREATE && empty_slot(basepath,1));
  button(4);
  button(3);
  type_name("TIDE   POOL - 23ABCD");
  assert(!strcmp(entry.name,"TIDE POOL - 23A"));
  button(2);
  frame("name");
  button(10);
  button(2);
  assert(!entry.key && entry.number);
  button(12); assert(entry.key==900000);
  button(11); assert(entry.key==0);
  button(13); button(12); assert(entry.key==9);
  button(14); button(0);
  button(11); button(0); button(11);
  assert(entry.key==11009);
  frame("digits");
  button(6);
  assert(seed==11009 && !strcmp(newName,"TIDE POOL - 23") && empty_slot(basepath,1));
  key(SDL_SCANCODE_M);
  key(SDL_SCANCODE_BACKSPACE); key(SDL_SCANCODE_BACKSPACE);
  key(SDL_SCANCODE_B); key(SDL_SCANCODE_1);
  key(SDL_SCANCODE_TAB);
  key(SDL_SCANCODE_0); key(SDL_SCANCODE_7); key(SDL_SCANCODE_5);
  key(SDL_SCANCODE_4); key(SDL_SCANCODE_0); key(SDL_SCANCODE_6);
  key(SDL_SCANCODE_RETURN);
  assert(page==CREATE && seed==75406 && !strcmp(newName,"TIDE POOL - B1"));
  button(2); button(2); assert(newLayout);
  button(11); frame("new");
  button(0); assert(page==PLAY && s.seed==seed && s.far.layout && !strcmp(newName,s.name));
  assert(committedHeader.magic==MAGIC && s.hollow.built && s.under.built && has_halls(&s) && has_line(&s) && valid_line_blocks(&s,world) && harbors() && valid(&s));
  puts("PASS animated title with untouched simulation, cancel, both keyboards, digit wrap, exact seed and named island");
}
static void owner(void) {
  D old=digest(world,SZ);
  int size=SZ;
  button(6); button(10); button(4);
  assert(page==NAME_ENTRY);
  button(10); assert(!entry.number);
  button(2); button(2);
  type_name("Z2"); button(6);
  assert(page==CREW && milestone && dirty && !strcmp(s.name,"TIDE POOL - Z2"));
  assert(begin_autosave());
  button(4); button(2); type_name("3"); button(6);
  assert(finish_write(true)==1 && dirty);
  State prior;
  assert(loadfile(savefile,&prior)==1 && !strcmp(prior.name,"TIDE POOL - Z2"));
  assert(savegame());
  assert(loadfile(savefile,&prior)==1 && !strcmp(prior.name,"TIDE POOL - Z3"));
  client=1; button(4); assert(page==CREW);
  client=0;
  assert(!crew_copy(2));
  button(1); button(1);
  leave_island();
  assert(page==TITLE && !*newName);
  button(0); frame("resume");
  assert(occupied && !strcmp(info.name,"TIDE POOL - Z3"));
  button(4); assert(page==CREATE);
  button(3); for(int i=0;i<9;i++) paint();
  frame("library");
  assert(cards[1].version==PRIMARY && !strcmp(cards[1].state.name,info.name));
  button(1); button(2); assert(page==COPY_SLOT && destination==3);
  button(0); assert(page==CREATE && slot==3 && !strcmp(info.name,"TIDE POOL - Z3"));
  button(0); assert(page==PLAY && !strcmp(s.name,info.name) && SZ==size && digest(world,SZ)==old);
  assert(valid(&s));
  memset(s.name,'X',sizeof s.name); assert(!valid(&s));
  strcpy(s.name,"../02"); assert(!valid(&s));
  memset(s.name,0,sizeof s.name); strcpy(s.name,"AB "); assert(!valid(&s));
  memset(s.name,0,sizeof s.name); strcpy(s.name,"A  B"); assert(!valid(&s));
  memset(s.name,0,sizeof s.name); s.name[2]='Z'; assert(!valid(&s));
  closeworld();
  puts("PASS owner rename, intervening edit during a save, guest read-only, crew and slot copies, map, safe alphabet");
}
static void upgrade(void) {
  slot=4;
  assert(openworld(basepath,slot,1,1703)==0);
  s.book.best[STUDY_JAY]=82;
  assert(savegame() && committedHeader.magic==FIELD_MAGIC);
  D sum=committedHeader.sum;
  char path[704];
  snprintf(path,sizeof path,"%s.pre35-%08x",savefile,sum);
  closeworld();
  assert(openworld(basepath,slot,0,0)==1 && !*s.name && s.book.best[STUDY_JAY]==82);
  assert(access(path,F_OK));
  crew_open(); button(4); type_name("REED"); button(6);
  // A failed attempt to preserve the older version must block replacement.
  FILE *f=fopen(path,"wb"); assert(f && fputc('!',f)=='!' && !fclose(f));
  assert(!savegame() && committedHeader.sum==sum && diskFault);
  assert(!unlink(path) && savegame() && committedHeader.magic==NAME_MAGIC && !diskFault);
  assert(savegame() && savegame());
  State old;
  assert(loadfile(path,&old)==1 && !*old.name && old.book.best[STUDY_JAY]==82);
  Head h;
  memcpy(&h,packet,sizeof h);
  assert(h.magic==FIELD_MAGIC && h.sum==sum);
  assert(openworld(basepath,slot,0,0)==1 && !strcmp(s.name,"REED") && s.book.best[STUDY_JAY]==82);
  closeworld();
  puts("PASS v11 archive verified across two rotations, failed archive blocks overwrite, journal intact in v12");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  title_draft();
  owner();
  upgrade();
}
