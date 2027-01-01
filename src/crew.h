#pragma once
// Save a separate playable world on this machine. A guest becomes the
// owner of that copy. Move character data as a unit, including a cot,
// a fishing line and a pending respawn. The live game keeps its roles.
static void switch_owner(State *t,int id) {
  if (!id) return;
#define TRADE_SEATS(field) do { U tmp[sizeof t->field[0]]; \
  memcpy(tmp,t->field,sizeof tmp); t->field[0]=t->field[id]; \
  memcpy(t->field+id,tmp,sizeof tmp); } while(0)
  TRADE_SEATS(p);
  TRADE_SEATS(anglers);
  TRADE_SEATS(tides.bag);
  TRADE_SEATS(railway.cart);
  TRADE_SEATS(railway.log);
  TRADE_SEATS(cook);
  TRADE_SEATS(runs.run);
  TRADE_SEATS(runs.pad);
  TRADE_SEATS(reef.lead);
  TRADE_SEATS(reef.glide);
  TRADE_SEATS(reef.rest);
  for(int i=0;i<MOON_BOARDS;i++) {
    MoonGame *b=t->hollow.game+i;
    if(!b->revision) continue;
    if(b->author==id) b->author=0;
    else if(!b->author) b->author=id;
  }
  for(int j=0;j<N;j++) if(t->runs.run[j].mode) t->runs.run[j].lap.seat=j+1;
  for(int j=0;j<RUN_RECORDS;j++) {
    U *seat=&t->runs.best[j].seat;
    if(*seat==1) *seat=id+1;
    else if(*seat==id+1) *seat=1;
  }
  for(int i=0;i<HERD;i++) {
    U *leader=&t->herd[i].keeper;
    if (*leader==1) *leader=id+1;
    else if (*leader==id+1) *leader=1;
  }
  for(int j=0;j<LODGERS;j++) {
    D *seat=&t->guests[j].recipient;
    if(*seat==1) *seat=id+1;
    else if(*seat==(D)id+1) *seat=1;
  }
  TRADE_SEATS(fitted);
  U parts[BREEDS-1];
  memcpy(parts,t->wild.trophy[0],sizeof parts);
  memcpy(t->wild.trophy[0],t->wild.trophy[id],sizeof parts);
  memcpy(t->wild.trophy[id],parts,sizeof parts);
  for(int j=0;j<GLOBS;j++) {
    U *by=&t->wild.glob[j].by;
    if(*by==1) *by=id+1;
    else if(*by==id+1) *by=1;
  }
  TRADE_SEATS(land.gift);
  TRADE_SEATS(land.burn);
  TRADE_SEATS(under.wins);
  TRADE_SEATS(under.gear);
  TRADE_SEATS(under.sting);
  TRADE_SEATS(brace);
  TRADE_SEATS(impact);
  int owner=pin_column(t,0),guestPin=pin_column(t,id);
  set_pin(t,id,owner); set_pin(t,0,guestPin);
  TRADE_SEATS(far.sailing);
  TRADE_SEATS(far.boosts);
  TRADE_SEATS(far.wake);
  TRADE_SEATS(far.moored);
  TRADE_SEATS(far.gate);
  TRADE_SEATS(far.best);
  TRADE_SEATS(far.time);
  TRADE_SEATS(journey.charm);
  TRADE_SEATS(hunt.relic);
  TRADE_SEATS(cloud.run);
  TRADE_SEATS(cloud.gust);
  TRADE_SEATS(cloud.spent);
  TRADE_SEATS(hunt.points);
  TRADE_SEATS(hunt.vitality);
  if (((t->hunt.roster>>id)^t->hunt.roster)&1) t->hunt.roster^=(1<<id)|1;
  if (((t->hunt.party>>id)^t->hunt.party)&1) t->hunt.party^=(1<<id)|1;
  if (((t->hunt.struck>>id)^t->hunt.struck)&1) t->hunt.struck^=(1<<id)|1;
  TRADE_SEATS(outfit);
  TRADE_SEATS(jump);
  TRADE_SEATS(lastFall);
