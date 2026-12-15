#pragma once
// Two small alternating copies, independent of island saves. There is
// always a complete prior revision while a new revision is published.
enum { PLAN_SLOTS=16, PLAN_VERSION=0x31504c57 };
typedef struct { char name[ISLE_NAME]; Design form; } Drawing;
typedef struct {
  D version,revision;
  Drawing slots[PLAN_SLOTS];
  D sum;
} Portfolio;
_Static_assert(sizeof(Portfolio)==2252,"plan library");
typedef struct {
  Portfolio book;
  int source;
  bool recovered;
} PlanBook;
static const char *planFiles[]={"plans-a.lwp","plans-b.lwp"};
static bool valid_drawing(const Drawing *d) {
  if (!d->form.n) return !memcmp(d,&(Drawing){0},sizeof *d);
  Blueprint b;
  return name_ok(d->name) && design_recipe(&d->form,&b);
}
static D book_digest(const Portfolio *p) { return digest((const U *)p,offsetof(Portfolio,sum)); }
static bool valid_book(const Portfolio *p) {
  if (p->version!=PLAN_VERSION || !p->revision || p->sum!=book_digest(p)) return false;
  for (int j=0;j<PLAN_SLOTS;j++) if (!valid_drawing(p->slots+j)) return false;
  return true;
}
// Missing is fine. Never overwrite a symlink, inaccessible or newer file.
enum { UNAVAILABLE=-2, CORRUPT=-1, ABSENT=0, READABLE=1 };
static int profile_revision(const char *leaf,void *out,size_t size,D version) {
  char path[680];
  snprintf(path,sizeof path,"%s/%s",basepath,leaf);
  int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
  if (fd<0) return errno==ENOENT ? ABSENT : UNAVAILABLE;
  struct stat st;
  if(fstat(fd,&st) || !S_ISREG(st.st_mode)) { close(fd);return UNAVAILABLE; }
  size_t done=0;
  while(done<size) {
    ssize_t n=read(fd,(U*)out+done,size-done);
    if(n<0 && errno==EINTR) continue;
    if(n<0) { close(fd);return UNAVAILABLE; }
    if(!n) break;
    done+=(size_t)n;
  }
  close(fd);
  if(done>=sizeof(D)) {
    D id;
    memcpy(&id,out,sizeof id);
    if(id!=version && (id&0xffffff)==(version&0xffffff)) return UNAVAILABLE;
  }
  return done==size && st.st_size==(off_t)size ? READABLE : CORRUPT;
}
static int plan_revision(int i,Portfolio *p) {
  int health=profile_revision(planFiles[i],p,sizeof *p,PLAN_VERSION);
  return health==READABLE && !valid_book(p) ? CORRUPT : health;
}
static bool read_plans(PlanBook *dst) {
  *dst=(PlanBook){.book.version=PLAN_VERSION,.source=-1};
  if(!*basepath) return false;
  Portfolio p;
  for(int i=0;i<LEN(planFiles);i++) {
    int health=plan_revision(i,&p);
    if (health==UNAVAILABLE) return false;
    if (health==CORRUPT) dst->recovered=true;
    if (health!=READABLE) continue;
    if (p.revision==dst->book.revision && memcmp(&p,&dst->book,sizeof p)) return false;
    if (p.revision>dst->book.revision) {
      dst->book=p;
      dst->source=i;
    }
  }
  return !dst->recovered || dst->source>=0;
}
static const char *write_drawing(PlanBook *view,int index,const Drawing *drawing) {
  if ((unsigned)index>=PLAN_SLOTS || !valid_drawing(drawing)) return "INVALID PLAN";
  if (!*basepath || (mkdir(basepath,0700) && errno!=EEXIST)) return "CHECK PLAN FOLDER";
  char path[680];
  snprintf(path,sizeof path,"%s/plans.lock",basepath);
  int fd=open(path,O_RDWR|O_CREAT|O_NOFOLLOW|O_NONBLOCK,0600);
  if (fd<0) return "CHECK PLAN FOLDER";
  PlanBook fresh;
  const char *error=NULL;
  if (flock(fd,LOCK_EX|LOCK_NB)) error="PLANS IN USE   RETRY";
  else if (!read_plans(&fresh) || fresh.book.revision==UINT32_MAX) error="CHECK PLAN FILES";
  else if (fresh.source!=view->source || fresh.recovered!=view->recovered ||
           memcmp(&view->book,&fresh.book,sizeof fresh.book)) error="PLANS CHANGED   REOPEN MY PLANS";
  else {
    Portfolio *p=&fresh.book;
    p->slots[index]=*drawing;
    p->revision++;
    p->sum=book_digest(p);
    int i=fresh.source==0 ? 1 : 0;
    Portfolio check;
    if (!profile_write(planFiles[i],p,sizeof *p) || plan_revision(i,&check)!=READABLE ||
        memcmp(&check,p,sizeof check)) error="CHECK STORAGE   REOPEN MY PLANS";
    else *view=(PlanBook){.book=*p,.source=i};
  }
  close(fd);
  return error;
}
