// Lumenwild | original voxel sandbox
#pragma once
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
// A compact save retains its original contiguous 128-wide layout.
// Expanding a map doubles each horizontal axis without changing height.
// Load and generation switch the active stride only between frames.
enum { HOME_SIDE=128, WIDE_SIDE=256, SEA_LINE=15 };
enum { SHORES=3, THEMES=6, GEOLOGIES=6 };
enum { COVES=SHORES+1, YOUNG=3, SHELL_STEPS=7 };
static int W=HOME_SIDE;
#define H 48
#define SZ (W * W * H)
#define MAX_CELLS (WIDE_SIDE * WIDE_SIDE * H)
#define DAY 10800
#define N 4
#define M 22
#define PI 3.14159265f
#define LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))
typedef uint8_t U;
typedef uint32_t D;
enum {
  AIR,
  GRASS,
  DIRT,
  ROCK,
  LOG,
  LEAF,
  SAND,
  SEA,
  SNOW,
  ICE,
  COPPER,
  STAR,
  BOARD,
  BLOCK,
  GLASS,
  LAMP,
  BRICK,
  ROSE,
  JADE,
  SPROUT,
  FRUIT,
  BUSH,
  RELIC,
  HEART,
  ROOT,
  STEPS,
  BED,
  CHEST,
  CHAR,
  BEAM,
  WOOL,
  TILES,
  BEAN,
  FOOD,
  PICK,
  BOOTS,
  COAT,
  CORE,
  ITEMS,
  // World-only states. Keep player and vault layouts compatible with 0.2.
  DOOR = ITEMS, DOOR_TOP, OPEN_DOOR, OPEN_TOP, SHELF, BLOOM, OVEN, BAKING, BROWNING, READY, CLOCK_BLOCK, MUSIC_BOX, MUSIC_ON, CANE, BUD, RIPE, MOUND, TRELLIS, RUNE, CHORD1, CHORD2, CHORD3, AWAKENED, PARCEL,
  QUAY, LENS, SOCKET, PRISM, GLEAM, LIGHTHOUSE, SUNLIT, VEIN, SKY_PAD, MIRROR, SUN_CUP, VENT,
  RAIL, SUN_RAIL, BELL_STOP,
  SUN_N, SUN_E, SUN_S, SUN_W, BEND_N, BEND_E, BEND_S, BEND_W,
  SENSOR, SENSOR_ON, SENSOR_WAIT,
  LIGHT_CACHE, EMPTY_CACHE, SPRING_MAT, RUN_BELL, RUN_CLOCK, TIDAL_PLANK,
  MOON_PATH, MOON_WALL, MOON_STAR, MOON_FLOWER, MOON_STOP, MOON_LAMP, MOON_RIM,
  ASH, MAGMA, FUMAROLE, EMBERSTONE, PEAT, REEDS, GLOWCAP, WICK, WICK_LIT,
  WATCHFIRE, WATCHFIRE_LIT, SPIKES, DART_N, DART_E, DART_S, DART_W, CRUSHER, MATERIALS
};
static const char *names[] = {
    "AIR",     "MEADOW",    "EARTH",    "STONE",     "CEDAR",    "CANOPY",
    "SAND",    "WATER",     "SNOW",     "ICE",       "COPPER",   "SUNSTONE",
    "PLANK",   "CUT STONE", "GLASS",    "LANTERN",   "BRICK",    "CORAL",
    "JADITE",  "SEEDLING",  "SUNFRUIT", "BERRIES",   "SKY SEAL", "HEARTH",
    "BEDROCK", "LADDER",    "COT",      "VAULT",     "BASALT",   "BEACON",
    "FLEECE",  "MOSAIC",    "SEEDS",    "TRAIL PIE", "DRILL",    "BOOTS",
    "CLOAK",   "STAR CORE", "DOOR", "DOOR", "OPEN DOOR", "OPEN DOOR", "BOOKSHELF",
    "BLOSSOM", "OVEN", "BAKING", "BROWNING", "PIES READY", "WEATHER CLOCK", "MUSIC BOX", "MUSIC BOX ON", "CANE", "BUDS", "BRAMBLE", "LOOSE SOIL", "TRELLIS", "STAR BELL", "ONE", "TWO", "THREE", "LIT BELL", "PARCEL",
    "QUAY STONE","SUN LENS","LENS STAND","DARK PRISM","LIT PRISM","LIGHTHOUSE","SUN TOWER","SALT CRUST","SKY MARK","SUN MIRROR","SUN CUP","FIRE VENT",
    "CEDAR RAIL","SUN RAIL","BELL STOP",
    "SUN LAMP","SUN LAMP","SUN LAMP","SUN LAMP","PRISM","PRISM","PRISM","PRISM",
    "RECEIVER","LIT RECEIVER","RECEIVER","LIGHT CACHE","OPEN CACHE","SPRING MAT","BELL TILE","RUN CLOCK","TIDAL DECK",
    "MOON GLASS","GROTTO STONE","STAR NEST","PETAL","SLATE","MOON LAMP","MOON ARCH",
    "ASH","MAGMA","STEAM VENT","EMBERSTONE","PEAT","REEDS","GLOWCAP","COLD BEACON","LIT BEACON",
    "WATCHFIRE","WATCHFIRE","SPIKES","DART POST","DART POST","DART POST","DART POST","CRUSHER"};
static D tint[] = {0,        0x7bba52, 0x945631, 0x878292, 0x955438, 0x36804d,
                   0xf2c179, 0x2487ab, 0xe0f7fb, 0x8edddd, 0xcf7643, 0x41efec,
                   0xd88b48, 0x9794a2, 0xb5f7fc, 0xffbc52, 0xc04d39, 0xec7b89,
                   0x328379, 0x62b152, 0xffb738, 0xb23c49, 0xfdd66c, 0x442e55,
                   0x332a42, 0xefa252, 0xcc4773, 0x965133, 0x48475b, 0x79ffff,
                   0xeee1cd, 0x4c7a9d, 0xa0c051, 0xe8a859, 0x91b7cc, 0xe39e65,
                   0x8e98cd, 0xfba666, 0xad6034, 0xad6034, 0x683924, 0x683924, 0x8a4732, 0xef81bb, 0x9c4735, 0xdd6122, 0xf88423, 0xffc955, 0xbc7442, 0x774236, 0xaa5328, 0x38704b, 0x609243, 0xd94456, 0xb17a44, 0xa4653c, 0xff8db2, 0xf39375, 0x9bc2ff, 0xce94fa, 0x70ffe2,0xff953a,0x436787,0xffce52,0x508c93,0x684987,0x50ffdd,0xec7337,0xffef8e,0x72b5c5,0xffb13f,0x70fcff,0xffdc72,0xd85338,
    0xc28b58,0x46cfd1,0xf2b442,
    0xffbd47,0xffbd47,0xffbd47,0xffbd47,0x85e8f7,0x85e8f7,0x85e8f7,0x85e8f7,
    0x9559a2,0x68fff5,0xb888a9,0xf8ae43,0x467981,0xff8065,0xffd34b,0x52dada,0x458c96,
    0x407389,0x42365b,0xffb643,0xf598bb,0x394057,0x74efdc,0x975577,
    0x675c66,0xff7a24,0x5b4a54,0xff9a3c,0x4b3a2c,0x93a657,0x7fe8c0,0x59627a,0xffd27a,
    0x8b6a52,0xff9c3f,0x9aa4b4,0x8d8796,0x8d8796,0x8d8796,0x8d8796,0x6f7486};
