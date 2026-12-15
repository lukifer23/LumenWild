#pragma once
// Independent scores per site and loadout. Keep the best result on
// screen if storage is full, then merge again under the lock on retry.
enum { WATCH_VERSION=0x3143574c };
static WatchScore watch_score(void) {
  return (WatchScore){watchRun.elapsed,watchRun.health,watchRun.lost,self()->hp};
}
static int watch_medal(WatchScore r) {
  return !r.ticks ? 0 : !r.lost ? 3 : r.flame>=4 ? 2 : 1;
}
static bool better_watch(WatchScore a,WatchScore b) {
  if (watch_medal(a)!=watch_medal(b)) return watch_medal(a)>watch_medal(b);
  if (a.flame!=b.flame) return a.flame>b.flame;
  if (a.lost!=b.lost) return a.lost<b.lost;
  if (a.ticks!=b.ticks) return a.ticks<b.ticks;
  return a.hp>b.hp;
}
static const char *const watchFiles[]={"watch-a.lwc","watch-b.lwc"};
_Static_assert(sizeof(WatchBook)==524,"watch record layout");
static D watch_sum(const WatchBook *t) { return digest((const U*)t,offsetof(WatchBook,sum)); }
static int watch_revision(int i,WatchBook *out) {
  WatchBook t;
  int got=profile_revision(watchFiles[i],&t,sizeof t,WATCH_VERSION);
  if(got!=READABLE) return got;
  if(t.version!=WATCH_VERSION || !t.revision || t.sum!=watch_sum(&t)) return CORRUPT;
  for(int i=0;i<2*WATCH_SITES;i++) for(int j=0;j<FOCUS_COUNT;j++) {
    WatchScore r=t.best[i][j];
    if(!r.ticks) {
      if(r.hp || r.flame || r.lost) return CORRUPT;
    } else if(r.ticks>WATCH_LIMIT || !r.hp || r.hp>10 ||
              !r.flame || r.flame>WATCH_HEALTH || r.lost>WATCH_LIMIT ||
              r.lost<WATCH_HEALTH-r.flame) return CORRUPT;
  }
  // An Eclipse entry must have a corresponding normal victory.
  for(int i=0;i<WATCH_SITES;i++) {
    bool cleared=false,eclipse=false;
    for(int j=0;j<FOCUS_COUNT;j++) {
      if(t.best[i][j].ticks) cleared=true;
      if(t.best[i+WATCH_SITES][j].ticks) eclipse=true;
    }
    if(eclipse && !cleared) return CORRUPT;
  }
  *out=t;
  return READABLE;
}
static bool watch_read(WatchBook *out,int *dest,bool *recovered) {
  *out=(WatchBook){.version=WATCH_VERSION};
  if(!basepath[0]) return false;
  int source=-1;
  bool damage=false;
  for(int i=0;i<2;i++) {
    WatchBook sample;
    int health=watch_revision(i,&sample);
    if(health==UNAVAILABLE) return false;
    if(health==CORRUPT) damage=true;
    if(health!=READABLE) continue;
    if(sample.revision==out->revision && memcmp(out,&sample,sizeof sample)) return false;
    if(sample.revision>out->revision) { *out=sample;source=i; }
  }
  if(dest) *dest=source==0 ? 1 : 0;
  if(recovered) *recovered=damage && source>=0;
  return source>=0 || !damage;
}
static void merge_watch(const WatchBook *source) {
  for(int i=0;i<2*WATCH_SITES;i++) for(int j=0;j<FOCUS_COUNT;j++)
    if(better_watch(source->best[i][j],watchBook.best[i][j]))
      watchBook.best[i][j]=source->best[i][j];
}
static bool watchPending;
static void watch_load(void) {
  WatchBook t;
  bool ok=watch_read(&t,NULL,&watchRun.recovered);
  if(!watchPending) watchBook=t;
  else merge_watch(&t);
  watchRun.recordError=!ok || watchPending;
}
static bool write_watch(void) {
  if(!*basepath || (mkdir(basepath,0700) && errno!=EEXIST)) return false;
  char path[680];
  snprintf(path,sizeof path,"%s/watch-records.lock",basepath);
  int fd=open(path,O_RDWR|O_CREAT|O_NOFOLLOW|O_NONBLOCK,0600);
  if(fd<0) return false;
  WatchBook t;
  int dest=0;
  bool ok=!flock(fd,LOCK_EX|LOCK_NB) && watch_read(&t,&dest,NULL) && t.revision!=UINT32_MAX;
  if(ok) {
    merge_watch(&t);
    watchBook.version=WATCH_VERSION;
    bool first=!t.revision;
    watchBook.revision=t.revision+1;
    watchBook.sum=watch_sum(&watchBook);
    ok=profile_write(watchFiles[dest],&watchBook,sizeof watchBook) &&
       watch_revision(dest,&t)==READABLE && !memcmp(&t,&watchBook,sizeof t);
    // Back the first win immediately. Later writes replace only the
    // older generation, keeping the last verified result throughout.
    if(ok && first)
      ok=profile_write(watchFiles[1-dest],&watchBook,sizeof watchBook) &&
         watch_revision(1-dest,&t)==READABLE && !memcmp(&t,&watchBook,sizeof t);
    if(ok) watchRun.recovered=false;
  }
  close(fd);
  return ok;
}
static void watch_finish(void) {
  WatchScore result=watch_score();
  watchRun.unlocked=!watchRun.eclipse && !watch_open(watchRun.site);
  WatchScore *best=&watchBook.best[watch_row()][watchRun.focus];
  watchRun.newBest=better_watch(result,*best);
  if (watchRun.newBest) *best=result;
  if (!watchRun.newBest && !watchPending) return;
  watchPending=!write_watch();
  watchRun.recordError=watchPending;
  if(better_watch(*best,result)) watchRun.newBest=false;
}
