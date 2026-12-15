#pragma once
static int speaker;
static int deals[ITEMS],dealCount;
static void list_deals(void) {
  Mob *m=s.crit+speaker;
  const Project *job=request(m);
  dealCount=0;
  if (job) deals[dealCount++]=deal_id(speaker,job->deal);
  for(int i=1;i<ITEMS;i++) {
    Trade t=offer(m,i);
    if (t.pay==i && (!job || job->deal.pay!=i)) deals[dealCount++]=deal_id(speaker,t);
  }
  cur=min(cur,max(0,dealCount-1));
}
static bool talkTips;
static int trade_route(void) {
  if (s.crit[speaker].kind!=TRADER) return 1+town_id(s.crit+speaker);
  return next_parcel()>=0 ? TRACK_PLACE+PARCELS :
         s.won && (!s.court[0] || s.seals>=4) ? TRACK_PLACE+CAMP : 3;
}
static void back_to_trade(void) {
  int saved=tradeReturn;
  openpage(TALK);
  talkTips=false;
  list_deals();
  for (int j=0;j<dealCount;j++) if (deals[j]==saved) { cur=j; return; }
  msg(self(),"OFFER CHANGED   CHECK THE LIST");
}
static void visit_friend(void) {
  int d=speaker-6;
  if (shared(d)) {
    giftReturn=dealCount ? deals[cur] : -1;
    openpage(PLANS);cur=MOSS_MILL+d;
  } else if (can_share(speaker)) {
    if ((client || listenfd>=0) && next.op) { msg(self(),"WAIT FOR CREW UPDATE");return; }
    sendop(SHARE_MEAL,d);
  } else track_visit(d);
}
static void talk_menu(int dy,int ok,int back,int tab) {
  if (back) {
    if (talkTips) { talkTips=false; return; }
    openpage(PLAY); freeze=1; return;
  }
  if (tab) {
    int route=trade_route();
    tracking=tracking==route ? 0 : route;
    self()->ttl=0;
    return;
  }
  if (dy && dealCount) { cur=(cur+dy+dealCount)%dealCount; self()->ttl=0; }
  if (ok && dealCount) {
    if (!talkTips) { sendop(BARTER,deals[cur]); return; }
    int recipe=material_recipe((deals[cur]>>5)&63);
    if (recipe>=0) {
      tradeReturn=deals[cur];
      openpage(BOOK);
      cur=recipe;
    }
  }
}
// Animate the same rig even during a paused conversation. Clear the
// depth outside its frame so neither hat nor hand can overlap the text.
static void portrait(Mob m,D beat) {
  memset(depth,0,sizeof depth);
  for (int y=12;y<77;y++) for (int x=14;x<83;x++) {
    depth[y][x]=12.f;
    pixels[y][x]=mix(0x365574,0x122438,3*(y-12));
  }
  Player camera={.pos={64,18,64}};
  m.pos=v(61.94f,19.39f,60.36f);
  m.a=PI-.32f+.12f*sinf(beat*.064f+speaker);
  draw_resident(&camera,m,speaker,beat,true);
}
static const char *trade_hint(int item) {
  switch (item) {
    case LEAF: return "SHEAR A TREE CANOPY WITH R2";
    case FOOD: return "USE AN OVEN OR CRAFT WITH FRUIT AND BERRIES";
    case TILES: return "MOSAIC   CRAFT CUT STONE WITH GLASS";
    case BRICK: return "MAKE BRICK FROM EARTH AND STONE";
    default: return supply_hint(item);
  }
}
static void conversation(D beat) {
  Mob *m=s.crit+speaker;
  bool farmer=m->kind==FARMER,camp=m->kind==TRADER;
  int dish=speaker-6;
  bool neighbor=neighbor_on(&s,dish);
  int town=town_id(m),stage=s.trust[town],route=trade_route();
  const Project *job=request(m);
  list_deals();
  box(0,0,SW,SH,0x091423);
  panel(10,8,300,73);
  portrait(*m,beat);
  text(91,16,GOLD,2,"%s",resident(speaker));
  text(153,19,TEAL,1,"%s",camp ? "CAMP OUTFITTER" : farmer ?
       speaker<8 ? "WEST GROWER" : "EAST GARDENER" : speaker<8 ? "WEST BAKER" : "EAST GLAZIER");
  const char *line=camp ? parcel_count()==4 ? "CINDER LOVES THE TRAILS." :
        s.parcel[0] && glow_rank()==2 ? "FOLLOW THE ROADS TO MY PARCELS." :
        glow_rank()==2 ? "THE MOTHS KEEP YOUR PATH LIT." : "TAKE BERRIES TO THE MINE MOTHS." :
      job ? job->name : night_market(town) ? "DANCE WITH US UNTIL SUNRISE." :
      farmer ? speaker<8 ? "THE CANAL KEEPS MY ROOTS COOL." : "BRING CANOPY FOR CEDAR." :
      stage>=2 ? "TRY Y AT MY GLAZED OVEN." :
               speaker<8 ? "I CAN HELP BAKE YOUR PIES." : "I MELT SAND INTO GLASS.";
  if (neighbor) {
    static const char *const favorite[DISHES]={
      "A BUN FOR THE ROAD?","TOAST WITH SUNFRUIT GLAZE!","I SMELL THE TIDE.","MOON TART! MY FAVORITE."
    };
    static const char *const thanks[DISHES]={
      "MY MILL SOWS ITS OWN SEED.","LET US BAKE SIDE BY SIDE.","BUILD MY GALLERY AT SEA.","PLAY OUR SONG AT HOME."
    };
    if (can_share(speaker)) line=favorite[dish];
    else if (shared(dish) && m->wait>45) line=thanks[dish];
  }
  text(91,39,WHITE,1,"%s",line);
  if (camp) text(91,60,DIM,1,"MOTHS %d/2   PARCELS %d/4",glow_rank(),parcel_count());
  else {
    text(91,60,DIM,1,"TRUST %d/4",stage);
    for (int i=0;i<4;i++)
      box(155+i*13,59,10,9,i<stage ? TEAL : i==stage && job ? GOLD : 0x354967);
    text(215,60,job ? GOLD : DIM,1,"%s",job ? "REQUEST" : stage>=FRIENDS ? "FRIENDS" : "VILLAGE");
  }
  Player *p=self();
  if (talkTips && dealCount) {
    Trade t=offer(m,(deals[cur]>>5)&63);
    panel(10,87,300,102);
    icon(19,95,t.pay,2);
    text(42,100,GOLD,1,"BRING %d %s",t.cost,names[t.pay]);
    text(217,100,p->inv[t.pay]>=t.cost ? TEAL : PINK,1,"PACK  %d",p->inv[t.pay]);
    text(-1,119,WHITE,1,"%s",trade_hint(t.pay));
    box(20,134,280,1,0x30455f);
    if (camp) {
      text(-1,144,TEAL,1,"FIND FOUR PARCELS FOR CINDER");
      text(-1,157,WHITE,1,"SHE HALVES REGULAR HUNGER OUTSIDE");
    } else if (stage<LEN(projects)) {
      const Project *up=projects+stage;
      int id=6+2*town+(up->role==BAKER);
      text(-1,144,TEAL,1,"NEXT   %s NEEDS %d %s",resident(id),up->deal.cost,names[up->deal.pay]);
      text(-1,157,WHITE,1,"UNLOCKS %s",((const char *[]){"GARDEN   DOUBLE GROWTH","BAKEHOUSE   THREE PIES","LODGE AND OVEN MOSAIC","NIGHT MARKET"})[stage]);
    } else {
      text(-1,144,TEAL,1,"NIGHT MARKET   %s",night_market(town) ? "OPEN" : "WAIT FOR A DRY NIGHT");
      text(-1,157,WHITE,1,"SWAP MOSAIC FOR FLEECE OR GLASS FOR LIGHTS");
    }
    text(-1,174,GOLD,1,"%s",material_recipe(t.pay)>=0 ? "A FIND RECIPE   B BACK TO TRADES" : "UP DOWN ITEM   B BACK TO TRADES");
  } else {
    text(23,91,DIM,1,"GIVE");
    text(136,91,DIM,1,"RECEIVE");
    text(251,91,DIM,1,"YOU HAVE");
    for(int i=0;i<dealCount;i++) {
      int y=108+i*15;
      Trade t=offer(m,(deals[i]>>5)&63);
      if (i==cur) {
        box(12,y-3,296,14,0x28465f);
        box(12,y-3,3,14,GOLD);
      }
      icon(23,y,t.pay,1);
      text(37,y,cur==i ? GOLD : WHITE,1,"%d %s",t.cost,names[t.pay]);
      text(117,y,TEAL,1,">");
      icon(136,y,t.product,1);
      text(150,y,WHITE,1,"%d %s",t.count,names[t.product]);
      text(263,y,p->inv[t.pay]>=t.cost ? TEAL : PINK,1,"%3d",p->inv[t.pay]);
    }
    text(-1,185,p->ttl ? GOLD : TEAL,1,"%s",p->ttl ? p->note :
         job && !cur ? "VILLAGE REQUEST   EARN TRUST" : "TRADE DIRECTLY FROM YOUR PACK");
  }
  const char *name=route==3 ? "BEACON" : route==TRACK_PLACE+PARCELS ? "PARCELS" :
                   route==TRACK_PLACE+CAMP ? "CAMP" : "REQUEST";
  text(-1,203,WHITE,1,"X %s %s   %s",tracking==route ? "UNTRACK" : "TRACK",name,
       talkTips ? "UP DOWN ITEM" : "Y TIPS   A TRADE   B BACK");
  if (!neighbor) text(-1,221,DIM,1,"%s",client || listenfd>=0 ? "ONLINE   TIME CONTINUES" : "WORLD PAUSED");
  else {
    int d=dish;
    if(shared(d)) text(13,221,TEAL,1,"R1 VIEW %s",shapes[MOSS_MILL+d]);
    else if(can_share(speaker)) text(13,221,GOLD,1,"R1 SHARE %s   FREE",dishes[d].name);
    else text(13,221,TEAL,1,"R1 %s %s",tracking==VISIT_ROUTE+d ? "UNTRACK" : "TRACK",dishes[d].name);
    text(212,221,DIM,1,"%s",client || listenfd>=0 ? "ONLINE   LIVE" : "WORLD PAUSED");
  }
}

