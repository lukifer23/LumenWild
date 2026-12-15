#pragma once
// One mount, one active charm. The panel and host share the same recipes.
static int focusRow;
static void charm_panel(D now) {
  Player *p=self();
  Charm f=s.journey.charm[me];
  const Focus *item=focusBook+cur;
  bool equipped=f.equipped==cur;
  bool made=made_focus(&f,cur);
  D hue=item->color;
  box(0,0,SW,SH,0x091423);
  text(12,10,GOLD,2,"CHARMS");
  text(187,13,TEAL,1,"L1 R1    BACK TO GEAR");
  panel(11,34,132,129);
  // A shallow pool of light and a turntable. Use the main voxel renderer
  // for the rotating item, with a fresh depth buffer inside its frame.
  for (int y=36;y<161;y++) for(int x=13;x<141;x++) {
    float a=x-77,b=y-88;
    int amount=max(4,56-(int)((a*a+b*b)*.013f));
    pixels[y][x]=mix(0x0c1b31,hue,amount);
    depth[y][x]=100;
  }
  for (int x=-48;x<=48;x++) {
    int height=fl(sqrtf(1-x*x/2304.f)*8);
    box(77+x,145-height,1,2*height+2,0x091628);
    box(77+x,144-height,1,2*height+1,lit(hue,130));
    if (height>1) box(77+x,146-height,1,2*height-2,0x172c40);
    if (abs(x)<15) box(77+x,144,1,3,INK);
  }
  float phase=(now%12000)*.00314159265f;
  for (int i=0;i<10;i++) {
    int x=77+45*sinf(phase+i*3.4f),y=139-(int)((now/28+79*i)%94);
    box(x,y,1,2,lit(hue,100+(i*21)%155));
  }
  Lens l={v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,-1),NULL};
  Joint j=upright(v(-.942f,(cur ? .085f : -.069f)+.026f*sinf(phase),-2.2f),PI+.19f+.40f*sinf(phase*.333333f));
  j=bank(j,.13f);
  focus_model(l,j,cur,cur==STAR_ROD ? 1.14f : 1.36f,phase,0);
  for (int i=0;i<FOCUS_COUNT;i++) {
    int y=34+22*i;
    bool on=f.equipped==i;
    box(152,y,156,20,i==cur ? 0x294861 : 0x14283d);
    if (i==cur) box(152,y,3,20,hue);
    box(161,y+6,8,8,focusBook[i].color);
    box(163,y+8,4,4,on ? WHITE : INK);
    text(176,y+6,i==cur ? GOLD : WHITE,1,"%s",focusBook[i].name);
    text(270,y+6,on ? TEAL : DIM,1,"%s",on ? "ON" : made ? "OWN" : "MAKE");
  }
  if (made || s.mode==2) {
    text(156,133,TEAL,1,"%s",equipped ? "EQUIPPED" : made ? "A EQUIP" : "A MAKE FREE");
    text(156,148,DIM,1,"YOUR PACK STAYS INTACT");
  } else for(int i=0;i<2;i++) {
    Recipe r=item->cost;
    int m=i ? r.b : r.a,n=i ? r.nb : r.na;
    icon(158,130+16*i,m,1);
    text(174,130+16*i,p->inv[m]>=n ? TEAL : PINK,1,"%-9s %3d / %d",names[m],p->inv[m],n);
  }
  text(-1,173,hue,1,"%s",item->action);
  text(-1,187,WHITE,1,"%s",item->detail);
  text(-1,203,p->ttl ? GOLD : DIM,1,"%s",p->ttl ? p->note : "TRY ALL THREE IN THE TITLE TRAINING RING");
  box(0,218,320,22,0x14273d);
  text(-1,225,WHITE,1,"UP DOWN PICK    A %s    B RETURN",made || s.mode==2 ? "EQUIP" : "MAKE AND EQUIP");
}
