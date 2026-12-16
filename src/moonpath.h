#pragma once
// A board is seven cells across. Number from the near left corner as
// seen from the entrance. Every glide ends at the last free tile.
// A flower lights even if the stone passes over it on the way to a stop.
typedef struct {
  const char *name;
  char floor[MOON_CELLS+1];
  U start,nest,flowers,par;
} MoonMap;
static const MoonMap moonMaps[MOON_BOARDS]={
  {"FIRST RISE","..P.......#...##...##....#.#...............#....N",2,48,0,2},
  {"ROSE BEND",".#.P.#.#..........1...........##......N.###.#....",3,38,1,4},
  {"FIREFALL","#....#.#...#...P..#............N.#...1##...#.....",15,31,1,6},
  {"CRESCENT","......#.#.......##.P.N#...#.#....#.###........##.",19,21,0,3},
  {"NIGHT FERRY","##.....#..P.#.......##..#...#.1N...##.......#....",10,31,1,6},
  {"KINGFISHER","#..P.##...1........####2..N.....#...##.......##..",3,26,3,8},
  {"FOXGLOVE",".##..#...##....P....#......N....##.......1#.....#",15,27,1,4},
  {"SUN SHOWER","#....#.#....P....#..#.#.N..2..1...........##..#..",12,24,3,7},
  {"ECLIPSE","..P...#....#..#.....#..2.......#...#....#.1.#..N#",2,47,3,11},
};
enum { MOON_UNDO=5, MOON_AGAIN, MOON_SLIDE_TICKS=12 };
static const int moonX[4]={0,1,0,-1},moonZ[4]={1,0,-1,0};

static const D moonHue[SHORES]={0x70f7cd,0xffa3c3,0x9dc1ff};
static inline float moon_progress(MoonGame b,float partial) {
  float u=limit((s.tick-b.when+partial)/MOON_SLIDE_TICKS,0,1);
  return u*u*(3-2*u);
}
// During a roll, petals change at the flower. The committed turn is
// already final, so an interrupted save never contains half a move.
static bool moon_lit(MoonGame b,int tile,char mark,float t) {
  int bit=1<<(mark-'1');
  if(t>=1 || b.action==MOON_AGAIN || !((b.before^b.petals)&bit))
    return (b.petals&bit)!=0;
  float length=abs(b.from%7-b.cell%7)+abs(b.from/7-b.cell/7);
  float stop=abs(b.from%7-tile%7)+abs(b.from/7-tile/7);
  return ((length*t+.18f>=stop ? b.petals : b.before)&bit)!=0;
}
static int moon_center(int id) { return id%3==0 ? 64 : id%3==1 ? 54 : 74; }
static int moon_hand(int i) { return i ? -1 : 1; }
static int moon_u(int id,int x) { return moon_center(id)+(x-3)*moon_hand(id/3); }
static int moon_cell(int id,int u,int d) {
  unsigned x=(u-moon_center(id))*moon_hand(id/3)+3,z=d-112;
  return x<7 && z<7 ? (int)(x+z*7) : -1;
}
// Keep progress in the original coordinates. Mirror the controls,
// geometry, animation and map together for this island's orientation.
static int moon_mirror(const State *t,int id) {
  return hash(t->seed+151u*id+37u*t->far.layout)&3;
}
static int moon_local(int k,int mirror) {
  return (mirror&1 ? 6-k%7 : k%7)+7*(mirror&2 ? 6-k/7 : k/7);
}
static int moon_direction(int d,int mirror) {
  return mirror&(d&1 ? 1 : 2) ? d^2 : d;
}
static int moon_step(const MoonMap *a,int cell,int d,int *petals) {
  int x=cell%7,z=cell/7;
  for (;;) {
    x+=moonX[d];z+=moonZ[d];
    if ((unsigned)x>=7 || (unsigned)z>=7 || a->floor[x+7*z]=='#') return cell;
    cell=x+7*z;
    char b=a->floor[cell];
    if(b=='1' || b=='2') *petals|=1<<(b-'1');
  }
}
static bool moon_done(const MoonMap *a,MoonGame b) {
  return b.cell==a->nest && b.petals==a->flowers;
}
static int moon_grade(const MoonMap *a,int count) {
  return !count ? 0 : count<=a->par ? 3 : count<=a->par+2 ? 2 : 1;
}
static int moon_stars(const State *t,int island) {
  int n=0;
  for(int id=island*3;id<island*3+3;id++) n+=!!t->hollow.game[id].best;
  return n;
}
static int wings(const State *t) {
  int n=0;
  if (t->hollow.built) for (int i=0;i<SHORES;i++) n+=moon_stars(t,i)==3;
  return n;
}
static int moon_room(int i,int u,int d) {
  if(d<111 || d>119) return -1;
  int r=abs(u-64)<=3 ? 0 : abs(u-54)<=3 ? 1 : abs(u-74)<=3 ? 2 : -1;
  return r<0 ? -1 : i*3+r;
}
static int near_moon(V v) {
  if(!s.hollow.built || v.y<6 || v.y>=10) return -1;
  int x=fl(v.x),z=fl(v.z),i=shore_id(x,z);
  if(i<0) return -1;
  int u=shore_u(i,x,z),d=shore_d(i,x,z),id=moon_room(i,u,d);
  if(id<0 || d==119 || (d==111 && abs(u-moon_center(id))>1)) return -1;
  return id;
}
static bool moon_ready(const State *t,int id) {
  return t->hollow.built && (unsigned)id<MOON_BOARDS && (t->far.trials[id/3]&4);
}
