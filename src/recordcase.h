#pragma once
// Local records travel across islands. They carry music and a label, never
// a host's revision counter. The editor binds them to the live box on load.
enum { RECORD_SLOTS=8, PRESSING_VERSION=0x314d4c57 };
typedef struct { Song tune;char name[ISLE_NAME]; } Pressing;
typedef struct {
  D version,revision;
  Pressing item[RECORD_SLOTS];
  D sum;
} RecordFile;
_Static_assert(sizeof(RecordFile)==716,"record case layout");
static const char *const discFiles[]={"records-a.lwm","records-b.lwm"};
typedef struct {
  RecordFile file;
  int source;
  bool recovered;
} RecordBook;
static struct {
  RecordBook book;
  int row;
  bool readable;
} collection;
static bool valid_pressing(const Pressing *r) {
  if(!r->tune.pages) return !memcmp(r,&(Pressing){0},sizeof *r);
  return !r->tune.revision && song_contents(&r->tune) && name_ok(r->name);
}
static D record_sum(const RecordFile *f) { return digest((const U*)f,offsetof(RecordFile,sum)); }
static int disc_revision(int i,RecordFile *f) {
  int ok=profile_revision(discFiles[i],f,sizeof *f,PRESSING_VERSION);
  if(ok!=READABLE) return ok;
  if(f->version!=PRESSING_VERSION || !f->revision || f->sum!=record_sum(f)) return CORRUPT;
  for(int j=0;j<RECORD_SLOTS;j++) if(!valid_pressing(&f->item[j])) return CORRUPT;
  return READABLE;
}
static bool read_records(RecordBook *dst) {
  *dst=(RecordBook){.file.version=PRESSING_VERSION,.source=-1};
  if(!*basepath) return false;
  for(int i=0;i<2;i++) {
    RecordFile f;
    int health=disc_revision(i,&f);
    if(health==UNAVAILABLE) return false;
    if(health==CORRUPT) dst->recovered=true;
    if(health!=READABLE) continue;
    if(f.revision==dst->file.revision && memcmp(&f,&dst->file,sizeof f)) return false;
    if(f.revision>dst->file.revision) { dst->file=f;dst->source=i; }
  }
  return !dst->recovered || dst->source>=0;
}
static const char *press_record(RecordBook *view,int i,const Pressing *r) {
  if((unsigned)i>=RECORD_SLOTS || !valid_pressing(r)) return "CHECK THE SONG";
  if(!*basepath || (mkdir(basepath,0700) && errno!=EEXIST)) return "CHECK PROFILE FOLDER";
  char path[680];
  snprintf(path,sizeof path,"%s/records.lock",basepath);
  int fd=open(path,O_RDWR|O_CREAT|O_NOFOLLOW|O_NONBLOCK,0600);
  if(fd<0) return "CHECK PROFILE FOLDER";
  RecordBook live;
  const char *error=NULL;
  if(flock(fd,LOCK_EX|LOCK_NB)) error="RECORDS BUSY   RETRY";
  else if(!read_records(&live) || live.file.revision==UINT32_MAX) error="CHECK RECORD FILES";
  else if(view->source!=live.source || view->recovered!=live.recovered ||
          memcmp(&live.file,&view->file,sizeof live.file)) error="RECORDS CHANGED   REOPEN THE CASE";
  else {
    RecordFile *f=&live.file,check;
    f->item[i]=*r;
    f->revision++;
    f->sum=record_sum(f);
    int dest=live.source==0 ? 1 : 0;
    if(!profile_write(discFiles[dest],f,sizeof *f) || disc_revision(dest,&check)!=READABLE ||
        memcmp(f,&check,sizeof *f)) error="CHECK STORAGE   REOPEN THE CASE";
    else *view=(RecordBook){.file=check,.source=dest};
  }
  close(fd);
  return error;
}
static const Pressing *sleeve(void) { return collection.book.file.item+collection.row; }
static const Song *studio_audio(void) {
  return studio.mode==PIANO_CASE && studio.listening ? &sleeve()->tune : &studio.draft;
}
