#pragma once
#include "seagrass.h"
// The shell rides a short rolling joint. The chin and each paddle have
// their own hinge. Local +Z points down the direction of travel.
// Keep the mother's colour on the muzzle and paddles. Read siblings
// from the large scutes and from one, two or three gold shell marks.
static D scutes(int style,int member) {
  static const D pattern[][YOUNG]={
    {0xff9161,0x9ee756,0x70c4ff}, {0xffda72,0xff9e39,0xe37293},
    {0xbcde44,0x44cca6,0xffb961}, {0x769aff,0xd7faff,0x6df3bf},
    {0xe4e76a,0x4cde89,0xd687ed}, {0x979aff,0xff8f54,0xffce4b},
    {0xffa383,0xf064ad,0xffcee5}
  };
  _Static_assert(LEN(pattern)==LEN(shellColors),"shell colours for all shores");
  return member ? pattern[style][member-1] : shellColors[style];
}
static void terrapin_model(Lens l,Joint root,int style,int member,float beat,float size,bool detail) {
  D accent=scutes(style,member),skin=mix(0x249270,shellColors[style],92);
  D ridge=mix(0x153247,accent,member ? 142 : 98),honey=0xffd88c,belly=0xf8c47b;
  root.right=mul(root.right,size);root.up=mul(root.up,size);root.forward=mul(root.forward,size);
  Joint j=bank(root,.05f*sinf(beat));
  cube(l,j,0,-.044f,-.068f,.91f,.251f,.925f,belly);
  cube(l,j,0,.038f,-.082f,1.04f,.14f,1.015f,ridge);
  cube(l,j,0,.131f,-.082f,.87f,.139f,.84f,accent);
  cube(l,j,0,.217f,-.082f,.619f,.106f,.605f,member ? mix(accent,ridge,118) : ridge);
  if(detail) {
    // A little gold mosaic on the adult, one to three dots on the young.
    if(!member) {
      cube(l,j,0,.277f,-.08f,.22f,.027f,.39f,honey);
      cube(l,j,0,.281f,-.08f,.4f,.027f,.174f,honey);
      cube(l,j,0,.304f,-.08f,.131f,.026f,.131f,0xffffda);
    } else for(int i=0;i<member;i++) cube(l,j,(i-(member-1)*.5f)*.195f,.28f,-.08f,.13f,.03f,member==1 ? .365f : .193f,0xffffc4);
    for(int a=-1;a<=1;a+=2) for(int z=-1;z<=1;z++)
      cube(l,j,.373f*a,.202f,-.082f+z*.254f,.106f,.03f,.185f,ridge);
    cube(l,j,0,-.046f,-.621f,.15f,.106f,.206f,skin);
  }
  Joint chin=pivot(j,0,.017f,.42f,.19f+.121f*sinf(beat*.46f));
  cube(l,chin,0,.023f,.13f,.473f,.394f,.437f,skin);
  cube(l,chin,0,-.069f,.335f,.37f,.133f,.134f,0xffdf9a);
  if(detail) {
    cube(l,chin,0,-.095f,.402f,.223f,.022f,.014f,0x92573c);
    cube(l,chin,0,.128f,.329f,.13f,.061f,.056f,accent);
  }
  for(int side=-1;side<=1;side+=2) {
    float blink=fmodf(beat+2.f*member,25.f)<.5f;
    float h=blink ? .027f : .132f;
    cube(l,chin,.186f*side,.066f,.316f,.133f,h,.111f,0x102237);
    if(!blink && detail) cube(l,chin,.164f*side,.101f,.374f,.047f,.046f,.024f,WHITE);
    if(detail) cube(l,chin,.242f*side,-.039f,.238f,.021f,.051f,.104f,0xff9c77);
    float sweep=sinf(beat+side*.16f);
    Joint wing=bank(pivot(j,.411f*side,-.052f,.104f,.15f*sweep),side*(.48f*sweep-.22f));
    cube(l,wing,.131f*side,-.018f,.02f,.364f,.112f,.271f,skin);
    if(detail) cube(l,wing,.285f*side,-.019f,-.045f,.089f,.083f,.2f,accent);
    Joint fin=pivot(j,side*.293f,-.078f,-.421f,-.25f*sweep);
    cube(l,fin,.064f*side,0,-.161f,.235f,.102f,.295f,skin);
  }
}
static void shell_bubbles(Lens l,V q,float beat,bool wet,float far,D tint) {
  if(!fish_visible(l,q,far)) return;
  Joint base=upright(q,0);
  for(int i=0;i<4;i++) {
    float f=fmodf(beat*.018f+i*.25f,1);
    float w=.033f+.035f*f;
    D col=i&1 ? tint : 0xb3fbff;
    V a=v(.142f*sinf(11*f+i),wet ? .2f+f*1.45f : .076f+.28f*f,.117f*cosf(5*f+i));
    if(wet && get(add(q,a))!=SEA) continue;
    cube(l,base,a.x,a.y,a.z,w,w,w,col);
    if(i<3 && wet && f>.32f) cube(l,base,a.x-.02f,a.y+.02f,a.z+.006f,.031f,.026f,.032f,WHITE);
  }
  if(!wet) for(int n=0;n<8;n++) {
    float a=n*(PI/4),r=.16f+.36f*fmodf(beat*.023f,1);
    cube(l,base,r*sinf(a),.023f,r*cosf(a),.062f,.024f,.06f,tint);
  }
}
static float swim_heading(int c,int dir) {
  int forward=dir==0 ? -1 : dir==1 ? 1 : 0;
  int cross=dir==2 ? -1 : dir==3 ? 1 : 0;
  return c==1 ? atan2f(cross,-forward) : atan2f(forward,-cross);
}
static void cove_scene(Player *cam) {
  Lens l=lens(cam);
  bool wet=get(l.eye)==SEA;
  float t=angling_time();
  for(int c=0;c<COVES;c++) {
    if(!cove_exists(&s,c)) continue;
    int u=64,d=pool_start(c)+10;
    if(fabsf(l.eye.x-pool_x(c,u,d))>=32 || fabsf(l.eye.z-pool_z(c,u,d))>=32 ||
       fabsf(l.eye.y-pool_top(c))>17) continue;
    if(wet && in_cove(c,l.eye,7.5f)) cove_grass(l,c,t);
    int style=kin_style(c);
    if(wet && home_count(&s,c)==YOUNG) {
      V nest=pool_pos(c,s.reef.den[c]);
      // Twin plumes rise along the two rear corners of the protected
      // pool. The foreground stays clear for the three returning young.
      for(int a=-1;a<=1;a+=2) {
        V q=add(nest,v(.86f*a,-1.51f,-.92f));
        shell_bubbles(l,q,t+a*11+16,true,8,0xffe498);
      }
    }
    for(int j=0;j<=YOUNG;j++) {
      D col=scutes(style,j);
      V q;
      if(!turtle_at(c,j,poseFraction,&q)) continue;
      float clock=t+57*j+31*c;
      if(!wet && j) {
        if(reunited(c,j)) continue;
        if(open_column(c,q)) shell_bubbles(l,v(q.x,pool_top(c)+1,q.z),clock,false,13,col);
        continue;
      }
      if(!fish_visible(l,q,wet ? 10 : 17)) continue;
      float range=dist(l.eye,q);
      if(range<.27f) continue;
      int leader=j ? leading(escort_id(c,j)) : -1;
      float beat=clock*.126f;
      float yaw=j ? 2.13f*j+.34f*sinf(.28f*beat) : (c==1 ? 2.48f : c ? -2.5f : -.92f)+.144f*sinf(.3f*beat);
      float tilt=0;
      if(leader>=0) {
        const Escort *e=s.reef.lead+leader;
        int last=(int)e->facing-1;
        V a=s.p[leader].pos;
        if(last>=0) yaw=last<4 ? swim_heading(c,last) : atan2f(a.x-q.x,q.z-a.z);
        if(e->phase) {
          int side=stroke_side(e);
          float f=limit((e->phase+poseFraction-1)/SHELL_STEPS,0,1);
          float k=f*f*(3-2*f);
          float end=side<4 ? swim_heading(c,side) : atan2f(a.x-q.x,q.z-a.z);
          yaw+=remainderf(end-yaw,2*PI)*k;
          float pull=sinf(PI*f);
          if(side>=4) tilt=(side==4 ? .74f : -.74f)*pull;
          beat+=1.34f*pull;
        }
      }
      q.y+=j ? .026f*sinf(.535f*beat) : .438f+.028f*sinf(.58f*beat);
      Joint root=pivot(upright(q,yaw),0,0,0,tilt);
      actorStep=!hd && range<3.65f ? 2 : 0;
      terrapin_model(l,root,style,j,beat,j ? .362f : .94f,range<(j ? 5.5f : 9));
      actorStep=0;
      if(wet && j && !reunited(c,j)) shell_bubbles(l,q,clock,true,9,col);
    }
  }
}
