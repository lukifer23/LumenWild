#pragma once
// The stair starts at the west roost. The three chambers lie underneath
// the upland trail, terraces and west bank. They never intersect the
// railway or the original surface plots. Coordinates are local to home,
// so changing the island width does not change the puzzle.
enum { HALLS=3, HALL_Y=4, HALL_X=50, HALL_FIRST=44, HALL_GAP=18,
       HALL_BEAM=HALL_Y+2, HALL_RELAY=4, HALL_MAX=8,
       HAS_HALLS=2, HALL_SOLVED=4, HALL_TAKEN=32 };
static const char *vaultName[]={"AMBER TURN","TWIN TIDE","STAR LOOM"};
static const int vaultWall[]={BRICK,JADE,CHAR},vaultInlay[]={BLOCK,ICE,ROSE};
static bool has_halls(const State *t) { return (t->lightworks&HAS_HALLS)!=0; }
static int room_z(int j) { return HALL_FIRST+HALL_GAP*j; }
static bool room_clear(const State *t,int j) { return (t->lightworks&(HALL_SOLVED<<j))!=0; }
static bool room_taken(const State *t,int j) { return (t->lightworks&(HALL_TAKEN<<j))!=0; }
static int claimed_rooms(const State *t) { return __builtin_popcount(t->lightworks/HALL_TAKEN); }
static bool valid_halls(const State *t) {
  if(!has_halls(t)) return !(t->lightworks&~HAS_LIGHTWORKS);
  if(t->crit[WEST_MOTH].kind!=MOTH || !(t->lightworks&HAS_LIGHTWORKS) || t->lightworks>255)
    return false;
  for(int j=0;j<HALLS;j++) if(room_taken(t,j) && !room_clear(t,j)) return false;
  return true;
}
static int hall_room(int x,int z) {
  if(x<35 || x>47) return -1;
  for(int j=0;j<HALLS;j++) if(abs(z-room_z(j))<=6) return j;
  return -1;
}
static bool hall_site(int x,int y,int z) {
  if(y<2 || y>10 || x<35 || x>53 || z<38 || z>86) return false;
  if(y==2) return x>=40 && x<=46 && abs(z-room_z(1))>=3 && abs(z-room_z(1))<=4;
  if(x<=47) return y<=9 && hall_room(x,z)>=0;
  if(x>=52 && abs(z-FORK_Z)<=2)
    return y>=x-48 && y<=x-43;
  return x<=52 && y<=8 && z>=41 && z<=82;
}
static bool in_halls(int x,int y,int z) {
  return has_halls(&s) && hall_site(x,y,z);
}
static int vault_at(int k) {
  return has_halls(&s) && valid_cell(k) && k/(W*W)>=3 && k/(W*W)<=9 ?
         hall_room(k%W,k/W%W) : -1;
}
typedef struct { int x,z,aim; } Crystal;
typedef struct {
  int count,lanes;
  Crystal lamp[2],mirror[HALL_RELAY],goal[2];
} VaultMap;
static VaultMap vault_map(D seed,int j) {
  D r=hash(seed+5220+j*17);
  int z=room_z(j),sign=r&1 ? 1 : -1;
  int a=40+(int)((r>>1)%3),b=44+(int)((r>>3)%2);
  int bend=3+(int)((r>>4)%2);
  int up=sign>0 ? 0 : 2,down=up^2;
  VaultMap m={.count=2,.lanes=1,.goal={{38,z,0}}};
  if(j==0) {
    m.lamp[0]=(Crystal){46,z-sign*bend,3};
    m.mirror[0]=(Crystal){a,z-sign*bend,down};
    m.mirror[1]=(Crystal){a,z,3};
  } else if(j==1) {
    m.count=4;m.lanes=2;
    for(int i=0;i<2;i++) {
      int lane=sign*(i ? 1 : -1);
      int turn=i ? a+2 : b;
      m.lamp[i]=(Crystal){39,z+lane*5,1};
      m.mirror[2*i]=(Crystal){turn,z+lane*5,lane>0 ? 0 : 2};
      m.mirror[2*i+1]=(Crystal){turn,z+lane*2,3};
      m.goal[i]=(Crystal){38,z+lane*2,0};
    }
  } else {
    // The second and fourth beams cross over the floor. There is no
    // prism at their intersection. A turn of either gold-rimmed prism
    // also advances its partner. The reverse turn stays independent.
    m.count=4;
    m.lamp[0]=(Crystal){46,z-sign*bend,3};
    m.mirror[0]=(Crystal){a,z-sign*bend,down};
    m.mirror[1]=(Crystal){a,z+sign*4,1};
    m.mirror[2]=(Crystal){b,z+sign*4,up};
    m.mirror[3]=(Crystal){b,z,3};
  }
  return m;
}
static int crystal_cell(Crystal c,int w) { return c.x+c.z*w+HALL_BEAM*w*w; }
static int vault_door(int j,int w) { return 38+room_z(j)*w+HALL_Y*w*w; }
static int vault_prize(int j,int w) { return 36+room_z(j)*w+(HALL_Y+1)*w*w; }
static int vault_mirror(VaultMap map,int k) {
  for(int i=0;i<map.count;i++) if(crystal_cell(map.mirror[i],W)==k) return i;
  return -1;
}
// All initial orientations are wrong. In Star Loom the first turn of
// each pair also changes its neighbor, so each pair remains solvable
// in order and no switch can strand the next one.
static int cold_prism(D seed,int j,int turn,int direction) {
  return BEND_N+((direction+1+hash(seed+j*431+turn*803)%3)&3);
}

