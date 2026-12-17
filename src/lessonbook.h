#pragma once
// Write only on an existing bookmark boundary, never from the frame loop.
typedef struct { D seed,mode,stage,active,check; } LessonMark;
static void lesson_leaf(char leaf[32]) { snprintf(leaf,32,"camp-%d",slot); }
static void lesson_restore(bool fresh) {
  bool begin=fresh && coach.pending && s.mode==1;
  memset(&coach,0,sizeof coach);
  if (client || listenfd>=0 || s.mode==2 || slot<1 || slot>SLOTS) return;
  char leaf[32];
  lesson_leaf(leaf);
  LessonMark mark;
  bool found=profile_read(leaf,&mark,sizeof mark);
  if (fresh) {
    if (begin || found) lesson_set(0,begin);
    return;
  }
  if (found && mark.seed==s.seed && mark.mode==(D)s.mode && mark.stage<=LESSON_COUNT &&
      mark.active<=1 && mark.check==digest((const U *)&mark,offsetof(LessonMark,check))) {
    lesson_set(mark.stage,mark.active);
    coach.changed=false;
  }
}
static bool lesson_store(void) {
  if (!coach.changed) return true;
  char leaf[32];
  lesson_leaf(leaf);
  LessonMark mark={s.seed,s.mode,coach.stage,coach.active,0};
  mark.check=digest((const U *)&mark,offsetof(LessonMark,check));
  if (!profile_write(leaf,&mark,sizeof mark)) return false;
  coach.changed=false;
  return true;
}
