#pragma once
static bool personal_belt(void) { return rack.selected>=READY_BELTS; }
static const ToolBelt *belt_choice(void) {
  return personal_belt() ? &rack.library.file.belt[rack.selected-READY_BELTS] : &readyBelts[rack.selected];
}
static void belt_name(char *out,int dest,const ToolBelt *t) {
  if(*t->name) {
    memcpy(out,t->name,ISLE_NAME-1);
    out[ISLE_NAME-1]=0;
  } else {
    _Static_assert(CUSTOM_BELTS<=9,"one digit belt labels");
    snprintf(out,ISLE_NAME,t->items[0] ? "BELT %c" : "EMPTY %c",'1'+dest);
  }
}
static void belt_page(void) {
  Player *p=self();
  int back=cur;
  bool filter=filtered;
  openpage(BELTS);
  memset(&rack,0,sizeof rack);
  rack.back=back;
  rack.filter=filter;
  rack.readable=load_belts(&rack.library);
  if(!rack.readable) {
    memset(&rack.library,0,sizeof rack.library);
    warn("CHECK BELT FILES   PRESETS STILL WORK");
  } else if(rack.library.recovered) warn("RECOVERED THE LAST GOOD BELTS");
  for(int i=0;i<BELT_ROWS;i++) {
    const ToolBelt *t=i<READY_BELTS ? &readyBelts[i] : &rack.library.file.belt[i-READY_BELTS];
    if(!memcmp(t->items,p->belt,8)) rack.selected=i;
  }
  rack.cell=belt_choice()->first;
}
static void belt_back(void) {
  openpage(BAG);
  cur=rack.back;filtered=rack.filter;
  inventory_move(0);
  freeze=1;
}
static const U pinList[]={
  BOARD,LOG,BLOCK,BRICK,GLASS,STEPS,LAMP,CHEST,BED,
  ROCK,DIRT,GRASS,SAND,LEAF,SNOW,ICE,WOOL,TILES,
  BEAN,BUSH,FRUIT,FOOD,STAR,COPPER,CHAR,ROSE,JADE
};
static int pin_index(int item) {
  for(int j=0;j<LEN(pinList);j++) if(pinList[j]==item) return j;
  return 0;
}
static void show_belt_slot(int i) {
  rack.cell=(i+8)%8;
  if(rack.page==BELT_EDIT) rack.material=pin_index(rack.draft.items[rack.cell]);
}
static void start_belt(bool current) {
  if(!rack.readable) { warn("CHECK BELT FILES   REOPEN THE LIBRARY");return; }
  const ToolBelt *chosen=belt_choice();
  rack.dest=personal_belt() ? rack.selected-READY_BELTS : 0;
  if(!personal_belt()) for(int i=0;i<CUSTOM_BELTS;i++) {
    if(!rack.library.file.belt[i].items[0]) { rack.dest=i;break; }
  }
  if(current || !chosen->items[0]) {
    Player *p=self();
    rack.draft=(ToolBelt){.first=p->slot};
    memcpy(rack.draft.items,p->belt,8);
    for(int i=0;i<8;i++) if(!can_pin(rack.draft.items[i])) rack.draft.items[i]=readyBelts[0].items[i];
  } else rack.draft=*chosen;
  rack.page=BELT_EDIT;
  show_belt_slot(rack.draft.first);
}
static void commit_belt(void) {
  bool erase=rack.page==BELT_REMOVE;
  const char *error=save_belt(&rack.library,rack.dest,erase ? &(ToolBelt){0} : &rack.draft);
  if(error) {
    rack.page=erase ? BELT_SHELF : BELT_EDIT;
    warn(error);
    return;
  }
  rack.selected=READY_BELTS+rack.dest;
  rack.page=BELT_SHELF;
  rack.cell=belt_choice()->first;
  warn(erase ? "BELT REMOVED   YOUR PACK IS UNCHANGED" : "SAVED ON THIS DEVICE   A EQUIP");
  cue(FXPack,.45f,1.16f,0);
}
static void choose_belt(void) {
  const ToolBelt *t=belt_choice();
  if(!t->items[0]) { start_belt(true);return; }
  if(s.anglers[me].timer) { warn("FINISH FISHING FIRST");return; }
  if(training || riding(me) || aloft(me) || down(me) || s.loss) { warn("EQUIP BELTS ON FOOT");return; }
  if(client || listenfd>=0) {
    if(next.op) { warn("FINISHING THE LAST ACTION   TRY AGAIN");return; }
    next=(Cmd){.op=WEAR_BELT,.item=rack.cell,.slot=-1};
    memcpy(next.layout,t->items,8);
  } else if(!wear_belt(self(),t->items,rack.cell)) { warn("CHECK THIS BELT");return; }
  pattern=SINGLE;buildTurns=0;
  openpage(PLAY);freeze=1;
  cue(FXLatch,.52f,1.08f,0);
}
static void next_belt(int step) {
  rack.selected=(rack.selected+step+BELT_ROWS)%BELT_ROWS;
  rack.cell=belt_choice()->first;
}
static void belt_button(int b) {
  notice[0]=0;
  if(rack.page==BELT_REPLACE || rack.page==BELT_REMOVE) {
    if(b==1) rack.page=rack.page==BELT_REMOVE ? BELT_SHELF : BELT_EDIT;
    else if(b==6) commit_belt();
    return;
  }
  if(rack.page==BELT_SHELF) {
    if(b==1 || b==6) { belt_back();return; }
    if(b==0) { choose_belt();return; }
    if(b==2 || b==3) start_belt(b==2);
    else if(b==11 || b==12) next_belt(b==11 ? -1 : 1);
    else if(b==13 || b==14) show_belt_slot(rack.cell+(b==13 ? -1 : 1));
    else if(b==9 || b==10) {
      rack.selected=personal_belt() ? 0 : READY_BELTS;
      rack.cell=belt_choice()->first;
    } else if(b==8 && personal_belt() && belt_choice()->items[0]) {
      rack.dest=rack.selected-READY_BELTS;
      rack.page=BELT_REMOVE;freeze=1;
    }
  } else {
    if(b==1) { rack.page=BELT_SHELF;rack.cell=belt_choice()->first;return; }
    if(b==6) {
      if(!rack.library.file.belt[rack.dest].items[0]) commit_belt();
      else { rack.page=BELT_REPLACE;freeze=1; }
      return;
    }
    if(b==0) {
      rack.draft.items[rack.cell]=pinList[rack.material];
      show_belt_slot(rack.cell+1);
    } else if(b==9 || b==10) show_belt_slot(rack.cell+(b==9 ? -1 : 1));
    else if(b==11 || b==12) rack.material=(rack.material+(b==11 ? -9 : 9)+LEN(pinList))%LEN(pinList);
    else if(b==13 || b==14) rack.material=(rack.material+(b==13 ? -1 : 1)+LEN(pinList))%LEN(pinList);
    else if(b==2) {
      entry=(Inscription){.origin=BELTS};
      memcpy(entry.name,rack.draft.name,ISLE_NAME);
      openpage(NAME_ENTRY);
    } else if(b==3) rack.dest=(rack.dest+1)%CUSTOM_BELTS;
    else if(b==4) rack.draft.first=rack.cell;
  }
  cue(FXTurn,.38f,1.02f,0);
}
