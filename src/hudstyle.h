#pragma once
// The bearing and its instruction are produced by the same routing decision.
// Transient turns (mine junctions, ramps) must not point at the final goal.
enum { HUD_FIELD, HUD_QUIET, HUD_TEXT, HUD_COUNT };
static int hudStyle;
typedef struct {
  D color,race,raceColor;
  float angle;
  bool active,guided,arriving;
  int focus;
  char line[52];
} RouteArrow;
static RouteArrow needle;
static void route_mark(float turn) {
  needle.active=true;
  needle.angle=turn;
}
#if defined(__GNUC__)
__attribute__((format(printf,2,3)))
#endif
static void route_line(D color,const char *fmt,...) {
  needle.color=color;
  va_list args;
  va_start(args,fmt);
  vsnprintf(needle.line,sizeof needle.line,fmt,args);
  va_end(args);
}

typedef struct {
  D last;
  int hp,food,slot,item,count;
  bool ready;
} HudMemory;
static HudMemory ribbon;

// Cut corners and a single-pixel rim leave the view visible around the dial.
// Fill only the interior of each instrument. No screen-sized overlay buffer.
static void plate(int x,int y,int w,int h,D rim) {
  if (x<0 || y<0 || w<5 || h<5 || x+w>SW || y+h>SH) return;
  for(int row=0;row<h;row++) {
    int pad=max(0,2-min(row,h-1-row)),l=x+pad,r=x+w-pad-1;
    D border=row<h-1 ? rim : 0x080e1f;
    D *dst=pixels[y+row];
    if (!row || row==h-1) {
      for (int i=l;i<=r;i++) dst[i]=border;
    } else {
      dst[l]=row<h-2 ? rim : 0x162541;
      dst[r]=row<h-2 ? 0x243751 : 0x162541;
      D color=row==1 ? 0x243854 : row<h/2 ? 0x102039 : 0x0b142b;
      for(int i=l+1;i<r;i++) dst[i]=mix(dst[i],color,222);
    }
  }
}
static void caption(int y,D color,const char *line) {
  int w=min(SW-4,(int)strlen(line)*6+14);
  plate((SW-w)/2,y,w,13,0x445a70);
  text(-1,y+3,color,1,"%s",line);
}
