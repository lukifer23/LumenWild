#pragma once
// Best runs belong to the device. An island is never opened for practice.
// Re-read under the lock before updating a row, so a second process can
// set a different record while this one is playing.
enum { TRIAL_VERSION=0x31474e52 };
static bool read_trials(TrialBook *out) {
  *out=(TrialBook){.version=TRIAL_VERSION};
  if(!*basepath) return false;
  TrialBook t;
  int health=profile_revision("ring-records",&t,sizeof t,TRIAL_VERSION);
  if(health==ABSENT) return true;
  if(health!=READABLE || t.version!=TRIAL_VERSION ||
     t.sum!=digest((const U*)&t,offsetof(TrialBook,sum)) ||
     t.ticks>RING_TIME || t.perfect>6 || t.misses>RING_TIME ||
     (!t.ticks && (t.perfect || t.misses))) return false;
  for(int i=0;i<FOCUS_COUNT;i++) if(t.best[i]>RING_TIME) return false;
  *out=t;
  return true;
}
static bool better_bout(TrialBook a,TrialBook b) {
  if(!a.ticks) return false;
  if(!b.ticks) return true;
  if(a.perfect!=b.perfect) return a.perfect>b.perfect;
  if(a.misses!=b.misses) return a.misses<b.misses;
  return a.ticks<b.ticks;
}
static void combine_trials(TrialBook t) {
  if(better_bout(t,ringBook)) {
    ringBook.ticks=t.ticks;
    ringBook.perfect=t.perfect;
    ringBook.misses=t.misses;
  }
  for(int i=0;i<FOCUS_COUNT;i++) {
    if(t.best[i] && (!ringBook.best[i] || t.best[i]<ringBook.best[i])) ringBook.best[i]=t.best[i];
    ringBests[i]=ringBook.best[i];
  }
  bestRing=ringBests[ringLoadout];
}
static bool unsavedTrial;
static void read_ring_records(void) {
  TrialBook t;
  bool ok=read_trials(&t);
  // Retain the session best if a prior write could not be completed.
  if(!unsavedTrial) ringBook=(TrialBook){.version=TRIAL_VERSION};
  combine_trials(t);
  arena.recordError=!ok || unsavedTrial;
}
static bool commit_trials(void) {
  if(!*basepath || (mkdir(basepath,0700) && errno!=EEXIST)) return false;
  char path[680];
  snprintf(path,sizeof path,"%s/ring-records.lock",basepath);
  int fd=open(path,O_RDWR|O_CREAT|O_NOFOLLOW|O_NONBLOCK,0600);
  if(fd<0) return false;
  TrialBook t;
  bool ok=!flock(fd,LOCK_EX|LOCK_NB) && read_trials(&t);
  if(ok) {
    combine_trials(t);
    ringBook.sum=digest((const U*)&ringBook,offsetof(TrialBook,sum));
    ok=profile_write("ring-records",&ringBook,sizeof ringBook);
  }
  close(fd);
  return ok;
}
static void finish_ring_record(void) {
  TrialBook run={0};
  if(arena.mirror) {
    run.ticks=arena.ticks;
    run.perfect=s.brace[me].perfect;
    run.misses=arena.mistakes;
    arena.newBest=better_bout(run,ringBook);
  } else {
    run.best[ringLoadout]=arena.ticks;
    arena.newBest=!bestRing || arena.ticks<bestRing;
  }
  if(!arena.newBest && !unsavedTrial) return;
  combine_trials(run);
  unsavedTrial=!commit_trials();
  arena.recordError=unsavedTrial;
  if(arena.newBest && (arena.mirror ? better_bout(ringBook,run) : bestRing<arena.ticks))
    arena.newBest=false;
}
