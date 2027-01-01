#pragma once
// The air between the eye and the terrain. Terrain rows, ground cover and
// shadows share one reading, so a tuft never glows in mist or after dark.
typedef struct {
  int day,far;
  bool haze,gale,highPort;
  D high,horizon;
} Weather;
static Weather weather_at(V o,bool wet) {
  Weather a={.day=256*sun(),.far=wet ? 10 : farclip};
  // The open courts sit above the storm layer. Hold enough light to
  // read the path after sunset while retaining the day and night sky.
  a.highPort=aloft(me) && o.y>KEEL;
  a.haze=!a.highPort && mist();
  a.gale=!a.highPort && storm();
  if (a.highPort) a.day=max(a.day,155);
  if (showers() && !a.highPort) a.day=a.day*(a.gale ? 2 : 3)/4;
  if (!wet && (a.haze || a.gale)) a.far=min(a.far,a.haze ? 21 : 26);
  a.high=mix(0x181737,0x348bd1,a.day);
  a.horizon=wet ? 0x156583 : mix(0x4a3764,0xb5e4f5,a.day);
  if (!wet && a.highPort) {
    int kind=port_kind(s.cloud.run[me].isle-1);
    a.high=mix(a.high,ports[kind].cloth,73);
    a.horizon=mix(a.horizon,ports[kind].trim,120);
  } else if (!wet && (a.haze || showers())) {
    a.horizon=mix(a.horizon,a.haze ? 0xf2ceb9 : 0x8797ac,185);
    a.high=mix(a.high,a.haze ? 0xdbaab4 : 0x495f7c,162);
  }
  // Smoke hangs over Emberfall and a green mist over the fen. Both stay
  // on the home island and thin out in a storm or under the ground.
  if (!wet && !a.highPort && new_land() && o.x<HOME_SIDE && o.z<HOME_SIDE) {
    bool fire=s.land.style==EMBERFALL;
    D low=fire ? 0xc07a5c : 0x9fbf9f,top=fire ? 0x5d4658 : 0x5f8f8c;
    a.horizon=mix(a.horizon,lit(low,70+a.day*186/256),110);
    a.high=mix(a.high,lit(top,70+a.day*186/256),120);
    if (!fire) a.far=min(a.far,26);
  }
  // Warm twilight near the horizon, with a blue-green falloff underwater.
  if (wet) {
    a.high=mix(0x0a4963,0x70e0ce,a.day);
    a.horizon=mix(0x06263d,0x13718a,a.day);
  } else if (!a.haze && !showers()) {
    int dusk=max(0,164-abs(a.day-112)*2);
    a.horizon=mix(a.horizon,0xff9269,dusk);
    a.high=mix(a.high,0x664a9b,dusk/2);
  }
  return a;
}
// Darken the corners where blocks meet. The eight cells around the open
// side of a face form one mask, and a table holds the finished shade for
// every texel. A ray pays for eight byte loads and at most one lookup.
static U cornerShade[256][64],casts[256];
enum { LEFT_SIDE=1, RIGHT_SIDE=2, LOW_SIDE=4, HIGH_SIDE=8,
       LOW_LEFT=16, LOW_RIGHT=32, HIGH_LEFT=64, HIGH_RIGHT=128 };
static void prepare_shading(void) {
  static const int depthOf[]={0,38,66,92};
  for(int m=0;m<MATERIALS;m++) casts[m]=m!=AIR && m!=SEA && !(optics[m]&(CUTOUT|FULLBRIGHT));
  for(int mask=0;mask<256;mask++) {
    bool l=mask&LEFT_SIDE,r=mask&RIGHT_SIDE,a=mask&LOW_SIDE,b=mask&HIGH_SIDE;
    // Two walls meeting hide the corner cell, whatever it holds.
    int la=depthOf[l+a+((l&&a) || (mask&LOW_LEFT))],ra=depthOf[r+a+((r&&a) || (mask&LOW_RIGHT))];
    int lb=depthOf[l+b+((l&&b) || (mask&HIGH_LEFT))],rb=depthOf[r+b+((r&&b) || (mask&HIGH_RIGHT))];
    for(int y=0;y<8;y++) for(int x=0;x<8;x++) {
      int u=2*x+1,w=2*y+1;
      int top=la*(16-u)+ra*u,bottom=lb*(16-u)+rb*u;
      cornerShade[mask][8*y+x]=255-(top*(16-w)+bottom*w)/256;
    }
  }
}
// Brightness of the four upright faces. The low sun warms the side it
// stands on, and by night they settle to a fixed, gentle difference.
typedef struct { int x[2],z[2]; } FaceLight;
static FaceLight face_light_at(V disk,bool moon,int day) {
  int reach=moon ? 0 : day;
  FaceLight a;
  for(int i=0;i<2;i++) {
    float sign=i ? 1 : -1;
    a.x[i]=min(256,208+(int)(fmaxf(0,sign*disk.x)*reach*46/256));
    a.z[i]=min(256,226+(int)(fmaxf(0,sign*disk.z)*reach*30/256));
  }
  return a;
}
static inline int corner_mask(const U *g,int across,int down) {
  return casts[g[-across]] | casts[g[across]]<<1 | casts[g[-down]]<<2 | casts[g[down]]<<3 |
         casts[g[-across-down]]<<4 | casts[g[across-down]]<<5 |
         casts[g[-across+down]]<<6 | casts[g[across+down]]<<7;
}
// Neighbouring rays usually land on the same face. Each worker keeps the
// last mask it read, so a wall filling the view costs eight loads per row.
typedef struct { int face,mask,gain; } FaceMask;
enum { CORNER_RANGE=20 };
// The open cell a ray came from gives the facing without comparing floats,
// which would stall the Cortex-A7 once per sample.
static inline int shade_face(int light,const FaceLight *sides,FaceMask *last,Hit a,int texel) {
  int front=a.prev>a.k;
  int face=a.k*8+a.side*2+front;
  if(last->face!=face) {
    // Rows of a wall texture run from the top edge downwards.
    static const int step[]={1,LAYER_STRIDE,ROW_STRIDE},across[]={ROW_STRIDE,1,1},
                     down[]={-LAYER_STRIDE,ROW_STRIDE,-LAYER_STRIDE};
    bool deep=a.k<15*LAYER_STRIDE; // Below Y14, out of the sun.
    last->face=face;
    last->gain=a.side==1 ? 256 : a.side==0 ? (deep ? 226 : sides->x[front]) : deep ? 240 : sides->z[front];
    // Distant corners are thinner than a sample and mostly lost in the air.
    last->mask=a.t>CORNER_RANGE ? 0 :
      corner_mask(renderGrid+a.k+(front ? step[a.side] : -step[a.side]),across[a.side],down[a.side]);
  }
  light=light*last->gain>>8;
  if(!last->mask) return light;
  int shade=cornerShade[last->mask][texel];
  // A dark tunnel needs its walls more than it needs deep corners.
  if(light<96) shade=(shade+255)>>1;
  return light*shade>>8;
}
