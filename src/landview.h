#pragma once
static const D *keeperDress;
static void guide_model(Lens l,Mob m,int kind,D beat,bool greeting);
// The keepers borrow the dock guides' joints and wear their own gear.
static void warden_model(Lens l,Mob m,int land,D beat,bool greeting) {
  static const D dress[2][4]={{0x6b3430,0xe07a38,0x2c2228,0x9a5838},{0x40614a,0xc9b26a,0xd8d2c4,0x7c4a34}};
  int kind=land ? REEF : CINDER_RIFT;
  keeperDress=dress[land];
  guide_model(l,m,kind,beat,greeting);
  keeperDress=NULL;
  float t=(beat%65536)*.11f+kind*3;
  Joint root=upright(m.pos,m.a);
  root.pos.y+=.012f*sinf(t);
  Joint head=pivot(root,0,1.405f,0,.04f*sinf(t*.58f));
  if (!land) {
    // A raised welding mask, a scorched apron and a hammer on the back.
    cube(l,head,0,.29f,.13f,.5f,.33f,.13f,0x4b4650);
    cube(l,head,0,.30f,.205f,.34f,.085f,.03f,0xffa040);
    cube(l,head,0,.17f,0,.57f,.075f,.49f,0x8d5b38);
    for (int a=-1;a<=1;a+=2) cube(l,head,.285f*a,.2f,.04f,.07f,.14f,.14f,0xd08a45);
    cube(l,root,0,.74f,.235f,.40f,.66f,.05f,0x7d4a30);
    cube(l,root,0,.99f,.265f,.16f,.11f,.03f,0xd9a04f);
    Joint haft=bank(pivot(root,0,.98f,-.30f,0),.62f);
    cube(l,haft,0,0,0,.085f,1.12f,.085f,0x8a5a36);
    cube(l,haft,0,.56f,0,.46f,.25f,.25f,0x5f6672);
    cube(l,haft,.2f,.56f,0,.09f,.28f,.28f,0xff8f3a);
  } else {
    // A moss hood and mantle, with a glowcap lantern on a tall staff.
    D moss=0x3d6b49,dark=0x294b3a;
    cube(l,head,0,.27f,-.06f,.62f,.17f,.60f,moss);
    cube(l,head,0,.06f,-.27f,.60f,.52f,.13f,dark);
    for (int a=-1;a<=1;a+=2) {
      cube(l,head,.30f*a,.05f,-.05f,.075f,.5f,.48f,moss);
      cube(l,root,.27f*a,1.05f,-.04f,.24f,.25f,.52f,moss);
    }
    cube(l,root,0,.66f,-.25f,.62f,.98f,.09f,dark);
    for (int a=-2;a<=2;a++) cube(l,root,.13f*a,.17f+.03f*(a&1),-.26f,.10f,.14f,.10f,moss);
    Joint staff=pivot(root,-.47f,.9f,.19f,0);
    cube(l,staff,0,0,0,.07f,1.9f,.07f,0x765538);
    cube(l,staff,.09f,.93f,0,.25f,.06f,.06f,0x765538);
    float glow=.02f*sinf(t*1.7f);
    cube(l,staff,.19f,.78f,0,.20f+glow,.11f,.20f+glow,0x7fe8c0);
    cube(l,staff,.19f,.69f,0,.10f,.11f,.10f,0xe9ffdf);
  }
}
// Vents are quiet, then push a column of pale steam up the chimney.
static void steam(Player *cam) {
  V c=v(PEAK_X+7.5f,18,PEAK_Z+.5f);
  Lens l=lens(cam);
  V d=add(c,mul(l.eye,-1));
  if (hypotf(d.x,d.z)>24 || dot(l.forward,d)<-20) return;
  D t=s.tick%BREATH_TIME;
  if (t>=BREATH_LIFT+20) return;
  float fade=t<10 ? t*.1f : t>BREATH_LIFT ? (BREATH_LIFT+20-t)*.05f : 1;
  for (int i=0;i<12;i++) {
    float rise=fmodf(((s.tick%65520)+poseFraction)*.21f+i*2.1f,24.5f);
    if (rise>t*.45f) continue;
    float a=i*2.4f+rise*.19f,size=(.22f+.018f*rise)*fade;
    V q=add(c,v(.95f*cosf(a),rise,.95f*sinf(a)));
    V e=add(q,mul(l.eye,-1));
    float z=dot(l.forward,e);
    if (z<.7f || z>farclip || size<.05f) continue;
    cube(l,bank(upright(q,a),a),0,0,0,size,size,size,i%3 ? 0xd8d4dc : 0xffd9b4);
  }
}
static void land_scene(Player *cam) {
  if (!new_land()) return;
  if (s.land.style==EMBERFALL) steam(cam);
  Lens l=lens(cam);
  Mob m=*warden_mob();
  V d=add(m.pos,mul(l.eye,-1));
  float z=dot(l.forward,d);
  if (z>-.5f && z<farclip && fabsf(dot(l.right,d))<view_span(z)+2 && fabsf(dot(l.up,d))<view_span(z)+3 &&
      dot(d,d)<900) {
    actorStep=!hd && z<5 ? 2 : 0;
    warden_model(l,m,s.land.style-EMBERFALL,s.tick,false);
    actorStep=0;
  }
  // A flame stands over each lit beacon, a dim gem over the others.
  for (int i=0;i<WICKS;i++) {
    int k=wick_cell(i);
    V q=v(k%W+.5f,k/(W*W)+1.25f,k/W%W+.5f);
    d=add(q,mul(l.eye,-1));
    z=dot(l.forward,d);
    if (z<.4f || z>min(farclip,26) || fabsf(dot(l.right,d))>view_span(z)+1) continue;
    float t=(s.tick%3600+poseFraction)*.2f+i;
    bool lit=world[k]==WICK_LIT;
    D hue=s.land.style==EMBERFALL ? 0xff8a2e : 0x63e6b0;
    if (lit) for (int j=0;j<4;j++) {
      float w=.34f-.075f*j;
      cube(l,bank(upright(add(q,v(.05f*sinf(t+j),.18f*j,.05f*cosf(t*1.3f+j))),t*.5f+j),PI/4*(j&1)),0,0,0,
           w,w*1.25f,w,j>1 ? 0xfff0b0 : j ? mix(hue,0xffe08a,120) : hue);
    } else cube(l,bank(upright(add(q,v(0,.06f*sinf(t*.5f),0)),t*.3f),PI/4),0,0,0,.2f,.2f,.2f,0x8d93a8);
  }
}
