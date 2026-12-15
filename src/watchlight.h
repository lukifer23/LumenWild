#pragma once
// Decorate the two solid lamp cells. Small sparks and the dial are
// camera-depth tested, just like the bodies whose hits drive them.
static void watch_light(Lens l) {
  LanternWatch *w=&watchRun;
  if(!on_watch() || w->choosing) return;
  float time=(s.tick%2160+poseFraction-1)*(PI/54);
  D hue=w->eclipse ? 0xff628e : watchSites[w->site].light;
  V center=watch_center();
  center.y=RING_Y;
  V offset=add(center,mul(l.eye,-1));
  if(dot(offset,l.forward)>-1 && dist(center,l.eye)<farclip) {
    Joint post=upright(center,0);
    float d=dot(offset,offset);
    actorStep=!hd && d<14 ? 2 : 0;
    D rim=w->hit ? PINK : w->restore ? TEAL : w->eclipse ? 0xda4881 : 0xd48d50;
    cube(l,post,0,.11f,0,1.07f,.21f,1.07f,0x182845);
    cube(l,post,0,.93f,0,1.06f,.18f,1.06f,rim);
    for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2)
      cube(l,post,.46f*a,1.47f,.46f*b,.118f,.99f,.118f,0x4f2a47);
    cube(l,post,0,1.94f,0,1.07f,.16f,1.07f,rim);
    cube(l,post,0,2.03f,0,.88f,.09f,.88f,0x273451);
    // The dial faces out from all four sides. Only draw visible faces.
    for(int a=0;a<4;a++) {
      Joint face=upright(center,PI*.5f*a);
      if(dot(face.forward,offset)>-.48f) continue;
      cube(l,face,0,.53f,.51f,.96f,.49f,.04f,0x152234);
      for(int k=0;k<WATCH_HEALTH;k++) {
        bool lit=k<w->health;
        cube(l,face,(k-2.5f)*.143f,.53f,.54f,.097f,lit ? .29f : .125f,.04f,
             lit ? (w->restore ? TEAL : GOLD) : 0x693356);
      }
    }
    if(w->health) {
      V q=add(center,v(0,2.48f+.065f*sinf(time*2),0));
      Joint jewel=bank(upright(q,time),PI/4);
      cube(l,jewel,0,0,0,.39f,.39f,.39f,w->hit ? PINK : hue);
      for(int j=-1;j<=1;j+=2) {
        cube(l,jewel,.26f*j,0,0,.15f,.08f,.08f,WHITE);
        cube(l,jewel,0,.26f*j,0,.08f,.15f,.08f,WHITE);
      }
      for(int k=0;k<10;k++) {
        float a=k*2.4f+time*2;
        V spark=add(q,v(.51f*cosf(a),.36f*sinf(a*.5f),.51f*sinf(a)));
        speck(l,spark,.048f,k%2 ? GOLD : hue,209);
      }
    }
    actorStep=0;
  }
  for(int j=0;j<WATCH_SLOTS;j++) {
    if (w->gates[j]) {
      V q=watch_marker(j);
      q.y+=1.54f+.15f*sinf(time*2);
      D c=j&1 ? 0xff953e : 0xda73ff;
      Joint seal=bank(upright(q,time),PI/4);
      cube(l,seal,0,0,0,.53f,.53f,.53f,c);
      if(w->eclipse) {
        for(int a=-1;a<=1;a+=2) {
          cube(l,seal,0,.41f*a,0,.11f,.22f,.11f,hue);
          cube(l,seal,.41f*a,0,0,.22f,.11f,.11f,hue);
        }
      }
      for(int k=0;k<7;k++) {
        float a=time*2+k*2*PI/7;
        speck(l,add(q,v(.64f*cosf(a),.22f*sinf(a),.64f*sinf(a))),.085f,WHITE,216);
      }
    } else if ((j&1) && s.crit[FIRST_WISP+j].hp && !w->taunt[j]) {
      Mob *m=s.crit+FIRST_WISP+j;
      int id=FIRST_WISP+j;
      if(dist(m->pos,center)>2.6f || !wisp_flare(id) ||
         !seeking_lamp(id,dist(m->pos,self()->pos))) continue;
      V from=spirit_center(m),toward;
      Hit h=watch_ray(id,center,&toward);
      if(h.k!=idx(RING_X,RING_Y,RING_Z)) continue;
      for(int n=0;n<5;n++) {
        float a=(n+fmodf(time*54/PI,4)*.25f)*h.t*.2f;
        speck(l,add(from,mul(toward,a)),.054f,n%2 ? WHITE : PINK,231);
      }
    }
  }
}
