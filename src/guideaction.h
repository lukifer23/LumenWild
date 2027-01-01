#pragma once
static void learn_world(void) {
  quick_world(false);
  if (page==CREATE && !occupied) {
    mode=1;
    coach.pending=true;
    newLand=0; // Lessons are written for the four older lands.
    cur=entries()-1;
  }
}
static void guide_action(GuideLink link,int article) {
  int row=link.row;
  if (returnto==TITLE) {
    openpage(TITLE);
    if (link.dest==CREATE) {
      if (row) learn_world();
      else { hosting=0;openpage(CREATE); }
    } else if (link.dest==SKY_MAP) trial_map(selectedCourse);
    else if (link.dest==PLAY) {
      begin_ring();
      if (row) ring_button(row);
    } else { padLast=NULL;padReturn=0;memset(&padEdit,0,sizeof padEdit);openpage(PAD); }
    return;
  }
  openpage(PAUSED);
  cur=2;
  switch(link.dest) {
    case OUTINGS: open_outings(); if (row>=0) cur=row; break;
    case PLANS:
      openpage(PLANS);cur=row;
      if (article==30 || article==31) open_kit();
      break;
    case PALETTE: open_palette(); break;
    case MY_PLANS: openpage(PLANS);cur=pattern;open_plans();break;
    case BELTS: openpage(BAG);filtered=true;inventory_move(0);belt_page();break;
    case PAD: padLast=NULL;padReturn=0;memset(&padEdit,0,sizeof padEdit);openpage(PAD);break;
    case GUESTBOOK: returnto=PLAY;guest_list(-1); break;
    case GUARDIANS: hunt_open(-1); break;
    case COVE_LOG: tide_open(-1,-1);tide_button(8);break;
    case RAIL_BOOK: tram_button(13); break;
    case BOOK: openpage(BOOK);cur=material_recipe(row);break;
    case MAP:
      returnto=PLAY;
      openpage(MAP);
      mineMap=vaultPage=false;
      if (row==-2) { mineMap=true;selectedPlace=CAVES;vault_page(); }
      else if (row==-1) cur=1;
      else selectedPlace=row;
      break;
    case CROSSINGS:
      returnto=PLAY;
      openpage(MAP);
      mineMap=vaultPage=false;
      selectedPlace=row ? LANDMARK_ROUTE+SALT : CAMP;
      crossing_open();
      if(row) { sailing_tab(1);cur=SALT;seekMoon=true; }
      break;
  }
}
