#pragma once
// Fire the driving action on the edge. Holding the throttle keeps
// speed up but never starts a cart that has arrived at a bell stop.
static void cart_key(int action) {
  if (next.op!=DRIVE_CART) {
    next.op=DRIVE_CART;
    next.item=0;
  }
  next.item=combine_cart_keys(next.item,action);
}
static bool tram_button(int b) {
  if (page==RAIL_BOOK) {
    bool route=b==0 && !riding(me) && has_line(&s) && !down(me) && !s.loss;
    if (b==9 && by_line(self()) && !down(me) && !s.loss) {
      tracking=TRACK_PLACE+CAVES;
      openpage(PLAY);
      freeze=1;
    } else if (b==3 || b==13 || b==14) cur^=1;
    else if (b==2 && !riding(me) && !down(me) && !s.loss) {
      openpage(PLANS);
      cur=RAIL_TIE;
      previewTurns=0;
    } else if (b==0 || b==1 || b==4 || b==6 || down(me) || s.loss) {
      if(route) tracking=tracking==LINE_ROUTE ? 0 : LINE_ROUTE;
      openpage(PLAY);
      freeze=1;
    } else return true;
    cue(b==1 ? FXBack : FXTurn,.45f,route ? 1.16f : 1,0);
    return true;
  }
  if(s.loss || down(me) || training || sky.active || draftMode || aloft(me)) return false;
  if ((page==PAUSED && (b==13 || (riding(me) && (b==4 || (b==0 && cur==1))))) ||
      (page==PLAY && b==4 && (riding(me) || (!builder.on && track_under(self()))))) {
    if(builder.on) leave_build();
    openpage(RAIL_BOOK);
    freeze=1;
    cue(FXTurn,.45f,1.1f,0);
    return true;
  }
  if (page==PAUSED && riding(me) && (b==3 || b==7 || b==8 || b==9 || b==14)) {
    warn("B STEP OFF THE CART IN PLAY FIRST");
    return true;
  }
  if (page!=PLAY || builder.on) return false;
  if (!riding(me)) {
    if(b!=3 || !track_under(self())) return false;
    next=(Cmd){.slot=-1,.op=BOARD_CART};
    sprintOn=false;
    return true;
  }
  switch(b) {
  case 0: cart_key(CART_GO);break;
  case 1: cart_key(CART_OFF);freeze=1;break;
  case 2: cart_key(CART_FLIP);break;
  case 3: cart_key(CART_TOOT);break;
  case 4: case 6: return false;
  case 7: case 8: cart_key(CART_CENTER_VIEW);break;
  case 9: case 13: cart_key(CART_LEFT);break;
  case 10: case 14: cart_key(CART_RIGHT);break;
  case 11: cart_key(CART_AHEAD);break;
  case 12: cart_key(CART_BRAKE);break;
  }
  return true;
}
static void cart_controls(Cmd *c,bool brake) {
  if(c->op!=BOARD_CART && !riding(me)) return;
  int flags=c->bits;
  c->bits=0;
  c->slot=-1;
  if(c->op==BOARD_CART) { c->dx=c->dz=0;return; }
  if(!c->op) { c->op=DRIVE_CART; c->item=0; }
  if(c->op==DRIVE_CART) {
    if (flags&DIG) c->item|=CART_FAST;
    if ((flags&USE) || brake || page!=PLAY) c->item|=CART_BRAKE;
  }
}
