#pragma once
enum { CHECK_ROOM, ROOM_OFFER, ROOM_VISIT, ROOM_PAID, ROOM_RELEASE, ROOM_PENDING, ROOM_MOVED, ROOM_DIRECTORY };
typedef struct {
  int k,j,mode,from,action;
  D desk,revision,count,started,sentAt;
  bool tasks,atlas;
  const Wish *w;
} GuestVisit;
static GuestVisit stay;
static const char *const roomNeeds[]={
  "ROOM READY","PLACE A LANTERN BY THE COT OR DESK","FINISH THE ROOF ABOVE THE WALK",
  "CLEAR THE WALK FROM COT TO DESK","CLEAR TWO BLOCKS OVER THE FURNITURE",
  "ADD SOLID FLOOR UNDER COT AND DESK","MOVE OFF THE TOP OF THE DESK",
  "THAT DESK HAS A GUEST","PLACE A VAULT OR BOOKSHELF NEARBY","PUT THE COT BACK"
};
static void lodge_tone(int j,bool reward) {
  enum Cue tone=((enum Cue[]){FXWater,FXSetGlass,FXRustle,FXDeck})[j];
  float pitch=((float[]){1.03f,1.32f,1.55f,.76f})[j];
  cue(tone,.40f,pitch,0);
  cue(FXChink,.32f,pitch,56);
  cue(FXChink,.28f,pitch*((j&1) ? .84f : 1.19f),154);
  if(reward) {
    cue(FXLatch,.25f,1.28f,252);
    cue(FXChink,.29f,1.55f,330);
    cue(FXChink,.22f,1.84f,412);
  }
}
static void room_close(void) {
  openpage(PLAY);
  freeze=1;
  cue(FXBack,.28f,1.1f,0);
}
static void read_guest(int j) {
  stay.j=j;
  stay.revision=s.guests[j].revision;stay.count=s.guests[j].orders;
  stay.w=guest_wish(j);
  stay.started=millis();
  notice[0]=0;
}
static void room_open(int k) {
  openpage(GUESTBOOK);
  freeze=1;
  stay=(GuestVisit){.k=k};
  int j=cot_owner(k);
  if(j<0) {
    for(j=0;j<LODGERS && s.guests[j].desk;j++) {}
    read_guest(j%LODGERS);
    stay.mode=ready_room(k,&stay.desk)==ROOM_OK ? ROOM_OFFER : CHECK_ROOM;
    stay.from=ROOM_OFFER;
  } else {
    read_guest(j);
    stay.mode=stay.from=ROOM_VISIT;
    stay.desk=s.guests[j].desk;
  }
  if(stay.mode!=CHECK_ROOM) lodge_tone(stay.j,false);
  else cue(FXDeck,.44f,1.06f,0);
}
static bool same_visit(void) {
  int k=stay.k;
  if(!valid_cell(k) || s.guests[stay.j].revision!=stay.revision ||
     lodge_target(self(),aim(self()))!=k) return false;
  if(stay.mode==ROOM_OFFER) {
    D desk;
    return ready_room(k,&desk)==ROOM_OK && desk==stay.desk && cot_owner(k)<0;
  }
  return cot_owner(k)==stay.j;
}
static void room_reply(D now) {
  if(stay.mode==ROOM_VISIT || stay.mode==ROOM_RELEASE) {
    if(stay.revision!=s.guests[stay.j].revision || cot_owner(stay.k)!=stay.j) {
      stay.mode=ROOM_MOVED;
      warn("CREW UPDATED THE ROOM   CHECK AGAIN");
    }
    return;
  }
  if(stay.mode!=ROOM_PENDING) return;
  int j=stay.j;
  Lodger g=s.guests[j];
  if(stay.revision==g.revision) {
    if(now-stay.sentAt<2400) return;
    stay.mode=ROOM_MOVED;
    warn("HOST DID NOT CONFIRM   CHECK THE ROOM");
    return;
  }
  if(stay.action==SEE_OFF && !g.cot) { room_close();return; }
  if(g.revision!=stay.revision+1 || g.desk!=stay.desk || cot_owner(stay.k)!=j ||
     (stay.action==GRANT_WISH && (g.orders!=stay.count+1 || g.recipient!=(D)me+1))) {
    stay.mode=ROOM_MOVED;
    warn("CREW UPDATED THE ROOM   CHECK AGAIN");
    return;
  }
  // Keep the just-completed request in the receipt. Never charge the
  // following offer if another player advanced the conversation.
  stay.started=now;
  if(stay.action==GRANT_WISH) stay.mode=ROOM_PAID;
  else {
    read_guest(j);
    stay.mode=ROOM_VISIT;
  }
  lodge_tone(j,true);
}
static void send_visit(int action) {
  if(!same_visit()) { stay.mode=ROOM_MOVED;warn("ROOM CHANGED   LOOK AGAIN");return; }
  if(action==GRANT_WISH) {
    WishCheck got=wish_check(self(),stay.j);
    if(!got.done || !got.space) {
      warn(!got.space ? "MAKE SPACE IN YOUR PACK FIRST" :
        stay.count==1 ? "BUILD NEAR THE DESK   Y DETAILS" : "CHECK YOUR PACK   Y FIND SUPPLIES");
      cue(FXBack,.35f,.82f,0);
      return;
    }
  }
  if(next.op) { warn("CREW BUSY   TRY AGAIN");return; }
  Cmd card=visit_card(stay.k,stay.j,action,stay.desk);
  stay.mode=ROOM_PENDING;
  stay.action=action;
  stay.sentAt=millis();
  notice[0]=0;
  if(client || listenfd>=0) { next=card;return; }
  host_visit(self(),card);
  if(stay.revision==s.guests[stay.j].revision) {
    stay.mode=ROOM_MOVED;
    warn("ROOM CHANGED   LOOK AGAIN");
  } else room_reply(stay.sentAt);
}
// A map visit never spends from the pack. Even if the cot or a
// request changes while browsing, there is no actionable handoff.
static void guest_list(int first) {
  bool atlas=!cur;
  if((unsigned)first>=LODGERS) {
    first=0;
    for(int j=0;j<LODGERS;j++) if(s.guests[j].desk) { first=j;break; }
  }
  openpage(GUESTBOOK);
  stay=(GuestVisit){.mode=ROOM_DIRECTORY,.atlas=atlas,.from=selectedPlace};
  read_guest(first);
  freeze=1;
  cue(FXTurn,.37f,1.1f,0);
}
static void browse_lodges(int b) {
  int j=stay.j;
  if(b==1) {
    openpage(MAP);
    if(stay.atlas) {
      mineMap=vaultPage=false;
      selectedPlace=place(stay.from).name ? stay.from : CAMP;
    } else cur=2;
    return;
  }
  int move=(b==14 || b==12 || b==10)-(b==13 || b==11 || b==9);
  if(move) {
    read_guest((j+move+LODGERS)%LODGERS);
    lodge_tone(stay.j,false);
    return;
  }
  if(!s.guests[j].desk) { if(!b || b==2) warn("INVITE AT A COT WITH Y");return; }
  if(b==3) { stay.tasks=!stay.tasks;cue(FXTurn,.36f,1.2f,0); }
  if(b==0 || b==2) {
    int dest=GUEST_ROUTE+j;
    if(b==2) tracking=tracking==TRACK_PLACE+dest ? 0 : TRACK_PLACE+dest;
    openpage(MAP);mineMap=vaultPage=false;selectedPlace=dest;
    freeze=1;
  }
}
static void room_button(int b) {
  if(stay.mode==ROOM_DIRECTORY) { browse_lodges(b);return; }
  if(stay.mode==ROOM_PENDING) return;
  if(stay.mode==ROOM_MOVED) {
    if(b==0 || b==1) room_close();
    return;
  }
  if(stay.mode==ROOM_RELEASE) {
    if(b==6) send_visit(SEE_OFF);
    else if(b==1) stay.mode=ROOM_VISIT;
    return;
  }
  if(stay.mode==CHECK_ROOM) {
    D desk=0;
    bool ready=ready_room(stay.k,&desk)==ROOM_OK || cot_owner(stay.k)>=0;
    if((b==0 && ready) || b==3) {
      if(!ready || lodge_target(self(),aim(self()))!=stay.k) room_close();
      else if(stay.from==ROOM_VISIT) stay.mode=stay.from;
      else room_open(stay.k);
    } else if(b==1) {
      if(ready) stay.mode=stay.from;
      else room_close();
    }
    return;
  }
  if(b==1) { room_close();return; }
  if(stay.mode==ROOM_PAID) {
    if(b==0 || (b==10 && stay.count==HOME_ORDERS-1)) {
      if(b==10) { openpage(PLANS);cur=TIDE_WELL+stay.j;return; }
      if(cot_owner(stay.k)!=stay.j) { room_close();return; }
      read_guest(stay.j);
      stay.mode=ROOM_VISIT;
    }
    return;
  }
  notice[0]=0;
  if(stay.mode==ROOM_OFFER) {
    int move=(b==14 || b==12 || b==10)-(b==13 || b==11 || b==9);
    if(move) {
      read_guest((stay.j+move+LODGERS)%LODGERS);
      lodge_tone(stay.j,false);
    }
    if(b==2 && s.guests[stay.j].cot) {
      openpage(MAP);mineMap=vaultPage=false;selectedPlace=GUEST_ROUTE+stay.j;
      return;
    }
    if(b==3) { stay.mode=CHECK_ROOM;stay.from=ROOM_OFFER; }
    if(b==0) {
      if(s.guests[stay.j].cot) { warn("ALREADY HERE   X AT THEIR COT TO MOVE");return; }
      send_visit(INVITE_IN);
    }
    return;
  }
  if(stay.mode!=ROOM_VISIT) return;
  if(b==3) { stay.tasks=!stay.tasks;cue(FXTurn,.36f,1.2f,0);return; }
  if(b==2) { stay.mode=ROOM_RELEASE;cue(FXBack,.28f,.9f,0);return; }
  if(b==10 && stay.count>=HOME_ORDERS) { openpage(PLANS);cur=TIDE_WELL+stay.j;return; }
  if(b==0) send_visit(GRANT_WISH);
}