#undef TRADE_SEATS
}
static const char *crew_copy(int id) {
  if (id<1 || id>SLOTS || !basepath[0] || strlen(basepath)>590 ||
      (client ? !(joined || heldWorld) : !savefile[0])) return "WORLD NOT READY";
  if (mkdir(basepath,0700) && errno!=EEXIST) return "CHECK SAVE FOLDER";
  if (!empty_slot(basepath,id)) return "CHOOSE AN EMPTY SLOT";
  int fd=copy_lock(basepath,id);
  if (fd<0) return "SLOT IS BUSY";
  const char *error="SLOT CHANGED   CHOOSE AGAIN";
  if (empty_slot(basepath,id)) {
    State local=s;
    switch_owner(&local,me);
    for (int i=0;i<N;i++) local.p[i].active=i==0;
    checkpoint_bytes(packet,&local,world);
    Head h;
    memcpy(&h,packet,sizeof h);
    error=publish_copy(basepath,id,h);
  }
  close(fd);
  return error;
}
static int guests_online(void) {
  int n=0;
  for (int i=1;i<N;i++) n+=s.p[i].active!=0;
  return n;
}
static int copyTo;
static D requestedAt;
static void crew_open(void) {
  copyTo=0;
  openpage(CREW);
}
static void crew_request(void) {
  if (!joined || !client) return;
  D now=millis();
  if (awaiting && now-requestedAt<2400) return;
  requestedAt=now;
  awaiting=now ? now : 1;
  if (awaiting==stamp.ack[me]) awaiting=awaiting==UINT32_MAX ? 1 : awaiting+1;
  memcpy(packet+16,&awaiting,sizeof awaiting);
  enqueue(peers,wrap(4,sizeof awaiting));
}
static const char *crew_status(void) {
  if (diskFault || (stamp.flags&WRITE_FAULT))
    return client ? "HOST SAVE FAILED   Y KEEP A COPY" : "SAVE ERROR   CHECK SPACE AND RETRY";
  if (writer.thread || (stamp.flags&WRITE_BUSY)) return "SAVING WORLD AND PLAYER PACKS";
  if (client && awaiting) {
    if (stamp.ack[me]==awaiting) return "HOST CONFIRMED YOUR SAVE";
    return millis()-requestedAt>5000 ? "NO REPLY YET   A REQUEST AGAIN" : "WAITING FOR HOST TO SAVE";
  }
  if (!stamp.tick || stamp.tick>s.tick) return client ? "HOST CHECKPOINT AVAILABLE ON REQUEST" : "SAVE TO CREATE YOUR FIRST CHECKPOINT";
  static char line[48];
  D age=(s.tick-stamp.tick)/30;
  snprintf(line,sizeof line,"%s   %uS OF PLAY SINCE SAVE",client ? "HOST" : "LOCAL",age);
  return line;
}
static void link_interrupted(void) {
  if (!heldWorld) {
    front();
    warn("LINK LOST OR SLOT IN USE");
    return;
  }
  bool again=page==WAITING;
  neterr=0;
  copyTo=0;
  openpage(LOST_LINK);
  if (wrongWorld) warn("HOST HAS A DIFFERENT WORLD");
  else if (again) warn("STILL OFFLINE   REOPEN THE HOST");
  freeze=1;
}
static void crew_button(int b) {
  if (b==1 || b==6) {
    if (copyTo) { copyTo=0; notice[0]=0; }
    else if (heldWorld) front();
    else openpage(PAUSED);
    return;
  }
  if (copyTo) {
    int delta=(b==14)-(b==13)+9*((b==10)-(b==9));
    if (delta) {
      copyTo=(copyTo-1+delta+SLOTS)%SLOTS+1;
      notice[0]=0;
    } else if (!b) {
      const char *err=crew_copy(copyTo);
      if (err) warn(err);
      else {
        snprintf(notice,sizeof notice,"COPY %02d READY   PLAY SOLO OR HOST",copyTo);
        copyTo=0;
      }
    }
    return;
  }
  notice[0]=0;
  if (b==3) {
    copyTo=next_empty(client ? SLOTS : slot);
    if (!copyTo) warn("ALL SLOTS FULL   NO COPY MADE");
  } else if (!b) {
    if (heldWorld) {
      if (join(peerAddress,peerPort,me)) openpage(WAITING);
      else warn("LINK UNAVAILABLE   WORLD KEPT");
    } else if (client) crew_request();
    else if (!savegame()) warn("SAVE FAILED   RETRY OR KEEP COPY");
    else warn(remember_route() ? "SAVED   WORLD  PACKS  VAULT" : "WORLD SAVED   GUIDE NOT SAVED");
  } else if (b==2 && !client) {
    if (listenfd>=0 && guests_online()) { warn("ASK GUESTS TO LEAVE FIRST"); return; }
    if (!savegame()) { warn("CHECKPOINT FAILED   CHECK FREE SPACE"); return; }
    if (listenfd<0) {
      listenfd=listener(PORT,crewCheck ? "127.0.0.1" : "0.0.0.0");
      if (listenfd<0) { warn("PORT BUSY   STILL SOLO"); return; }
      close_builder();
      hosting=1;
      warn("OPEN   FRIENDS CHOOSE JOIN A WORLD");
    } else {
      netreset();
      hosting=0;
      warn("SAVED   BACK TO SOLO");
    }
  }
}
static void crew_panel(void) {
  box(0,0,SW,SH,0x091423);
  text(12,10,GOLD,2,"CREW");
  text(73,14,heldWorld ? PINK : WHITE,1,"%s",heldWorld ? "OFFLINE" : client ? "GUEST" : listenfd>=0 ? "HOSTING" : "SOLO");
  if (!client) text(141,14,TEAL,1,"SLOT %02d",slot);
  text(206,14,DIM,1,"%s",*s.name ? s.name : home_name(&s));
  panel(10,34,300,99);
  text(19,42,DIM,1,"SEAT      STATUS    HP   X   Z      PLANKS");
  for (int i=0;i<N;i++) {
    int y=59+i*18;
    Player *p=s.p+i;
    bool live=p->active;
    if (i==me) box(14,y-5,292,17,0x25445e);
    D hue=live ? WHITE : 0x7b93a8;
    box(19,y-1,8,9,jacket(s.outfit[i],i));
    if (i) text(32,y,hue,1,"GUEST %d",i);
    else text(32,y,hue,1,"HOST");
    text(79,y,live ? TEAL : DIM,1,"%s",i==me ? "YOU" : !live ? "AWAY" : heldWorld ? "LAST" : "HERE");
    text(140,y,down(i) ? PINK : hue,1,"%2d",p->hp);
    text(168,y,hue,1,"%3d %3d",fl(p->pos.x),fl(p->pos.z));
    text(239,y,hue,1,"%3d",p->inv[BOARD]);
    if (live) icon(269,y-1,p->belt[p->slot],1);
  }
  if (copyTo) {
    bool empty=empty_slot(basepath,copyTo);
    text(-1,142,empty ? TEAL : PINK,1,"<  LOCAL SLOT %02d  >    %s",copyTo,empty ? "EMPTY" : "PROTECTED");
    text(-1,159,WHITE,1,"KEEP YOUR PACK AS HOST OF THE NEW COPY");
    text(-1,173,DIM,1,"%s",heldWorld ? "COPY THE LAST COMPLETE UPDATE" : "THE CURRENT SESSION WILL CONTINUE");
    text(-1,195,GOLD,1,"LEFT RIGHT SLOT   L1 R1 PAGE");
    text(-1,217,notice[0] ? PINK : WHITE,1,"%s",notice[0] ? notice : "A SAVE SEPARATE COPY   B CANCEL");
    return;
  }
  if (heldWorld) {
    text(-1,141,PINK,1,"LINK LOST   WORLD HELD IN MEMORY");
    text(-1,156,DIM,1,"ONLY THE LAST RECEIVED UPDATE IS AVAILABLE");
    box(10,173,300,17,0x203754);
    text(-1,178,WHITE,1,"A REJOIN AS GUEST %d   Y KEEP A COPY",me);
    text(-1,199,GOLD,1,"B LEAVE THIS SESSION");
    text(-1,220,TEAL,1,"%s",notice[0] ? notice : "SAVE A COPY BEFORE SWITCHING WORLDS");
    return;
  }
  text(-1,141,stamp.flags&WRITE_FAULT ? PINK : TEAL,1,"%s",crew_status());
  text(-1,156,DIM,1,"%s",client ? "REJOIN WITH THE SAME GUEST NUMBER" :
       listenfd>=0 ? "LAN 36470 OR USB LINK   TIME CONTINUES" : "SAVE ONCE   PLAY SOLO OR HOST THIS WORLD");
  box(10,173,300,17,0x203754);
  text(-1,178,WHITE,1,"%s",client ? "A ASK HOST TO SAVE   Y KEEP A LOCAL COPY" : "A SAVE NOW    Y KEEP A SEPARATE COPY");
  text(-1,199,GOLD,1,"%s",client ? "HOST OWNS THE SHARED WORLD" :
       listenfd>=0 ? "X CLOSE HOSTING WHEN GUESTS LEAVE" : "X OPEN TO CO-OP ON TRUSTED NETWORK");
  text(-1,220,notice[0] ? WHITE : DIM,1,"%s",notice[0] ? notice : client ? "B BACK TO CAMP MENU" : "SELECT RENAME   B BACK TO CAMP MENU");
}
