#pragma once
// The field guide and the courts draw the same articulated creatures.
// The bright heart sits inside the hittable torso in every pose. Wings,
// streamers and antlers are decorative and fold in during recovery.
static void keeper_model(Lens l,V q,float yaw,int i,float t,int stage,int timer,int flash) {
  const Keeper *k=keepers+i;
  float charge=stage==WINDUP ? 1-timer/(float)charge_time[i] : 0;
  float fire=stage==RELEASING ? timer/(float)cast_time[i] : 0;
  float weak=stage==WEAK ? sinf(PI*timer/40.f) : 0;
  float wave=sinf(t*.16f),step=sinf(t*.32f),rise=wave*.046f+charge*.074f-.13f*weak;
  float hurt=limit((flash-2)*.17f,0,1);
  Joint j=upright(add(q,v(0,.88f+rise,0)),yaw);
  j=pivot(j,0,0,0,.16f*charge-.16f*fire-.15f*weak+.13f*hurt);
  D coat=mix(k->coat,0xff6862,fl(177*hurt));
  D trim=mix(k->trim,WHITE,fl(138*hurt));
  D glow=stage==WEAK ? GOLD : stage==WINDUP ? mix(k->glow,0xff6046,fl(240*charge)) : k->glow;
  D edge=lit(coat,155);
  float blink=cosf(t*.098f)>.982f || weak>.83f ? .21f : 1;
  if (i==FROST) {
    // A leaping spirit with two split, crystalline racks.
    cube(l,j,0,-.21f,-.03f,.55f,.51f,.78f,coat);
    cube(l,j,0,-.38f,-.02f,.42f,.18f,.69f,trim);
    cube(l,j,0,-.15f,-.439f,.18f,.25f,.11f,glow);
    Joint neck=pivot(j,0,-.12f,.18f,.15f*step-.26f*weak);
    cube(l,neck,0,.18f,.038f,.379f,.47f,.33f,coat);
    cube(l,neck,0,.38f,.078f,.49f,.373f,.406f,coat);
    cube(l,neck,0,.308f,.329f,.307f,.169f,.19f,trim);
    cube(l,neck,0,.35f,.424f,.215f,.09f,.052f,INK);
    cube(l,neck,0,.473f,.272f,.117f,.11f,.052f,glow);
    for (int side=-1;side<=1;side+=2) {
      cube(l,neck,side*.163f,.41f,.28f,.117f,.108f,.04f,INK);
      cube(l,neck,side*.146f,.41f,.308f,.054f,.068f*blink,.021f,WHITE);
      Joint crown=bank(pivot(neck,side*.16f,.54f,.012f,.12f),-side*(.36f+.1f*charge));
      cube(l,crown,0,.122f,0,.075f,.3f,.09f,trim);
      cube(l,crown,-side*.071f,.237f,0,.182f,.066f,.08f,trim);
      cube(l,crown,-side*.143f,.292f,0,.055f,.15f,.072f,glow);
      cube(l,crown,side*.08f,.135f,0,.204f,.069f,.087f,trim);
      cube(l,crown,side*.17f,.208f,0,.065f,.206f,.072f,glow);
      cube(l,crown,side*.128f,-.056f,-.028f,.203f,.081f,.157f,glow);
      cube(l,j,side*.28f,-.18f,.025f,.047f,.082f,.49f,glow);
      for (int front=-1;front<=1;front+=2) {
        Joint leg=pivot(j,side*.181f,-.34f,front*.241f,side*front*.27f*step+.39f*charge);
        cube(l,leg,0,-.166f,0,.121f,.352f,.153f,edge);
        cube(l,leg,0,-.368f,.018f,.143f,.11f,.195f,glow);
      }
    }
  } else if (i==ECHO) {
    // Twin facial discs and a three-flight feather fan.
    cube(l,j,0,-.08f,-.02f,.6f,.76f,.493f,edge);
    cube(l,j,0,-.133f,.16f,.5f,.56f,.25f,coat);
    cube(l,j,0,.326f,.05f,.764f,.49f,.53f,coat);
    for (int side=-1;side<=1;side+=2) {
      cube(l,j,side*.17f,.323f,.312f,.316f,.312f,.081f,trim);
      cube(l,j,side*.17f,.323f,.359f,.231f,.229f,.044f,INK);
      cube(l,j,side*.152f,.315f,.388f,.149f,.153f*blink,.038f,glow);
      if (blink>.5f) cube(l,j,side*.152f,.316f,.415f,.061f,.12f,.027f,edge);
      Joint ear=bank(pivot(j,side*.236f,.504f,.254f,0),-.39f*side);
      cube(l,ear,0,.066f,0,.121f,.26f,.201f,trim);
      cube(l,ear,-side*.09f,-.023f,.106f,.354f,.081f,.12f,coat);
      cube(l,j,side*.142f,-.469f,.082f,.164f,.147f,.242f,GOLD);
      Joint wing=bank(pivot(j,side*.321f,.076f,0,.14f),side*(.46f*step+.57f*charge-.32f-weak));
      cube(l,wing,side*.123f,0,0,.29f,.259f,.323f,coat);
      for(int n=0;n<3;n++) {
        float length=.28f+.088f*n;
        cube(l,wing,side*(.245f+length/2),.112f-n*.135f,0,length,.133f,.205f, n==1 ? edge : coat);
        cube(l,wing,side*(.25f+length),.112f-n*.135f,0,.098f,.126f,.189f,n==1 ? glow : trim);
      }
    }
    cube(l,j,0,.21f,.383f,.116f,.17f,.143f,GOLD);
    cube(l,j,0,-.279f,.283f,.29f,.079f,.058f,trim);
  } else if (i==PEARL) {
    // Segmented fins lead the tail by one beat.
    j=bank(j,.105f*cosf(t*.118f));
    cube(l,j,0,.009f,-.05f,.72f,.477f,.75f,coat);
    cube(l,j,0,-.183f,.007f,.63f,.208f,.741f,trim);
    cube(l,j,0,.189f,.018f,.52f,.227f,.481f,edge);
    cube(l,j,0,.33f,-.081f,.273f,.147f,.25f,glow);
    for (int side=-1;side<=1;side+=2) {
      cube(l,j,side*.225f,.066f,.336f,.199f,.145f,.094f,INK);
      cube(l,j,side*.211f,.071f,.396f,.119f,.086f*blink,.05f,WHITE);
      Joint wing=pivot(j,side*.31f,0,-.012f,0);
      for(int n=0;n<4;n++) {
        wing=bank(wing,side*(.345f*sinf(t*.235f-n*.6f)+.237f*charge-.17f*weak));
        cube(l,wing,side*.107f,0,0,.24f,.21f-n*.029f,.692f-n*.131f,coat);
        cube(l,wing,side*.105f,.037f,.342f-.065f*n,.23f,.159f-n*.021f,.089f,n%2 ? glow : trim);
        if(n<3) cube(l,wing,side*.103f,.105f,-.07f,.115f,.061f,.12f,glow);
        wing=pivot(wing,side*.211f,0,-.022f,0);
      }
      Joint horn=pivot(j,side*.277f,-.217f,.315f,-.41f-.21f*step);
      cube(l,horn,0,0,.127f,.112f,.106f,.33f,trim);
    }
    Joint tail=pivot(j,0,0,-.344f,-.32f);
    for(int n=0;n<6;n++) {
      tail=pivot(tail,0,0,-.137f,.249f*sinf(t*.23f-n*.57f));
      cube(l,tail,0,0,0,.225f-.02f*n,.159f,.201f,n==5 ? glow : edge);
    }
  } else {
    // Heavy bark plates, a crown of buds and separately swinging roots.
    cube(l,j,0,-.137f,0,.67f,.829f,.635f,edge);
    cube(l,j,0,.265f,0,.599f,.6f,.579f,coat);
    cube(l,j,0,.22f,.273f,.54f,.362f,.14f,0x824237);
    for (int side=-1;side<=1;side+=2) {
      Joint brow=bank(pivot(j,side*.134f,.344f,.31f,0),.29f*side);
      cube(l,brow,0,0,.022f,.277f,.112f,.159f,trim);
      cube(l,brow,0,-.106f,.023f,.112f,.096f*blink,.108f,glow);
      cube(l,j,side*.259f,.596f,-.061f,.137f,.23f,.23f,trim);
      cube(l,j,side*.259f,.7f,-.061f,.096f,.084f,.139f,glow);
      Joint arm=bank(pivot(j,side*.349f,.098f,0,.26f*wave+.85f*fire),side*(.2f+.95f*charge));
      cube(l,arm,side*.083f,-.117f,0,.25f,.449f,.349f,coat);
      cube(l,arm,side*.083f,-.33f,.01f,.265f,.099f,.35f,trim);
      cube(l,arm,side*.083f,-.481f,.055f,.305f,.253f,.4f,0x904032);
      cube(l,arm,side*.083f,-.481f,.26f,.105f,.106f,.066f,glow);
      for (int z=-1;z<=1;z+=2) {
        Joint toe=pivot(j,side*.18f,-.456f,z*.166f,.33f*wave*side*z);
        cube(l,toe,0,-.102f,0,.175f,.348f,.193f,coat);
        cube(l,toe,0,-.28f,.05f,.182f,.071f,.236f,trim);
      }
    }
    cube(l,j,0,.495f,0,.713f,.133f,.713f,trim);
    cube(l,j,0,.641f,0,.127f,.224f,.161f,glow);
  }
  float z=i==FROST ? .395f : i==ECHO ? .317f : i==PEARL ? .394f : .345f;
  Joint heart=bank(pivot(j,0,-.064f,z,0),PI*.25f);
  float w=.144f+.024f*wave+.073f*charge+.065f*weak;
  cube(l,heart,0,0,0,w+.059f,w+.059f,.086f,edge);
  cube(l,heart,0,0,.046f,w,w,.083f,glow);
  cube(l,heart,0,0,.09f,w*.51f,w*.51f,.045f,WHITE);
}
