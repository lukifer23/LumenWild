#pragma once
static void shell_pack(Lens l,Joint j,bool detail) {
  cube(l,j,0,1,-.216f,.625f,.548f,.114f,0xfacc76);
  cube(l,j,0,1,-.276f,.582f,.507f,.135f,0x104854);
  cube(l,j,0,1,-.326f,.463f,.434f,.143f,0x229d85);
  cube(l,j,0,1,-.384f,.334f,.305f,.107f,0x75e3ae);
  if(!detail) return;
  Joint crest=bank(pivot(j,0,1,-.439f,0),PI/4);
  cube(l,crest,0,0,0,.18f,.18f,.024f,0x0c4753);
  cube(l,crest,0,0,-.014f,.102f,.102f,.028f,GOLD);
  for(int c=0;c<COVES;c++) if(cove_exists(&s,c)) {
    D col=home_count(&s,c)==YOUNG ? shellColors[kin_style(c)] : 0x17465b;
    float x=(c&1) ? .198f : -.198f,y=c<2 ? 1.173f : .827f;
    cube(l,j,x,y,-.402f,.104f,.103f,.039f,0x113a48);
    cube(l,j,x,y,-.422f,.074f,.072f,.031f,col);
  }
}
static void diving_mask(Lens l,Joint head,Joint root,bool detail) {
  cube(l,head,0,.034f,0,.576f,.104f,.516f,0x264551);
  cube(l,head,0,0,.293f,.491f,.19f,.048f,0xffbf58);
  for(int side=-1;side<=1;side+=2) {
    cube(l,head,side*.111f,0,.319f,.19f,.144f,.026f,0x0b425d);
    if(detail) {
      cube(l,head,side*.111f,-.004f,.338f,.148f,.114f,.016f,0x199ca7);
      cube(l,head,side*.103f,-.011f,.346f,.064f,.081f,.015f,INK);
      cube(l,head,side*.127f,.031f,.36f,.074f,.025f,.008f,WHITE);
      cube(l,head,side*.294f,.035f,.116f,.042f,.14f,.123f,GOLD);
      cube(l,root,side*.185f,.988f,.176f,.07f,.47f,.057f,0x13967f);
      cube(l,root,side*.185f,.926f,.209f,.079f,.071f,.026f,GOLD);
    }
  }
  if(detail) {
    cube(l,head,-.315f,.134f,-.025f,.06f,.476f,.073f,0x24bbaa);
    cube(l,head,-.315f,.359f,-.025f,.091f,.074f,.095f,0xff885c);
    cube(l,head,-.315f,.41f,-.025f,.084f,.049f,.097f,0xffd686);
    cube(l,head,-.315f,.435f,-.025f,.049f,.017f,.056f,0x173b49);
    cube(l,head,-.315f,-.103f,.021f,.068f,.129f,.166f,0x1e716d);
    Joint medal=bank(pivot(root,0,1,.202f,0),PI*.25f);
    cube(l,medal,0,0,0,.128f,.128f,.046f,0xe4b256);
    cube(l,medal,0,0,.028f,.079f,.079f,.022f,swimmer_count(&s)==COVES ? WHITE : TEAL);
  }
}
