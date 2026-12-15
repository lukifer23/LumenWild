#pragma once
// Only the highlighted layout is sent to a host. The names and the
// rest of this pocket library stay with the player across islands.
enum { BELT_RECORD=0x31424c57, CUSTOM_BELTS=6 };
typedef struct {
  char name[ISLE_NAME];
  U items[8],first;
} ToolBelt;
static const ToolBelt readyBelts[]={
  {"TRAIL",{BOARD,DIRT,ROCK,LOG,LAMP,BUSH,BEAN,BLOCK},0},
  {"CAVES",{LAMP,STEPS,BOARD,BLOCK,GLASS,BRICK,FOOD,CHEST},0},
  {"WORKSHOP",{BOARD,LOG,BLOCK,BRICK,GLASS,LAMP,STEPS,TILES},0},
  {"GARDEN",{BEAN,BUSH,DIRT,GRASS,LOG,LEAF,FRUIT,FOOD},0}
};
enum { READY_BELTS=LEN(readyBelts), BELT_ROWS=READY_BELTS+CUSTOM_BELTS };
typedef struct {
  D version,revision;
  ToolBelt belt[CUSTOM_BELTS];
  U reserved[2];
  D sum;
} BeltFile;
_Static_assert(sizeof(ToolBelt)==25 && sizeof(BeltFile)==164,"belt profile");
typedef struct { BeltFile file;int source;bool recovered; } BeltLibrary;
static const char *beltFiles[]={"belts-a.lwb","belts-b.lwb"};
static bool valid_belt(const ToolBelt *t) {
  if(!t->items[0]) return !memcmp(t,&(ToolBelt){0},sizeof *t);
  return name_ok(t->name) && valid_layout(t->items,t->first);
}
static D belt_digest(const BeltFile *f) {
  return digest((const U*)f,offsetof(BeltFile,sum));
}
static int belt_revision(int i,BeltFile *f) {
  int ok=profile_revision(beltFiles[i],f,sizeof *f,BELT_RECORD);
  if(ok!=READABLE) return ok;
  if(f->version!=BELT_RECORD || !f->revision || f->sum!=belt_digest(f) ||
      f->reserved[0] || f->reserved[1]) return CORRUPT;
  for(int j=0;j<CUSTOM_BELTS;j++) if(!valid_belt(&f->belt[j])) return CORRUPT;
  return READABLE;
}
static bool load_belts(BeltLibrary *dst) {
  *dst=(BeltLibrary){.file.version=BELT_RECORD,.source=-1};
  if(!*basepath) return false;
  for(int i=0;i<2;i++) {
    BeltFile f;
    int health=belt_revision(i,&f);
    if(health==UNAVAILABLE) return false;
    if(health==CORRUPT) dst->recovered=true;
    if(health!=READABLE) continue;
    if(f.revision==dst->file.revision && memcmp(&f,&dst->file,sizeof f)) return false;
    if(f.revision>dst->file.revision) { dst->file=f;dst->source=i; }
  }
  return !dst->recovered || dst->source>=0;
}
static const char *save_belt(BeltLibrary *view,int i,const ToolBelt *t) {
  if((unsigned)i>=CUSTOM_BELTS || !valid_belt(t)) return "INVALID BELT";
  if(!*basepath || (mkdir(basepath,0700) && errno!=EEXIST)) return "CHECK PROFILE FOLDER";
  char path[680];
  snprintf(path,sizeof path,"%s/belts.lock",basepath);
  int fd=open(path,O_RDWR|O_CREAT|O_NOFOLLOW|O_NONBLOCK,0600);
  if(fd<0) return "CHECK PROFILE FOLDER";
  BeltLibrary current;
  const char *error=NULL;
  if(flock(fd,LOCK_EX|LOCK_NB)) error="BELTS BUSY   RETRY";
  else if(!load_belts(&current) || current.file.revision==UINT32_MAX) error="CHECK BELT FILES";
  else if(view->source!=current.source || view->recovered!=current.recovered ||
          memcmp(&current.file,&view->file,sizeof view->file)) error="BELTS CHANGED   REOPEN THE LIBRARY";
  else {
    BeltFile *f=&current.file;
    f->belt[i]=*t;
    f->revision++;
    f->sum=belt_digest(f);
    int dest=current.source==0 ? 1 : 0;
    BeltFile check;
    if(!profile_write(beltFiles[dest],f,sizeof *f) || belt_revision(dest,&check)!=READABLE ||
        memcmp(f,&check,sizeof *f)) error="CHECK STORAGE   REOPEN THE LIBRARY";
    else *view=(BeltLibrary){.file=check,.source=dest};
  }
  close(fd);
  return error;
}
enum { BELT_SHELF, BELT_EDIT, BELT_REPLACE, BELT_REMOVE };
static struct {
  BeltLibrary library;
  ToolBelt draft;
  int page,selected,cell,material,dest,back;
  bool readable,filter;
} rack;
static void name_belt(const char *name) {
  memcpy(rack.draft.name,name,ISLE_NAME);
}