// Paint the full-detail rig at the optical center. Copy the small frame
// before drawing the register so the lens never stretches a face at the
// edge of the screen. This also leaves all text at native resolution.
enum { PORTRAIT_W=112, PORTRAIT_H=110 };
static D guestPortrait[PORTRAIT_H][PORTRAIT_W];
static void paint_guest(int j,float time,bool talking) {
  int x0=(SW-PORTRAIT_W)/2,y0=(SH-PORTRAIT_H)/2;
  D hue=lodgeHue[j];
  memset(depth,0,sizeof depth);
  for(int y=0;y<PORTRAIT_H;y++) {
    D col=mix(0x101a39,mix(0x3e416c,hue,126),min(256,y*3));
    if(y>=91) col=y==91 || y==101 ? 0x4d2a35 : (D[]){0x834436,0x9c5439,0xae6740}[min(2,(109-y)/7)];
    for(int x=0;x<PORTRAIT_W;x++) {
      pixels[y0+y][x0+x]=col;
      depth[y0+y][x0+x]=12;
    }
  }
  for(int n=0;n<20;n++) {
    D key=hash(n+113);
    D c=mix(0x3d5674,WHITE,(int)(124+102*sinf(n+time*.107f)));
    box(x0+key%108,y0+((key>>8)%65),1+n%2,1+n%2,c);
  }
  for(int i=0;i<14;i++) {
    int h=10+(int)(hash(i+4)%24);
    box(x0+8*i,y0+91-h,8,h,0x233452);
    if(i%2) box(x0+8*i+2,y0+98-h,3,4,0xffb867);
  }
  for(int i=0;i<2;i++) {
    int x=x0+i*99;
    box(x,y0,13,91,0x582e40);
    box(x+4,y0,4,91,0x8b4950);
    box(x,y0+52,13,5,0xeea955);
    box(x+1,y0+5,11,20,0x381d37);
    box(x+3,y0+7,7,16,0xff7145);
    box(x+4,y0+9,5,12,0xffca61);
    box(x+5,y0+12,3,7,WHITE);
  }
  for(int n=0;n<6;n++) box(124+n*3,163+n,72-n*6,1,0x512b3b);
  Lens l={.eye={0,.646f,1.91f},.right={1,0,0},.up={0,.995f,-.0998f},.forward={0,-.0998f,-.995f}};
  float saved=focal;
  set_projection(195);
  lodge_pose(l,upright(v(0,0,0),PI-.23f+.093f*sinf(time*.052f)),j,time,true,true,talking);
  set_projection(saved);
  for(int y=0;y<PORTRAIT_H;y++) memcpy(guestPortrait[y],pixels[y0+y]+x0,sizeof guestPortrait[y]);
}
static void book_star(int x,int y,bool on,D color) {
  D c=on ? color : 0x475571;
  box(x-1,y-5,3,11,c);box(x-5,y-1,11,3,c);
  box(x-3,y-3,7,7,c);
  box(x-1,y-1,3,3,on ? WHITE : 0x23304c);
}
static void room_title(void) {
  box(0,0,SW,SH,0x10192e);
  box(0,0,SW,30,0x182640);
  box(0,30,SW,1,0x344966);
  box(12,3,6,7,0x765747);
  box(9,8,12,14,0xcf6744);
  box(11,10,8,10,0xffb546);
  box(13,12,4,7,WHITE);
  box(8,6,14,2,GOLD);
  box(8,22,14,2,GOLD);
  text(29,8,WHITE,2,"LANTERN LODGE");
  for(int i=0;i<LODGERS;i++) book_star(217+i*24,14,s.guests[i].orders>=HOME_ORDERS,lodgeHue[i]);
}
static void room_guide(void) {
  room_title();
  D desk=0;
  int result=cot_owner(stay.k)>=0 ? ROOM_OK : ready_room(stay.k,&desk);
  text(12,42,result ? PINK : TEAL,1,"%s",roomNeeds[result]);
  box(10,58,103,98,0x213550);
  for(int n=0;n<4;n++) {
    box(15+n*23,63,21,12,0xa8643d);
    box(15+n*23,63,21,3,0xd79352);
    box(15+n*23,137,21,12,0x71503b);
    box(15+n*23,137,21,3,0xa56945);
  }
  box(54,63,15,12,GOLD);
  box(57,65,9,8,WHITE);
  icon(19,115,BED,2);icon(87,115,CHEST,2);
  for(int i=0;i<7;i++) box(41+6*i,122,3,2,DIM);
  book_star(62,95,true,TEAL);
  text(125,64,GOLD,1,"ONE BEDROOM PER GUEST");
  text(125,82,WHITE,1,"COT AND VAULT OR BOOKSHELF");
  text(125,95,WHITE,1,"1 TO 3 STEPS ON LEVEL FLOOR");
  text(125,108,WHITE,1,"CLEAR TWO BLOCKS ABOVE BOTH");
  text(125,121,WHITE,1,"DRY WALK AND ROOF 3 TO 5 UP");
  text(125,134,WHITE,1,"LANTERN BESIDE OR IN ROOF");
  text(-1,171,TEAL,1,"USE THE LODGE PLAN OR BUILD YOUR OWN");
  text(-1,187,DIM,1,"L2 STILL SETS RESPAWN AND OPENS THE VAULT");
  text(-1,220,GOLD,1,"%s",result ? "B BACK TO BUILDING" : "A RETURN TO THE REGISTER");
}
static void wish_stock(int y,int a,int amount,int need,const char *what) {
  D color=amount>=need ? TEAL : PINK;
  icon(142,y-1,a,1);
  text(157,y,WHITE,1,"%s",what);
  text(265,y,color,1,"%3d/%d",min(amount,999),need);
}
static const char *room_hint(int j,const Wish *w,WishCheck check) {
  if(stay.count==1) {
    const char *build[]={"MAKE GLASS AND CUT STONE AT THE BENCH","PLANS   MUSIC BOX AND 3 LANTERNS",
      "BUILD A BOOKSHELF   L2 BERRIES FOR FLEECE","PLANS   BUILD A NURSERY BY THE LODGE"};
    return build[j];
  }
  int item=check.first<w->na ? w->a : check.second<w->nb ? w->b : w->a;
  if(item==GLASS) return "GLASS   WORKBENCH   3 SAND AND 1 STONE";
  if(item==TILES) return "MOSAIC   TRADE OR CRAFT WITH GLASS AND CUT STONE";
  if(item==FOOD) return "TRAIL PIE   2 SUNFRUIT AND 1 BERRIES AT BENCH";
  if(item==DIRT) return "EARTH   MINE JUST BELOW THE GRASS";
  if(item==ROSE) return "CORAL   TRADE WITH RILL OR DIVE BELOW THE SURF";
  return supply_hint(item);
}