_Static_assert(LEN(names)==MATERIALS && LEN(tint)==MATERIALS,"material tables");
static bool moon_tile(int m) { return m>=MOON_PATH && m<=MOON_RIM; }
static bool track_block(int m) { return m>=SPRING_MAT && m<=TIDAL_PLANK; }
static bool rail(int m) { return m>=RAIL && m<=BELL_STOP; }
static bool landmark(int m) { return m>=QUAY && m<=SUNLIT; }
static bool rune(int m) { return m>=RUNE && m<=AWAKENED; }
static bool oven(int m) { return m>=OVEN && m<=READY; }
static bool door(int m) { return m>=DOOR && m<=OPEN_TOP; }
static bool open_door(int m) { return m==OPEN_DOOR || m==OPEN_TOP; }
static bool valid_block(int m) { return m<=TILES || (m>=DOOR && m<MATERIALS); }
static const char *modes[] = {"EXPEDITION", "HAVEN", "CREATIVE", "DUSK RUSH"};
typedef struct {
  float x, y, z;
} V;
static V v(float x, float y, float z) { return (V){x, y, z}; }
static V add(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); }
static V mul(V a, float f) { return v(a.x * f, a.y * f, a.z * f); }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float dist(V a, V b) {
  V d = add(a, mul(b, -1));
  return sqrtf(dot(d, d));
}
static float limit(float x, float a, float b) {
  return x < a ? a : x > b ? b : x;
}
static int min(int a, int b) { return a < b ? a : b; }
static int max(int a, int b) { return a > b ? a : b; }
static int fl(float x) {
  int n = (int)x;
  return n - (x < n);
}
static int inside(int x, int y, int z) {
  return (unsigned)x < (unsigned)W && (unsigned)y < H && (unsigned)z < (unsigned)W;
}
static int idx(int x, int y, int z) { return x + z * W + y * W * W; }
static U world[MAX_CELLS];
static bool valid_cell(int k) { return (unsigned)k<(unsigned)SZ; }
#include "archway.h"
#include "lightindex.h"
// The game thread alone maintains this map of unsnapshotted edits. A
// writer holds a private, immutable image until its join, including when
// another user is walking, building or disconnecting in the meantime.
enum { SAVE_PAGE=4096 };
_Static_assert(MAX_CELLS%SAVE_PAGE==0 && HOME_SIDE*HOME_SIDE*H%SAVE_PAGE==0,"whole save pages");
static U unstaged[MAX_CELLS/SAVE_PAGE];
// Display and disk consume edits independently. A save can run before
// the first draw of a changed page, or thousands of draws later.
static U redraw[MAX_CELLS/SAVE_PAGE];
// Upper bound for sky culling. Includes non-solid blocks like blossoms.
static U skyline[WIDE_SIDE*WIDE_SIDE];
static D skyRevision;
// A roof can hide a tunnel edit from the skyline. Invalidate local path
// hints on every edit, including replicated changes and bulk loads.
static D terrainRevision;
static D coveRevision[COVES];
static void cove_edit(int x,int y,int z);
static void refresh_column(int k) {
  unstaged[k/SAVE_PAGE]=redraw[k/SAVE_PAGE]=1;
  gate_edit(k);
  light_edit(k);
  terrainRevision++;
  int c=k%(W*W), h=H;
  cove_edit(c%W,k/(W*W),c/W);
  while (h && !world[c+(h-1)*W*W]) h--;
  if (skyline[c]!=h) skyRevision++;
  skyline[c]=h;
}
static void refresh_sky(void) {
  for(int i=0;i<COVES;i++) coveRevision[i]++;
  memset(unstaged,1,sizeof unstaged);
  memset(redraw,1,sizeof redraw);
  terrainRevision++;
  // Walk contiguous layers for bulk rebuilds. A per-column scan strides
  // 16 KiB on every read, thrashing the handheld's cache.
  memset(skyline,0,sizeof skyline);
  gateCount=0; gateRevision++;
  lightGrid.count=0; lightGrid.current=false;
  for (int y=0;y<H;y++)
    for (int c=0;c<W*W;c++) {
      int k=c+y*W*W;
      if (world[k]) skyline[c]=y+1;
      if (world[k]==STAR) gate_update(k);
      if(light_part(world[k]) && lightGrid.count<LIGHT_LIMIT) lightGrid.cells[lightGrid.count++]=k;
    }
  skyRevision++;
}
static int at(int x, int y, int z) {
  return inside(x, y, z) ? world[idx(x, y, z)] : y >= H ? AIR : ROOT;
}
static int get(V q) { return at(fl(q.x), fl(q.y), fl(q.z)); }
// Every collision, ray and footstep asks this, so it is one load.
static const U passable[256]={[AIR]=1,[SEA]=1,[STEPS]=1,[SPROUT]=1,[BLOOM]=1,[REEDS]=1,[SPIKES]=1,[OPEN_DOOR]=1,[OPEN_TOP]=1};
static inline bool solid(int a) { return !passable[(U)a]; }
static void put(int x, int y, int z, int a) {
  if (inside(x, y, z))
  {
    terrainRevision++;
    cove_edit(x,y,z);
    int k=idx(x,y,z);
    world[k]=a;
    unstaged[k/SAVE_PAGE]=redraw[k/SAVE_PAGE]=1;
    if (a && y>=skyline[x+z*W]) {
      skyline[x+z*W]=y+1;
      skyRevision++;
    }
  }
}
static D hash(D a) {
  a ^= a >> 16;
  a *= 0x7feb352du;
  a ^= a >> 15;
  a *= 0x846ca68bu;
  return a ^ (a >> 16);
}
static D noise(int x, int z, D s) {
  return hash((D)x * 31657 + (D)z * 109987 + s);
}
static float smooth(float x) { return x * x * (3 - 2 * x); }
static float field(int x, int z, int step, D s) {
  int a = x / step, b = z / step;
  float u = smooth(x / (float)step - a), t = smooth(z / (float)step - b);
  return (((noise(a, b, s) & 255) * (1 - u) + (noise(a + 1, b, s) & 255) * u) *
              (1 - t) +
          ((noise(a, b + 1, s) & 255) * (1 - u) +
           (noise(a + 1, b + 1, s) & 255) * u) *
              t) /
         255;
}
typedef struct {
  V pos;
  float yaw, pitch, vy;
  int hp, food, slot, ground, mine, aim, cool, hurt, fly, homeX, homeY, homeZ,
      active, deaths, score;
  int inv[ITEMS];
  U belt[8];
  char note[44];
  int ttl;
} Player;
typedef struct {
  V pos;
  float a;
  int kind, hp, wait;
} Mob;
enum { AIR_TICKS=360, REEL_TICKS=45 };
typedef struct {
  int cell, timer, fish, airUsed;
} Angler;
enum { UNHURT, FALL, DROWN, HUNGER, WISP, GUARDIAN_HIT, BURN, TRAP };
typedef struct {
  D hitTick,hurtTick;
  U target,cause,pain,lost;
} Impact;
typedef struct { U press,grace,held; } JumpWindow;
// A Sunbrace is fitted to one explorer. Its short action and recovery
// are authoritative on the same 30 Hz clock as an incoming wisp.
enum { BRACE_OPEN=15, BRACE_GOLD=6, BRACE_WAIT=42, BRACE_SPARK=18, SUN_GOAL=6 };
typedef struct {
  uint16_t catches,perfect;
  U worn,window,cool,flash;
  U target,grade;
  uint16_t reserved;
} Sunbrace;
// A fall site is separate from the hand-placed waypoint and the crew pin.
// The cause also marks whether a site exists, including at X0 Z0.
typedef struct { U x,y,z,cause; } FallSite;
enum { FAIR_SKIES=1, LONG_DAYS=2, SUPPLIES=4, TOUGH_NIGHTS=8, WORLD_RULES=15 };
typedef struct {
  U layout, rules; // 0 is an unmodified compact island.
  U corner, visits; // extra bit for a one-based 256 x 256 waypoint
  U trials[SHORES], lights;
  U drums[SHORES], restored;
  U sailing[N], boosts[N], wake[N], moored[N], gate[N];
  D best[N], time[N];
} Voyage;
// Equipment belongs to the player, independent of the shared geography.
// A spark travels on the same 30 Hz clock as the rest of the world.
enum { PLAIN, GALE_BELL, STAR_ROD, TIDE_WARD, FOCUS_COUNT };
enum { WARD_TICKS=210, SPARK_TICKS=18, SPARK_RANGE=12 };
typedef struct {
  U known,equipped,guard,flight;
  U target,flash,ripple,burst;
  V spark,tail;
} Charm;
typedef struct {
  Charm charm[N];
} Journey;
// The last ordinary wisp becomes the guardian only during a court
// challenge. The party shares victories. Relic choices belong to a seat.
enum { GUARDIAN=M-1, ROAMING=1, WINDUP, RELEASING, WEAK, HUNT_LIMIT=30*120, BRIAR_WAIT=30*45 };
typedef struct {
  U off,leap,burst,saved;
  uint16_t briar;
  U bubbles,echo;
} Relics;
typedef struct {
  D best[4],cleared;
  U entered,won;
  Relics relic[N];
  U area,phase,timer,round;
  U party,capacity,vitality[N],struck,roster,points[N];
  D age;
  V origin,mark;
} Hunt;
// Only personal bests belong to the island. The photographs themselves
// live on the photographer's device and are never part of a network tick.
enum { STUDY_GRAZER, STUDY_FERN, STUDY_MERCHANT, STUDY_FARMER, STUDY_BAKER, STUDY_MOTH,
       STUDY_SUNFIN, STUDY_WISP, STUDY_KEEPER, STUDY_JAY, STUDY_BEE, STUDY_GLINT, STUDIES };
