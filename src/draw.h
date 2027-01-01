#pragma once
#include <SDL.h>
#include <stdarg.h>
#define SW 320
#define SH 240
#define GOLD 0xffcf64
#define TEAL 0x75f8da
#define WHITE 0xfff2d6
#define DIM 0x9eb7ce
#define INK 0x101930
#define PURPLE 0x292345
#define PINK 0xff8489
static D pixels[SH][SW], tex[MATERIALS][3][64];
static float depth[SH][SW];
#include "viewfinder.h"
static int third, music = 7;
static int hd = 0, farclip = 36, sense = 5, sound = 6, showfps = 0, fps;
static D mix(D a, D b, int k) {
  int l = 256 - k;
  return (((a & 0xff00ff) * l + (b & 0xff00ff) * k) & 0xff00ff00) >> 8 |
         (((a & 0xff00) * l + (b & 0xff00) * k) & 0xff0000) >> 8;
}
static D lit(D a, int k) {
  return (min(255, (a >> 16) * k >> 8) << 16) |
         (min(255, (a >> 8 & 255) * k >> 8) << 8) |
         min(255, (a & 255) * k >> 8);
}
// Switch the baked palette at world boundaries before starting the row
// worker. Maps use the same colours as their own world, including previews.
static int textureStyle=-1;
static D terrain_tint(int style,int block);
// Snow on the tips of a pine would pepper a map with single white squares.
// From above, give the whole crown one frosted green.
static D map_tint(int style,int block,int under) {
  D leaf=terrain_tint(style,LEAF);
  return block==SNOW && (under==AIR || under==LEAF || under==LOG) ? mix(leaf,WHITE,70) : terrain_tint(style,block);
}
static D terrain_tint(int style,int block) {
  if (block==SEA && style==KEYS) return 0x1cb6b1;
  if (block==GRASS && style==KEYS) return 0x78ca63;
  if (block==GRASS && style==WOOD) return 0xb79842;
  if (block==GRASS && style==PINES) return 0x489372;
  if (block==LEAF && style==WOOD) return 0xe47831;
  if (block==LEAF && style==PINES) return 0x236869;
  if (style==EMBERFALL) switch (block) {
    case GRASS: return 0x8e7448;
    case LEAF: return 0xa8402c;
    case SAND: return 0x58505f;
    case DIRT: return 0x6b4438;
    case SEA: return 0x2b6f8c;
  } else if (style==MIREFEN) switch (block) {
    case GRASS: return 0x5f8a4a;
    case LEAF: return 0x557f4a;
    case SAND: return 0x9a8a62;
    case DIRT: return 0x5a4230;
    case SEA: return 0x2f6a5e;
  }
  return tint[block];
}
#include "railtiles.h"
static void prepare_font(void);
static void prepare_shading(void);
static void prepare_crisp(void);
static void textures(void) {
  prepare_font();
  rail_textures();
  prepare_shading();
  prepare_crisp();
  textureStyle=terrain_style(&s);
  for (int i = 0; i < MATERIALS; i++)
    for (int side = 0; side < 3; side++)
      for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
          int t = y * 8 + x, r = hash(t + i * 13) % 89;
          D col = terrain_tint(textureStyle,i);
          int b = 225 + r * 2 / 3;
          switch (i) {
          case GRASS:
            if (side != 1 && y > 1 + (int)(hash(x) % 3)) {
              col = tint[DIRT];
              if (y <= 4)
                b -= 38;
            } else if (y % 3 == 1 && r > 64)
              b += 34;
            break;
          case LOG:
            if (side != 1)
              b = 178 + hash(x) % 94 + r / 3;
            else {
              col = 0xe5a068;
              if (max(abs(x - 4), abs(y - 4)) % 2)
                b -= 52;
            }
            break;
          case COPPER:
          case STAR:
            if ((x - 2) * (x - 2) + (y - 5) * (y - 5) > 2 &&
                (x - 5) * (x - 5) + (y - 2) * (y - 2) > 2)
              col = 0x5a5261;
            break;
          case BOARD:
          case BRICK:
          case BLOCK:
            if (!((y + 1) % 4) || !((x + (y / 4) * 4) % 8))
              b = 156;
            else if (!(y % 4))
              b = 316;
            break;
          case TRELLIS:
            col=(x==0 || y==7) ? 0x673731 : (x+y)%4==0 ? 0xd88e4e : 0xaa623e;
            if (x==(y/2+2)%8 || y<2 || r<13) col=r<50 ? 0x21674b : 0x60ad49;
            if ((y==1 && (x==1 || x==6)) || (y==4 && x==3)) col=0xffbe8b;
            break;
          case ASH:
            col=r<20 ? 0x544b58 : r<70 ? 0x6d6270 : 0x887d88;
            if (side!=1 && y%3==2) col=0x4b4350;
            if (r==33) col=0xe8793a;
            break;
          case MAGMA: {
            // Dark crust plates with bright seams between them.
            int seam=(x*3+y*5+(x^y))%7;
            col=seam<2 ? 0xffd75a : seam<4 ? 0xff8a26 : r<40 ? 0xb93a1c : 0xe05a1e;
            b=256;
            break;
          }
          case FUMAROLE: {
            int u=min(x,7-x),v=min(y,7-y);
            col=side!=1 ? (r<40 ? 0x4b3c46 : 0x66535c) : min(u,v)==0 ? 0x77646a : min(u,v)==1 ? 0xb9763f : 0x1d1420;
            if (side==1 && u+v==6) col=0xffa04a;
            break;
          }
          case EMBERSTONE: {
            int vein=(x+2*y)%5;
            col=vein==0 ? 0xfff0a8 : vein==1 ? 0xff9a30 : r<45 ? 0x4d3a44 : 0x6a4c4c;
            b=256;
            break;
          }
          case PEAT:
            col=r<30 ? 0x33281f : r<72 ? 0x4b3a2c : 0x665039;
            if (side==1 && (x*5+y*3)%11==0) col=0x6f8a46;
            if (side!=1 && y<2) col=r<44 ? 0x56703c : 0x42552f;
            break;
          case REEDS:
            col=y<2 && x%3==1 ? 0x8a5a34 : x%2 ? 0x6f8f46 : 0xb2bd68;
            break;
          case GLOWCAP: {
            int u=min(x,7-x),v=min(y,7-y);
            col=side==1 ? (u+v>=5 ? 0xe4fff0 : (x*3+y)%5==0 ? 0xcffff0 : 0x59c9a4) :
                y<4 ? ((x+y)%4==0 ? 0xd6fff0 : 0x58c7a2) : y==4 ? 0x2c6e62 : u>=2 ? 0xe2e0b6 : 0x8fae8a;
            b=256;
            break;
          }
          case WATCHFIRE: case WATCHFIRE_LIT: {
            int u=min(x,7-x),v=min(y,7-y);
            bool on=i==WATCHFIRE_LIT;
            if(side==1) col=u+v<2 ? 0x4b4656 : !u || !v ? 0x777084 : on ? (u+v>=5 ? 0xffe08a : r<50 ? 0xc63d1c : 0xf07a2a) : r<60 ? 0x2a242c : 0x3b333c;
            else col=y==0 || y==7 ? 0x4b4656 : y==4 ? 0xa9763f : ((x+(y/2)*3)%5==0) ? 0x4f4959 : r<40 ? 0x6b6577 : 0x7d778a;
            b=on && side==1 ? 256 : 226+r/2;
            break;
          }
          case SPIKES: col=side==1 ? 0x8b96a8 : x%3==1 ? 0x8b6a44 : 0x59442f; break;
          case DART_N: case DART_E: case DART_S: case DART_W: case CRUSHER: {
            int u=min(x,7-x),v=min(y,7-y);
            col=!u || !v ? (u+v<2 ? 0xb9813f : 0x3f3a4c) : u==1 || v==1 ? 0x6a6579 : i==CRUSHER ? ((x+y)%4<2 ? 0xc47a34 : 0x3a3544) : r<44 ? 0x57526a : 0x77718a;
            b=226+r/2;
            break;
          }
          case WICK: case WICK_LIT: {
            int u=min(x,7-x),v=min(y,7-y);
            bool on=i==WICK_LIT;
            D flame=textureStyle==MIREFEN ? 0x6df0bc : 0xff9a35;
            col=!u || !v ? (u+v<2 ? 0xc99a52 : 0x3a4257) : u==1 || v==1 ? 0x566079 :
                on ? (u+v>=5 ? 0xfff6cc : flame) : u+v>=5 ? 0x232a3a : 0x2f3850;
            if (on) b=256;
            break;
          }
          case MOUND:
            col=r<30 ? 0x895032 : r<75 ? 0xae7041 : 0xd29350;
            if ((x+2*y)%7==0) col=0x60392e;
            break;
          case CANE: case BUD: case RIPE:
            col=r<22 ? 0x164c45 : r<61 ? 0x357442 : 0x76ab4b;
            if (x==(y+2)%7 || x==6-y/2) col=0x663828;
            if (i!=CANE && ((x+1)%4<=1 && (y+x/4*2)%4<=1))
              col=i==BUD ? 0xffdfa9 : y%2 ? 0xbf2454 : 0xff665a;
            break;
          case LEAF:
          case BUSH:
            col = r < 17 ? 0x224650 : r < 54 ? 0x307350 : 0x75a744;
            if (i==LEAF && textureStyle==WOOD)
              col=r<17 ? 0x913d3a : r<54 ? 0xd86324 : 0xfda532;
            if (i==LEAF && textureStyle==PINES)
              col=r<17 ? 0x183751 : r<54 ? 0x216267 : 0x49927c;
            if (i==LEAF && textureStyle==KEYS)
              col=r<17 ? 0x176044 : r<54 ? 0x429a4e : 0x91ca41;
            if (i==LEAF && textureStyle==EMBERFALL)
              col=r<24 ? 0x4a2a30 : r<60 ? 0x9c3a2a : 0xe2702e;
            if (i==LEAF && textureStyle==MIREFEN)
              col=(x&1) && r<50 ? 0x2b4a38 : r<58 ? 0x517a46 : 0x93ab5c;
            if (i == BUSH && r % 4 == 0)
              col = 0xff5053;
            break;
          case SEA:
          case ICE:
            if (r > 80 || ((x + y * 3) % 9 == 0 && y % 2))
              b = 320;
            break;
          case QUAY: {
            int u=min(x,7-x),v=min(y,7-y);
            col=!u || !v ? 0x263948 : u+v==2 ? 0xceb27b : side==1 ? 0x60869b : 0x577992;
            if (y==6 && x>1 && x<6) col=0x8eb6ba;
            break;
          }
          case MIRROR: case SKY_PAD: case SUN_CUP: {
            int u=min(x,7-x),v=min(y,7-y);
            col=!u || !v ? 0x223453 : u+v<4 ? 0x3b4870 :
                u+v>=6 ? WHITE : tint[i];
            if (i==MIRROR && u && v) col=x+y==7 ? 0xe5ffff : x+y<7 ? 0x5cd6f9 : 0x2c7ec6;
            if (!u && !v) col=GOLD;
            if (i==SUN_CUP && v==1 && u>1) col=0xff9b43;
            break;
          }
          case RAIL: case SUN_RAIL: case BELL_STOP:
            if(side==1) col=railTops[i-RAIL][5][t];
            else if(!y) col=x==1 || x==6 ? WHITE : 0x413644;
            else if(y==1 || y==5) col=0xc5844a;
            else if(!x || x==7) col=0x50323a;
            else if(y==6 || y==7) col=(x==1 || x==6) && y==6 ? 0xb8afb2 : 0x332b41;
            else if(i==RAIL) col=y==3 ? 0x704031 : 0x955437;
            else if(i==BELL_STOP) col=x==3 || x==4 ? GOLD : 0xcc502e;
            else col=(y==3 && x%3) ? 0x65ffe9 : 0x1c647a;
            break;
          case VENT:
            col=x%3==0 || !x || x==7 || !y || y==7 ? 0x713242 : y%3 ? 0x251b33 : 0xe46240;
            break;
          case VEIN:
            col=(x+y*3)%7<2 || abs(x-y)==1 ? 0xdbf8f5 : r<34 ? 0x69b9bf : 0x438198;
            if (x==4 && y==3) col=WHITE;
            break;
          case LIGHTHOUSE: case SUNLIT: case LENS: case SOCKET: case PRISM: case GLEAM: {
            int u=min(x,7-x),v=min(y,7-y);
            bool on=i==GLEAM || i==SUNLIT || i==LENS;
            D rim=i==PRISM ? 0xc796fe : i==SOCKET ? 0x629591 : tint[i];
            col=!u || !v ? (u+v<2 ? GOLD : 0x29334f) : 0x232b44;
            if (i==LIGHTHOUSE || i==SUNLIT) {
              if (u>=2 && (y<4 || y==6)) col=rim;
              if (v==2 && (u==1 || y==2)) col=on ? WHITE : GOLD;
              if (v==3) col=u==3 ? WHITE : rim;
            } else if (u+v>=4) {
              col=u+v==4 ? rim : on ? WHITE : i==PRISM ? 0x662e99 : INK;
            }
            if (i==LENS && u+v==3) col=0xff8628;
            break;
          }
          case PARCEL: {
            int u=min(x,7-x),v=min(y,7-y);
            col=!u || !v ? 0x643733 : u==3 && v==3 ? GOLD :
                u==1 || v==2 ? 0xf29542 : 0x23637a;
            if (x==3 && y==3) col=WHITE;
            break;
          }
          case RUNE: case CHORD1: case CHORD2: case CHORD3: case AWAKENED: {
            int u=min(x,7-x),v=min(y,7-y);
            bool pip=i==CHORD1 ? u==3 && v==3 :
              i==CHORD2 ? (x==1 || x==2 || x==5 || x==6) && v==3 :
              i==CHORD3 ? (x==1 || x==2 || x==5 || x==6) && (y==4 || y==5) :
              u+v>=5 || (u==3 && v==1) || (v==3 && u==1);
            if (i==CHORD3 && u==3 && (y==1 || y==2)) pip=true;
            col=pip ? WHITE : !u || !v ? (u+v<=1 ? GOLD : tint[i]) :
                (i==RUNE || i==AWAKENED) ? mix(INK,tint[i],118) : INK;
            break;
          }
          case MOON_WALL:
          case MOON_RIM: {
            int u=min(x,7-x),v=min(y,7-y);
            if(i==MOON_RIM) {
              col=u==0 ? 0x372842 : u==1 ? 0xd07d5a : 0x914363;
              if(u>=2 && u+v==4) col=0xf7b965;
              if(v==0 && u==1) col=0xffcb86;
            } else {
              col=((x+4*(y/4))%8==0 || y%4==0) ? 0x231d39 :
                  y%4==1 ? 0x725382 : r<20 ? 0x59345e : 0x503765;
            }
            break;
          }
          case MOON_LAMP: {
            int u=min(x,7-x),v=min(y,7-y);
            col=u+v>=5 ? 0xfffee5 : u+v>=3 ? 0x65edce :
                u+v==2 ? 0x26828a : u+v==1 ? 0xf49a55 : 0x393047;
            break;
          }
          case MOON_STAR: case MOON_FLOWER: case MOON_STOP: case MOON_PATH: {
            int u=min(x,7-x),v=min(y,7-y);
            col=(!u || !v) ? 0x162741 : (x+y)%5==0 ? 0x245375 : 0x245e76;
            if(u+v==0) col=0x769bb1;
            if(i==MOON_STOP) {
              col=!u || !v ? 0x171228 : min(u,v)==1 ? 0x805986 : 0x472f57;
              if(u+v==2) col=0xc68385;
            } else if(i==MOON_STAR) {
              if(max(u,v)==3 || u+v>4) col=u+v>4 ? 0xfffac7 : GOLD;
              else if(u+v==2) col=0xee8c33;
            } else if(i==MOON_FLOWER) {
              if(u+v==4 || u+v==5) col=0xff96bf;
              if(u+v==6) col=WHITE;
            }
            b=240+r/3;
            break;
          }
          case TIDAL_PLANK: {
            // Dyed cedar on top. A copper lip with a double wave below
            // makes a raised platform easy to pick out at eye level.
            int u=min(x,7-x),v=min(y,7-y);
            if(side==1) {
              col=!v ? (y ? 0x193349 : 0x689a9b) :
                  v==3 ? (y==3 ? 0x25445b : 0x548896) : 0x397080;
              if(!u && v==1) col=x==0 ? 0xb68554 : 0x315364;
              else if(u==1 && v==1) col=0x345c71;
            } else {
              col=y==0 ? 0x6fb2ad : y==1 ? 0x244453 : y==6 ? 0xd67140 :
                  y==7 ? 0x362537 : 0x235475;
              if(v>=2 && y==min(5,2+u)) col=u==3 ? 0xfbbb55 : 0x5bafba;
              else if(v>=2 && !u) col=0x1c374e;
            }
            b=222+r/2;
            break;
          }
          case RUN_CLOCK: case RUN_BELL: case SPRING_MAT: {
            int u=min(x,7-x),v=min(y,7-y);
            D rim=i==RUN_CLOCK ? 0x128e98 : i==RUN_BELL ? 0xbd5326 : 0xd33847;
            D shine=i==RUN_CLOCK ? 0x87f3d9 : i==RUN_BELL ? 0xf7bd51 : 0xff9666;
            col=0x16283c;
            if(side==1) {
              if(!u || !v) col=!u && !v ? 0x29162c : (u+v==3 ? shine : rim);
              else if(i==SPRING_MAT) {
                col=v==1 && u==1 ? 0x623a56 : 0xb83848;
                if(y+u==5 || y+u==8) col=y+u==5 ? WHITE : 0xffce55;
              } else if(i==RUN_BELL) {
                if((y==1 && u==3) || (y>=2 && y<=4 && u>=2) || y==5) col=x<4 ? 0xffeb93 : 0xf7a041;
                if(y==6 && u==3) col=rim;
              } else {
                if(u==1 || v==1) col=u+v==2 ? 0x08586d : rim;
                if(x==3 && y>=1 && y<=4) col=WHITE;
                if(y==4 && x>=4 && x<=5) col=0xff7541;
              }
            } else if(!v) col=y ? 0x142239 : shine;
            else if(y==1 || y==6) col=rim;
            else if(!u) col=v==2 ? 0xc48a55 : 0x563542;
            else if(i==SPRING_MAT) {
              if(u+v==5) col=shine;
              else if(v==3 && u==1) col=rim;
            } else {
              if(u==3 || (u==2 && v==3)) col=shine;
              if(i==RUN_CLOCK && x==4 && y==4) col=0xff7140;
            }
            b=186+r/5;
            break;
          }
          case LIGHT_CACHE: case EMPTY_CACHE: {
            bool empty=i==EMPTY_CACHE;
            int u=min(x,7-x),v=min(y,7-y);
            D bronze=empty ? 0x467981 : 0xb5542d;
            D rim=empty ? 0x87a6a8 : GOLD;
            col=0x163250;
            if(side==1) {
              if(!u || !v) col=u+v==1 ? rim : bronze;
              else if(!empty && u+v>=4) col=u+v==6 ? WHITE : u+v==5 ? TEAL : GOLD;
              else col=empty ? 0x0e1b2d : INK;
            } else {
              if(!u) col=!v || y==2 ? rim : bronze;
              else if(!v) col=bronze;
              else if(y==1 || y==6) col=rim;
              else if(y==3) col=INK;
              if(u+v>=5) col=empty ? INK : u+v==6 ? WHITE : TEAL;
              else if(u+v==4) col=rim;
              else if(u==1 && v==2) col=empty ? bronze : 0xed9940;
            }
            b=240+r%31;
            break;
          }
          case SUN_N: case SUN_E: case SUN_S: case SUN_W:
          case BEND_N: case BEND_E: case BEND_S: case BEND_W:
          case SENSOR: case SENSOR_ON: case SENSOR_WAIT: {
            int u=min(x,7-x),v=min(y,7-y);
            bool start=projector(i),end=receiver(i);
            int dir=optic_face(i);
            D rim=start ? 0xbc6236 : end ? 0x8e5090 : 0x25859d;
            D edge=start ? 0xfab94c : end ? 0xffadbd : 0x69eadf;
            D glow=start ? 0xffed7d : end ? i==SENSOR_ON ? TEAL : PINK : 0x9eeaff;
            // Copper frame, two rows of studs and a faceted crystal.
            col=INK;
            if(!u || !v) col=u+v==1 ? GOLD : u+v==2 || u+v==3 ? rim : 0x522e48;
            else if(!end && (side==1 || (side==2)==(dir%2==1))) {
              // In the side textures, x increases towards +Z or +X.
              // Arrowheads keep the real world direction on either face.
              int a=side==1 ? (dir%2 ? x : y) : x;
              int across=side==1 && !(dir%2) ? u : v;
              if(!dir || dir==3) a=7-a;
              if(across==3 || (across==2 && (a==4 || a==5)) || (across==1 && a==4))
                col=a==6 ? WHITE : glow;
              else if(a==1 || a==2) col=rim;
            } else if(end) {
              col=u+v>=6 ? (i==SENSOR_ON ? WHITE : rim) :
                  u+v==5 ? glow : u+v==4 ? 0x51204a : u+v==2 ? edge : INK;
            } else if(u==3 && v==3) col=WHITE;
            else if(u+v>=4) col=u+v==5 ? glow : rim;
            else if(u==1 && v==1) col=edge;
            b=249+(r%20);
            break;
          }
          case LAMP:
          case BEAM:
          case RELIC:
            if (i==RELIC) {
              int edge=min(min(x,7-x),min(y,7-y));
              col=edge==0 ? GOLD : edge==1 ? 0x68364d : edge==2 ? 0xee8b29 : WHITE;
              if (edge<3 && (x+y==7 || x==y)) col=GOLD;
              break;
            }
            if (!x || !y || x == 7 || y == 7)
              col = 0x793d35;
            else if ((abs(x - 4) + abs(y - 4)) < 3)
              col = 0xfff7b4;
            break;
          case HEART:
          case TILES:
            if (x == 0 || y == 0)
              b = 145;
            else if (abs(4 - x) + abs(4 - y) == 3)
              col = i == HEART ? GOLD : TEAL;
            break;
          case STEPS:
            col = x == 1 || x == 6 || y % 3 == 0 ? 0xffaf43 : 0x62352e;
            break;
          case GLASS:
            if (!x || !y || x + y == 7)
              col = WHITE;
            break;
          case CLOCK_BLOCK:
            if (!x || x==7 || !y || y==7) col=0x542633;
            else if (side!=1 && y<6) {
              col=(y==1 || y==5) && (x==1 || x==6) ? GOLD : 0xffe4a2;
              if ((x==3 && y<=3) || (y==3 && x>=3 && x<=5)) col=INK;
            } else if (y==6) col=x==4 ? GOLD : INK;
            break;
          case MUSIC_ON: case MUSIC_BOX:
            if (!x || x==7 || !y || y==7) col=0x452135;
            else if (side==1) col=(x+y)%2 ? GOLD : 0x793e32;
            else if (y==1 || y==6) col=0xd19153;
            else if ((x==4 && y>1) || (y==2 && x==5) || (x==3 && y>=4))
              col=i==MUSIC_ON ? TEAL : GOLD;
            break;
          case SHELF:
            if (side==1 || x==0 || x==7 || y%4==3) col=0x643322;
            else if (y%4==0) col=0x352135;
            else col=(D[]){TEAL,0xc4413a,GOLD,0x44669e,0xe99555}[(x+y/4*2)%5];
            break;
          case OPEN_DOOR: case OPEN_TOP:
          case DOOR: case DOOR_TOP:
            if (!x || x==7 || y==7 || (i==DOOR_TOP && !y)) col=0x522039;
            else if (i==DOOR_TOP && y>=2 && y<=4 && x>=2 && x<=5)
              col=x==4 || y==3 ? 0x522039 : 0x74d9de;
            else if (i==DOOR && x==6 && y==1) col=GOLD;
            else if (x==2 || x==5) b=167;
            break;
          case CHEST:
            if (!y || y == 3 || !x || x == 7)
              col = 0x432943;
            if (y == 3 && x == 4)
              col = GOLD;
            break;
          case BED:
            if (y < 3)
              col = WHITE;
            break;
          case OVEN: case BAKING: case BROWNING: case READY:
            col= y%3==0 || (x+(y/3)*4)%8==0 ? 0x592836 : 0xb84f36;
            if (side!=1 && y>=2 && y<=6 && x>0 && x<7) {
              col=0x2e1e30;
              if (i==READY && y>2 && y<6 && x>1 && x<6)
                col=(x+y)%3 ? GOLD : 0xd4772d;
              if ((i==BAKING || i==BROWNING) && y>=4-(i==BROWNING) && x>1 && x<6)
                col=r<42 ? GOLD : 0xff6027;
            }
            break;
          case SPROUT: case BLOOM: case FRUIT:
            col=r<28 ? 0x38813f : 0x65a542;
            if (i!=SPROUT && ((x-2)*(x-2)+(y-2)*(y-2)<=1 ||
                (x-5)*(x-5)+(y-5)*(y-5)<=2)) col=r<18 ? WHITE : tint[i];
            break;
          default:
            break;
          }
          tex[i][side][t] = lit(col, b *
                                         (side == 1   ? 256
                                          : side == 0 ? 211
                                                      : 174) /
                                         256);
        }
}
static void box(int x, int y, int w, int h, D c) {
  for (int j = max(0, y); j < min(SH, y + h); j++)
    for (int i = max(0, x); i < min(SW, x + w); i++)
      pixels[j][i] = c;
}
static void dim(int amount) {
  for (int y = 0; y < SH; y++)
    for (int x = 0; x < SW; x++)
      pixels[y][x] = mix(pixels[y][x], 0x091326, amount);
}
static void panel(int x, int y, int w, int h) {
  box(x + 2, y + 3, w, h, 0x0a101e);
  box(x, y, w, h, 0x627491);
  box(x + 1, y + 1, w - 2, h - 2, INK);
  box(x + 2, y + 2, w - 4, 1, 0x253449);
}
static const char alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-+/<>:!?[]=%#*,";
static const U letters[][5] = {
    {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54},  {62, 65, 65, 65, 34},
    {127, 65, 65, 34, 28}, {127, 73, 73, 73, 65},  {127, 9, 9, 9, 1},
    {62, 65, 73, 73, 122}, {127, 8, 8, 8, 127},    {0, 65, 127, 65, 0},
    {32, 64, 64, 64, 63},  {127, 8, 20, 34, 65},   {127, 64, 64, 64, 64},
    {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},   {62, 65, 65, 65, 62},
    {127, 9, 9, 9, 6},     {62, 65, 81, 33, 94},   {127, 9, 25, 41, 70},
    {38, 73, 73, 73, 50},  {1, 1, 127, 1, 1},      {63, 64, 64, 64, 63},
    {31, 32, 64, 32, 31},  {127, 32, 24, 32, 127}, {99, 20, 8, 20, 99},
    {3, 4, 120, 4, 3},     {97, 81, 73, 69, 67},   {62, 81, 73, 69, 62},
    {0, 66, 127, 64, 0},   {98, 81, 73, 73, 70},   {34, 65, 73, 73, 54},
    {24, 20, 18, 127, 16}, {39, 69, 69, 69, 57},   {62, 73, 73, 73, 50},
    {1, 113, 9, 5, 3},     {54, 73, 73, 73, 54},   {6, 73, 73, 73, 62},
    {0, 96, 96, 0, 0},     {8, 8, 8, 8, 8},        {8, 8, 62, 8, 8},
    {96, 16, 8, 4, 3},     {8, 20, 34, 65, 0},     {0, 65, 34, 20, 8},
    {0, 54, 54, 0, 0},     {0, 0, 95, 0, 0},       {2, 1, 81, 9, 6},
    {0, 127, 65, 65, 0},   {0, 65, 65, 127, 0},    {20, 20, 20, 20, 20},
    {99, 19, 8, 100, 99}, {20, 127, 20, 127, 20},
    {20, 8, 62, 8, 20}, {0, 64, 48, 0, 0}};