static void room_panel(D now) {
  if(stay.mode==CHECK_ROOM) { room_guide();return; }
  int j=stay.j;
  Lodger g=s.guests[j];
  float t=(now%1440000)/33.3333f;
  D hue=lodgeHue[j];
  bool list=stay.mode==ROOM_DIRECTORY;
  if(list && stay.revision!=g.revision) read_guest(j);
  bool offer=stay.mode==ROOM_OFFER || (list && !g.desk),paid=stay.mode==ROOM_PAID;
  const Wish *w=stay.w;
  paint_guest(j,t,now-stay.started<1190);
  room_title();
  box(9,38,120,118,0x523647);
  box(10,37,118,116,hue);
  box(11,38,116,114,0x21162d);
  for(int y=0;y<PORTRAIT_H;y++) memcpy(pixels[40+y]+13,guestPortrait[y],sizeof guestPortrait[y]);
  text(140,41,hue,2,"%s",lodgerName[j]);
  for(int i=0;i<HOME_ORDERS;i++) book_star(259+19*i,47,g.orders>(D)i,GOLD);
  text(141,61,DIM,1,"%s",tradeTitle[j]);
  box(141,74,168,1,0x3a4c65);
  const char *line=w->line,*hint="",*prompt="";
  char buf[52]="",action[52]="";
  D ink=hue;
  if(offer) {
    const char *welcome[]={"I MAKE WINDOWS THAT CATCH THE TIDE.",
      "I TUNE BELLS BY EAR.  BOTH EARS.","I KNOW A STITCH FOR EVERY SEASON.",
      "I COOK FROM SEED TO SUPPER."};
    text(141,84,GOLD,1,"<   GUEST %d OF 4   >",j+1);
    text(141,101,WHITE,1,"%s",g.cot ? "ALREADY ON THIS ISLAND" : g.orders ? "WELCOME BACK" : "READY TO MOVE IN");
    text(141,122,DIM,1,"%s",g.orders>=HOME_ORDERS ? "EARNED PLAN" : "THREE WISHES EARN");
    text(141,137,hue,1,"%s",shapes[TIDE_WELL+j]);
    line=welcome[j];
    if(g.cot) snprintf(buf,sizeof buf,"COT AT %d %d   X THERE TO MOVE ME",g.cot&255,(g.cot>>8)&255);
    else snprintf(buf,sizeof buf,"SHARE THIS ROOM   KEEP YOUR RESPAWN");
    hint=list ? "INVITE WITH Y AT A LIT COVERED COT" : buf;
    prompt=list ? "D PAD GUEST   B BACK TO MAP" : g.cot ? "D PAD GUEST   X FIND COT   Y ROOM   B BACK" :
      "D PAD GUEST   A INVITE   Y ROOM   B BACK";
  } else if(stay.mode==ROOM_RELEASE) {
    text(141,87,GOLD,1,"SAY GOODBYE?");
    text(141,106,WHITE,1,"FREE THIS ROOM AND DESK");
    text(141,123,DIM,1,"KEEP PROGRESS AND PLANS");
    line="I CAN ALWAYS COME BACK.";
    hint="INVITE ME AT ANY READY COT";
    prompt="START CONFIRM   B CANCEL";
  } else if(stay.mode==ROOM_PENDING || stay.mode==ROOM_MOVED) {
    text(141,91,GOLD,1,"%s",stay.mode==ROOM_PENDING ? "ASKING THE HOST..." : "CHECK THE ROOM");
    line="THE CREW SHARES THIS LODGE.";
    prompt=stay.mode==ROOM_PENDING ? "WAITING FOR THE ISLAND" : "B RETURN";
  } else if(paid) {
    bool gift=stay.count==HOME_ORDERS-1;
    text(141,84,GOLD,1,"%s",gift ? "NEW BUILD PLAN" : "WISH COMPLETE");
    if(gift) text(141,102,hue,1,"%s",shapes[TIDE_WELL+j]);
    else text(141,102,WHITE,1,"%s",w->title);
    if(s.mode==2) text(141,128,TEAL,1,"CREATIVE   FREE SUPPLIES");
    else {
      icon(142,121,w->out,2);
      text(166,126,TEAL,1,"+%d %s",w->count,names[w->out]);
    }
    line=w->thanks;
    hint=gift && friends_home(&s)==LODGERS ? "INNKEEPER OUTFIT EARNED   X THEN X THEN Y" :
       gift ? "FIND THIS PLAN IN THE GIFTS SET" : "THANK YOU FOR HELPING";
    prompt=gift ? "A NEXT   R1 SEE PLAN   B BACK" : "A NEXT WISH   B BACK";
    for(int i=0;i<8;i++) {
      D q=hash(i+95);
      int v=(int)(q%98+t*(1+(i%3)*.3f))%100;
      if(v%46<26) book_star((i&1 ? 110 : 21)+i%4,142-v,true,i&1 ? WHITE : GOLD);
    }
  } else {
    WishCheck check=wish_check(self(),j);
    bool build=stay.count==1,repeat=stay.count>=HOME_ORDERS;
    text(141,82,WHITE,1,"%s",w->title);
    text(141,97,GOLD,1,"%s",build ? "BUILD BY MY DESK" : repeat ? "FROM YOUR PACK   TRADE" : "FROM YOUR PACK");
    wish_stock(113,w->a,check.first,w->na,build ? wishPlace[j] : names[w->a]);
    if(w->nb) wish_stock(128,w->b,check.second,w->nb,build && j==CRESS ? "WATERED" : names[w->b]);
    if(s.mode==2) text(141,144,DIM,1,"%s",build ? "KEEP YOUR BUILD" : "CREATIVE   NO COST");
    else text(141,144,DIM,1,"GIFT   %d %s",w->count,names[w->out]);
    if(stay.tasks) {
      line=room_hint(j,w,check);
      hint=build && j==CRESS ? "OR PUT WATER NEXT TO THE SOIL" : build ? "WITHIN 5 OF DESK   2 DOWN TO 4 UP" : "CARRY GOODS IN YOUR PACK   A TO SHARE";
    } else {
      if(repeat) hint="R1 VIEW PLAN   NEW TRADE AFTER EACH GIFT";
      else if(build) hint="WITHIN 5 BLOCKS   YOUR BUILD STAYS";
      else hint=stay.count==2 ? "ONE LAST WISH EARNS MY BUILD PLAN" : "FINISH 3 WISHES FOR A NEW BUILD PLAN";
    }
    snprintf(action,sizeof action,"A %s   Y %s   X GOODBYE   B BACK",
      build ? "CHECK" : "GIVE",stay.tasks ? "STORY" : "HINT");
    prompt=action;
    if(list) {
      bool active=tracking==TRACK_PLACE+GUEST_ROUTE+j;
      snprintf(action,sizeof action,"< > GUEST  A MAP  X %s  Y HINT  B BACK",active ? "UNTRACK" : "TRACK");
      if(!stay.tasks) {
        snprintf(buf,sizeof buf,"COT X%d Z%d   RETURN AND PRESS Y TO HELP",g.cot&255,(g.cot>>8)&255);
        hint=buf;
      } else if(!build) hint="CARRY GOODS TO THE LODGE   Y AT THE COT";
    }
  }
  box(9,165,301,42,0x243249);
  box(9,165,3,42,ink);
  for(int i=0;i<5;i++) box(43-i,160+i,1+i*2,1,0x243249);
  text(-1,174,WHITE,1,"%s",line);
  text(-1,191,notice[0] ? PINK : ink,1,"%s",notice[0] ? notice : hint);
  text(-1,220,WHITE,1,"%s",prompt);
}