typedef struct { U best[STUDIES]; } FieldBook;
// The name is display text only. Save, archive and album paths stay numeric.
enum { ISLE_NAME=16 };
static const char nameKeys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.+!";
static bool name_ok(const char name[ISLE_NAME]) {
  bool end=false;
  for(int i=0;i<ISLE_NAME;i++) {
    char c=name[i];
    if (!c) {
      if (i && name[i-1]==' ') return false;
      end=true;
    } else if (end || (c==' ' ? (!i || name[i-1]==' ') : !strchr(nameKeys,c)))
      return false;
  }
  return end;
}
static int studied(const FieldBook *b) {
  int n=0;
  for(int i=0;i<STUDIES;i++) n+=b->best[i]!=0;
  return n;
}
// Each seat has a run, including while its owner is away. Structures,
// records, dock guides and travel rewards belong to the whole island.
typedef struct {
  D time;
  U isle,marks,finished,strikes;
  U dial[3],slide;
  U wait,flash,heat,breath;
  U flying,reward,record,returning;
} CloudRun;
_Static_assert(sizeof(CloudRun)==20,"fixed course save format");
typedef struct {
  U site[SHORES],won;
  D best[SHORES];
  Mob guide[SHORES];
  CloudRun run[N];
  U gust[N],spent[N];
} Harbors;
// The old basket total still includes every fish. Non-sunfin counts
// distinguish the new species, so a legacy catch needs no conversion.
enum { SUNFIN, LEAFSKIP, GLASSRAY, MOON_EEL, LOCAL_FISH,
       FISH_KINDS=LOCAL_FISH+THEMES, TANK_LIMIT=16,
       TANK_SHIFT=22, TANK_CELL=(1<<TANK_SHIFT)-1 };
