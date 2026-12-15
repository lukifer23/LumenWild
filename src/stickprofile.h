#pragma once
// Integer endpoints let a return to defaults reproduce the original
// response exactly. Center offsets are measured in SDL signed-axis units.
typedef struct { int dead,full,curve,x,y; } StickProfile;
typedef struct { StickProfile stick[2]; } PadProfile;
#define NOMINAL_STICKS {{{16,97,0,0,0},{16,97,63,0,0}}}
static const PadProfile factoryPad=NOMINAL_STICKS;
static PadProfile padProfile=NOMINAL_STICKS;
#undef NOMINAL_STICKS
static bool valid_stick(StickProfile v) {
  return v.dead>=4 && v.dead<=32 && v.full>=70 && v.full<=100 &&
         v.curve>=0 && v.curve<=90 && abs(v.x)<=8192 && abs(v.y)<=8192 &&
         v.x*v.x+v.y*v.y<=8192*8192;
}
static bool write_sticks(int fd) {
  StickProfile a=padProfile.stick[0],b=padProfile.stick[1];
  return dprintf(fd,"STICKS1 %d %d %d %d %d %d %d %d %d %d END\n",
      a.dead,a.full,a.curve,a.x,a.y,b.dead,b.full,b.curve,b.x,b.y)>0;
}
static void read_sticks(FILE *f) {
  // An old or interrupted settings file may end after any earlier
  // field. Never accept a partial center or half of a profile.
  StickProfile a,b;
  char tag[5]={0};
  if(fscanf(f," STICKS1 %6d %6d %6d %6d %6d %6d %6d %6d %6d %6d %4s",
     &a.dead,&a.full,&a.curve,&a.x,&a.y,&b.dead,&b.full,&b.curve,&b.x,&b.y,tag)==11 &&
     !strcmp(tag,"END") && valid_stick(a) && valid_stick(b)) padProfile=(PadProfile){{a,b}};
}
