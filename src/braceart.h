#pragma once
// The catch uses the free arm. The folding mirror and its eight tips
// follow one joint in first person, on the island and on the gear page.
static float unfolding(Sunbrace b) {
  if(b.flash)
    return limit((b.flash+1-poseFraction)/10.f,0,1);
  if(b.window)
    return limit((BRACE_OPEN-b.window+poseFraction+.25f)/3.f,0,1);
  // On a miss, let the arm descend over six ticks of recovery.
  return limit((b.cool-BRACE_WAIT+BRACE_OPEN+7-poseFraction)/6.f,0,1);
}
static void sun_dial(Lens l,Joint m,Sunbrace b,float scale,int face,bool close) {
  float f=scale,d=face*f;
  D glass=b.grade==2 ? 0xffc545 : 0x49e5d6;
  D rim=b.flash ? WHITE : 0xe29a49;
  cube(l,m,0,0,0,.69f*f,.69f*f,.16f*f,0x251e37);
  Joint diagonal=bank(m,.785398f);
  cube(l,diagonal,0,0,.012f*d,.69f*f,.69f*f,.16f*f,rim);
  cube(l,m,0,0,.078f*d,.61f*f,.61f*f,.08f*f,0x5d3652);
  cube(l,diagonal,0,0,.125f*d,.48f*f,.48f*f,.07f*f,0x174663);
  cube(l,diagonal,0,0,.17f*d,.295f*f,.295f*f,.06f*f,glass);
  if(!close) return;
  cube(l,m,0,0,.208f*d,.118f*f,.118f*f,.045f*f,WHITE);
  for(int i=0;i<8;i++) {
    Joint ray=bank(m,i*(PI/4));
    float travel=b.flash ? 1-(b.flash+1-poseFraction)/BRACE_SPARK : 0;
    float reach=(i%2 ? .405f : .377f)+.08f*sinf(travel*PI);
    cube(l,ray,0,reach*f,.104f*d,.071f*f,.16f*f,.068f*f,i%2 ? glass : rim);
    if(b.flash && travel<.74f) {
      float r=(.52f+.44f*travel)*f,q=(.064f-.061f*travel)*f;
      cube(l,ray,0,r,.14f*d,q,q*1.6f,q,i%2 ? rim : glass);
    }
  }
}
static void daybreak_coat(Lens l,Joint head,Joint root,bool close) {
  D bronze=0xe99645,blue=0x16486a;
  cube(l,head,0,.218f,.017f,.69f,.076f,.644f,blue);
  cube(l,head,0,.33f,0,.108f,.179f,.097f,GOLD);
  for(int side=-1;side<=1;side+=2) {
    Joint wing=bank(pivot(head,side*.15f,.243f,0,0),side*-.42f);
    cube(l,wing,0,.055f,0,.113f,.146f,.18f,bronze);
    cube(l,wing,0,.148f,0,.091f,.052f,.13f,TEAL);
    cube(l,head,side*.308f,.018f,0,.06f,.29f,.27f,blue);
    cube(l,head,side*.338f,-.053f,.047f,.03f,.077f,.13f,GOLD);
    cube(l,root,side*.195f,1.256f,0,.214f,.105f,.412f,bronze);
    if(!close) continue;
    for(int j=0;j<3;j++) {
      Joint plume=bank(pivot(root,side*.234f,1.17f-j*.095f,-.18f,.21f),side*.32f);
      cube(l,plume,0,-.123f,0,.129f,.307f,.08f,j==1 ? TEAL : bronze);
      cube(l,plume,0,-.295f,0,.105f,.055f,.06f,j==1 ? WHITE : GOLD);
    }
  }
  sun_dial(l,pivot(root,0,1.072f,.202f,0),(Sunbrace){0},.28f,1,false);
}
