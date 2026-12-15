#pragma once
// Everything in a circuit is a physical block. Keep a small sorted list
// in world order on each machine so tracing a beam never scans the map.
// A ray can wake another prism once, even with loops and joined paths.
enum { LIGHT_LIMIT=192, LIGHT_SPAN=24, HAS_LIGHTWORKS=1 };
static bool projector(int a) { return a>=SUN_N && a<=SUN_W; }
static bool prism(int a) { return a>=BEND_N && a<=BEND_W; }
static bool receiver(int a) { return a>=SENSOR && a<=SENSOR_WAIT; }
static bool light_part(int a) { return a>=SUN_N && a<=SENSOR_WAIT; }
static int light_core(int a) { return projector(a) ? STAR : prism(a) ? GLASS : LAMP; }
static int optic_face(int a) { return (a-SUN_N)&3; }
static int face_light(int a,int quarter) {
  if(!projector(a) && !prism(a)) return a;
  int d=optic_face(a);
  // Personal plans can mirror east and west before the rotation.
  if(quarter&4) d=(-d)&3;
  return (prism(a) ? BEND_N : SUN_N)+((d+quarter)&3);
}
static int facing_axis(int dx,int dz) { return dx ? (dx>0 ? 1 : 3) : dz>0 ? 2 : 0; }
static const int glowX[]={0,1,0,-1},glowZ[]={-1,0,1,0};
static const char *bearing_name[]={"NORTH","EAST","SOUTH","WEST"};
typedef struct {
  int cells[LIGHT_LIMIT],count;
  D revision;
  U lit[LIGHT_LIMIT],distance[LIGHT_LIMIT];
  bool current;
} LightGrid;
static LightGrid lightGrid;
static int light_slot(int k) {
  int lo=0,hi=lightGrid.count;
  while(lo<hi) {
    int mid=(lo+hi)/2;
    if(lightGrid.cells[mid]<k) lo=mid+1;
    else hi=mid;
  }
  return lo;
}
static void light_edit(int k) {
  bool present=light_part(world[k]);
  if(!present && !lightGrid.count) return;
  int i=light_slot(k);
  bool before=i<lightGrid.count && lightGrid.cells[i]==k;
  if(before==present) return;
  if(present) {
    if(lightGrid.count==LIGHT_LIMIT) return;
    memmove(lightGrid.cells+i+1,lightGrid.cells+i,(lightGrid.count-i)*sizeof(int));
    lightGrid.cells[i]=k;
    lightGrid.count++;
  } else {
    lightGrid.count--;
    memmove(lightGrid.cells+i,lightGrid.cells+i+1,(lightGrid.count-i)*sizeof(int));
  }
}
static bool light_space(const U *blocks,int n) {
  if(lightGrid.count+n<=LIGHT_LIMIT) return true;
  int count=lightGrid.count;
  for(int i=0;i<n;i++) count+=light_part(blocks[i]);
  return count<=LIGHT_LIMIT;
}
