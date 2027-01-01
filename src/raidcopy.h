#pragma once
// Raids need nothing from the map, so any expedition can take them on.
enum { ADD_RAIDS=2*ADD_UNDER };
static const char *restore_raids(State *t) {
  if(t->raid.ready) return "NIGHT RAIDS ARE ALREADY HERE";
  t->raid.ready=1;
  return NULL;
}