_Static_assert(MAX_CELLS<=TANK_CELL && FISH_KINDS<=15,"packed tank cell and species");
enum { LAND_GOLD=0x80 };
typedef struct {
  U other[FISH_KINDS-1],line;
  // The last measured catch belongs to the player. Displaying a fish,
  // trading tanks and cooking never rewrite this record.
  U recent,length;
} Creel;
typedef struct {
  uint16_t landed[FISH_KINDS],gold;
  U best[FISH_KINDS];
  Creel bag[N];
  D tank[TANK_LIMIT];
} Tides;
_Static_assert(sizeof(Tides)==144,"tide log save layout");
enum { HERD=6, COLLARS=6, TRAIL_FULL=16*128 };
enum { WILD, STAYING, LEADING, AT_HOME, SEARCHING, POINTING };
typedef struct {
  char name[ISLE_NAME];
  D home,scent,leg;
  uint16_t walked,finds;
  U order,keeper,collar,gifts;
  U retry,gait,stride,joy;
} Bond;
_Static_assert(sizeof(Bond)==40,"grazer record");
// The guide blocks are terrain. Only vehicles, delivery records and
// the existence of the protected line need extra space in a save.
// Each address stores X, Z, Y in three bytes, independent of map size.
typedef struct {
  D tie,clock;
  uint16_t phase,speed;
  U enter,exit,turn,cruise;
  U charge,look,stuck,mail;
  U bell,whistle,spin,flash;
} Cart;
typedef struct {
  D best;
  uint16_t trips;
  U medals,dispatches;
} RailLog;
enum { NO_RAIL, CUSTOM_RAIL, LANTERN_LINE };
typedef struct {
  D kind;
  Cart cart[N];
  RailLog log[N];
} Railway;
_Static_assert(sizeof(Cart)==24 && sizeof(RailLog)==8 && sizeof(Railway)==132,"railway save layout");
// A dish is charged only when served. An interrupted recipe leaves no
// unfinished work in a save, only a record of meals actually made.
enum { BERRY_BUN, SUN_TOAST, REEF_POT, MOON_TART, DISHES };
typedef struct {
  D served;
  U best[DISHES]; // zero is untried, otherwise one plus the star count
  uint16_t left;
  U meal,stars;
} Cook;
_Static_assert(sizeof(Cook)==12,"cook save layout");
// A song belongs to its island. The floor under a music box selects
// one of four arrangements, including after a rebuild or island copy.
// One pitch (1..8) or a rest (0) per instrument and step. A byte holds
// two steps. A cleared song keeps its revision to reject a stale edit.
enum { HOME_SONG, PLANK_SONG, GLASS_SONG, BRICK_SONG, SONGS,
       SONG_STEPS=32, SONG_SPEEDS=5, SONG_KEYS=4, SONG_SWINGS=3 };
enum { CHIME_LEAD, REED_LEAD, STRING_LOW, HAND_DRUM, PARTS };
typedef struct {
  D revision;
  U pages,speed,key,swing;
  U notes[PARTS][SONG_STEPS/2];
} Song;
_Static_assert(sizeof(Song)==72,"compact music score");
static int pitch_at(const Song *a,int track,int step) {
  return (a->notes[track][step/2]>>((step&1)*4))&15;
}
static inline void set_pitch(Song *a,int track,int step,int pitch) {
  int shift=(step&1)*4;
  U *pair=&a->notes[track][step/2];
  *pair=(*pair&~(15<<shift))|(pitch<<shift);
}
static bool music_written(const Song *a) {
  for(int j=0;j<PARTS;j++)
    for(int i=0;i<SONG_STEPS/2;i++) if(a->notes[j][i]) return true;
  return false;
}
static bool song_contents(const Song *a) {
  if(a->pages>2 || a->speed>=SONG_SPEEDS || a->key>=SONG_KEYS || a->swing>=SONG_SWINGS) return false;
  if(!a->pages) return !a->speed && !a->key && !a->swing && !music_written(a);
  for(int j=0;j<PARTS;j++) for(int i=0;i<SONG_STEPS;i++)
    if(pitch_at(a,j,i)>(i>=16*a->pages ? 0 : 8)) return false;
  return music_written(a);
}
// Packed room anchors use the same width-independent X,Z,Y+1 as rail ties.
// Orders follow a traveler between rooms. A revision binds each acceptance
// to one invitation, handoff or good-bye, even with simultaneous visitors.
enum { LODGERS=4, HOME_ORDERS=3 };
typedef struct { D cot,desk,orders,revision,recipient; } Lodger;
// Each of eight bells occupies one nibble in the order of touch.
// Keep clocks and records independent of the island's physical stride.
enum { MAX_RUN_BELLS=8, RUN_RECORDS=12, RUN_RANGE=10, RUN_DURATION=30*120 };
enum { RUN_NONE, RUN_WAIT, RUN_READY, RUN_LIVE, RUN_DONE, RUN_BEST };
enum { SOFT_STEP=1, MAT_CATCH, MAT_BOUNCE, MAT_LEAP };
typedef struct {
  D origin,layout,order;
  uint16_t ticks;
  U count,seat;
} RunLap;
typedef struct { RunLap lap; U mode,show; uint16_t wait; } CourseRun;
typedef struct { D pad; U age,kind; uint16_t serial; } PadContact;
typedef struct {
  RunLap best[RUN_RECORDS];
  CourseRun run[N];
  PadContact pad[N];
  U built,write,medals,reserved;
} RunBook;

// A cell in a cove is relative to that pier. Expanding the island to
// 256 columns never changes a hatchling's saved position.
typedef struct {
  uint16_t from,to;
  U child,phase,facing,wait;
} Escort;
typedef struct {
  Escort lead[N];
  uint16_t home,den[COVES],site[COVES][YOUNG];
  U visited,reserved;
  U glide[N],rest[N];
} Families;

