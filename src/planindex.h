#pragma once
// Preserve the preview behind the catalog. Browsing doesn't spend stock
// or equip anything. SEL+L1 can open a list on top of either view.
static int set_end(int i) {
  return i+1==LEN(planSets) ? PLAN_COUNT : planSets[i+1].start;
}
static bool plan_index_button(int b) {
  if(catalogOrigin<0) catalogOrigin=cur;
  else if(b==0 || b==1 || b==6 || b==4) {
    if(b) cur=catalogOrigin;
    catalogOrigin=-1;
  } else if(b==9 || b==10 || b==13 || b==14) switch_plans(b==9 || b==13 ? -1 : 1);
  else if(b==11 || b==12) {
    int set=set_of_plan(cur),first=planSets[set].start,n=set_end(set)-first;
    cur=first+(cur-first+n+(b==12 ? 1 : -1))%n;
  } else return false;
  notice[0]=0;
  return true;
}
static void plan_index(void) {
  static const int symbol[]={BOARD,DOOR,BLOOM,LAMP,BED,WOOL,RAIL,SUN_E,FOOD,RUN_BELL,WATCHFIRE_LIT};
  _Static_assert(LEN(symbol)==LEN(planSets),"set icons");
  int set=set_of_plan(cur),known=0;
  for(int i=0;i<PLAN_COUNT;i++) known+=unlocked(i);
  box(0,0,SW,SH,0x091423);
  box(0,0,SW,30,0x17273f);
  text(12,8,WHITE,2,"PLAN INDEX");
  text(202,12,GOLD,1,"%d/%d UNLOCKED",known,PLAN_COUNT);
  panel(8,35,122,165);
  for(int i=0;i<LEN(planSets);i++) {
    int y=42+14*i,count=0,first=planSets[i].start,end=set_end(i);
    for(int j=first;j<end;j++) count+=unlocked(j);
    if(i==set) { box(12,y-3,114,14,0x304661);box(12,y-3,2,14,TEAL); }
    icon(18,y,symbol[i],1);
    text(32,y,i==set ? GOLD : WHITE,1,"%s",planSets[i].label);
    text(98,y,count==end-first ? TEAL : DIM,1,"%d/%d",count,end-first);
  }
  panel(136,35,176,165);
  int first=planSets[set].start;
  for(int i=first;i<set_end(set);i++) {
    int y=44+17*(i-first);
    if(i==cur) box(141,y-3,166,14,0x304661);
    bool can=unlocked(i);
    bool pinned=kitPin.kit.count && !kitPin.drawing && kitPin.kit.shape==i;
    if(pinned) box(141,y-3,2,14,GOLD);
    if(i==pattern) text(146,y,TEAL,1,"*");
    text(156,y,i==cur ? GOLD : can ? WHITE : DIM,1,"%s",shapes[i]);
    const char *state="LOCKED";
    D ink=DIM;
    if(can) {
      Kit k={i,offered_item(i),1,0};
      Bill b=kit_bill(self(),k,NULL);
      if(s.mode==2 || (!b.crafts && !b.missing)) { state="READY";ink=TEAL; }
      else if(b.missing) { state="GATHER";ink=WHITE; }
      else if(b.overflow) { state="FULL";ink=PINK; }
      else { state="CRAFT";ink=GOLD; }
    }
    text(262,y,ink,1,"%s",state);
  }
  box(145,181,157,1,0x334967);
  text(147,187,DIM,1,"%s",s.mode==2 ? "CREATIVE   FREE SUPPLIES" : "ONE COPY FROM YOUR PACK");
  if(notice[0]) text(-1,207,PINK,1,"%s",notice);
  else text(-1,207,DIM,1,"< > SET    UP DOWN PLAN    * EQUIPPED");
  text(-1,223,WHITE,1,"%s",unlocked(cur) ? "A PREVIEW    SEL+L1 BUILD LIST    B BACK" : "A PREVIEW AND UNLOCK HINT    B BACK");
}