// The small HUD font dominates text work. Index its ink once, in row
// order. Clipped and scaled glyphs still go through the same box clip.
_Static_assert(sizeof alphabet==LEN(letters)+1,"one glyph per character");
typedef struct { U x,y; } InkDot;
typedef struct { InkDot dots[35]; U count; } Glyph;
static Glyph glyphs[LEN(letters)];
static const Glyph *typeMap[256];
static void prepare_font(void) {
  if(typeMap['A']) return;
  for(int i=0;i<LEN(letters);i++) {
    Glyph *g=glyphs+i;
    for(int y=0;y<7;y++) for(int x=0;x<5;x++)
      if(letters[i][x]&(1<<y)) g->dots[g->count++]=(InkDot){x,y};
    typeMap[(U)alphabet[i]]=g;
  }
}
#if defined(__GNUC__)
__attribute__((format(printf,5,6)))
#endif
static void text(int x, int y, D c, int size, const char *fmt, ...) {
  char a[120];
  const char *s=fmt;
  if(strchr(fmt,'%')) {
    va_list v;
    va_start(v,fmt);
    vsnprintf(a,sizeof a,fmt,v);
    va_end(v);
    s=a;
  }
  if(x==-1) x=(SW-((int)strlen(s)*6-1)*size)/2;
  for(;*s;s++,x+=size*6) {
    const Glyph *g=typeMap[(U)*s];
    if(!g) continue;
    if(size==1 && (unsigned)x<=SW-5 && (unsigned)y<=SH-7) {
      for(int i=0;i<g->count;i++) pixels[y+g->dots[i].y][x+g->dots[i].x]=c;
    } else {
      for(int i=0;i<g->count;i++) box(x+g->dots[i].x*size,y+g->dots[i].y*size,size,size,c);
    }
  }
}
static void icon(int x, int y, int a, int sz) {
  for (int b = 0; b < 8; b++)
    for (int i = 0; i < 8; i++)
      box(x + i * sz, y + b * sz, sz, sz, tex[a][1][b * 8 + i]);
}
static void sprite(V o, V f, V rt, V up, V pos, float height, int kind,
                   D color) {
  V a = add(pos, mul(o, -1));
  float z = dot(f, a);
  if (z < .25f || z >= farclip)
    return;
  int h = min(300, focal * height / z), x = 160 + focal * dot(rt, a) / z - h / 2,
      y = 120 - focal * dot(up, a) / z - h / 2;
  static const char *art[][12] = {
      {"            ", "            ", "  22    22  ", "  23333332  ",
       "   333333   ", " 333131313  ", "3333222222  ", "3333244422  ",
       " 33333333   ", "  22   22   ", "  11   11   ", "            "},
      {"     3      ", "   23 32    ", "  2444422   ", " 24444442   ",
       " 24144142   ", " 24144142   ", "  244442    ", "  322223    ",
       "  3 33 3    ", "    3       ", "            ", "            "},
      {"    2222    ", "   233332   ", "   234342   ", "    4444    ",
       "  32222223  ", "  32233223  ", "  42222224  ", "   333333   ",
       "   22  22   ", "   22  22   ", "   11  11   ", "            "},
      {"    1111    ", "   122221   ", "   122221   ", "   144441   ",
       "  13333331  ", "  21444412  ", "  21433412  ", "  21444412  ",
       "   122221   ", "   14  41   ", "   11  11   ", "            "}};
  D cols[] = {0, 0x201930, color, kind == 1 ? 0xff894d : WHITE,
              kind == 1 ? 0x99166a : 0xf4ad71};
  for (int j = max(y, 0); j < min(y + h, 240); j++)
    for (int i = max(x, 0); i < min(x + h, 320); i++) {
      char t = art[kind][(j - y) * 12 / h][(i - x) * 12 / h];
      if (t != ' ' && z < depth[j][i]) {
        pixels[j][i] = cols[t - '0'];
        depth[j][i] = z;
      }
    }
}
#include "sight.h"
#include "postcloth.h"
#include "horizon.h"
// Festival decorations live above the market road. Their phase is shared
// by everyone and they never edit the terrain or consume simulation RNG.
static V fair_light(int town,int i) {
  float t=s.tick*.023f+i*2.4f;
  return v(village_x(6+2*town)+.5f+(i-4)*1.35f,
           21.85f+.32f*sinf(t)+.09f*abs(i-4),64.5f+.25f*cosf(t*.7f));
}
static bool clear_light(V q) {
  for (int y=fl(q.y-.65f);y<=fl(q.y+.45f);y++)
    for (int z=fl(q.z-.3f);z<=fl(q.z+.3f);z++)
      for (int x=fl(q.x-.3f);x<=fl(q.x+.3f);x++)
        if (at(x,y,z)!=AIR) return false;
  return true;
}
// Construct once before releasing the row worker. Both threads read the
// same bounded list until all scanlines have finished.
static V lights[16];
static int lightCount;
// Lots of lanterns at dusk used to turn one hit into sixteen float to
// integer conversions. Only the nearest point can raise this sample's
// brightness. On Tekko, compare four squared distances together.
#if defined(TEKKO) && defined(__ARM_NEON)
#include <arm_neon.h>
_Static_assert(LEN(lights)%4==0,"SIMD batches cover four lights");
static struct { float x[LEN(lights)],y[LEN(lights)],z[LEN(lights)]; } emitters;
#endif
static void align_lights(void) {
#if defined(TEKKO) && defined(__ARM_NEON)
  for(int i=0;i<LEN(lights);i++) {
    V a=i<lightCount ? lights[i] : v(1000,1000,1000);
    emitters.x[i]=a.x;
    emitters.y[i]=a.y;
    emitters.z[i]=a.z;
  }
#endif
}
static inline int local_light(int light,V pt,int count) {
#if defined(TEKKO) && defined(__ARM_NEON)
  if (count>=4) {
    float32x4_t near=vdupq_n_f32(33.f);
    for(int i=0;i<count;i+=4) {
      float32x4_t x=vsubq_f32(vdupq_n_f32(pt.x),vld1q_f32(emitters.x+i));
      float32x4_t y=vsubq_f32(vdupq_n_f32(pt.y),vld1q_f32(emitters.y+i));
      float32x4_t z=vsubq_f32(vdupq_n_f32(pt.z),vld1q_f32(emitters.z+i));
      float32x4_t d=vaddq_f32(vmulq_f32(x,x),vmulq_f32(y,y));
      near=vminq_f32(near,vaddq_f32(d,vmulq_f32(z,z)));
    }
    float32x2_t pair=vmin_f32(vget_low_f32(near),vget_high_f32(near));
    return max(light,290-(int)(vget_lane_f32(vpmin_f32(pair,pair),0)*9));
  }
#endif
  for (int l=0;l<count;l++) {
    V q=add(pt,mul(lights[l],-1));
    light=max(light,290-(int)(dot(q,q)*9));
  }
  return light;
}
static void collect_lights(Player *p) {
  V o=eyes(p);
  int count = 0;
  if ((p->pos.y<13 && glow_rank()) || (s.fitted[me]&HEADLAMP) || s.outfit[me]==LAMPLIGHTER || nourished(me,MOON_TART))
    lights[count++]=eyes(self());
  for(int i=0;i<N;i++) if (i!=me && nourished(i,MOON_TART) && present_player(i) &&
      dist(o,s.p[i].pos)<10) lights[count++]=eyes(s.p+i);
  // Only lights which move independently of terrain need point tests.
  int ox=fl(o.x),oz=fl(o.z);
  for (int town=0;town<2;town++) {
    if (abs(oz-64)>7 || abs(ox-village_x(6+2*town))>12 || !night_market(town)) continue;
    for (int i=0;i<9 && count<LEN(lights);i+=2) {
      V q=fair_light(town,i);
      if (clear_light(q)) lights[count++]=q;
    }
  }
  lightCount=count;
  align_lights();
}
#include "still.h"
#include "shading.h"
#include "crisp.h"
static inline __attribute__((always_inline)) void terrain_pass(Player *p,bool wet,bool aerial,int mode) {
  V o = eyes(p), f = dir(p), rt = v(cosf(p->yaw), 0, sinf(p->yaw)),
    up = v(-sinf(p->yaw) * sinf(p->pitch), cosf(p->pitch),
           cosf(p->yaw) * sinf(p->pitch));
  const Weather air=weather_at(o,wet);
  const int day=air.day,far=air.far,step=hd ? 1 : 2;
  const bool highPort=air.highPort,haze=air.haze;
  const D high=air.high,horizon=air.horizon;
  float orbit=(solar_tick()%DAY)*2*PI/DAY;
  float rise=sinf(orbit);
  bool moon=rise<0;
  V disk=v(moon ? -cosf(orbit) : cosf(orbit),fabsf(rise)*.6f,-fabsf(rise)*.8f);
  const FaceLight sides=face_light_at(disk,moon,highPort || !(haze || showers()) ? day : day/3);
  bool sunny=!wet && (highPort || !showers()) && !haze && dot(disk,f)>.36f;
  const int count=lightCount,aimCell=p->mine ? picture_index(p->aim) : -1;
  // The worker camera can be a copy. Use the real seat and compute
  // progress once per pass, outside the texture loop.
  const int progress=p->mine && valid_cell(p->aim) ? p->mine*10/cost(self(),world[p->aim]) : 0;
  const D ocean=lit(terrain_tint(textureStyle,SEA),64+day*3/4);
  FaceMask corner={-1,0,256};
  const bool keep=step==2 && crispPicture;
  for (;;) {
    int start=SDL_AtomicAdd(&nextRow,BAND);
    if (start>=SH) break;
    for (int j=start;j<start+BAND;j+=step) {
    V base = add(f, mul(up, rayOffset[280-j]));
    RayRow row=ray_row(o,base.y);
    // Adding the horizontal camera vector cannot shorten the horizontal
    // projection. At least one axis covers 1/sqrt(2) of that projection.
    float speed=.706f*fabsf(base.z*rt.x-base.x*rt.z);
    float width=-rayOffset[0];
    float fastest=fmaxf(fabsf(base.x)+width*fabsf(rt.x),fabsf(base.z)+width*fabsf(rt.z));
    const float *roof=wet || mode==REUSING ? NULL : sky_limits(base.y,fastest);
    AirRow gap;
    if (aerial) gap=clear_air(o,row,far,speed);
    // Horizontal offsets never change elevation. Shade the sky once per row.
    D sky=mix(horizon,high,(int)limit(base.y*510,0,256));
    // The sea-plane distance is constant across a scanline.
    float reach=!wet && base.y<-.001f && o.y>15 ? (15-o.y)/base.y : 0;
    D waterline=reach>0 ? mix(ocean,horizon,(int)limit(52+reach*6,52,256)) : sky;
    for (int i = 0; i < SW; i += step) {
      V d = add(base, mul(rt, rayOffset[i]));
      Hit a;
      if (mode==REUSING) {
        RestRay sample=stillRays[hd ? j : j/2][hd ? i : i/2];
        int k=sample.face>>3;
        a=(Hit){k,sample.face&4 ? k+1 : -1,sample.face&3,sample.distance};
      } else {
        a=render_hit(o,d,far,row,aerial ? &gap : NULL,roof);
        if (mode==STORING) stillRays[hd ? j : j/2][hd ? i : i/2]=(RestRay){a.k<0 ? -1 : a.k*8+(a.prev>a.k)*4+a.side,a.t};
      }
      D col;
      Coarse *kept=keep ? &coarse[j/2][i/2] : NULL;
      if(kept) { kept->key=0;kept->t=a.t; }
      if (a.k < 0) {
        col = sky;
        // Carry the waterline to the horizon at the island boundary.
        if (reach>0) {
          float x=o.x+reach*d.x,z=o.z+reach*d.z;
          if (x<0 || z<0 || x>=W || z>=W) col=waterline;
        }
        if (d.y > .08f && !wet) {
          float ax = d.x / d.y, az = d.z / d.y;
          if (day < 110 && noise(fl(ax * 60), fl(az * 60), 1) % 101 == 0)
            col = WHITE;
          if (noise(fl(ax * 1.3f + s.tick * .0004f), fl(az * 2.8f), 43) % 8 ==
              0)
            col = mix(col, WHITE, day / 2);
        }
        // Daylight travels from east to west. Compare angular distance
        // without normalizing every sky ray on the handheld.
        if (sunny && d.y>0) {
          float along=dot(disk,d);
          if (along>.95f) {
            float dd=dot(d,d),r=dd-along*along;
            if (r<dd*.0034f) col=moon ? 0xb5fff0 : 0xfff9ce;
            else if (r<dd*.010f) col=mix(col,moon ? 0x8ee7ff : 0xffe8a8,137);
            else if (r<dd*.031f) col=mix(col,moon ? 0xa1d6ff : 0xffdb9a,56);
          }
        }
      } else {
        int m = renderGrid[a.k];
        V pt = add(o, mul(d, a.t));
        // 1/256ths of a block, so the pixels between can take midpoints.
        int across=(int)((a.side==0 ? pt.z : pt.x)*256),along=(int)((a.side==1 ? pt.z : pt.y)*256);
        int tx=across>>5&7,ty=a.side==1 ? along>>5&7 : 7-(along>>5&7);
        if (m == SEA)
          tx = (tx + s.tick / 12) % 8;
        col = tex[m][a.side][tx + 8 * ty];
        if (rail(m) && a.side==1 && d.y<0) {
          const U *tile=renderGrid+a.k;
          int ways=rail(tile[-ROW_STRIDE]) | (rail(tile[1])<<1) |
                   (rail(tile[ROW_STRIDE])<<2) | (rail(tile[-1])<<3);
          col=railTops[m-RAIL][ways][tx+8*ty];
        }
        if ((m==BAKING || m==BROWNING) && ty>=3 && ty<=6 && tx>1 && tx<6 &&
            (hash(s.tick/3+tx*19+ty)%4)==0) col=GOLD;
        int light = 64 + day * 3 / 4;
        if (pt.y < 14 && m != SEA)
          light = max(54, light - (int)((14 - pt.y) * 21));
        if (a.side == 1 && d.y > 0)
          light = light * 3 / 4;
        if (optics[m]&FULLBRIGHT)
          light = 315;
        if (light<220) {
          if (lampGroups) light=surface_light(light,pt,a.side);
          if (count && a.t<11) light=local_light(light,pt,count);
        }
        if (!(optics[m]&FULLBRIGHT) && m!=SEA)
          light=shade_face(light,&sides,&corner,a,8*ty+tx);
        if (wet) {
          // Moving bands cross the reef in world coordinates.
          int x=(int)(pt.x*12),z=(int)(pt.z*12),t=s.tick/2;
          int beam=(x+z+t+((x-z-t)&15)/3)&31;
          int ripple=(z*2-x-t+((x+t)&15)/2)&31;
          if (a.side==1 && d.y<0 && (beam<3 || ripple<3)) light+=day/3;
          col=mix(col,0x24bcbe,40);
        } else if (m==SEA && a.side==1) {
          // Broad wind ripples stay legible while the camera moves.
          // Fade out the small highlights before they alias at distance.
          int x=(int)(pt.x*3),z=(int)(pt.z*6),t=(s.tick/4)&255;
          int wave=(z+t+abs(((x+t/2)&31)-16)/4)&15;
          int cross=((x*3-z/2-t)&31);
          D blue=terrain_tint(textureStyle,SEA);
          col=lit(blue,213+abs(wave-8)*5);
          if (wave==0 && cross<12 && a.t<18) col=mix(col,0xb5f8f6,112-5*(int)a.t);
          else if (wave<3) col=mix(col,horizon,32);
          if (a.t>6) col=mix(col,horizon,min(74,(int)a.t*4-24));
        }
        int fog = haze && !wet ? (int)(a.t*248/far) : (int)(a.t*a.t*215/(far*far));
        if(kept) {
          int plane=(int)((a.side==0 ? pt.x : a.side==1 ? pt.y : pt.z)+.5f);
          int finish=wet || a.k==aimCell ? LIVELY : crispFinish[m];
          kept->key=m|a.side<<AXIS_BIT|(a.prev>a.k)<<FRONT_BIT|finish<<FINISH_BIT|plane<<PLANE_BIT;
          kept->place=across|(D)along<<16;
          kept->t=a.t;
          kept->shade=light|(D)min(fog,255)<<16;
        }
        if (m==BOARD && a.side!=1 && flags.count) {
          int face=post_face(a.k);
          if(face && sign_paint(face,a,pt,d,&col,i,j,step==1,wet,light,horizon,fog)) { if(kept) kept->key|=LETTERED<<FINISH_BIT;continue; }
        }
        col = lit(col, light);
        if (a.k == aimCell && p->mine > 0) {
          // Branching fracture spreads outwards as the block weakens.
          static const U cracks[8][8] = {
            {8,0,0,0,0,7,0,0}, {0,7,0,0,6,0,0,0},
            {0,0,5,0,4,0,0,0}, {0,0,0,2,3,0,0,0},
            {0,0,0,1,0,3,4,0}, {0,0,3,0,0,0,0,6},
            {0,0,5,0,0,0,0,0}, {0,7,0,0,0,0,0,0}};
          int line = cracks[ty][tx];
          if (line && line<=progress)
            col = INK;
        }
        col = mix(col, horizon, fog);
      }
      pixels[j][i] = col;
      depth[j][i] = a.t;
      if (step == 2) {
        pixels[j + 1][i] = pixels[j + 1][i + 1] = pixels[j][i + 1] = col;
        depth[j + 1][i] = depth[j + 1][i + 1] = depth[j][i + 1] = a.t;
      }
    }
    }
    // Finish this band while its rays are still in the cache. Its last
    // row needs the band below and waits until every ray is home.
    if(keep) for(int r=start/2;r<(start+BAND)/2-1;r++) crisp_row(r);
  }
}
// Specialize once per view. The extra checks for descending rays pay
// off at altitude. Most ground views encounter a block within a few steps.
static void terrain(Player *p) {
  V eye=eyes(p);
  if (get(eye)==SEA) terrain_pass(p,true,false,TRACING);
  else if (worker && focal>=97 && eye.y>=26.f) terrain_pass(p,false,true,TRACING);
  else terrain_pass(p,false,false,TRACING);
}
// Keep the moving-camera hot path independent of rest bookkeeping.
static __attribute__((noinline)) void steady_terrain(Player *p) {
  V eye=eyes(p);
  bool wet=get(eye)==SEA;
  terrain_pass(p,wet,!wet && worker && focal>=97 && eye.y>=26.f,stillPass);
}
static SDL_sem *begin_rows, *rows_done;
static Player *camera;
// A second, optional job can reuse the idle terrain worker. The same
// semaphore pair publishes its parameters and joins before the next pass.
static void (*rowJob)(void);
static int render_worker(void *data) {
  (void)data;
  for (;;) {
    SDL_SemWait(begin_rows);
    if (rowJob) rowJob();
    else if (camera && stillPass!=TRACING) steady_terrain(camera);
    else if (camera) terrain(camera);
    else return 0;
    SDL_SemPost(rows_done);
  }
}
static void start_worker(void) {
  if (SDL_getenv("LW_SINGLE"))
    return;
  begin_rows = SDL_CreateSemaphore(0);
  rows_done = SDL_CreateSemaphore(0);
  if (begin_rows && rows_done)
    worker = SDL_CreateThread(render_worker, "terrain", NULL);
}
static void stop_worker(void) {
  if (worker) {
    camera = NULL;
    SDL_SemPost(begin_rows);
    SDL_WaitThread(worker, NULL);
    worker = NULL;
  }
  if (begin_rows)
    SDL_DestroySemaphore(begin_rows);
  if (rows_done)
    SDL_DestroySemaphore(rows_done);
}
#include "models.h"
#include "darkview.h"
#include "landview.h"
#include "underview.h"
#include "raidview.h"
#include "dockmodel.h"
#include "pollinators.h"
#include "millview.h"
static void draw_rows(Player *p) {
  prepare_landscape();
  prepare_posts();
  if(flags.count && !hd) {
    Lens l=lens(p);
    postRay[1]=mul(l.right,1/focal);
    postRay[2]=mul(l.up,-1/focal);
    postRay[3]=add(postRay[1],postRay[2]);
  }
  check_view(p);
  if(!hd && crispPicture) crisp_ready(p);
  // Each renderer owns disjoint scanlines. No mutation until both return.
  if (worker && focal>=97) survey(eyes(p),min(SURVEY_MAX,2+(int)(survey_speed()*farclip)));
  SDL_AtomicSet(&nextRow,0);
  if (worker) {
    camera = p;
    SDL_SemPost(begin_rows);
    if (stillPass==TRACING) terrain(p); else steady_terrain(p);
    SDL_SemWait(rows_done);
  } else if (stillPass==TRACING) terrain(p);
  else steady_terrain(p);
  if(!hd && crispPicture) {
    SDL_AtomicSet(&crispRow,BAND/2-1);
    if(worker) { rowJob=crisp_seams;SDL_SemPost(begin_rows); }
    crisp_seams();
    if(worker) { SDL_SemWait(rows_done);rowJob=NULL; }
  }
}
#include "rinkview.h"
#include "groundcover.h"
static void view(Player *p) {
  set_projection(focal);
  if (textureStyle!=terrain_style(&s)) textures();
  collect_lights(p);
  if(focal==101 && skating(me) && !finder) rink_floor(p);
  else draw_rows(p);
  V o = eyes(p), f = dir(p), rt = v(cosf(p->yaw), 0, sinf(p->yaw)),
    up = v(-sinf(p->yaw) * sinf(p->pitch), cosf(p->pitch),
           cosf(p->yaw) * sinf(p->pitch));
  cast_shadows(p);
  draw_cover(p);
  waterside(p);
  cove_scene(p);
  garden_visitors(p);
  town_scene(p);
  lodge_scene(p);
  bell_course_view(p);
  fair_lanterns(p);
  dock_people(p);
  land_scene(p);
  under_scene(p);
  raid_scene(p);
  bell_lights(p);
  meadow_mats(p);
  dark_scene(p);
  crowd_scene(p);
  for (int i = 0; i < M; i++) {
    Mob m = s.crit[i];
    if (in_crowd(i) || !visible_mob(s.crit+i))
      continue;
    V relative = add(m.pos,mul(o,-1));
    float z = dot(relative,f);
    // Screen half-extents at unit depth, padded for hats and raised arms.
    // Test the whole actor before posing its individual joints.
    V center=add(relative,v(0,1,0));
    float ahead=dot(center,f);
    if (ahead < -1.7f || fabsf(dot(center,rt))>view_span(ahead)*.821f+2.2f ||
        fabsf(dot(center,up))>view_span(ahead)*.616f+2.f) continue;
    if (finder) subject_tag(study_kind(i));
    if (m.kind==MOTH) {
      if (z>.35f && z<farclip && fabsf(dot(relative,rt))<view_span(z)+1) glowmoth(p,m,i);
      continue;
    }
    if (m.kind>=TRADER) {
      if (z>.35f && z<farclip) trader(p,m,i);
      continue;
    }
    if (guardian_id(i)) {
      Hunt *h=&s.hunt;
      if (ahead<farclip) {
        actorStep=!hd && ahead<5.6f ? 2 : 0;
        keeper_model(lens(p),m.pos,m.a,h->area-1,(s.tick%65536)+poseFraction-1,
                     h->phase,h->timer,m.wait);
        actorStep=0;
      }
      continue;
    }
    if (m.kind==2 && z>.35f && z<(finder ? farclip : min(farclip,10)) && fabsf(dot(relative,rt))<view_span(z)+1) {
      if (s.wild.breed[i]) dark_foe(p,m,i);
      else wisp(p,m,i);
      continue;
    }
    if (m.kind == 1 && z > .45f && z < (finder ? farclip : min(15,farclip)) &&
        fabsf(dot(relative,rt)) < view_span(z)+1) {
      actorStep=!hd && ahead<3.9f ? 2 : 0;
      grazer(p,m,i);
      actorStep=0;
      continue;
    }
    if (finder) continue;
    sprite(o, f, rt, up,
           add(m.pos, v(0, .57f + sinf((s.tick + i) * .1f) * .06f, 0)), 1.35f,
           m.kind - 1, m.kind == 1 ? 0xab5536 : i%2 ? 0x9c51c4 : 0xff9742);
  }
  subject_tag(-1);
  // A nearby crew member can fill the screen. Match their 3D samples
  // to the terrain in standard detail, keeping distant faces crisp.
  for (int i = 0; i < N; i++)
    if (i != me && present_player(i)) {
      actorStep=(!hd && dist(o,s.p[i].pos)<4.6f) ? 2 : 0;
      explorer(p,s.p+i,i);
    }
  actorStep=0;
}