// Signed trail posts live on the three ordinary blocks of a Trail Post.
// A packed base position stays valid when a home island is expanded.
enum { POSTS=12, POST_COLORS=10, POST_SIGNS=12, POST_WAYS=5 };
typedef struct {
  D base,revision;
  char name[ISLE_NAME];
  U color,sign,arrow,edition;
} TrailPost;
enum { MOON_BOARDS=3*SHORES, MOON_CELLS=49 };
typedef struct {
  U cell, petals, slides, best;
  U from, before, action, author;
  D revision, when;
} MoonGame;
typedef struct { D built; MoonGame game[MOON_BOARDS]; } Hollows;
// Creatures that share the night spirits' places in the world. Breeds,
// phases and timers belong to a mob slot, trophies to a player.
enum { BURROWER=1, SPITTER, BRUTE, BREEDS, GLOBS=3 };
enum { DARK_READY=1, DARK_WILDS=2, DARK_NIGHTS=4 };
#define GLOB_FALL .006f
typedef struct { V pos,vel; U life,owner,by,spare; } Glob;
typedef struct {
  D rules;
  U breed[M],phase[M],timer[M],clang[M];
  U trophy[N][BREEDS-1];
  Glob glob[GLOBS];
} Wilds;
// The Underway and the machine at the bottom of it. Traps follow the
// world clock and need no record. Gear and victories belong to a seat.
enum { PADS=10 };
typedef struct {
  U built,opened,phase,timer;
  U round,struck,hp,full;
  U clang,flash,away,armed;
  U fall[PADS],spare[2];
  U wins[N],gear[N],sting[N];
  D rest,age,best;
  V pos,mark;
  float a;
} Under;
// The two lands chosen by hand. A zero style keeps the four seed lands
// and the whole record empty, so their saves never change.
typedef struct { U style,spare[3]; U gift[N],burn[N]; } Land;
// A raid is started by hand. The record keeps what the creatures broke,
// so a save, a dropped link or a full battery never costs a build.
enum { WRECKS=64, SHOTS=8, RAMMER=BREEDS };
typedef struct { D tile; U kind,life,reach,spare; } TrapShot;
typedef struct {
  U ready,built,held,phase;
  U wave,left,fire,full;
  U side,crew,flash,stoke;
  U chew[M],dodge[M],stale[M],near[M],spawn,spare[3];
  uint16_t lull,clock;
  D site,age;
  TrapShot shot[SHOTS];
  D wreck[WRECKS];
} Raid;
typedef struct {
  D seed, tick, rng;
  int mode, seals, won, days, victoryTicks, loss;
  int vault[ITEMS];
  int deeds[6], pinX, pinZ, pinTime;
  Player p[N];
  Mob crit[M];
  int trust[2]; // Shared village projects completed, west then east.
  Angler anglers[N];
  int lagoon;
  U court[4]; // Altar heights. Zero preserves the original open shrines.
  U fitted[N];
  Impact impact[N];
  uint16_t waypoint[N]; // One plus the marked column, or zero for none.
  U outfit[N];
  JumpWindow jump[N];
  D parcel[4];
  FallSite lastFall[N];
  Voyage far;
  Journey journey;
  Hunt hunt;
  FieldBook book;
  char name[ISLE_NAME];
  Harbors cloud;
  Tides tides;
  Bond herd[HERD];
  Railway railway;
  Cook cook[N];
  D favors; // One shared recipe plan per neighbor, earned by any seat.
  D trails; // Landmarks added to an independent copy of a classic island.
  D lightworks; // New materials require a reader that understands the circuits.
  Sunbrace brace[N];
  Song songs[SONGS];
  Lodger guests[LODGERS];
  RunBook runs;
  Families reef;
  TrailPost posts[POSTS];
  Hollows hollow;
  Wilds wild;
  Land land;
  Under under;
  Raid raid;
} State;
static bool lodge_started(const State *t) {
  for(int j=0;j<LODGERS;j++) if(t->guests[j].revision) return true;
  return false;
}
static int friends_home(const State *t) {
  int n=0;
  for(int j=0;j<LODGERS;j++) n+=t->guests[j].orders>=HOME_ORDERS;
  return n;
}
static V perch(D desk) {
  return v((desk&255)+.5f,(int)(desk>>16),((desk>>8)&255)+.5f);
}
static int sunrise_count(const State *t) {
  int catches=0;
  for(int i=0;i<N;i++) catches+=t->brace[i].catches;
  return catches;
}
static bool has_songs(const State *t) {
  static const Song empty[SONGS];
  return memcmp(t->songs,empty,sizeof empty)!=0;
}
static bool has_brace(const State *t) {
  for(int i=0;i<N;i++) if(t->brace[i].worn) return true;
  return false;
}
enum { ADD_TOWNS=1, ADD_ROOSTS=2, ADD_LAGOON=4, ADD_GROVE=8, ADD_COURTS=16,
       ALL_TRAILS=31 };
