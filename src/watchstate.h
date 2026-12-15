#pragma once
// Lantern Watch runs in the same throwaway world as the training ring.
// Keep the objective out of both island snapshots and the network.
enum { RING_X=92, RING_Z=40, FIRST_WISP=11,
       WATCH_WALL=10, WATCH_HEALTH=6, WATCH_SITES=4, WATCH_WAVES=3,
       WATCH_LIMIT=120*30, WATCH_SLOTS=6, REPAIR_COST=4 };
enum { LAMP_FALL=1, LAMP_MEND=2, LAMP_BREACH=4, LAMP_COUNT=8, LAMP_GATE=16,
       LAMP_REST=32, LAMP_WIN=64, LAMP_OUT=128 };
typedef struct {
  unsigned cues;
  bool active,choosing,won,recordError,newBest,eclipse,unlocked,recovered;
  int site,focus,wave,cleared,spawned,alive,delay,elapsed,health;
  int repairs,lost,gates[WATCH_SLOTS],count,look;
  bool mend;
  int hit,restore,breach,breaches,taunt[WATCH_SLOTS];
  int draw,building;
  V cracks;
} LanternWatch;
static LanternWatch watchRun;
static bool on_watch(void) { return training && watchRun.active; }
static V watch_center(void) { return v(RING_X+.5f,RING_Y+.12f,RING_Z+.5f); }
static bool gate_reserved(int dx,int dz) {
  return (abs(dx)>=WATCH_WALL-2 && abs(dz)<=1) || (abs(dz)>=WATCH_WALL-2 && abs(dx)<=1);
}
static bool guard_row(int j) { return j>=FIRST_WISP && j<FIRST_WISP+WATCH_SLOTS; }
static inline bool watch_over(void) {
  return watchRun.won || !watchRun.health || down(me) || watchRun.elapsed>=WATCH_LIMIT;
}
