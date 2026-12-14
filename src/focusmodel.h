#pragma once
// Local origin is the grip. The same articulated prop is shown on
// the preview stand, in the player's hand and on other explorers.
static void focus_model(Lens l,Joint root,int which,float scale,float phase,float action) {
  root.up=mul(root.up,scale);
  root.right=mul(root.right,scale);
  root.forward=mul(root.forward,scale);
  D glow=focusBook[which].color;
  D brass=0xd3813b,light=0xffda85,wood=0x774533,blue=0x263d5c;
  if (!which) {
    Joint fist=pivot(root,0,.17f,0,.15f);
    cube(l,fist,0,0,0,.34f,.32f,.28f,wood);
    cube(l,fist,0,-.11f,0,.39f,.12f,.33f,blue);
    cube(l,fist,0,-.04f,0,.40f,.04f,.34f,brass);
    for(int j=-1;j<=1;j++)
      cube(l,fist,.103f*j,.17f,.04f,.09f,.16f,.18f,0xe89e5d);
    cube(l,fist,.176f,.054f,.082f,.091f,.139f,.123f,0xd87d44);
    cube(l,fist,0,-.10f,.18f,.12f,.10f,.04f,light);
    return;
  }
  if (which==GALE_BELL) {
    cube(l,root,0,-.01f,0,.11f,.45f,.10f,wood);
    cube(l,root,0,-.22f,0,.16f,.08f,.16f,brass);
    cube(l,root,0,.18f,0,.42f,.065f,.10f,light);
    for(int i=-1;i<=1;i+=2) {
      cube(l,root,i*.18f,.28f,0,.059f,.24f,.08f,0x427977);
      cube(l,root,i*.18f,.396f,0,.086f,.07f,.11f,light);
    }
    cube(l,root,0,.415f,0,.345f,.05f,.08f,brass);
    Joint bell=bank(pivot(root,0,.39f,0,0),(.11f+.68f*action)*sinf(phase));
    cube(l,bell,0,-.07f,0,.14f,.16f,.14f,0x2d9d99);
    cube(l,bell,0,-.124f,0,.21f,.07f,.20f,glow);
    cube(l,bell,0,-.16f,0,.24f,.04f,.23f,light);
    cube(l,bell,0,-.20f,0,.06f,.074f,.064f,0xff9541);
  } else if (which==STAR_ROD) {
    cube(l,root,0,.015f,0,.105f,.61f,.104f,0x373052);
    for (int i=0;i<3;i++)
      cube(l,root,0,-.24f+.22f*i,0,.14f,.065f,.141f,i==1 ? 0xda7954 : brass);
    for(int i=-1;i<=1;i+=2) {
      Joint prong=bank(pivot(root,.079f*i,.229f,0,0),-.51f*i);
      cube(l,prong,0,.065f,0,.091f,.216f,.087f,0x7c52bd);
      cube(l,prong,0,.166f,0,.093f,.075f,.095f,light);
    }
    Joint star=bank(pivot(root,0,.45f+.026f*sinf(phase)+.05f*action,0,0),phase*.51f);
    cube(l,star,0,0,0,.099f,.29f,.09f,glow);
    cube(l,star,0,0,0,.29f,.09f,.08f,glow);
    cube(l,star,0,0,0,.13f,.135f,.145f,0xfff7dc);
  } else {
    Joint dial=bank(pivot(root,0,.11f,0,0),.13f*sinf(phase));
    cube(l,root,0,-.12f,0,.116f,.30f,.11f,wood);
    for(int i=-2;i<=2;i++) {
      float h=.54f-.088f*i*i;
      cube(l,dial,.101f*i,.013f*i*i,0,.101f,h,.108f-.006f*abs(i),0x266a91);
      for(int side=-1;side<=1;side+=2)
        cube(l,dial,.101f*i,.013f*i*i+side*(h*.5f-.023f),0,.101f,.045f,.122f-.006f*abs(i),light);
    }
    for(int side=-1;side<=1;side+=2) {
      Joint gem=bank(pivot(dial,0,.023f,.051f*side,0),.785f);
      cube(l,gem,0,0,0,.218f,.218f,.068f,glow);
      cube(l,gem,0,0,.035f*side,.125f,.125f,.036f,0x71f8df);
    }
  }
}