// Access, wall and plinth geometry all come from the same function as
// the save check. The old surface and its skyline are never regenerated.
static int gallery_block(int x,int y,int z) {
  int side=abs(x-HALL_X),h=x>51 && abs(z-FORK_Z)<=2 ? x-47 : HALL_Y;
  if(y<h) return (side==0 || (x>50 && z==FORK_Z)) ? TILES : BLOCK;
  if(y==h+4) return side==0 && (z+1)%6==0 ? LAMP : CHAR;
  if(x>=52 && abs(z-FORK_Z)<=2)
    return abs(z-FORK_Z)==2 ? y==h+1 ? LAMP : BRICK : AIR;
  if(z==41 || z==82) return y==5 && !side ? LAMP : TILES;
  if(x==48) {
    for(int j=0;j<HALLS;j++) {
      int u=abs(z-room_z(j));
      if(u<2) return y==7 ? vaultWall[j] : AIR;
      if(u==2) return y==5 ? LAMP : vaultInlay[j];
    }
  }
  if(side==2) return y==5 && z%4==1 ? GLASS : y==4 || y==7 ? BLOCK : CHAR;
  if(side==1 && z>45 && z%9==8) return y==5 ? LAMP : LOG;
  return AIR;
}
static int chamber_block(D seed,int j,const VaultMap *m,int x,int y,int z) {
  int middle=room_z(j),dz=abs(middle-z);
  int wall=vaultWall[j],trim=vaultInlay[j];
  D grain=noise(x,z,seed+371*j);
  if(y==2) return JADE;
  if(y==3) {
    if(j==1 && x>=40 && x<=46 && dz>=3 && dz<=4)
      return x%3 ? SEA : GLASS;
    if(!dz || x==41 || x==45 || x==38 || dz==5) return TILES;
    return (x+z)%2 ? wall : trim;
  }
  if(y==9) {
    if((x==40 || x==45) && (dz==3 || dz==0)) return LAMP;
    if(x==38 || x==42 || dz==4) return trim;
    return j==1 && grain%3 ? GLASS : CHAR;
  }
  if(x==47 && dz<2 && y<=6) return AIR;
  if(x==35 || x==47 || dz==6) {
    if((x==35 && !dz) || ((x==40 || x==44) && dz==6))
      return y==6 ? LAMP : y==7 ? GLASS : trim;
    if(dz==6 && x>=39 && x<=46) {
      if(j==0) {
        if(x==42 || x==46) return y==5 ? COPPER : y==7 ? TILES : LOG;
        if(y==7 && (x==41 || x==45)) return COPPER;
      } else if(j==1) {
        if(y==5+(x%3==0) || y==8) return ICE;
        if(y==4 && x%2) return TILES;
        if(y==7 && x%2) return GLASS;
      } else {
        if(y==6+(x%3==1)) return x%2 ? ROSE : STAR;
        if(y==8) return x%3 ? CHAR : JADE;
      }
    }
    if(y==7 && (x+z)%3==0) return j==0 ? LOG : j==1 ? ICE : STAR;
    return y==4 || y==8 ? trim : wall;
  }
  if(x==36 && !dz && y<=5) return y==4 ? TILES : LIGHT_CACHE;
  if(x==38 && !dz && (y==4 || y==5)) return y==4 ? DOOR : DOOR_TOP;
  for(int i=0;i<m->lanes;i++) {
    Crystal c=m->goal[i];
    if(x==c.x && z==c.z && y==HALL_BEAM) return SENSOR;
    c=m->lamp[i];
    if(x==c.x && z==c.z && y<=HALL_BEAM)
      return y==HALL_BEAM ? SUN_N+c.aim : y==5 ? TILES : wall;
  }
  for(int i=0;i<m->count;i++) {
    Crystal c=m->mirror[i];
    if(x!=c.x || z!=c.z) continue;
    if(y==HALL_BEAM) return cold_prism(seed,j,i,c.aim);
    if(y==5) return j==2 && !(i&1) ? LAMP : GLASS;
    if(y==4) return TILES;
  }
  if(x==38) {
    if(y==6 && !dz) return TILES;
    if(dz==1 && y<=6) return y==5 ? GLASS : trim;
    if(dz==3 || dz==4) {
      // Lit windows flank the gate. The rear chamber has its own
      // sealed shell so the glass cannot become a walk-around route.
      if(y==5 || (y==6 && dz==3) || (y==7 && dz==3 && j==1)) return GLASS;
      if(y==7 && dz==3) return j==2 ? STAR : COPPER;
      if(y==4) return TILES;
      return trim;
    }
    if(dz==5) return y==5 || y==7 ? trim : j==0 ? LOG : j==1 ? JADE : CHAR;
    if(y==7 && !dz) return j==0 ? COPPER : j==1 ? JADE : STAR;
    if(j==2 && y==6 && dz==2) return JADE;
    return y==8 || (y==7 && dz<=2) ? trim : wall;
  }
  if(x==36 && dz>=2) {
    if(dz==3 && y==6) return j==1 ? SEA : j==2 ? JADE : COPPER;
    return y==5 ? LAMP : y<7 ? trim : AIR;
  }
  if(y==8 && dz==5) return wall;
  if(y==8 && j==2 && grain%11==0) return STAR;
  if(y==8 && j==0 && x%3==0) return LOG;
  if(j==1 && dz==2 && x==40 && (y==6 || y==7)) return GLASS;
  return AIR;
}
static int vault_terrain(D seed,const VaultMap *maps,int x,int y,int z) {
  if(x>=48) return gallery_block(x,y,z);
  int j=hall_room(x,z);
  return chamber_block(seed,j,maps+j,x,y,z);
}
static void install_halls(State *t,U *blocks) {
  int w=side_of(t);
  VaultMap map[HALLS];
  for(int j=0;j<HALLS;j++) map[j]=vault_map(t->seed,j);
  for(int z=38;z<=86;z++) for(int x=35;x<=53;x++) for(int y=2;y<=10;y++) {
    if(hall_site(x,y,z)) blocks[x+z*w+y*w*w]=vault_terrain(t->seed,map,x,y,z);
  }
  t->lightworks|=HAS_LIGHTWORKS|HAS_HALLS;
}
// Only puzzle mechanisms are mutable inside a protected footprint.
static bool hall_change(int k,int a,int b) {
  if(a==b) return true;
  int j=vault_at(k);
  if(j<0) return b!=LIGHT_CACHE && b!=EMPTY_CACHE && !in_halls(k%W,k/(W*W),k/W%W);
  if(a==LIGHT_CACHE) return b==EMPTY_CACHE && room_clear(&s,j);
  if(room_clear(&s,j)) return false;
  return (prism(a) && prism(b)) || ((a==SENSOR || a==SENSOR_ON) && (b==SENSOR || b==SENSOR_ON)) ||
         ((a==DOOR || a==DOOR_TOP) && b==a+2);
}
static bool valid_hall_blocks(const State *t,const U *blocks) {
  if(!has_halls(t)) return true;
  int w=side_of(t);
  VaultMap map[HALLS];
  for(int j=0;j<HALLS;j++) map[j]=vault_map(t->seed,j);
  for(int z=38;z<=86;z++) for(int x=35;x<=53;x++) for(int y=2;y<=10;y++) {
    if(!hall_site(x,y,z)) continue;
    int expected=vault_terrain(t->seed,map,x,y,z);
    int a=blocks[x+z*w+y*w*w];
    if(x<=47) {
      int j=hall_room(x,z);
      if(prism(expected) && prism(a)) {
        if(!room_clear(t,j)) continue;
        for(int n=0;n<map[j].count;n++) {
          Crystal c=map[j].mirror[n];
          if(x==c.x && z==c.z && a!=BEND_N+c.aim) return false;
        }
        continue;
      }
      if(expected==SENSOR && (a==SENSOR_ON || room_clear(t,j))) expected=SENSOR_ON;
      if(expected==LIGHT_CACHE && room_taken(t,j)) expected=EMPTY_CACHE;
      if(door(expected) && room_clear(t,j)) expected+=2;
    }
    if(expected!=a) return false;
  }
  return true;
}
