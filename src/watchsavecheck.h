#pragma once
static void watch_records(void) {
  WatchBook keep,a,b;
  int dest;
  bool recovered;
  assert(watch_read(&keep,&dest,&recovered) && !recovered);
  assert(keep.revision==32 && watch_revision(0,&a)==READABLE && watch_revision(1,&b)==READABLE);
  for(int i=0;i<2*WATCH_SITES;i++) for(int j=0;j<FOCUS_COUNT;j++) {
    WatchScore r=keep.best[i][j];
    assert(r.flame && r.hp && r.ticks && r.ticks<WATCH_LIMIT);
  }
  open_watch(0,PLAIN,true);
  button(3);assert(watchRun.eclipse);
  button(0);assert(watchRun.eclipse && watchRun.health==6 && self()->inv[BOARD]==6);
  button(6);button(1);
  assert(page==TITLE && !on_watch());
  for(int i=0;i<SLOTS;i++) assert(empty_slot(basepath,i+1));

  // A process waiting on its own result must not remove a record that
  // was saved by a different instance in the meantime.
  char path[692];
  snprintf(path,sizeof path,"%s/watch-records.lock",basepath);
  int lock=open(path,O_RDWR);
  assert(lock>=0 && !flock(lock,LOCK_EX|LOCK_NB));
  open_watch(0,STAR_ROD,false);
  watchRun.elapsed=412;watchRun.health=6;watchRun.lost=0;
  watch_finish();
  assert(watchPending && watchRun.newBest && watchRun.recordError);
  assert(watch_read(&a,NULL,NULL) && !memcmp(&a,&keep,sizeof a));
  b=keep;
  b.best[2][PLAIN]=(WatchScore){387,6,0,10};
  b.best[0][STAR_ROD]=(WatchScore){405,6,0,9};
  b.revision++;
  b.sum=watch_sum(&b);
  assert(profile_write(watchFiles[dest],&b,sizeof b));
  close(lock);
  open_watch(0,STAR_ROD,false);
  assert(watchRun.recordError && watchBook.best[2][PLAIN].ticks==387);
  watchRun.elapsed=450;watch_finish();
  assert(!watchPending && !watchRun.recordError && !watchRun.newBest);
  assert(watch_read(&keep,&dest,NULL) && keep.best[0][STAR_ROD].ticks==405 &&
         keep.best[2][PLAIN].ticks==387);

  int latest=1-dest;
  assert(profile_write(watchFiles[latest],&keep,sizeof keep-1));
  watch_load();
  assert(watchRun.recovered && !watchRun.recordError && watchBook.revision==keep.revision-1);
  assert(watchBook.best[0][STAR_ROD].ticks==405);
  assert(write_watch() && !watchRun.recovered);
  assert(watch_read(&keep,&dest,NULL));
  // File length, checksum and a matching checksum on invalid data.
  for(int i=0;i<10;i++) {
    b=keep;
    b.revision++;
    WatchScore *r=b.best[0];
    switch(i) {
      case 0:r->ticks=WATCH_LIMIT+1;break;
      case 1:r->hp=0;break;
      case 2:r->hp=11;break;
      case 3:r->flame=7;break;
      case 4:r->flame=0;break;
      case 5:r->lost=0;r->flame=4;break;
      case 6:r->ticks=0;break;
      case 7:b.revision=0;break;
      case 8:memset(b.best[0],0,sizeof b.best[0]);break;
    }
    b.sum=watch_sum(&b)+(i==9);
    assert(profile_write(watchFiles[dest],&b,sizeof b));
    assert(watch_revision(dest,&a)==CORRUPT);
    assert(watch_read(&a,NULL,&recovered) && recovered && !memcmp(&keep,&a,sizeof keep));
  }
  assert(profile_write(watchFiles[latest],&b,sizeof b));
  assert(!watch_read(&a,NULL,NULL) && !write_watch());
  assert(profile_write(watchFiles[latest],&keep,sizeof keep));
  b=keep;b.best[2][PLAIN].ticks++;b.sum=watch_sum(&b);
  assert(profile_write(watchFiles[dest],&b,sizeof b));
  assert(!watch_read(&a,NULL,NULL) && !write_watch());
  b.version+=0x1000000u;b.sum=watch_sum(&b);
  assert(profile_write(watchFiles[dest],&b,sizeof b));
  assert(!watch_read(&a,NULL,NULL) && !write_watch());
  assert(profile_read(watchFiles[dest],&a,sizeof a) && !memcmp(&a,&b,sizeof b));

  snprintf(path,sizeof path,"%s/%s",basepath,watchFiles[dest]);
  assert(!unlink(path) && !symlink(watchFiles[latest],path));
  assert(!watch_read(&a,NULL,NULL) && !write_watch());
  assert(!unlink(path));
  assert(watch_read(&a,&dest,NULL) && !memcmp(&a,&keep,sizeof keep));
  assert(write_watch() && watch_read(&a,&dest,&recovered) && !recovered);
  puts("PASS 32 Watch records, all island slots free, lock and competing results, retry, truncation, ten damaged generations, forks, future versions and symlinks");
}
