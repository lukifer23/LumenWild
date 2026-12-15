#pragma once
#include "testpad.h"
static void turn(float yaw,float pitch) {
  float x=.42f*yaw/(.015f*sense),y=-.42f*pitch/(.012f*sense);
  float l=hypotf(x,y);
  if(l>.01f) {
    float t=(sqrtf(.37f*.37f+4*.63f*fminf(.81f,l))-.37f)/1.26f;
    float g=(.16f+.81f*t)/l;
    x*=g;
    y*=g;
  } else x=y=0;
  test_axis(SDL_CONTROLLER_AXIS_RIGHTX,(int)(32767*x));
  test_axis(SDL_CONTROLLER_AXIS_RIGHTY,(int)(32767*y));
}
static void fire(bool shoot) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,shoot ? 32767 : -32768);
}
static inline void walk_stick(V goal) {
  Player *p=self();
  V delta=add(goal,mul(p->pos,-1));
  float x=dot(lens(p).right,delta),z=delta.z*cosf(p->yaw)-delta.x*sinf(p->yaw);
  float length=hypotf(x,z);
  float amt=length<.07f ? 0 : (.16f+.81f*limit(length*1.25f,0,.98f))/length;
  test_axis(SDL_CONTROLLER_AXIS_LEFTX,fl(amt*x*32767));
  test_axis(SDL_CONTROLLER_AXIS_LEFTY,fl(amt*z*32767));
}
