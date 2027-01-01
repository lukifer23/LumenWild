#pragma once
// Open the existing camp actions from a list, including ones that
// otherwise need a modifier. Save the cursor so B returns to the same row.
static const struct {
  int page,art;
  const char *name,*description;
} campTools[]={
  {FIELD_LENS,GLASS,"FIELD LENS","AIM AND TAKE A PHOTO"},
  {PALETTE,BRICK,"BUILDER","PICK A BUILDING BLOCK"},
  {TIDE_LOG,SEA,"TIDE LOG","BAIT AND FISHING SPOTS"},
  {POST_DESK,LAMP,"TRAIL POSTS","FIND A SIGN"},
  {PLANS,BOARD,"BUILD PLANS","CHOOSE A SHAPE"},
  {OUTINGS,BEAM,"OUTINGS","TRACK AN ACTIVITY"},
  {RAIL_BOOK,RAIL,"RAIL GUIDE","ROUTES AND CART CONTROLS"},
  {CREW,CHEST,"CREW","PLAYERS AND SAVES"},
  {NIGHT_BOOK,CHAR,"NIGHT BOOK","CREATURES OF THE DARK"}
};
static int campRow;
#include "nightbook.h"
#include "landpage.h"
static int first_tool(void) { return client || listenfd>=0 ? 2 : 0; }
static bool tools_available(void) {
  return !training && !sky.active && !aloft(me) && !riding(me) && !down(me) && !s.loss;
}
static void tools_open(void) {
  campRow=cur;
  openpage(CAMP_TOOLS);
  cur=first_tool();
  freeze=1;
  cue(FXPack,.42f,1,0);
}
static void tools_panel(void) {
  box(0,0,SW,SH,0x091423);
  box(0,0,SW,32,0x17273f);
  text(12,9,WHITE,2,"CAMP TOOLS");
  text(180,13,TEAL,1,"%s",first_tool() ? "CREW IS STILL PLAYING" : "SOLO   WORLD PAUSED");
  for (int i=0;i<LEN(campTools);i++) {
    int y=41+i*18;
    bool off=i<first_tool(),focus=i==cur,exitBuild=campTools[i].page==PALETTE && builder.on;
    if (focus) {
      box(9,y-4,302,16,0x27485e);
      box(9,y-4,3,16,TEAL);
    }
    if(!off) icon(18,y,campTools[i].art,1);
    text(34,y,focus ? GOLD : off ? DIM : WHITE,1,"%s",exitBuild ? "END BUILD" : campTools[i].name);
    text(146,y,focus ? WHITE : DIM,1,"%s",off ? "SOLO ONLY" :
         exitBuild ? "RETURN TO NORMAL PLAY" : campTools[i].description);
  }
  if (coach.active && (coach.stage==LENS_LESSON || coach.stage==PHOTO_LESSON))
    text(-1,203,GOLD,1,"LESSON   CHOOSE FIELD LENS AND PRESS A");
  text(-1,222,TEAL,1,"UP DOWN CHOOSE    A OPEN    B BACK");
}
static void tools_button(int b) {
  int first=first_tool(),count=LEN(campTools)-first;
  if (b==1 || b==6 || b==4 || !tools_available()) {
    openpage(PAUSED);cur=min(campRow,entries()-1);freeze=1;
    return;
  }
  if (b==11 || b==12) {
    cur=first+(cur-first+count+(b==11 ? -1 : 1))%count;
    cue(FXClick,.38f,1,0);
    return;
  }
  if (b!=0 || cur<first) return;
  int dest=campTools[cur].page;
  openpage(PAUSED);
  cur=min(campRow,entries()-1);
  switch(dest) {
    case FIELD_LENS: open_lens();break;
    case PALETTE: builder_button(8);break;
    case TIDE_LOG: tide_button(4);break;
    case POST_DESK: post_directory(-1);break;
    case PLANS: openpage(PLANS);cur=pattern;break;
    case OUTINGS: open_outings();break;
    case RAIL_BOOK: tram_button(13);break;
    case CREW: crew_open();break;
    case NIGHT_BOOK: openpage(NIGHT_BOOK);cur=0;break;
  }
  freeze=1;
}
