#pragma once
// The largest personal drawing, nine copies. In the field each turn
// crosses both usable stone and grass. At the desk scroll a real quote.
static void supply_setup(bool receipt) {
  generate_world(1701,1,true);
  openpage(PLAY);
  third=false;
  pattern=SINGLE;
  tracking=0;
  kitPin=(BuildPin){.kit={SINGLE,0,9,0},.drawing=1,.copy={.name="THE WINTER LOFT"}};
  Design *d=&kitPin.copy.form;
  d->width=5;d->height=3;d->length=4;
  int parts[]={BOARD,BLOCK,BRICK,STEPS,GLASS,LAMP,CHEST,BED,GRASS,TILES,ROCK,OVEN};
  for(int y=0;y<3;y++) for(int z=0;z<4;z++) for(int x=0;x<5;x++) {
    int a=parts[d->n%LEN(parts)];
    d->blocks[d->n++]=tile_offset(x,y,z)|(a<<9);
  }
  assert(d->n==PLAN_CELLS);
  Player *p=self();
  for(int x=58;x<71;x++) for(int z=58;z<72;z++)
    for(int y=26;y<H;y++) put(x,y,z,y==26 ? (x%3 ? ROCK : GRASS) : AIR);
  refresh_sky();nc=0;
  p->pos=v(64.5f,27,66.5f);p->ground=1;p->ttl=0;
  p->yaw=0;p->pitch=-.57f;
  if(receipt) {
    // Leave only raw inputs. Include a few ordinary vault withdrawals.
    memset(p->inv,0,sizeof p->inv);
    Bill missing=kit_bill(p,kitPin.kit,d);
    for(int i=1;i<ITEMS;i++) {
      p->inv[i]=max(0,missing.lack[i]-3);
      s.vault[i]=min(3,missing.lack[i]);
    }
    put(63,27,66,CHEST);refresh_sky();
    openpage(BOOK);button(7);button(2);button(0);
    assert(kitDesk.open && kitDesk.quote);
    assert(kitDesk.shown.kit.options&FROM_VAULT);
    memset(depth,0,sizeof depth);
  } else {
    Bill b=kit_bill(p,kitPin.kit,d);
    assert(b.lack[ROCK] && kit_target(p,&b,aim(p))==ROCK);
  }
}
static void supply_turn(float a,int i) {
  if(kitDesk.open) {
    if((i%4)==0) button(12);
    return;
  }
  Player *p=self();
  p->yaw=.84f*sinf(a);
  p->pitch=-.62f+.19f*cosf(a);
}
