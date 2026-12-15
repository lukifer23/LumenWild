#pragma once
// "Wind Charts". Six two-bar calls, a common response, then a bridge.
// Keep the eighth-note clock running through the trip so the ferryman's
// last note rings into the first bar above the clouds.
static void wind_charts(int kind,int step) {
  static const U changes[][5]={
    {50,62,66,69,76}, {45,61,64,69,71}, {47,59,62,66,73},
    {43,59,62,67,69}, {40,59,64,67,74}, {42,57,61,66,73}
  };
  static const U progression[][16]={
    {0,0,3,1, 2,5,3,1, 4,3,0,1, 2,3,1,0},
    {2,3,0,5, 4,3,2,1, 3,1,5,2, 4,3,1,0}
  };
  // Zero is a rest. Numbers are chord members, not pitches.
  static const U call[THEMES][16]={
    {1,0,3,0,4,3,2,0, 1,0,3,4,0,0,2,0},
    {0,2,3,0,2,0,1,3, 0,4,3,0,2,1,0,0},
    {4,3,2,1,0,0,3,0, 4,0,2,1,0,2,3,0},
    {1,2,0,0,0,3,0,4, 0,0,3,0,1,0,0,0},
    {1,0,0,3,0,0,2,3, 4,0,2,1,0,0,3,0},
    {0,0,1,0,2,0,0,0, 3,0,0,0,4,0,3,0}
  };
  static const U reply[]={3,0,2,1,0,0,2,0, 1,0,0,0,3,0,0,0};
  int beat=step%8,bar=step/8%16;
  bool bridge=step>=256,turn=(step&128)!=0;
  const U *c=changes[progression[bridge][bar]];
  int down=afterDark ? 12 : 0;
  if(!beat) {
    note(0,c[1],8*EIGHTH,2000,1340,0);
    note(1,c[3],8*EIGHTH,3550,1170,0);
    note(2,c[2],8*EIGHTH,2860,900,0);
  }
  int n=(bar%4<2 || turn ? call[kind] : reply)[step%16];
  if(n && turn && (bar&1)) n=5-n;
  if(n) {
    int timbre=(int[]){5,3,2,6,5,6}[kind];
    int octave=(kind==REEF || (turn && n==4)) ? 0 : 12;
    note(4+beat%4,c[n]+octave-down,4*EIGHTH,kind==REEF ? 1100 : 75,4220,timbre);
  }
  bool dancing=kind==FEN || kind==CINDER_RIFT;
  if(!beat || beat==4 || (dancing && beat==6)) {
    note(3,c[0]+(beat==4 ? 7 : 0),dancing ? 2*EIGHTH : 4*EIGHTH,112,3190,1);
    if(dancing) note(11,51,3220,46,1900,4);
  } else if(dancing && beat==3) note(11,66,1200,38,950,4);
  if(kind!=REEF || (beat&1)) {
    int key=(int[]){1,3,2,3,1,2,4,2}[(beat+kind)%8];
    if(!n || beat%3==0 || bridge)
      note(8+step%3,c[key]+(afterDark && !n ? 12 : 0),3*EIGHTH,122,2130,
           kind==GLACIER || kind==REEF ? 5 : 3);
  }
}
