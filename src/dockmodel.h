#pragma once
// The six guides wear the materials of their home shore. Portraits use
// the same joints, silhouettes, tools and idle animations as the pier.
// The keepers of the new lands borrow the same joints with other colours.
static const D *keeperDress;
static void guide_model(Lens l,Mob m,int kind,D beat,bool greeting) {
  const CloudPort *port=ports+kind;
  D coat=port->cloth,scarf=port->trim;
  D hair=(D[]){0x422434,0x983f38,0x3b3140,0x302745,0x342434,0x602f3d}[kind];
  D skin=(D[]){0xb0603d,0xea945a,0x844632,0xd57848,0xf1ab70,0xb26e48}[kind];
  if (keeperDress) { coat=keeperDress[0];scarf=keeperDress[1];hair=keeperDress[2];skin=keeperDress[3]; }
  D leather=0x542d33,metal=kind==REEF ? 0xee9e36 : 0xcc7739;
  float t=(beat%65536)*.11f+kind*3,walk=!greeting && !m.wait ? .54f*sinf((m.pos.x+m.pos.z)*PI) : 0;
  bool wave=greeting || (m.wait==60 && (beat+kind*103)%172<55);
  Joint root=upright(m.pos,m.a);
  root.pos.y+=.012f*sinf(t)+walk*walk*.16f;
  Joint head=pivot(root,0,1.405f,0,.04f*sinf(t*.58f));
  // Travel coat and two rows of clasps.
  cube(l,root,0,.827f,0,.527f,.73f,.359f,coat);
  cube(l,root,0,.568f,0,.595f,.207f,.406f,coat);
  cube(l,root,0,.71f,0,.564f,.106f,.395f,leather);
  cube(l,root,0,.72f,.213f,.135f,.10f,.044f,metal);
  cube(l,root,0,1.132f,.015f,.61f,.147f,.483f,scarf);
  cube(l,root,.105f,.997f,.211f,.117f,.237f,.06f,scarf);
  if (kind==CINDER_RIFT) cube(l,root,0,.799f,.198f,.42f,.57f,.065f,0x562939);
  if (kind==JADE_HILLS || kind==FEN) {
    cube(l,root,0,.838f,-.294f,.55f,.401f,.30f,0xbc7132);
    cube(l,root,0,1.014f,-.294f,.588f,.074f,.345f,0xfad071);
    cube(l,root,.12f,1.14f,-.34f,.218f,.271f,.126f,0x76b451);
  }
  for(int a=-1;a<=1;a+=2) {
    Joint leg=pivot(root,.14f*a,.5f,0,walk*a);
    cube(l,leg,0,-.213f,0,.223f,.417f,.255f,0x263044);
    cube(l,leg,0,-.405f,.04f,.237f,.19f,.341f,leather);
    cube(l,leg,0,-.328f,.05f,.243f,.064f,.353f,metal);
    cube(l,root,.19f*a,.897f,.205f,.049f,.052f,.047f,GOLD);
    Joint arm=pivot(root,.344f*a,1.052f,0,a==1 && wave ? 2.07f+.25f*sinf(2*t) : .17f-walk*a);
    if (a==1 && wave) arm=bank(arm,.55f+.31f*cosf(1.8f*t));
    cube(l,arm,0,-.165f,0,.177f,.45f,.263f,coat);
    cube(l,arm,0,-.343f,0,.201f,.112f,.27f,scarf);
    cube(l,arm,0,-.488f,0,.166f,.193f,.228f,skin);
    if (a==1) continue;
    if (kind==FEN) {
      Joint oar=bank(arm,.107f);
      cube(l,oar,0,-.2f,.156f,.078f,1.42f,.064f,leather);
      cube(l,oar,0,.495f,.156f,.21f,.413f,.076f,0xe1a753);
    } else if (kind==SAFFRON || kind==CINDER_RIFT) {
      cube(l,arm,0,-.36f,.134f,.07f,.53f,.093f,metal);
      cube(l,arm,0,-.121f,.15f,.16f,.154f,.36f,kind==SAFFRON ? GOLD : 0x432e43);
      cube(l,arm,0,-.122f,.343f,.123f,.11f,.048f,kind==SAFFRON ? TEAL : metal);
    } else {
      cube(l,arm,0,-.581f,.19f,.238f,.28f,.192f,metal);
      cube(l,arm,0,-.581f,.19f,.256f,.179f,.215f,kind==REEF ? TEAL : 0xffda65);
    }
  }
  cube(l,head,0,0,0,.5f,.464f,.443f,skin);
  cube(l,head,0,.202f,-.046f,.55f,.161f,.469f,hair);
  cube(l,head,0,-.05f,-.201f,.519f,.364f,.159f,hair);
  cube(l,head,0,-.113f,.232f,.118f,.036f,.048f,0x723336);
  for(int side=-1;side<=1;side+=2) {
    cube(l,head,.232f*side,.072f,-.024f,.112f,.275f,.409f,hair);
    if (kind==JADE_HILLS || kind==FEN) {
      Joint braid=pivot(head,.245f*side,.037f,.052f,.136f*sinf(t+side));
      cube(l,braid,0,-.193f,0,.114f,.434f,.128f,hair);
      cube(l,braid,0,-.328f,0,.144f,.074f,.135f,scarf);
    }
    float blink=(beat+kind*23)%105<4 ? .023f : .092f;
    cube(l,head,.11f*side,.025f,.226f,.08f,blink,.021f,INK);
    if(blink>.03f) cube(l,head,.11f*side-.013f,.045f,.24f,.026f,.026f,.014f,WHITE);
    cube(l,head,.123f*side,.109f,.23f,.129f,.036f,.027f,hair);
  }
  if (keeperDress) return; // They bring their own headgear.
  if (kind==FEN || kind==JADE_HILLS) {
    cube(l,head,0,.245f,0,.822f,.072f,.729f,kind==FEN ? 0xffca69 : 0x3d7049);
    cube(l,head,0,.32f,0,.532f,.121f,.52f,kind==FEN ? 0xca7040 : 0x73ad39);
    cube(l,head,-.157f,.367f,.196f,.19f,.113f,.16f,PINK);
    cube(l,head,-.155f,.36f,.284f,.074f,.071f,.038f,WHITE);
    if (kind==JADE_HILLS) {
      Joint stem=bank(head,.43f+.15f*sinf(t));
      cube(l,stem,.13f,.444f,0,.3f,.081f,.109f,0x9bde62);
    }
  } else if (kind==REEF) {
    cube(l,head,0,.065f,-.046f,.658f,.63f,.57f,metal);
    cube(l,head,0,.057f,.22f,.554f,.467f,.14f,leather);
    cube(l,head,0,.057f,.284f,.472f,.356f,.08f,0x155378);
    cube(l,head,-.093f,.145f,.334f,.183f,.05f,.023f,TEAL);
    for (int a=-1;a<=1;a+=2) {
      cube(l,head,a*.097f,.021f,.335f,.047f,.082f,.027f,WHITE);
      cube(l,head,a*.342f,0,0,.084f,.224f,.235f,0x474165);
    }
    cube(l,head,0,.389f,0,.245f,.126f,.25f,0x814a32);
    cube(l,head,0,.423f,.128f,.164f,.076f,.048f,TEAL);
  } else if(kind==SAFFRON) {
    cube(l,head,0,.254f,0,.644f,.168f,.535f,coat);
    cube(l,head,0,.363f,-.03f,.411f,.108f,.411f,0xfb8044);
    cube(l,head,0,.248f,.299f,.162f,.178f,.082f,GOLD);
    cube(l,head,0,.249f,.347f,.076f,.104f,.034f,TEAL);
  } else {
    bool snow=kind==GLACIER;
    cube(l,head,0,.26f,0,.638f,.206f,.556f,snow ? WHITE : hair);
    for(int a=-1;a<=1;a+=2) {
      float y=snow ? .02f : .218f;
      cube(l,head,.135f*a,y,.27f,.245f,.21f,.084f,leather);
      cube(l,head,.135f*a,y,.32f,.185f,.154f,.044f,snow ? 0x4f9cff : 0xe46d42);
      cube(l,head,.135f*a-.024f,y+.02f,.36f,.08f,.044f,.028f,WHITE);
      if (snow) cube(l,head,.28f*a,.056f,0,.133f,.356f,.42f,WHITE);
    }
    cube(l,head,0,.408f,-.044f,.16f,.14f,.161f,snow ? coat : scarf);
  }
}
static void dock_people(Player *cam) {
  if (!harbors()) return;
  Lens l=lens(cam);
  for(int i=0;i<SHORES;i++) {
    Mob m=s.cloud.guide[i];
    V d=add(m.pos,mul(l.eye,-1));
    float z=dot(l.forward,d);
    if(z<-.5f || z>farclip || fabsf(dot(l.right,d))>view_span(z)+2 || fabsf(dot(l.up,d))>view_span(z)+3) continue;
    if (finder) subject_tag(STUDY_MERCHANT);
    actorStep=!hd && z<5 ? 2 : 0;
    guide_model(l,m,port_kind(i),s.tick,false);
    actorStep=0;
  }
}
