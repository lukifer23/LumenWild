#pragma once
// The same little rigs sit on a solid vault or a shelf, appear in the
// register and talk to the player. Locomotion remains on the desk tile.
static const char *const tradeTitle[LODGERS]={"RIVER OTTER","BELL BAT","TAILOR FINCH","GARDEN TOAD"};
static const D lodgeFur[LODGERS]={0xb96037,0x574678,0xe04135,0x56a952};
static void lodge_pose(Lens l,Joint base,int j,float t,bool portrait,bool detail,bool talking) {
  float clock=t*.083f+j*2.1f;
  bool music=!portrait && hears_box(base.pos,.54f);
  float beat=music ? houseBeat.pulse : 0;
  float sway=music ? houseBeat.sway : sinf(clock*.68f)*.36f;
  float blink=fmodf(t+31*j,104+j*13)<4;
  float chat=talking ? fabsf(sinf(t*.46f)) : 0;
  float nod=.009f*sinf(clock)+.036f*beat;
  float wave=(talking ? .44f : .16f)+.29f*beat;
  bool master=s.guests[j].orders>=HOME_ORDERS;
  D fur=lodgeFur[j],scarf=lodgeHue[j],dark=lit(fur,150);
  D cheek=((D[]){0xffcb8a,0xab96c8,0xffeab5,0xfbe898})[j];
  D eye=0x17172c;
  Joint body=bank(pivot(base,0,.105f+nod,0,0),sway*.102f);
  Joint head=bank(pivot(body,0,j==NOLL ? .44f : .494f,.012f,.042f*sinf(clock*.71f)-.09f*beat),-.136f*sway);
  for(int dir=-1;dir<=1;dir+=2) {
    cube(l,base,.137f*dir,.057f,.073f,.181f,.108f,.265f,j==BRIO ? 0xff972f : dark);
    if(detail) cube(l,base,.137f*dir,.088f,.18f,.14f,.045f,.071f,j==BRIO ? GOLD : cheek);
    if(j==NOLL) {
      Joint wing=bank(pivot(body,dir*.155f,.291f,-.032f,.102f*sinf(clock)),dir*(beat*.52f-.33f));
      cube(l,wing,dir*.102f,-.016f,0,.176f,.249f,.147f,0x332757);
      if(detail) {
        cube(l,wing,dir*.091f,-.037f,.067f,.132f,.181f,.036f,0x83539c);
        cube(l,wing,dir*.176f,.059f,0,.066f,.172f,.111f,0xaf79d6);
      }
    } else {
      Joint arm=bank(pivot(body,dir*.189f,.246f,.018f,-.36f-.38f*beat),
                     dir*(.24f+wave*(dir>0 ? sinf(t*.23f) : cosf(clock))));
      cube(l,arm,0,-.08f,0,.102f,.21f,.146f,dark);
      if(detail) cube(l,arm,0,-.176f,.028f,.105f,.081f,.134f,j==BRIO ? 0x233351 : cheek);
    }
  }
  if(j==RILL) {
    Joint tail=bank(pivot(body,0,.061f,-.15f,.22f),sway*.33f);
    cube(l,tail,.041f,.016f,-.092f,.184f,.14f,.21f,dark);
  }
  cube(l,body,0,.169f,0,.354f,.357f,.308f,fur);
  cube(l,body,0,.155f,.133f,.255f,.246f,.092f,cheek);
  cube(l,body,0,.322f,.008f,.427f,.086f,.365f,scarf);
  if(detail) {
    cube(l,body,.1f,.223f,.205f,.089f,.191f,.045f,lit(scarf,213));
    cube(l,body,.102f,.138f,.23f,.09f,.028f,.024f,WHITE);
    Joint clasp=bank(pivot(body,-.064f,.278f,.211f,0),PI*.25f);
    cube(l,clasp,0,0,0,.094f,.094f,.042f,master ? GOLD : dark);
    if(master) cube(l,clasp,0,0,.024f,.049f,.049f,.014f,WHITE);
  }
  // Distinct silhouettes and facial animation even when idle.
  cube(l,head,0,0,0,j==CRESS ? .539f : .455f,.338f,.356f,fur);
  for(int dir=-1;dir<=1;dir+=2) {
    if(j==RILL) {
      cube(l,head,dir*.206f,.19f,-.044f,.151f,.157f,.124f,dark);
      if(detail) cube(l,head,dir*.207f,.199f,.032f,.09f,.092f,.032f,0xff9a79);
      cube(l,head,dir*.071f,-.076f,.208f,.164f,.126f,.13f,cheek);
      if(detail) {
        Joint whisker=bank(pivot(head,dir*.208f,-.072f,.198f,0),dir*.11f);
        cube(l,whisker,0,0,0,.166f,.014f,.018f,0xffdfaa);
        cube(l,whisker,0,-.038f,0,.119f,.013f,.017f,0xedb47c);
      }
    } else if(j==NOLL) {
      Joint ear=bank(pivot(head,dir*.144f,.133f,-.04f,0),-dir*(.208f+.081f*sinf(clock*1.6f)));
      cube(l,ear,0,.081f,0,.141f,.24f,.144f,dark);
      cube(l,ear,0,.074f,.068f,.085f,.18f,.043f,0xf287a7);
      if(detail) cube(l,ear,0,.2f,0,.077f,.058f,.093f,fur);
      cube(l,head,dir*.055f,-.12f,.207f,.029f,.085f,.061f,WHITE);
    } else if(j==BRIO) {
      cube(l,head,dir*.149f,-.009f,.134f,.176f,.174f,.13f,cheek);
      cube(l,head,dir*.204f,.096f,.127f,.119f,.08f,.119f,0x293855);
      if(detail) cube(l,head,dir*.164f,-.066f,.2f,.068f,.027f,.029f,0xf49569);
    } else {
      cube(l,head,dir*.152f,.144f,.044f,.174f,.18f,.226f,fur);
      cube(l,head,dir*.152f,.145f,.144f,.134f,.138f,.093f,0xffd450);
      if(detail) {
        cube(l,head,dir*.178f,-.046f,.179f,.115f,.048f,.024f,0xed7b64);
        cube(l,head,dir*.24f,.025f,-.031f,.062f,.057f,.069f,0xadd242);
      }
    }
    float x=dir*(j==CRESS ? .153f : .123f),y=j==CRESS ? .147f : .037f;
    float z=j==BRIO ? .203f : .189f;
    cube(l,head,x,y,z,.062f,blink ? .018f : .086f,.03f,eye);
    if(detail && !blink) cube(l,head,x-.01f,y+.018f,z+.019f,.028f,.032f,.012f,WHITE);
  }
  if(j==RILL) {
    cube(l,head,0,-.014f,.268f,.1f,.057f,.074f,eye);
    if(detail) cube(l,head,0,-.129f-.022f*chat,.249f,.073f,.033f,.051f,0x5a2727);
  } else if(j==NOLL) {
    cube(l,head,0,-.052f,.19f,.15f,.074f,.092f,0xff8396);
    cube(l,head,0,-.122f-.021f*chat,.182f,.074f,.034f,.075f,eye);
  } else if(j==BRIO) {
    cube(l,head,0,-.015f,.233f,.15f,.072f,.146f,GOLD);
    cube(l,head,0,-.077f-.039f*chat,.219f,.119f,.065f,.139f,0xfb7b29);
    Joint tuft=pivot(head,0,.139f,-.021f,.63f+beat*.24f);
    cube(l,tuft,0,.051f,0,.106f,.21f,.114f,0xff674a);
    if(detail) cube(l,tuft,0,.151f,0,.103f,.056f,.107f,GOLD);
  } else {
    cube(l,head,0,-.052f,.18f,.282f,.021f+.026f*chat,.047f,eye);
    cube(l,head,0,-.131f-.02f*chat,.097f,.392f,.098f,.222f,cheek);
    if(detail) {
      Joint petal=bank(pivot(head,-.212f,.234f,.038f,.23f),.5f);
      cube(l,petal,0,0,0,.134f,.039f,.206f,0x5fd68a);
      cube(l,petal,0,.063f,0,.123f,.106f,.108f,0xff6e98);
    }
  }
}
static void lodge_scene(Player *cam) {
  Lens l=lens(cam);
  for(int j=0;j<LODGERS;j++) if(s.guests[j].desk) {
    V q=perch(s.guests[j].desk),d=add(q,mul(l.eye,-1));
    float z=dot(l.forward,add(d,v(0,.45f,0)));
    if(z<-.61f || z>farclip || fabsf(dot(d,l.right))>view_span(z)*.821f+.92f ||
       fabsf(dot(d,l.up)+.45f*l.up.y)>view_span(z)*.616f+.94f) continue;
    // Look up from the desk at the visitor. Keep the animation under
    // one block wide so a low roof or side wall still clips correctly.
    float t=(s.tick%86400)+poseFraction-1;
    float a=atan2f(-d.x,d.z)+.14f*sinf(t*.041f+j);
    actorStep=!hd && z<4 ? 2 : 0;
    if(finder) subject_tag(-1);
    lodge_pose(l,upright(q,a),j,t,false,z<9,false);
    actorStep=0;
  }
}
static void lodge_coat(Lens l,Joint head,Joint root,bool detail) {
  // Piped cap, embroidered lapels and a brass key.
  cube(l,head,0,.223f,-.021f,.648f,.178f,.619f,0x963444);
  cube(l,head,0,.164f,.122f,.662f,.055f,.531f,0x562641);
  cube(l,head,0,.234f,.287f,.665f,.038f,.019f,GOLD);
  if(!detail) return;
  Joint badge=bank(pivot(head,0,.236f,.314f,0),PI*.25f);
  cube(l,badge,0,0,0,.103f,.103f,.047f,GOLD);
  for(int side=-1;side<=1;side+=2) {
    Joint lapel=bank(pivot(root,.125f,1.081f,.21f,0),side*.466f);
    cube(l,lapel,0,0,0,.108f,.312f,.041f,0xffedc7);
    cube(l,lapel,side*.048f,0,.029f,.025f,.318f,.019f,GOLD);
  }
  cube(l,root,-.126f,.878f,.226f,.046f,.215f,.038f,GOLD);
  cube(l,root,-.096f,.792f,.225f,.077f,.046f,.045f,GOLD);
  cube(l,root,-.126f,.987f,.229f,.114f,.101f,.046f,GOLD);
  cube(l,root,-.126f,.987f,.254f,.051f,.046f,.018f,INK);
}