static State s;
static bool nourished(int id,int dish) {
  return s.cook[id].meal==dish+1 && s.cook[id].left;
}
static int dishes_served(const State *t) {
  int count=0;
  for(int d=0;d<DISHES;d++) for(int i=0;i<N;i++) if (t->cook[i].best[d]) { count++; break; }
  return count;
}
static bool riding(int id) { return s.railway.cart[id].tie!=0; }
static void stow_cart(int id) { s.railway.cart[id]=(Cart){0}; }
static bool harbors(void) { return s.cloud.site[0]!=0; }
static inline bool aloft(int id) { return s.cloud.run[id].isle!=0; }
static bool guardian_id(int j) { return s.hunt.area && j==GUARDIAN; }
static bool challenging(int id) { return s.hunt.area && (s.hunt.party&(1<<id)); }
static bool relic_on(int id,int i) {
  return (s.hunt.won & ~s.hunt.relic[id].off & (1<<i))!=0;
}
static int side_of(const State *t) { return t->far.layout ? WIDE_SIDE : HOME_SIDE; }
static int volume_of(const State *t) { int w=side_of(t); return w*w*H; }
static int pin_column(const State *t,int i) {
  return (t->far.corner & (1<<i)) ? WIDE_SIDE*WIDE_SIDE : t->waypoint[i];
}
static void set_pin(State *t,int i,int mark) {
  t->waypoint[i]=(uint16_t)mark;
  t->far.corner=(t->far.corner & ~(1<<i)) | ((mark==WIDE_SIDE*WIDE_SIDE)<<i);
}
enum { TRADER=3, FARMER, BAKER, MOTH };
// Keep simulation, crops, network deltas and animation on the 30 Hz
// clock. Only the sun, the weather and daily schedules slow down.
static D day_scale(void) { return s.far.rules&LONG_DAYS ? 2 : 1; }
static D solar_tick(void) { return s.tick/day_scale(); }
static D rain_start(void) { return 3000+hash(s.seed+solar_tick()/DAY)%1800; }
static bool mist(void) {
  if (s.far.rules&FAIR_SKIES) return false;
  D t=solar_tick()%DAY;
  return t<800 || t>DAY-450 || t-rain_start()-1050<480;
}
static bool storm(void) { return !(s.far.rules&FAIR_SKIES) && solar_tick()%DAY-rain_start()-300<450; }
static bool showers(void) {
  if (s.far.rules&FAIR_SKIES) return false;
  D start=rain_start();
  return solar_tick()%DAY-start<1050;
}
static bool outdoors(int k) {
  for (k+=W*W;k<SZ;k+=W*W)
    if (solid(world[k])) return false;
  return true;
}
// The same answer for the picture. The height map knows where the column
// ends, so open air takes one look instead of a climb to the top.
static bool open_sky(int x,int y,int z) {
  int column=x+z*W,top=skyline[column];
  for(y++;y<top;y++) if(solid(world[column+y*W*W])) return false;
  return true;
}
static int me;
static bool down(int id) { return s.p[id].hp<=0 && s.impact[id].cause; }
static Player *self(void) { return &s.p[me]; }
static int px[] = {22, 101, 97, 26}, pz[] = {16, 27, 107, 96};
static D advance_random(D *state) {
  *state = *state * 1664525 + 1013904223;
  return *state;
}
static D rnd(void) { return advance_random(&s.rng); }
static int top(int x, int z) {
  int y = H - 1;
  while (y > 0 && !solid(at(x, y, z)))
    y--;
  return y + 1;
}
static int ground[WIDE_SIDE*WIDE_SIDE];
// All home landmarks use the compact stride, including a proposed
// addition previewed while a completely different island is loaded.
// Generation rebuilds the lighting and page tables once, at the end.
enum { HOME_AREA=HOME_SIDE*HOME_SIDE, HOME_CELLS=HOME_AREA*H };
typedef struct {
  U *blocks;
  int *height;
  U *claimed; // Keep new saplings off the finished landmarks.
  State *state;
  U *touch; // Optional owner of each proposed change in a copy.
  U owner;
} HomeSite;
static int home_cell(int x,int y,int z) {
  return x+z*HOME_SIDE+y*HOME_AREA;
}
static void home_put(HomeSite *site,int x,int y,int z,int block) {
  if ((unsigned)x>=HOME_SIDE || (unsigned)z>=HOME_SIDE || (unsigned)y>=H) return;
  int k=home_cell(x,y,z);
  site->blocks[k]=block;
  if (site->touch) site->touch[k]|=site->owner;
  if (block && site->claimed) site->claimed[x+z*HOME_SIDE]=1;
}
static int home_top(const HomeSite *site,int x,int z) {
  int y=H-1;
  while(y>0 && !solid(site->blocks[home_cell(x,y,z)])) y--;
  return y+1;
}
static void settle(HomeSite *site,int x, int z, int a) {
  int h = site->height[x + z * HOME_SIDE];
  for (int i = x - 3; i <= x + 3; i++)
    for (int j = z - 3; j <= z + 3; j++) {
      int r = abs(i - x) + abs(j - z);
      for (int y = 1; y < H; y++)
        home_put(site,i, y, j,
            y < h - 1    ? ROCK
            : y == h - 1 ? (r <= 3 ? TILES : GRASS)
                         : 0);
      if (abs(i - x) == 2 && abs(j - z) == 2) {
        for (int y = 0; y < 3; y++)
          home_put(site,i, h + y, j, BLOCK);
        home_put(site,i, h + 3, j, LAMP);
      }
    }
  home_put(site,x, h, z, a);
}
static void shrines(HomeSite *site) {
  for (int i=0;i<4;i++) {
    int c=px[i]+pz[i]*HOME_SIDE;
    site->height[c]=max(17,site->height[c]);
    settle(site,px[i],pz[i],RELIC);
  }
  settle(site,64,64,HEART);
}
static V spawn_position(Player *p);
static void spawn(Player *p) {
  stow_cart(p-s.p);
  p->pos=spawn_position(p);
  p->vy = 0;
  p->hp = p->food = 10;
  p->ground = 0;
  p->hurt = 45;
  p->cool=0;
  s.impact[p-s.p]=(Impact){0};
  s.jump[p-s.p]=(JumpWindow){0};
  Charm *f=&s.journey.charm[p-s.p];
  f->flight=f->flash=f->ripple=f->burst=f->target=0;
  p->pitch = -.15f;
  p->yaw = 0;
  p->mine = 0;
}
static void first(Player *p) {
  memset(p, 0, sizeof *p);
  p->homeX = 64;
  p->homeY = ground[idx(64, 0, 64)];
  p->homeZ = 66;
  spawn(p);
  memcpy(p->belt, (U[]){BOARD, DIRT, ROCK, LOG, LAMP, BUSH, BEAN, BLOCK}, 8);
  p->inv[BOARD] = 16;
  p->inv[BUSH] = 4;
  p->inv[LAMP] = 3;
  p->inv[BEAN] = 2;
  if (s.mode == 2) {
    for (int i = 1; i < ITEMS; i++)
      p->inv[i] = 99;
    p->fly = 1;
    s.fitted[p-s.p]=3;
  }
}
#include "villages.h"
#include "glowdeep.h"
#include "lagoon.h"
#include "grove.h"
#include "trails.h"
#include "courts.h"
#include "parcels.h"
#include "landforms.h"
#include "sunhalls.h"
#include "newlands.h"
#include "underway.h"
#include "raidbase.h"
// The copy screen can reconstruct the untouched rock without replacing
// a running world, changing the active stride or advancing its RNG.
// The caller supplies a zero-filled home-sized volume.
static void geology(U *blocks,int *levels,D seed,int style,D *seq) {
  enum { side=HOME_SIDE };
  for (int z = 0; z < side; z++)
    for (int x = 0; x < side; x++) {
      int d = min(min(x, z), min(side - 1 - x, side - 1 - z));
      float a = field(x, z, 18, seed), b = field(x, z, 7, seed + 52);
      int h=elevation(style,x,z,d,a,b);
      if (abs(x - 64) < 11 && abs(z - 64) < 11)
        h = 18 + max(0, max(abs(x - 64), abs(z - 64)) - 6) * (h - 18) / 5;
      if (abs(x - 64) <= 4 && abs(z - 64) <= 4)
        h = 18;
      if (levels) levels[x+z*side]=h;
      int surface = style>=EMBERFALL ? land_surface(style,x,z,h,seed)
                    : h >= 23            ? SNOW
                    : h <= 15          ? SAND
                    : x > 82 && z > 72 ? ROSE
                                       : GRASS;
      for (int y = 0; y < max(h, SEA_LINE); y++) {
        D r = noise(x, z, seed + y * 1117);
        int m = !y                       ? ROOT
                : y >= h                 ? SEA
                : y == h - 1             ? surface
                : y >= h - 3             ? DIRT
                : r % 55 == 0 && y <= 12 ? STAR
                : style==EMBERFALL && y>=5 && r%37==1 ? EMBERSTONE
                : r % 23 == 0            ? COPPER
                : y < 5                  ? CHAR
                                         : ROCK;
        blocks[x+z*side+y*side*side]=m;
      }
    }
  // Elliptic tunnels and open shafts.
  for (int i = 0; i < 30; i++) {
    float x = 5 + advance_random(seq) % 118, z = 5 + advance_random(seq) % 118,
          y = i % 3 ? 5 + advance_random(seq) % 7 : 19, dir = advance_random(seq) % 63 * .1f;
    for (int j = 0; j < 49; j++) {
      for (int a = -2; a <= 2; a++)
        for (int b = -2; b <= 2; b++)
          for (int c = -2; c <= 2; c++) {
            int u = (int)x + a, t = (int)y + b, w = (int)z + c;
            if (a * a + b * b + c * c <= 6 && t > 1 && (unsigned)u<side && (unsigned)t<H && (unsigned)w<side &&
                (abs(u - 64) > 10 || abs(w - 64) > 10) && blocks[u+w*side+t*side*side]!=SEA)
              blocks[u+w*side+t*side*side]=AIR;
          }
      dir += (int)(advance_random(seq) % 13) * .036f - .216f;
      x += cosf(dir);
      z += sinf(dir);
      y = limit(y + (int)(advance_random(seq) % 9) * .1f - .49f, 4, 23);
    }
  }
  // Molten rock has settled into the deepest tunnels under Emberfall.
  if (style==EMBERFALL) for (int y=2;y<4;y++) for (int c=0;c<side*side;c++)
    if (blocks[c+y*side*side]==AIR) blocks[c+y*side*side]=MAGMA;
}
static void settle_wildlife(void);
static void new_line(void);
// World Select's choice. Practice courses and fixtures always pass zero.
static int newLand;
static void raise_world(D seed,int mode,bool line,int land) {
  W=HOME_SIDE;
  memset(&s, 0, sizeof s);
  memset(world, 0, SZ);
  memset(skyline, 0, sizeof skyline);
  s.mode = mode;
  s.rng = s.seed = seed;
  s.tick = 1100;
  s.land.style=land;
  int style=land ? land : landform(seed);
  geology(world,ground,seed,style,&s.rng);
  U sapling[HOME_SIDE*HOME_SIDE]={0};
  for (int z = 3; z < W - 3; z++)
    for (int x = 3; x < W - 3; x++) {
      int h = ground[x + z * W], m = at(x, h - 1, z);
      if ((abs(x - 64) < 6 && abs(z - 64) < 8) ||
          (m != GRASS && m != SNOW && m != ROSE))
        continue;
      D hsh = noise(x, z, seed + 19);
      // Keep low, easily harvested starter cedars on the camp terrace.
      bool camp=max(abs(x-64),abs(z-64))<=10;
      int spacing=camp ? 39 : style==WOOD ? 25 : style==PINES ? 32 : style==EMBERFALL ? 47 : style==MIREFEN ? 21 : 39;
      if (hsh % spacing == 0) {
        if (camp) cedar(VALE,x,h,z,m,0);
        else sapling[x+z*W]=m;
      } else if (hsh % 46 == 0)
        put(x, h, z, BUSH);
      else if (style==MIREFEN && !camp) marsh_plant(x,h,z,hsh);
    }
  // During this pass skyline records only columns used by landmarks.
  // The completed terrain gets its full height map below.
  memset(skyline,0,sizeof skyline);
  HomeSite site={.blocks=world,.height=ground,.claimed=skyline,.state=&s};
  shrines(&site);
  villages(&site,true);
  lagoon(&site);
  grove(&site);
  seal_roads(&site);
  if (land) raise_landmark(&site,land);
  for (int i=0;i<4;i++) build_court(&site,i,false);
  for (int i=0;i<4;i++) waystation(&site,i);
  carve_roosts(&site,true);
  // Grow the canopy only if the whole crown fits. Cutting a road
  // through a finished forest would leave unsupported leaves in the air.
  for(int c=0;c<W*W;c++) if (sapling[c]) {
    for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++)
      if (skyline[c+a+b*W]) sapling[c]=0;
  }
  for(int c=0;c<W*W;c++) if (sapling[c]) {
    int x=c%W,z=c/W;
    cedar(style,x,ground[c],z,sapling[c],noise(x,z,seed+19));
  }
  if(line) {
    new_line();install_halls(&s,world);
#ifdef LW_BEFORE_UNDERWAY // Suites that save islands from earlier releases.
    if(!(LW_BEFORE_UNDERWAY))
#endif
    install_underway(&s,world);
#if defined(LW_BEFORE_UNDERWAY) && !defined(LW_BEFORE_RAIDS)
#define LW_BEFORE_RAIDS (LW_BEFORE_UNDERWAY)
#endif
#ifdef LW_BEFORE_RAIDS
    if(!(LW_BEFORE_RAIDS))
#endif
    s.raid.ready=1;
  }
  refresh_sky();
  for (int j = 0; j < N; j++)
    first(&s.p[j]);
  s.p[0].active = 1;
  for (int i = 0; i < M; i++) {
    Mob *m = &s.crit[i];
    int x = 4 + rnd() % 119, z = 4 + rnd() % 119;
    if (i < 3) {
      x = 56 + i * 7;
      z = 55 + i;
    }
    m->pos = v(x + .5f, top(x, z), z + .5f);
    m->kind = i < 11 ? 1 : 2;
    if (i>=6 && i<=9) {
      m->kind=i%2 ? BAKER : FARMER;
      m->pos=v(lane_x(i)+.5f,18,62.5f);
    }
    if (i==WEST_MOTH || i==EAST_MOTH) {
      m->kind=MOTH;
      m->pos=v(roost_x(i)+.5f,FLOOR_Y+.25f,FORK_Z+.5f);
    }
    if (i==10) {
      m->kind=TRADER;
      m->pos=v(64.5f,18,61.5f);
    }
    m->hp = 3;
    m->a = rnd() % 63 * .1f;
    if (m->kind==TRADER) m->a=PI;
    if (i==FERN) {
      m->pos=v(GROVE_X+.5f,GROVE_Y,TRAIL_HEAD+.5f);
      m->hp=WAITING_FERN;
      m->a=PI;
    }
  }
  settle_wildlife();
}
// Practice courses, menu scenes and legacy fixtures use the same
// geography without adding the protected route or upgrading the save.
static void generate_world(D seed,int mode,bool line) { raise_world(seed,mode,line,line ? newLand : 0); }
static void generate(D seed,int mode) { raise_world(seed,mode,false,0); }
typedef struct {
  int k, prev, side;
  float t;
} Hit;
// All rays in a screen row share an origin and vertical component.
typedef struct {
  int x,y,z,k,sy;
  float b,w;
  bool wet;
} RayRow;
static inline RayRow ray_row(V o,float dy) {
  int x=fl(o.x), y=fl(o.y), z=fl(o.z), sy=dy<0 ? -1 : 1;
  int k=idx(x,y,z);
  float b=1/(fabsf(dy)+1e-8f);
  return (RayRow){x,y,z,k,sy,b,(sy<0 ? o.y-y : y+1-o.y)*b,
                  inside(x,y,z) && world[k]==SEA};
}
// Common surfaces take one lookup. Defer cutout geometry to the few rays
// crossing a glass pane, open door, ladder or plant.
enum { CUTOUT=1, FULLBRIGHT=2, LIGHT_SOURCE=4 };
static const U optics[MATERIALS]={
  [SUN_N]=FULLBRIGHT|LIGHT_SOURCE,[SUN_E]=FULLBRIGHT|LIGHT_SOURCE,
  [SUN_S]=FULLBRIGHT|LIGHT_SOURCE,[SUN_W]=FULLBRIGHT|LIGHT_SOURCE,
  [BEND_N]=FULLBRIGHT,[BEND_E]=FULLBRIGHT,[BEND_S]=FULLBRIGHT,[BEND_W]=FULLBRIGHT,
  [RUN_CLOCK]=FULLBRIGHT,[RUN_BELL]=FULLBRIGHT,[SPRING_MAT]=FULLBRIGHT,
  [LIGHT_CACHE]=FULLBRIGHT|LIGHT_SOURCE,[EMPTY_CACHE]=FULLBRIGHT,
  [SENSOR]=FULLBRIGHT,[SENSOR_ON]=FULLBRIGHT|LIGHT_SOURCE,[SENSOR_WAIT]=FULLBRIGHT,
  [MOON_PATH]=FULLBRIGHT,[MOON_STOP]=FULLBRIGHT,
  [MOON_LAMP]=FULLBRIGHT|LIGHT_SOURCE,[MOON_STAR]=FULLBRIGHT,[MOON_FLOWER]=FULLBRIGHT,
  [GLASS]=CUTOUT,[STEPS]=CUTOUT,[SPROUT]=CUTOUT,[BLOOM]=CUTOUT,
  [OPEN_DOOR]=CUTOUT,[OPEN_TOP]=CUTOUT,
  [LENS]=FULLBRIGHT|LIGHT_SOURCE,[GLEAM]=FULLBRIGHT|LIGHT_SOURCE,
  [SUN_RAIL]=FULLBRIGHT,[BELL_STOP]=FULLBRIGHT|LIGHT_SOURCE,
  [SKY_PAD]=FULLBRIGHT,[MIRROR]=FULLBRIGHT,[SUN_CUP]=FULLBRIGHT|LIGHT_SOURCE,
  [LIGHTHOUSE]=FULLBRIGHT,[SUNLIT]=FULLBRIGHT|LIGHT_SOURCE,
  [RELIC]=FULLBRIGHT,[STAR]=FULLBRIGHT,[RUNE]=FULLBRIGHT,[PARCEL]=FULLBRIGHT,
  [CHORD1]=FULLBRIGHT,[CHORD2]=FULLBRIGHT,[CHORD3]=FULLBRIGHT,
  [LAMP]=FULLBRIGHT|LIGHT_SOURCE,[BEAM]=FULLBRIGHT|LIGHT_SOURCE,
  [AWAKENED]=FULLBRIGHT|LIGHT_SOURCE,[BAKING]=FULLBRIGHT|LIGHT_SOURCE,
  [BROWNING]=FULLBRIGHT|LIGHT_SOURCE,[READY]=FULLBRIGHT,
  // A lake of magma glows, but only a few chosen stones cast light.
  [MAGMA]=FULLBRIGHT,[EMBERSTONE]=FULLBRIGHT|LIGHT_SOURCE,[REEDS]=CUTOUT,
  [GLOWCAP]=FULLBRIGHT|LIGHT_SOURCE,[WICK_LIT]=FULLBRIGHT|LIGHT_SOURCE,
  [WATCHFIRE_LIT]=FULLBRIGHT|LIGHT_SOURCE,[SPIKES]=CUTOUT
};
static bool opaque_texel(int h,int side,V point) {
  int u=(int)((side==0 ? point.z : point.x)*8)&7;
  int v=(int)((side==1 ? point.z : point.y)*8)&7;
  if (h==GLASS) return !u || !v || u==7 || v==7;
  if (open_door(h)) return !u || u==7;
  int y=7-v;
  if (h==SPIKES) return side!=1 && !v;
  if (h==STEPS) return side!=1 && (u==1 || u==6 || y%3==0);
  if (side==1) return u>=2 && u<=5 && v>=2 && v<=5;
  if (u==3 || u==4) return y>=(h==SPROUT ? 4 : 1);
  return u>=1 && u<=6 && y==(h==SPROUT ? 5 : 3);
}
enum { VISUAL_RAY, USE_RAY, BODY_RAY };
static inline __attribute__((always_inline)) Hit trace_row(V o,V d,float range,int look,RayRow row,float skip) {
  int x=row.x,y=row.y,z=row.z,sy=row.sy,k=row.k,wet=row.wet;
  int sx=d.x<0 ? -1 : 1,sz=d.z<0 ? -1 : 1;
  float a=1/(fabsf(d.x)+1e-8f),c=1/(fabsf(d.z)+1e-8f);
  float u=(sx<0 ? o.x-x : x+1-o.x)*a,r=(sz<0 ? o.z-z : z+1-o.z)*c;
  float b=row.b,w=row.w,t=0;
  int last=-1,side=0;
  if (!inside(x,y,z)) return (Hit){-1,-1,0,range};
  if (skip>0) {
    // Advance each axis independently inside guaranteed empty space.
    // Repeated adds preserve the exact edge order and texture sample
    // of the full traversal, including at oblique and near-parallel rays.
    while (u<skip) { u+=a; x+=sx; }
    while (r<skip) { r+=c; z+=sz; }
    while (w<skip) { w+=b; y+=sy; }
    if (!inside(x,y,z)) return (Hit){-1,-1,0,range};
    k=idx(x,y,z);
  }
  while (t < range) {
    int h = world[k];
    if (h && !(h == SEA && (look || wet)) && (look!=BODY_RAY || solid(h))) {
      // USE stops at a targetable cell, including a clear window. Ignore
      // a ladder or an open door already occupied by the camera.
      if (!(optics[h]&CUTOUT) || ((t>0 || h==GLASS) &&
          (look || opaque_texel(h,side,add(o,mul(d,t))))))
        return (Hit){k,last,side,t};
    }
    last = k;
    if (u < w && u < r) {
      x += sx;
      if ((unsigned)x>=(unsigned)W) break;
      k += sx;
      side = 0;
      t = u;
      u += a;
    } else if (w < r) {
      y += sy;
      if ((unsigned)y>=H) break;
      k += sy * W * W;
      side = 1;
      t = w;
      w += b;
    } else {
      z += sz;
      if ((unsigned)z>=(unsigned)W) break;
      k += sz * W;
      side = 2;
      t = r;
      r += c;
    }
  }
  return (Hit){-1, -1, 0, range};
}
static inline Hit trace(V o,V d,float range,int look) {
  return trace_row(o,d,range,look,ray_row(o,d.y),0);
}
static V eyes(Player *p) { return add(p->pos, v(0, 1.57f, 0)); }
static V dir(Player *p) {
  float f = cosf(p->pitch);
  return v(sinf(p->yaw) * f, sinf(p->pitch), -cosf(p->yaw) * f);
}
static Hit aim(Player *p) { return trace(eyes(p), dir(p), 6, USE_RAY); }
static float sun_at(D tick) {
  return limit(.43f + .85f * sinf((tick % DAY) * 2 * PI / DAY), .06f, 1);
}
static float sun(void) { return sun_at(solar_tick()); }
static void msg(Player *p, const char *t) {
  snprintf(p->note, sizeof p->note, "%s", t);
  p->ttl = 72;
}
static void allmsg(const char *t) {
  for (int i = 0; i < N; i++)
    msg(&s.p[i], t);
}

#include "shoregen.h"
static bool blocked(V a);
#include "collision.h"
static bool blocked(V a) {
  if (a.x < .3f || a.x > W - .3f || a.z < .3f || a.z > W - .3f || a.y < 0 ||
      a.y > H - 1.85f)
    return true;
  return terrain_overlap(a,person);
}
#include "tides.h"
#include "herd.h"
#include "railway.h"
#include "waymarks.h"
#include "rooms.h"
#include "runcourse.h"
#include "linegen.h"
