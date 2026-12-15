#pragma once
// Native-scale relief icons. The top diamond and both side faces sample
// all eight texels along each block edge. Keep glass and ladders open.
static void block_badge(int x,int y,int m,bool stocked) {
  for(int i=-8;i<8;i++) {
    int peak=(i<0 ? i+8 : 7-i)/2;
    for(int j=-peak;j<=peak;j++) {
      int u=(2*j+i+8)/2,v=min(7,(2*j-i+8)/2);
      D c=tex[m][1][u+v*8];
      pixels[y+j+3][x+i]=stocked ? c : mix(c,0x161f39,123);
    }
    for(int j=0;j<8;j++) {
      int u=(i+8)%8;
      if (m==GLASS && u>0 && u<7 && j>0 && j<7 && j+u!=7) continue;
      D c=tex[m][i<0 ? 0 : 2][u+(7-j)*8];
      pixels[y+4+peak+j][x+i]=stocked ? c : mix(c,0x161f39,123);
    }
  }
}
static void berry_badge(int x,int y,int m,bool stocked) {
  D leaf=stocked ? 0x8feb72 : DIM, shade=stocked ? 0x218459 : 0x465470;
  box(x-1,y+2,2,7,shade); box(x-4,y,4,3,leaf);
  box(x+1,y+1,4,3,shade); box(x+3,y,3,2,leaf);
  if (m==BEAN) {
    for(int i=0;i<3;i++) {
      int a=x-5+i*4,b=y+6+(i==1 ? 3 : 0);
      box(a,b,3,5,stocked ? 0xc67c4a : 0x736e73);
      box(a+1,b,2,3,stocked ? GOLD : DIM);
      box(a+2,b-1,1,1,WHITE);
    }
  } else {
    bool fruit=m==FRUIT;
    D main=stocked ? fruit ? 0xffb326 : 0xef465f : 0x996c70;
    D dark=stocked ? fruit ? 0xe87035 : 0x9b2652 : 0x664158;
    if (fruit) {
      box(x-5,y+5,10,8,dark); box(x-6,y+7,12,4,dark);
      box(x-5,y+6,9,5,main); box(x-4,y+5,7,7,main);
      box(x-3,y+6,3,2,WHITE);
    } else for(int i=0;i<3;i++) {
      int a=x+(i-1)*4,b=y+(i==1 ? 9 : 4);
      box(a-2,b,4,6,dark); box(a-3,b+1,6,4,dark);
      box(a-2,b,4,4,main); box(a-3,b+1,5,2,main);
      box(a-2,b+1,2,1,stocked ? WHITE : DIM);
    }
  }
}
static void small_icon(int x,int y,int m,bool stocked) {
  if (m==BEAN || m==BUSH || m==FRUIT) berry_badge(x,y,m,stocked);
  else if (m==STEPS) {
    D c=stocked ? 0xffbe63 : 0x90755f;
    for(int i=-1;i<=1;i+=2) box(x-1+i*5,y,2,15,c);
    for(int i=0;i<4;i++) box(x-4,y+1+i*4,8,2,c);
  } else if (m==LAMP) {
    D trim=stocked ? GOLD : 0xb99b7d;
    box(x-2,y,4,3,trim); box(x-1,y+1,2,2,INK);
    box(x-6,y+3,12,2,trim); box(x-5,y+5,10,8,stocked ? 0xff762f : 0x93573f);
    box(x-3,y+5,6,7,trim); box(x-2,y+6,4,5,stocked ? WHITE : DIM);
    box(x-6,y+13,12,2,trim);
  } else if (m==FOOD) {
    box(x-7,y+6,14,6,stocked ? 0xe67837 : 0x906a55);
    box(x-5,y+4,10,6,stocked ? GOLD : DIM);
    box(x-6,y+10,12,2,stocked ? PINK : 0x975863);
    for(int i=-1;i<=1;i++) box(x+i*3-1,y+5,1,3,stocked ? 0x91441d : 0x605063);
    box(x-6,y+12,12,2,stocked ? GOLD : DIM);
  } else block_badge(x,y,m,stocked);
}
static void guardian_badges(Player *p) {
  if (!s.hunt.won) return;
  Relics *r=s.hunt.relic+me;
  plate(288,205,27,31,0x62788e);
  for(int i=0;i<4;i++) {
    int x=296+(i%2)*11,y=213+(i/2)*11;
    bool worn=relic_on(me,i);
    bool ready=worn && (i!=WEIR || (!r->briar && p->inv[BUSH])) && (i!=FROST || !r->leap);
    D hue=keepers[i].glow,c=ready ? hue : worn ? lit(hue,124) : 0x304065;
    for(int d=-4;d<=4;d++) {
      int size=4-abs(d);
      box(x-size,y+d,size*2+1,1,c);
      if (size>0) box(x-size+1,y+d,size*2-1,1,ready ? d<0 ? WHITE : lit(c,156) : INK);
    }
    if (!ready && worn && i==WEIR && !p->inv[BUSH]) box(x-1,y,3,2,PINK);
  }
  if (relic_on(me,WEIR)) {
    box(292,231,19,2,0x304065);
    box(292,231,19*(BRIAR_WAIT-min(BRIAR_WAIT,r->briar))/BRIAR_WAIT,2,
        p->inv[BUSH] ? keepers[WEIR].glow : PINK);
  }
}
static void draw_belt(Player *p) {
  plate(40,205,240,32,0x698190);
  for(int i=0;i<8;i++) {
    int x=58+i*29, m=p->belt[i],count=p->inv[m];
    bool selected=i==p->slot,stocked=count || s.mode==2 || (m==BEAN && (lure() || s.anglers[me].fish));
    int y=selected ? 202 : 208;
    if (selected) {
      plate(x-14,y-1,29,35,GOLD);
      box(x-12,y,25,1,0xf7a34d);
      box(x-14,y+1,2,30,GOLD); box(x+12,y+1,3,30,GOLD);
      box(x-12,y+31,25,2,GOLD);
      box(x-11,y+2,23,20,0x473242);
    } else if (i && i-1!=p->slot) box(x-15,210,1,22,0x364b60);
    small_icon(x,y+(selected ? 4 : 1),m,stocked);
    int base=y+(selected ? 23 : 18);
    if (s.mode==2) text(x-2,base,TEAL,1,"+");
    else if (m==BEAN && !count && lure()) text(x-11,base,TEAL,1,"LURE");
    else text(x-(count>=100 ? 8 : count>=10 ? 5 : 2),base,count ? selected ? GOLD : WHITE : DIM,1,"%d",count);
  }
  guardian_badges(p);
}
static void frame_reticle(AimPixel at,int r,D hue) {
  for(int i=-1;i<=1;i+=2) for(int j=-1;j<=1;j+=2) {
    int x=at.x+r*i,y=at.y+r*j;
    box(x-1-(i>0?3:0),y-1,6,3,INK);
    box(x-1,y-1-(j>0?3:0),3,6,INK);
    box(x-(i>0?3:0),y,4,1,hue);
    box(x,y-(j>0?3:0),1,4,hue);
  }
}
static void reticle(Player *p,Hit h,int target,bool cast,AimPixel at) {
  // Four small corners keep an NPC's face clear at conversation range.
  if (target>=0 && s.crit[target].kind>=TRADER && s.crit[target].kind!=MOTH) {
    frame_reticle(at,10,TEAL);
    return;
  }
  bool hot=target>=0 && s.crit[target].kind==2;
  int gap=hot && p->cool ? 3+min(3,p->cool/3) : 2;
  D c=hot ? p->cool ? PINK : GOLD : target>=0 || cast ? TEAL : WHITE;
  for(int side=-1;side<=1;side+=2) {
    int o=side<0 ? -gap-2 : gap;
    box(at.x-1,at.y-1+o,3,5,INK);
    box(at.x-1+o,at.y-1,5,3,INK);
    box(at.x,at.y+o,1,3,c);
    box(at.x+o,at.y,3,1,c);
  }
  if (h.k>=0 || target>=0) box(at.x,at.y,1,1,c);
  if (p->mine && h.k>=0) {
    int length=min(32,p->mine*32/max(1,cost(self(),world[h.k])));
    box(at.x-17,at.y+9,34,4,INK);
    box(at.x-16,at.y+10,length,2,length>=28 ? TEAL : GOLD);
  }
}