// The same worker and quote as the tracked line on the HUD. Hide the
// marker behind walls and outside the current drawing range.
static void village_marker(Player *cam) {
  V q;
  bool ready;
  if (visit_route(tracking)) {
    int d=tracking-VISIT_ROUTE;
    if (!visit_open(d)) return;
    Visit goal=supper_stop(d);
    q=goal.q;
    q.y+=goal.speaker<0 ? 1.52f : 2.36f;
    ready=goal.kind==VISIT_TABLE;
  } else {
    if (tracking<1 || tracking>2 || s.crit[6].kind!=FARMER) return;
    int town=tracking-1,stage=s.trust[town];
    if (stage>=LEN(projects)) return;
    const Project *job=projects+stage;
    q=s.crit[6+2*town+(job->role==BAKER)].pos;
    q.y+=2.36f;
    ready=self()->inv[job->deal.pay]>=job->deal.cost;
  }
  Lens l=lens(cam);
  q.y+=.075f*sinf(s.tick*.13f);
  V delta=add(q,mul(l.eye,-1));
  float z=dot(delta,l.forward);
  if (z<2 || z>farclip || fabsf(dot(delta,l.right))>z*.88f ||
      fabsf(dot(delta,l.up))>z*.6f) return;
  // In a close conversation the overhead gem would cross the pinned
  // request line. Float beside the hat while the resident is in range.
  float side=limit((6.f-z)*.63f,0,1);
  q=add(q,mul(add(l.right,v(0,-.89f,0)),.81f*side));
  if (solid(get(q))) return;
  Joint gem=bank(upright(q,cam->yaw),PI*.25f);
  float r=limit(z*.048f,.16f,.41f);
  cube(l,gem,0,0,0,r*1.42f,r*1.42f,.05f,INK);
  cube(l,gem,0,0,-.036f,r,r,.06f,ready ? TEAL : GOLD);
  if (ready) cube(l,gem,0,0,-.08f,r*.45f,r*.45f,.04f,WHITE);
}
