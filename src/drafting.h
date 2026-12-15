#pragma once
enum { BROWSE_PLANS, REVIEW_PLAN, REPLACE_PLAN, ERASE_PLAN };
static struct {
  PlanBook library;
  Drawing copy;
  V a,b;
  int screen,face,offset,origin,row,turns,item;
  bool fromPalette,readable,wide;
  float widen;
  D lensAt;
} desk;
static const Drawing *saved_drawing(void) { return desk.library.book.slots+personalSlot; }
static const Drawing *shown_drawing(void) {
  return desk.screen==REVIEW_PLAN || desk.screen==REPLACE_PLAN ? &desk.copy : saved_drawing();
}
static const char *drawing_title(const Drawing *d) {
  return d->name[0] ? d->name : d->form.n ? "CUSTOM PLAN" : "EMPTY SLOT";
}
static void reload_plans(void) {
  desk.readable=read_plans(&desk.library);
  if (!desk.readable) warn("CHECK PLAN FILES   LIBRARY PROTECTED");
  else if (desk.library.recovered) warn("RECOVERED LAST GOOD LIBRARY");
}
static void open_plans(void) {
  desk.screen=BROWSE_PLANS;
  desk.offset=0;
  if(page==PLANS || page==PALETTE) {
    desk.origin=page;
    desk.row=cur;
    desk.turns=previewTurns;
    desk.item=planItem;
    desk.fromPalette=palettePlans;
    desk.face=0;
  } else desk.origin=PLAY;
  openpage(MY_PLANS);
  reload_plans();
  freeze=1;
}
static void leave_plans(void) {
  openpage(desk.origin);
  if (page==PLANS || page==PALETTE) {
    cur=desk.row;
    palettePlans=desk.fromPalette;
    previewTurns=desk.turns;
    planItem=desk.item;
  }
  freeze=1;
}
static bool store_drawing(const Drawing *d) {
  const char *err=write_drawing(&desk.library,personalSlot,d);
  if(err) { warn(err); cue(FXBack,.46f,.75f,0); return false; }
  if(kitPin.drawing==personalSlot+1) {
    if(memcmp(&kitPin.copy.form,&d->form,sizeof d->form)) kitPin=(BuildPin){0};
    else kitPin.copy=*d;
  }
  desk.screen=BROWSE_PLANS;
  desk.offset=0;
  cue(FXSetGlass,.45f,1.2f,0);
  cue(FXChink,.38f,1.5f,87);
  warn(d->form.n ? "PLAN SAVED ON THIS DEVICE" : "PLAN REMOVED   WORLD UNCHANGED");
  return true;
}
static void rename_drawing(const char *name) {
  Drawing d=*shown_drawing();
  if (!strcmp(name,d.name)) return;
  memcpy(d.name,name,sizeof d.name);
  if (desk.screen==REVIEW_PLAN) desk.copy=d;
  else store_drawing(&d);
}
static bool free_to_plan(void) {
  return !down(me) && !training && !sky.active && !s.loss && !aloft(me) && !s.far.sailing[me] &&
         !s.anglers[me].timer && !challenging(me);
}
static void begin_drafting(int phase) {
  if (!free_to_plan()) { warn("FINISH THE CURRENT ACTIVITY FIRST"); return; }
  if ((client || listenfd>=0) && next.op) { warn("WAIT FOR CREW UPDATE"); return; }
  pattern=buildTurns=0;
  end_stroke();
  builder.on=phase==STAMP_PLAN && !client && listenfd<0;
  openpage(PLAY);
  desk.wide=false;
  desk.widen=desk.lensAt=0;
  draftMode=phase;
  self()->ttl=0;
  freeze=1;
}
static void end_drafting(void) {
  draftMode=HAND_FREE;
  leave_build();
  msg(self(),"NORMAL CONTROLS");
  self()->ttl=26;
}
static void review_box(void) {
  Design d;
  const char *error=copy_design(desk.a,desk.b,&d);
  if (error) { msg(self(),error); self()->ttl=40; cue(FXBack,.4f,.75f,0); return; }
  desk.copy=(Drawing){.form=d};
  desk.screen=REVIEW_PLAN;
  desk.face=desk.offset=0;
  openpage(MY_PLANS);
  freeze=1;
  cue(FXChink,.5f,1.28f,0);
}
static void library_button(int b) {
  bool cancel=b==1 || b==6;
  if(!desk.readable) { if(cancel || b==4) leave_plans(); return; }
  bool review=desk.screen==REVIEW_PLAN;
  bool filled=shown_drawing()->form.n!=0;
  if(desk.screen==REPLACE_PLAN || desk.screen==ERASE_PLAN) {
    bool erase=desk.screen==ERASE_PLAN;
    if (b==6) store_drawing(erase ? &(Drawing){0} : &desk.copy);
    else if (b==1 || b==4) {
      desk.screen=erase ? BROWSE_PLANS : REVIEW_PLAN;
      notice[0]=0;
    }
    return;
  }
  if (cancel) {
    if (!review) leave_plans();
    else begin_drafting(BOX_MARK);
    return;
  }
  notice[0]=0;
  if (!b) {
    if (review) {
      if (saved_drawing()->form.n) { desk.screen=REPLACE_PLAN; freeze=1; }
      else store_drawing(&desk.copy);
    } else if (filled) {
      desk.copy=*saved_drawing();
      begin_drafting(STAMP_PLAN);
    } else begin_drafting(FIRST_MARK);
  } else if (b==2) {
    if (review) { desk.screen=BROWSE_PLANS; desk.offset=desk.face=0; }
    else begin_drafting(FIRST_MARK);
  } else if (b==3 && filled) {
    entry=(Inscription){.origin=MY_PLANS,.row=cur};
    memcpy(entry.name,shown_drawing()->name,ISLE_NAME);
    openpage(NAME_ENTRY);
    freeze=1;
  } else if (b==4 && !review && filled) {
    desk.screen=ERASE_PLAN;
    freeze=1;
  } else if ((b==13 || b==14) && !review) {
    personalSlot=(personalSlot+PLAN_SLOTS+(b==13 ? -1 : 1))%PLAN_SLOTS;
    desk.offset=desk.face=0;
  } else if ((b==9 || b==10) && filled) desk.face=(desk.face&4)|((desk.face+(b==9?3:1))&3);
  else if (b==8 && filled && !review) desk.face^=4;
  else if ((b==11 || b==12) && filled) {
    Blueprint bill;
    if (!design_recipe(&shown_drawing()->form,&bill)) return;
    int n=0;
    for(int i=1;i<ITEMS;i++) n+=!!bill.cost[i];
    desk.offset=max(0,min(n-6,desk.offset+(b==11 ? -1 : 1)));
  }
}
// Snap either corner to a real visible cell. After the first point the
// D-pad moves the far corner relative to the nearest cardinal direction,
// so a second corner in empty air never needs a temporary scaffold.
static void mark_corner(Hit h) {
  Player *p=self();
  if (h.k<0 || design_obscured(p,h)) { msg(p,"AIM AT A VISIBLE BLOCK"); return; }
  V q=v(h.k%W,h.k/(W*W),h.k/W%W);
  if (draftMode==FIRST_MARK) {
    desk.a=desk.b=q;
    draftMode=BOX_MARK;
  } else {
    if(fabsf(desk.a.x-q.x)>=8 || fabsf(desk.a.y-q.y)>=8 || fabsf(desk.a.z-q.z)>=8) {
      msg(p,"MAXIMUM   8 X 8 X 8"); return;
    }
    desk.b=q;
  }
  p->ttl=0;
  cue(FXClick,.44f,1.08f,0);
}
static void adjust_corner(int b) {
  int dx=(b==14)-(b==13),dz=(b==12)-(b==11);
  int turns=fl(self()->yaw/(PI*.5f)+4.5f)&3;
  turn_plan(&dx,&dz,turns);
  V q=add(desk.b,v(dx,(b==10)-(b==9),dz));
  if (!inside(q.x,q.y,q.z) || fabsf(q.x-desk.a.x)>=8 || fabsf(q.y-desk.a.y)>=8 || fabsf(q.z-desk.a.z)>=8) {
    msg(self(),"LIMIT   8 PER SIDE   STAY ON MAP"); self()->ttl=28;
    return;
  }
  desk.b=q;
  self()->ttl=0;
}
static bool drafting_button(int b) {
  if ((page==PLANS || page==PALETTE) && b==8) { open_plans(); return true; }
  if (page==MY_PLANS) { library_button(b); return true; }
  if (page!=PLAY || !draftMode || down(me) || s.loss) return false;
  if (b==6) { openpage(PAUSED); return true; }
  if (b==4) { end_drafting(); return true; }
  if (b==2) { open_plans(); return true; }
  if (b==0 || b==1 || b==7) return false;
  if (draftMode==STAMP_PLAN) {
    if (b==3) desk.face=(desk.face&4)|((desk.face+1)&3);
    else if (b==8) desk.face^=4;
    else if ((b==13 || b==14) && builder.on) return false; // undo, redo
    else if (b==11) return false; // fly
  } else if (draftMode==BOX_MARK) {
    if (b==3) review_box();
    else if (b==8) { draftMode=FIRST_MARK; self()->ttl=0; }
    else if (b>=9 && b<=14) adjust_corner(b);
  } else if (b==11) return false;
  return true;
}
static void draft_action(Player *p,Cmd *c) {
  desk.wide=(c->bits&DIG)!=0;
  c->bits&=~(ACT|DIG|CONTACT_MASK|BUILD_MASK);
  if (!(c->bits&USE)) return;
  Hit h=aim(p);
  if (draftMode!=STAMP_PLAN) {
    c->bits&=~USE;
    mark_corner(h);
    return;
  }
  c->bits|=PERSONAL_PLAN|plan_bits(SINGLE,desk.face)|(desk.face&4 ? FLIP_PLAN : 0);
  c->surface=design_surface(h);
  c->design=desk.copy.form;
}
