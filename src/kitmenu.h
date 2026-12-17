#pragma once
// A modal sheet keeps the native Plans or Pack cursor, rotation, filter
// and return path intact. Opening it does not select or spend anything.
static bool showing_pin(void) {
  return kitPin.kit.count && kit_id(kitPin.kit)==kit_id(kitDesk.shown.kit) &&
         kitPin.turns==kitDesk.shown.turns && kitPin.drawing==kitDesk.shown.drawing &&
         (!kitPin.drawing || !memcmp(&kitPin.copy.form,&kitDesk.shown.copy.form,sizeof(Design)));
}
static bool kit_ready(const Bill *b) {
  return s.mode==2 || (!b->crafts && !b->pulls && !b->missing);
}
// Enable a small edge around the normal crosshair only when the player
// could collect a missing raw material from the cell that is really hit.
// Never ask someone to dismantle a structure in pursuit of ingredients.
static int kit_target(Player *p,const Bill *b,Hit h) {
  if(!valid_cell(h.k)) return 0;
  int m=world[h.k];
  switch(m) {
    case GRASS: m=DIRT;break;
    case LOG:case DIRT:case ROCK:case SAND:case LEAF:case SNOW:case ICE:
    case COPPER:case STAR:case CHAR:case ROSE:case WOOL:break;
    default:return 0;
  }
  if(!b->lack[m] || p->inv[m]>=999 || dig_limit(p,h.k) || guest_in_view(p,h)>=0 || guide_aim(p)>=0 ||
     clip_shells(eyes(p),dir(p),h.t)<h.t)
    return 0;
  return m;
}
static struct {
  D seed,tick,ready;
  int id,slot,shortage;
  bool lit;
} gathering;
static void kit_feedback(void) {
  if(!kitPin.kit.count || page!=PLAY || training || sky.active || builder.on || draftMode ||
     s.loss || down(me) || challenging(me) || s.runs.run[me].mode || (!savefile[0] && !joined)) {
    gathering.id=0;gathering.lit=false;return;
  }
  Kit k=kitPin.kit;
  int id=kit_id(k);
  bool same=gathering.id==id && gathering.slot==kitPin.drawing &&
            gathering.seed==s.seed && s.tick-gathering.tick<120;
  if(same && s.tick==gathering.tick) return;
  Bill bill=kit_bill(self(),k,&kitPin.copy.form);
  if(same && gathering.shortage && !bill.missing && !kit_interrupted()) {
    // Leave the first beat for the sound of the block breaking.
    cue(FXChink,.36f,1.16f,110);
    chime(CHIME_READY,.42f,1.25f,204);
    gathering.ready=s.tick;
    gathering.lit=true;
  } else if(!same || bill.missing || s.tick-gathering.ready>=48) gathering.lit=false;
  gathering.seed=s.seed;gathering.tick=s.tick;
  gathering.id=id;gathering.slot=kitPin.drawing;
  gathering.shortage=bill.missing;
}
static bool kit_hud(Player *p,Hit h) {
  Kit k=kitPin.kit;
  Bill b=kit_bill(p,k,&kitPin.copy.form);
  const char *what=kitPin.drawing ? drawing_title(&kitPin.copy) : shapes[k.shape];
  char line[64];
  if(b.full) snprintf(line,sizeof line,"%.15s   STACK LIMIT   DOWN SEL+L1",what);
  else if(b.missing) {
    int hit=kit_target(p,&b,h);
    int t=hit ? hit : b.first,goal=b.need[t],have=goal-b.lack[t];
    int gap=goal>=1000 ? 1 : 2;
    snprintf(line,sizeof line,"%.11s%*s%.10s %d/%d%*sDOWN SEL+L1",what,gap,"",names[t],have,goal,gap,"");
    int w=27+6*(int)strlen(line),x=(SW-w)/2;
    D ink=hit ? GOLD : 0x537799;
    plate(x,67,w,14,ink);
    icon(x+5,69,t,1);
    text(x+19,70,hit ? GOLD : WHITE,1,"%s",line);
    box(x+18,79,w-24,1,0x42526c);
    box(x+18,79,(w-24)*have/goal,1,b.take[t] ? GOLD : TEAL);
    return hit!=0;
  } else {
    const char *step=kit_ready(&b) ? "EQUIP" : b.pulls && !nearby(p,CHEST) ? "FIND VAULT" :
                     b.kiln && !nearby(p,OVEN) ? "FIND OVEN" : "PREPARE";
    snprintf(line,sizeof line,"%.13s X%d   %s   DOWN SEL+L1",what,k.count,step);
  }
  caption(67,b.full || (gathering.lit && ((s.tick-gathering.ready)/8)%2==0) ? GOLD : TEAL,line);
  return false;
}
static void gather_brackets(AimPixel cursor) {
  for(int sign=-1;sign<=1;sign+=2) {
    int x=cursor.x+sign*8,y=cursor.y;
    box(x-1,y-4,3,9,INK);
    box(x,y-3,1,7,GOLD);
    for(int i=-1;i<=1;i+=2) box(x-sign,y+3*i,1,1,GOLD);
  }
}
static int kit_rows(const Bill *b,int *rows,int *selected) {
  int n=0;
  *selected=0;
  for(int support=0;support<2;support++) for(int t=1;t<ITEMS;t++)
    if(!support ? b->direct[t]!=0 : !b->direct[t] && b->need[t]) {
      if(t==kitDesk.selected) *selected=n;
      rows[n++]=t;
    }
  return n;
}
static void kit_message(const char *line) {
  snprintf(kitDesk.hint,sizeof kitDesk.hint,"%s",line);
}
static void open_kit(void) {
  int source=page==PLANS ? cur : page==BOOK && !kitPin.kit.count ? planReturn : -1;
  if(page!=MY_PLANS && source<0 && !kitPin.kit.count) {
    if(page==BOOK && (tradeReturn>=0 || paletteReturn>=0)) {
      msg(self(),"B BACK FIRST   START L1 FOR PLANS");return;
    }
    planBack.page=page;planBack.row=cur;planBack.filtered=filtered;
    openpage(PLANS);cur=pattern;cue(FXPack,.44f,1,0);
    return;
  }
  if(page==PLANS && !unlocked(cur)) {
    plan_lock(false);
    cue(FXBack,.42f,.91f,0);return;
  }
  BuildPin start=kitPin;
  if(page==MY_PLANS) {
    const Drawing *d=saved_drawing();
    if(!desk.readable || !d->form.n) { warn("CAPTURE A PLAN FIRST");return; }
    if(kitPin.drawing!=personalSlot+1 || memcmp(&kitPin.copy.form,&d->form,sizeof d->form))
      start=(BuildPin){.kit={SINGLE,0,1,0}};
    start.turns=desk.face;
    start.drawing=personalSlot+1;
    start.copy=*d;
  } else if(source>=0) {
    int item=offered_item(source);
    if(!kitPin.kit.count || source!=kitPin.kit.shape || item!=kitPin.kit.material)
      start=(BuildPin){.kit={source,item,1,0}};
    start.turns=previewTurns;
  }
  if(!personal_kit(start.kit) && !valid_kit(start.kit)) { warn("CHOOSE A BUILD MATERIAL");return; }
  kitDesk.open=true;
  kitDesk.shown=start;
  kitDesk.quote=0;kitDesk.selected=0;
  kitDesk.hint[0]=0;notice[0]=0;
  self()->ttl=0;
  cue(FXPack,.44f,1,0);
}
static bool same_drawing(void) {
  if(!kitDesk.shown.drawing) return true;
  BuildPin *shown=&kitDesk.shown;
  PlanBook book;
  if(!read_plans(&book)) {kit_message("LIBRARY UNAVAILABLE   REOPEN MY PLANS");return false;}
  Drawing *d=book.book.slots+shown->drawing-1;
  if(memcmp(&d->form,&shown->copy.form,sizeof d->form)) {
    if(showing_pin()) kitPin=(BuildPin){0};
    kit_message("DRAWING CHANGED   REOPEN MY PLANS");return false;
  }
  shown->copy=*d;
  return true;
}
static void kit_equip(void) {
  if((client || listenfd>=0) && next.op) { kit_message("WAIT FOR CREW UPDATE");return; }
  Kit k=kitDesk.shown.kit;
  if(personal_kit(k)) {
    if(!free_to_plan()) { kit_message("FINISH THE CURRENT ACTIVITY FIRST");return; }
    if(!same_drawing()) return;
    personalSlot=kitDesk.shown.drawing-1;
    desk.copy=kitDesk.shown.copy;
    desk.face=kitDesk.shown.turns;
    if(showing_pin()) kitPin=(BuildPin){0};
    begin_drafting(STAMP_PLAN);
    cue(FXPack,.45f,1.15f,0);
    return;
  }
  if(!stocked(k.material) || !unlocked(k.shape)) { kit_message("CHECK PLAN AND PACK");return; }
  bool resume=palettePlans || builder.on;
  if(showing_pin()) kitPin=(BuildPin){0};
  pattern=k.shape;
  buildTurns=pattern==SINGLE ? 0 : kitDesk.shown.turns;
  openpage(PLAY);
  use_material(k.material);
  if(resume && !client && listenfd<0) build_active();
  freeze=1;
  cue(FXPack,.45f,1.15f,0);
}
static int oven_flag(int t) {
  return t==GLASS ? FIRE_GLASS : t==BRICK ? FIRE_BRICK : t==TILES ? FIRE_TILES : 0;
}
static void kit_button(int b) {
  Kit *k=&kitDesk.shown.kit;
  Player *p=self();
  if(!kitDesk.open) return;
  kitDesk.hint[0]=0;
  if(b==1 || b==7 || b==6) {
    if(kitDesk.quote) kitDesk.quote=0;
    else if(b==6 && builder.on && kitPin.kit.count) leave_build();
    else if(b==6) {openpage(PLAY);freeze=1;}
    else kitDesk.open=false;
    cue(FXBack,.42f,.9f,0);return;
  }
  Bill cost=kit_bill(p,*k,&kitDesk.shown.copy.form);
  int rows[ITEMS],atRow;
  int n=kit_rows(&cost,rows,&atRow);
  if(!n) return;
  int choice=rows[atRow];
  if(!kitDesk.quote && !personal_kit(*k) && !required_material(k->shape) && (b==15 || b==16)) {
    int t=k->material;
    for(int j=1;j<=ITEMS;j++) {
      t=(t+ITEMS+(b==16 ? 1 : -1))%ITEMS;
      Kit alternate=*k;alternate.material=t;
      if(valid_kit(alternate)) {
        k->material=t;
        k->options&=FROM_VAULT;
        kitDesk.selected=t;
        cue(FXTurn,.4f,1.08f,0);
        return;
      }
    }
  }
  if(b==11 || b==12 || b==15 || b==16) {
    int step=b==11 ? -1 : b==12 ? 1 : b==15 ? -5 : 5;
    int id=abs(step)>1 ? min(n-1,max(0,atRow+step)) : (atRow+step+n)%n;
    kitDesk.selected=rows[id];cue(FXTurn,.32f,1,0);return;
  }
  if(kitDesk.quote) {
    if(b!=0) return;
    D quote=kitDesk.quote;
    kitDesk.quote=0;
    const char *why=kit_blocked(p,*k,&cost);
    if(kit_receipt(*k,&cost)!=quote || why) {
      kit_message("STOCK OR STATION CHANGED   REVIEW AGAIN");
      cue(FXBack,.4f,.8f,0);return;
    }
    if(!same_drawing()) return;
    Cmd c={.op=PREPARE_KIT,.slot=-1,.item=kit_id(*k),.surface=quote};
    if(personal_kit(*k)) c.design=kitDesk.shown.copy.form;
    if(client || listenfd>=0) {
      if(next.op) { kit_message("WAIT FOR CREW UPDATE");return; }
      next=c;
      cue(FXClick,.4f,1,0);
    } else if(prepare_kit(p,c)) {
      cue(FXForge,.52f,1,0);cue(FXPack,.45f,1.14f,115);
    }
    kitDesk.selected=0;
    return;
  }
  if(b==0) {
    if(kit_ready(&cost)) { kit_equip();return; }
    const char *why=kit_blocked(p,*k,&cost);
    if(why) {
      if(cost.first) {
        // Repeated A visits each missing ingredient without losing the list.
        for(int j=1;j<=n;j++) {
          int t=rows[(atRow+j)%n];
          if(cost.lack[t]) {kitDesk.selected=t;break;}
        }
      }
      kit_message(why);cue(FXBack,.4f,.89f,0);return;
    }
    kitDesk.quote=kit_receipt(*k,&cost);
    kitDesk.selected=0;
    cue(FXClick,.42f,1,0);return;
  }
  p->ttl=0;
  if(b==9 || b==10) {
    k->count=1+(k->count-1+KIT_MAX+(b==10 ? 1 : -1))%KIT_MAX;
    cue(FXTurn,.36f,b==10 ? 1.15f : .9f,0);return;
  }
  if(s.mode==2) return;
  if(b==2) {
    k->options^=FROM_VAULT;
    kit_message((k->options&FROM_VAULT) ? "INCLUDE SHARED STOCK   REVIEW BEFORE TAKING" : "USING YOUR PACK ONLY");
  } else if(b==3) {
    if(showing_pin()) { kitPin=(BuildPin){0};kit_message("LIST UNPINNED"); }
    else {
      kitPin=kitDesk.shown;
      pinnedRecipe=-1;
      kit_message("PINNED   START TO PLAY   DOWN SEL+L1 TO REOPEN");
    }
    cue(FXPack,.46f,showing_pin() ? 1.18f : .85f,0);return;
  } else if(b==13 || b==14) {
    int flag=oven_flag(choice);
    if(!flag) { kit_message("NO ALTERNATE RECIPE FOR THIS ITEM");return; }
    if(flag==FIRE_TILES && !recipe_known(KILN_MOSAIC)) {
      kit_message("OVEN MOSAIC NEEDS VILLAGE TRUST 3");return;
    }
    k->options^=flag;
  } else return;
  cue(FXTurn,.4f,1.05f,0);
}
// Costs are intentionally shown in the same order on the list and the
// receipt. An amber edge marks a finished part, blue marks an ingredient.
static void kit_details(const Bill *b,Kit k,int t) {
  int id=kit_recipe(k,t),d=b->direct[t],used=b->need[t]-d;
  if(kitDesk.quote) {
    text(-1,151,WHITE,1,"KEEP %d %s FOR BUILDING   USE %d TO CRAFT",d,names[t],used);
    text(-1,165,b->pulls ? GOLD : TEAL,1,"%d %s    %d FROM THE SHARED VAULT",b->crafts,b->crafts==1 ? "BATCH" : "BATCHES",b->pulls);
    return;
  }
  if(s.mode==2) {
    text(-1,151,WHITE,1,"%d %s PER BUILD   %d %s",d/k.count,names[t],k.count,k.count==1 ? "BUILD" : "BUILDS");
    text(-1,165,TEAL,1,"CREATIVE   UNLIMITED SUPPLIES");
    return;
  }
  if(id>=0) {
    Recipe r=recipes[id];
    char line[54];
    int n=snprintf(line,sizeof line,"%s   %d %s",needs_oven(id) ? "OVEN" : "HAND",r.na,names[r.a]);
    if(r.nb) n+=snprintf(line+n,sizeof line-n," + %d %s",r.nb,names[r.b]);
    snprintf(line+n,sizeof line-n," > %d %s",r.num,names[t]);
    text(-1,151,WHITE,1,"%s",line);
    if(oven_flag(t)) text(-1,165,GOLD,1,"< > CHANGE RECIPE    %d %s",b->batches[id],b->batches[id]==1 ? "BATCH" : "BATCHES");
    else text(-1,165,DIM,1,"KEEP %d   USE %d IN RECIPES   %d %s",d,used,b->batches[id],b->batches[id]==1 ? "BATCH" : "BATCHES");
  } else {
    text(-1,151,WHITE,1,"%s",block_source(t));
    text(-1,165,b->lack[t] ? GOLD : TEAL,1,"KEEP %d   USE %d IN RECIPES   GATHER %d",d,used,b->lack[t]);
  }
}
static void kit_panel(void) {
  Player *p=self();
  Kit k=kitDesk.shown.kit;
  Bill bill=kit_bill(p,k,&kitDesk.shown.copy.form);
  bool review=kitDesk.quote!=0,ready=kit_ready(&bill);
  int rows[ITEMS],current;
  int n=kit_rows(&bill,rows,&current);
  if(!n) {kitDesk.open=false;return;}
  const char *why=kit_blocked(p,k,&bill);
  bool expired=review && (why || kitDesk.quote!=kit_receipt(k,&bill));
  bool vault=k.options&FROM_VAULT;
  D trim=review ? GOLD : TEAL;
  box(0,0,SW,SH,0x091423);
  box(0,0,SW,30,0x17273f);
  // Joinery and a folded paper corner.
  box(10,7,15,16,0x304968);box(12,5,13,16,trim);box(14,7,9,12,0x17273f);
  for(int y=9;y<=16;y+=3) box(15,y,y==15 ? 4 : 7,1,WHITE);
  box(20,4,7,4,trim);
  text(32,8,WHITE,2,"%s",review ? "REVIEW" : "BUILD LIST");
  const char *title=kitDesk.shown.drawing ? drawing_title(&kitDesk.shown.copy) : shapes[k.shape];
  text(159,12,GOLD,1,"%.13s X%d",title,k.count);
  text(273,12,trim,1,"%s",review ? "CHECK" : showing_pin() ? "PINNED" : "");
  panel(8,34,304,110);
  text(18,41,DIM,1,"ITEM %02d/%02d",current+1,n);
  text(122,41,WHITE,1,"%s",review ? "NOW" : "NEED");
  text(161,41,WHITE,1,"%s",review ? "USE" : "PACK");
  text(199,41,vault ? GOLD : DIM,1,"TAKE");
  text(237,41,TEAL,1,"MAKE");
  text(275,41,review ? TEAL : PINK,1,"%s",review ? "END" : "FIND");
  box(16,52,288,1,0x334967);
  int top=min(max(n-6,0),max(0,current-2));
  for(int row=top;row<min(n,top+6);row++) {
    int i=rows[row],y=59+14*(row-top);
    bool sel=row==current;
    if(sel) box(13,y-3,289,13,0x334967);
    box(14,y-2,2,11,bill.direct[i] ? GOLD : 0x5588ac);
    icon(21,y-1,i,1);
    text(34,y,sel ? GOLD : WHITE,1,"%s",names[i]);
    if(!review && oven_flag(i) && s.mode!=2)
      text(107,y,GOLD,1,"%s",needs_oven(kit_recipe(k,i)) ? "O" : "<>");
    text(128,y,WHITE,1,"%3d",review ? p->inv[i] : bill.direct[i] && s.mode==2 ? bill.direct[i] : bill.need[i]);
    if(s.mode==2) {text(178,y,TEAL,1,"FREE");continue;}
    text(167,y,DIM,1,"%3d",review ? bill.need[i]-bill.direct[i] : p->inv[i]);
    if(bill.take[i]) text(205,y,GOLD,1,"%3d",bill.take[i]);else text(217,y,DIM,1,"-");
    if(bill.made[i]) text(243,y,TEAL,1,"%3d",bill.made[i]);else text(255,y,DIM,1,"-");
    if(review) text(281,y,expired ? DIM : TEAL,1,"%3d",p->inv[i]+kit_delta(&bill,i));
    else if(bill.lack[i]) text(281,y,PINK,1,"%3d",bill.lack[i]);
    else text(293,y,TEAL,1,"+");
  }
  if(n>6) {
    box(305,56,2,84,0x334967);
    box(305,56+84*top/n,2,84*6/n,trim);
  }
  kit_details(&bill,k,rows[current]);
  if(review) {
    plate(10,179,300,19,expired ? PINK : GOLD);
    text(-1,185,expired ? PINK : WHITE,1,"%s",expired ? "STOCK OR STATION CHANGED   B TO REVIEW" :
         bill.pulls ? "TAKE SHARED STOCK AND PREPARE THIS LIST?" : "PREPARE THESE SUPPLIES FROM YOUR PACK?");
    text(-1,206,DIM,1,"UP DOWN INSPECT   NOTHING PLACED YET");
    text(-1,223,WHITE,1,"%s",expired ? "B BACK" : "A CONFIRM     B CANCEL");
    return;
  }
  const char *hint=kitDesk.hint[0] ? kitDesk.hint : p->ttl && p->note[0] ? p->note :
                   ready ? (!personal_kit(k) && !required_material(k.shape) ? "L2 R2 MATERIAL   INCLUDING OUT OF STOCK" : "ALL PARTS READY   L2 BUILDS AFTER EQUIPPING") :
                   !personal_kit(k) && !required_material(k.shape) ? "L2 R2 MATERIAL   INCLUDING OUT OF STOCK" :
                   bill.full ? why :
                   bill.missing ? "FIND THE PINK AMOUNTS   Y PIN   DOWN SEL+L1 LIST" :
                   why ? why : bill.pulls ? "READY TO REVIEW   INCLUDES SHARED STOCK" : "READY TO REVIEW   YOUR PACK ONLY";
  text(-1,182,!ready && why && !kitDesk.hint[0] ? GOLD : TEAL,1,"%s",hint);
  box(9,197,302,1,0x304968);
  if(s.mode==2) text(-1,205,DIM,1,"UP DOWN ITEM    L1 R1 COUNT");
  else text(-1,205,DIM,1,"L1 R1 COUNT    X VAULT %s    Y %s",vault ? "ON" : "OFF",showing_pin() ? "UNPIN" : kitPin.kit.count ? "REPIN" : "PIN");
  text(-1,222,WHITE,1,"A %s    B BACK    START PLAY",ready ? "EQUIP PLAN" : bill.missing ? "FIND MISSING" : "REVIEW");
}
