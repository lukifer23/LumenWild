#pragma once
static void shortcut_icon(int x,int y,int w,int h,int item,bool pick,bool use,bool count) {
  box(x,y,w,h,pick ? GOLD : use ? TEAL : 0x364b65);
  box(x+1,y+1,w-2,h-2,pick ? 0x443e38 : INK);
  icon(x+(w-16)/2,y+3,item,2);
  int qty=self()->inv[item];
  if(count) text(x+(w-18)/2,y+h-10,qty ? WHITE : DIM,1,"%3d",qty);
  if(!qty) box(x+3,y+3,3,3,PINK);
  if(use) box(x+3,y+h-2,w-6,2,TEAL);
}
static void belt_shelf(void) {
  const ToolBelt *t=belt_choice();
  text(11,10,GOLD,2,"TOOL BELTS");
  text(178,14,TEAL,1,"L1 R1   PRESETS / YOURS");
  box(10,29,300,1,0x38516a);
  int y=36;
  for(int i=0;i<BELT_ROWS;i++) {
    char label[ISLE_NAME];
    const ToolBelt *v=i<READY_BELTS ? &readyBelts[i] : &rack.library.file.belt[i-READY_BELTS];
    belt_name(label,i-READY_BELTS,v);
    bool on=i==rack.selected;
    if(i==READY_BELTS) { box(10,y+1,119,1,0x365476);y+=5; }
    box(10,y,119,14,on ? 0x28516a : (i&1) ? 0x111f31 : 0x14253a);
    if(on) box(10,y,3,14,TEAL);
    text(16,y+3,i<READY_BELTS ? GOLD : TEAL,1,"%s",i<READY_BELTS ? "+" : "");
    if(i>=READY_BELTS) text(16,y+3,TEAL,1,"%d",i-READY_BELTS+1);
    text(27,y+3,on ? WHITE : v->items[0] ? 0xb2cbe7 : 0x8299b6,1,"%s",label);
    if(v->items[0] && !memcmp(self()->belt,v->items,8)) box(123,y+5,4,4,TEAL);
    y+=14;
  }
  panel(137,36,173,145);
  bool empty=!t->items[0];
  int filled=0;
  for(int i=0;i<8;i++) {
    int item=empty ? self()->belt[i] : t->items[i];
    shortcut_icon(145+(i%4)*40,56+(i/4)*34,37,31,item,
                  i==(empty ? self()->slot : rack.cell),!empty && i==t->first,true);
    filled+=self()->inv[item]>0;
  }
  text(146,43,TEAL,1,"%s",empty ? "CURRENT BELT" : personal_belt() ? "PERSONAL" : "PRESET");
  text(217,43,DIM,1,"%d/8 IN STOCK",filled);
  if(empty) {
    text(146,132,GOLD,1,"A COPY CURRENT BELT");
    text(146,149,DIM,1,"EDIT BEFORE SAVING");
    text(146,162,DIM,1,"USE ON ANY ISLAND");
  } else {
    int item=t->items[rack.cell];
    text(146,132,GOLD,1,"SLOT %d   %s",rack.cell+1,names[item]);
    text(146,149,self()->inv[item] ? WHITE : PINK,1,"%s",
         self()->inv[item] ? pack_hint(item) : "NEED STOCK TO USE");
    text(146,164,DIM,1,"LEFT RIGHT   START SLOT");
  }
  text(-1,189,notice[0] ? GOLD : DIM,1,"%s",notice[0] ? notice :
      personal_belt() && !empty ? "SEL+R1 REMOVE   ONLY THE LAYOUT IS SAVED" :
      "PINK DOT   NO STOCK     TEAL   DEFAULT SLOT");
  text(-1,206,TEAL,1,"UP DOWN CHOOSE   A %s   B PACK",empty ? "CREATE" : "EQUIP");
  text(-1,222,WHITE,1,"X COPY CURRENT BELT   Y EDIT LAYOUT");
}
static void belt_editor(void) {
  ToolBelt *t=&rack.draft;
  char label[ISLE_NAME];belt_name(label,rack.dest,t);
  text(11,10,GOLD,2,"%s",label);
  text(211,14,TEAL,1,"DESTINATION   %02d",rack.dest+1);
  box(10,29,300,1,0x38516a);
  for(int i=0;i<8;i++)
    shortcut_icon(13+37*i,35,34,32,t->items[i],i==rack.cell,i==t->first,true);
  text(14,73,GOLD,1,"L1 R1 SLOT %d",rack.cell+1);
  text(142,73,TEAL,1,"SELECT   SET DEFAULT SLOT");
  for(int i=0;i<LEN(pinList);i++)
    shortcut_icon(13+(i%9)*33,87+i/9*24,30,22,pinList[i],i==rack.material,false,false);
  int item=pinList[rack.material];
  box(10,162,300,18,0x203c54);
  text(15,167,WHITE,1,"%s",names[item]);
  text(126,167,self()->inv[item] ? TEAL : PINK,1,"PACK %d",self()->inv[item]);
  text(235,167,GOLD,1,"A PIN ITEM");
  const ToolBelt *existing=&rack.library.file.belt[rack.dest];
  if(notice[0]) text(-1,187,PINK,1,"%s",notice);
  else if(existing->items[0]) {
    belt_name(label,rack.dest,existing);
    text(-1,187,GOLD,1,"SLOT %d CONTAINS %s",rack.dest+1,label);
  } else text(-1,187,DIM,1,"SLOT %d EMPTY    AVAILABLE ON ALL ISLANDS",rack.dest+1);
  text(-1,205,TEAL,1,"D PAD CHOOSE   X NAME   Y CHANGE SAVE SLOT");
  text(-1,222,WHITE,1,"START SAVE   B CANCEL");
}
static void belt_panel(void) {
  box(0,0,SW,SH,0x091423);
  if(rack.page==BELT_SHELF) belt_shelf();
  else if(rack.page==BELT_EDIT) belt_editor();
  else {
    bool remove=rack.page==BELT_REMOVE;
    const ToolBelt *was=rack.library.file.belt+rack.dest;
    char label[ISLE_NAME];
    belt_name(label,rack.dest,was);
    text(-1,22,GOLD,2,"%s BELT %d",remove ? "REMOVE" : "REPLACE",rack.dest+1);
    text(13,53,PINK,1,"OLD   %s",label);
    for(int i=0;i<8;i++) shortcut_icon(13+37*i,68,34,25,was->items[i],false,i==was->first,false);
    if(!remove) {
      belt_name(label,rack.dest,&rack.draft);
      text(13,109,TEAL,1,"NEW   %s",label);
      for(int i=0;i<8;i++) shortcut_icon(13+37*i,124,34,25,rack.draft.items[i],false,i==rack.draft.first,false);
    }
    text(-1,166,WHITE,1,"ONLY THIS SAVED LAYOUT WILL CHANGE");
    text(-1,184,DIM,1,"YOUR PACK AND ACTIVE BELT ARE SAFE");
    text(-1,214,GOLD,1,"START %s   B KEEP OLD BELT",remove ? "REMOVE" : "REPLACE");
  }
}
