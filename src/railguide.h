#pragma once
// Look down the track, not down the player's sight line. A single-exit
// bend carries a buffered choice through to the following switch.
typedef struct {
  D tie;
  int blocks,enter,ways,chosen,suggested;
} RailSwitch;
static int relative_turn(int from,int to) {
  return from==to ? TURN_AHEAD : ((to+1)&3)==from ? TURN_LEFT : TURN_RIGHT;
}
static int mail_suggestion(RailMap m,D tie,int enter,int ways,int mail) {
  int x=tie&255,z=(tie>>8)&255;
  if (x!=LINE_X || (z!=m.fork && z!=m.north)) return 0;
  int center=z==m.fork ? 0 : 2;
  // A completed run should head down the stem. Coming from the
  // north switch, the middle is quickest, then the shorter outer loop.
  if(mail==ALL_MAIL) {
    if(ways&4) return relative_turn(enter,2);
    if(z==m.north && (ways&2)) return relative_turn(enter,1);
  }
  int paths[]={3,center,1};
  // Start on the west circuit. Crossing the central bridge after
  // each outer loop takes us past the last letter and back to the depot.
  if(mail && !(mail&(1<<BELFRY)) && (ways&(1<<center)))
    return relative_turn(enter,center);
  for(int i=0;i<LINE_GATES;i++)
    if(!(mail&(1<<i)) && (ways&(1<<paths[i]))) return relative_turn(enter,paths[i]);
  if(ways&(1<<center)) return relative_turn(enter,center);
  // A reversal can put the only unvisited drop behind the driver.
  // Take an outer loop instead of sending them home empty-handed.
  if(ways&2) return relative_turn(enter,1);
  if(ways&8) return relative_turn(enter,3);
  return 0;
}
static int depot_turn(D tie,int enter,int ways) {
  int x=tie&255,z=(tie>>8)&255;
  if(!on_line(x,tie>>16,z)) return 0;
  const LinePath *path=line_path(false);
  int best=GUIDE_N,hint=0;
  int public=rail_paths(tie,true)&ways;
  for(int i=0;i<4;i++) if(public&(1<<i)) {
    int k=path_node(x+railX[i],LINE_Y,z+railZ[i]);
    if(k>=0 && path->steps[k]>=0 && path->steps[k]<best) {
      best=path->steps[k];
      hint=relative_turn(enter,i);
    }
  }
  return hint;
}
static RailSwitch next_switch(const Cart *c) {
  D tie=c->tie;
  int d=c->exit,mail=c->mail;
  bool guiding=c->clock || at_depot(tie);
  RailMap m=line_map(s.seed);
  // Boarding in the middle of a junction allows a choice before
  // departure. Match drive_cart's decision at that very same tie.
  bool here=!c->speed && !c->cruise && c->phase==CART_CENTER && c->enter==c->exit;
  for(int i=here ? 0 : 1;i<=96;i++) {
    if(i) {
      if(guiding && (i>1 || c->phase<CART_CENTER)) {
        int j=signal_at(m,tie&255,(tie>>8)&255);
        if(j>=0) mail|=1<<j;
      }
      tie=rail_neighbor(tie,d);
      if(!tie || tie==c->tie) break;
    }
    int ways=rail_outlets(tie,d,guiding);
    if(!ways) break;
    if(rail_fork(ways)) {
      int pick=rail_choose(ways,d,c->turn);
      int hint=guiding ? mail_suggestion(m,tie,d,ways,mail) : depot_turn(tie,d,ways);
      return (RailSwitch){tie,i,d,ways,relative_turn(d,pick),hint};
    }
    if(i && paw_floor(tie)==BELL_STOP) break;
    d=rail_choose(ways,d,TURN_AUTO);
  }
  return (RailSwitch){0};
}
static const D drop_colors[3]={0x55ecc0,0x96ceff,0xff8d54};
static void post_mark(int x,int y,int kind,bool stamped,bool small) {
  D color=drop_colors[kind];
  if(small) {
    box(x-3,y-3,7,7,INK);
    box(x-2,y-2,5,5,color);
    box(x-1,y-1,3,3,stamped ? INK : WHITE);
    return;
  }
  box(x-8,y-6,17,13,INK);
  box(x-7,y-5,15,11,stamped ? lit(color,140) : color);
  box(x-6,y-4,13,9,stamped ? INK : 0xfff2ce);
  if(stamped) {
    for(int i=0;i<4;i++) box(x-5+i,y-1+i,2,2,color);
    for(int i=0;i<7;i++) box(x-2+i,y+2-i,2,2,color);
  } else {
    for(int i=0;i<6;i++) {
      box(x+i,y-i+1,2,1,0x864744);
      box(x-i-1,y-i+1,2,1,0x864744);
    }
    box(x-1,y,3,3,color);
  }
}
static int rail_scale(int point,int start,int end,int size) {
  return ((point-start)*size+(end-start)/2)/(end-start);
}
static void line_chart(int x,int y,int w,int h,bool small) {
  RailMap m=line_map(s.seed);
  int center=x+rail_scale(LINE_X,m.west,m.east,w);
  int fork=y+rail_scale(m.fork,m.north,LINE_Z,h);
  int t=small ? 0 : 1;
  D iron=small ? 0xa9b9cc : 0xe0b475;
  Cart *c=s.railway.cart+me;
  int mail=c->clock ? c->mail : s.railway.log[me].dispatches;
  for(int i=0;i<2;i++) {
    int v=i ? fork : y;
    box(x-t,v-t,w+2*t+1,2*t+1,iron);
    if(!small) {
      for(int k=4;k<w;k+=7) box(x+k,v-2,2,5,0xeece93);
      for(int j=0;j<2;j++) {
        int boost=j ? (x+w+center)/2 : (x+center)/2;
        box(boost-4,v-3,9,7,INK);
        text(boost-2,v-3,GOLD,1,">");
      }
    }
  }
  for(int i=0;i<3;i++) {
    int u=i==1 ? center : i==0 ? x : x+w;
    int end=i==1 ? y+h : fork;
    box(u-t,y-t,2*t+1,end-y+2*t+1,iron);
    if(!small) {
      for(int k=y+4;k<end;k+=7) box(u-2,k,5,2,0xeece93);
      for(int j=0;j<2;j++) {
        int v=j ? fork : y;
        box(u-4,v-4,9,9,INK);
        box(u-3,v-3,7,7,iron);
        box(u-1,v-1,3,3,i==1 ? PINK : INK);
      }
    }
    post_mark(u,y+rail_scale(m.gate[i],m.north,LINE_Z,h),i,mail&(1<<i),small);
  }
  box(center-3,y+h-3,7,7,INK);
  box(center-2,y+h-2,5,5,GOLD);
  if(!small) text(center+8,y+h-3,GOLD,1,"DEPOT");
  for(int i=N-1;i>=0;i--) {
    Player *p=s.p+i;
    if(i!=me && (!p->active || !riding(i))) continue;
    int a=fl(p->pos.x),b=fl(p->pos.z);
    if(!on_line(a,fl(p->pos.y+.1f),b)) continue;
    int u=x+rail_scale(a,m.west,m.east,w),v=y+rail_scale(b,m.north,LINE_Z,h);
    int d=riding(i) ? s.railway.cart[i].exit : (int)lroundf(p->yaw*2/PI)&3;
    D col=i==me ? PINK : TEAL;
    box(u-2-t,v-2-t,5+2*t,5+2*t,INK);
    box(u-1-t,v-1-t,3+2*t,3+2*t,col);
    box(u-1+(3+t)*railX[d],v-1+(3+t)*railZ[d],3,3,WHITE);
  }
}
static void rail_guide(void) {
  bool ready=has_line(&s),aboard=riding(me);
  Cart *c=s.railway.cart+me;
  RailLog *h=s.railway.log+me;
  box(0,0,SW,SH,0x0b172c);
  text(11,10,GOLD,2,"%s",cur ? "RAIL WORKS" : ready ? "LANTERN LINE" : "CART GUIDE");
  text(216,14,TEAL,1,"Y  %s",cur ? "DRIVING" : "BUILD TRACK");
  box(10,32,300,1,0x476077);
  if(cur) {
    for(int i=0;i<4;i++) {
      int y=41+33*i;
      int kind=i==2 ? SUN_RAIL : i==3 ? BELL_STOP : RAIL;
      plate(11,y,298,30,0x304c67);
      for(int v=0;v<8;v++) for(int u=0;u<8;u++)
        box(16+3*u,y+3+3*v,3,3,railTops[kind-RAIL][5][8*v+u]);
      text(49,y+6,GOLD,1,"%s",shapes[RAIL_TIE+i]);
      text(175,y+6,TEAL,1,"%s",i==0 ? "1 PLANK" : i==1 ? "5 PLANKS" :
        i==2 ? "1 PLANK + 1 SUNSTONE" : "1 PLANK + 1 LAMP");
      text(49,y+17,WHITE,1,"%s",i==0 ? "JOINS NEIGHBORS AT THE SAME HEIGHT" :
        i==1 ? "EXTEND FIVE RAILS   X ROTATES IN PLANS" :
        i==2 ? "A BURST OF SPEED IN EITHER DIRECTION" : "AUTO STOP   A TO GO AGAIN");
    }
    text(-1,180,WHITE,1,"L2 BUILD   LEAVE TWO FREE BLOCKS ABOVE");
    text(-1,194,DIM,1,"EXIT BUILDER AND STAND ON TRACK   Y BOARD");
  } else if(ready) {
    panel(10,41,156,121);
    for(int u=16;u<162;u+=8) for(int v=48;v<=156;v+=8) box(u,v,1,1,0x324968);
    line_chart(30,57,116,91,false);
    for(int i=0;i<LINE_GATES;i++) {
      int y=43+i*17;
      bool done=((c->clock ? c->mail : h->dispatches)>>i)&1;
      post_mark(184,y+4,i,done,false);
      text(198,y+1,drop_colors[i],1,"%s",mailbox_names[i]);
      if(done) text(278,y+1,DIM,1,"%s",c->clock ? "SENT" : "SEEN");
    }
    box(176,96,132,1,0x476077);
    if(h->trips) {
      medal_art(192,116,h->medals);
      text(216,104,metal[h->medals],1,"%s  %u",medals[h->medals],h->trips);
      text(216,117,DIM,1,"BEST");
      time_label(250,117,WHITE,h->best);
    } else {
      text(176,104,WHITE,1,"FINISH ONE MAIL RUN");
      text(176,117,GOLD,1,"EARN A CONDUCTOR SUIT");
    }
    text(176,140,DIM,1,"SILVER");
    text(176,152,GOLD,1,"GOLD");
    for(int i=2;i<=3;i++) time_label(250,140+12*(i-2),metal[i],mail_target(s.seed,i));
    text(-1,172,WHITE,1,"%s",aboard ? "L1 LEFT   UP STRAIGHT   R1 RIGHT   SET EARLY" :
         "FOLLOW GLOWDEEP STEPS   Y BOARD AT THE DEPOT");
    text(-1,186,TEAL,1,"%s",aboard ? "A GO   R2 FAST   L2 BRAKE   X REVERSE   B OFF" :
         "A GO   VISIT ALL THREE   RETURN IN ONE RUN");
    text(-1,200,DIM,1,"%s",aboard ? "Y WHISTLE   SEL+R1 CENTER   START X CAMERA" :
         "L1 OR R1 CHOOSES THE NEXT SWITCH IN ADVANCE");
  } else {
    panel(11,42,298,96);
    text(21,52,GOLD,1,"RIDING YOUR OWN RAILWAY");
    text(21,68,WHITE,1,"STAND ON A RAIL   Y BOARD   A GO   B OFF");
    text(21,83,WHITE,1,"R2 FAST   L2 BRAKE   X REVERSE   Y WHISTLE");
    text(21,98,TEAL,1,"L1 LEFT   UP STRAIGHT   R1 RIGHT");
    text(21,113,DIM,1,"CHOOSE EARLY   THE NEXT SWITCH REMEMBERS");
    text(-1,151,GOLD,1,"LANTERN LINE MAIL RUNS ON NEW ISLANDS");
    text(-1,170,WHITE,1,"%s",s.crit[WEST_MOTH].kind==MOTH ?
         "WORLD SELECT   X COPY   Y ADD THE LINE" : "BUILD YOUR OWN TRACK HERE IN PLANS");
    text(-1,185,DIM,1,"%s",s.crit[WEST_MOTH].kind==MOTH ?
         "REQUIRES A CLEAR SITE AND AN EMPTY SLOT" : "CREATE A NEW ISLAND TO EXPLORE GLOWDEEP");
  }
  box(0,214,SW,26,0x1b324a);
  text(-1,223,WHITE,1,"%s",aboard ? "Y TURN PAGE     A RESUME" :
       !ready ? "X RAIL PLANS     B BACK" : by_line(self()) ?
       (tracking==LINE_ROUTE ? "A UNTRACK   L1 WAY OUT   X PLANS   B BACK" :
                               "A DEPOT   L1 WAY OUT   X PLANS   B BACK") :
       tracking==LINE_ROUTE ? "A UNTRACK   X RAIL PLANS   B BACK" : "A TRACK DEPOT   X RAIL PLANS   B BACK");
}

static void rail_hud(void) {
  Player *p=self();
  Cart *c=s.railway.cart+me;
  bool home=at_depot(c->tie);
  bool public=on_line(c->tie&255,c->tie>>16,(c->tie>>8)&255);
  bool health=hudStyle!=HUD_QUIET || p->hp<5 || p->food<4 || p->hurt;
  if(health) vitals(p);
  if (diskFault || writer.thread) {
    plate(125,4,70,13,diskFault ? PINK : GOLD);
    text(130,7,diskFault ? PINK : GOLD,1,"%s",diskFault ? "SAVE ERROR" : "SAVING...");
  }
  if (public) {
    plate(249,4,66,48,c->mail==ALL_MAIL ? TEAL : 0x7295a7);
    line_chart(258,12,47,31,true);
  }
  // Keep the moving parts over the track visible above the windshield.
  int sy=health ? 31 : 4;
  plate(5,sy,95,23,c->charge ? TEAL : 0x526e8b);
  if(c->clock) {
    time_label(12,sy+4,c->clock>LINE_LIMIT-30*20 ? PINK : WHITE,c->clock);
    text(74,sy+4,GOLD,1,"%d/3",three_count(c->mail));
  } else text(11,sy+4,WHITE,1,"%s",home ? "LANTERN LINE" : public ? "START AT DEPOT" : "LOCAL RAILWAY");
  for(int i=0;i<16;i++)
    box(13+i*5,sy+14,4,4,i*CART_TOP<c->speed*16 ? (c->charge ? TEAL : i>8 ? GOLD : WHITE) : 0x39516c);
  RailSwitch turn=next_switch(c);
  static const char *buttons[]={"AUTO","L1 LEFT","R1 RIGHT","UP AHEAD"};
  static const char *choices[]={"AUTO","LEFT","RIGHT","AHEAD"};
  if(turn.tie) {
    bool ok=turn.suggested && turn.chosen==turn.suggested;
    bool missing=c->turn && c->turn!=turn.chosen;
    D sign=missing ? PINK : ok ? TEAL : GOLD;
    plate(5,207,104,28,sign);
    if(turn.blocks) text(12,213,WHITE,1,"SWITCH IN %d",turn.blocks);
    else text(12,213,WHITE,1,"SWITCH HERE");
    text(12,223,sign,1,"%s  %s",missing ? "ONLY" : c->turn ? "SET" : "AUTO",choices[turn.chosen]);
    plate(211,207,104,28,sign);
    if (turn.suggested) {
      text(218,213,DIM,1,"%s",c->clock || home ? "MAIL ROUTE" : "TO DEPOT");
      text(218,223,sign,1,"%s",buttons[turn.suggested]);
    } else {
      text(218,213,DIM,1,"PRESET TURN");
      text(218,223,WHITE,1,"%s%s%s",
        turn.ways&(1<<((turn.enter+3)&3)) ? "L1  " : "",
        turn.ways&(1<<turn.enter) ? "UP  " : "",
        turn.ways&(1<<((turn.enter+1)&3)) ? "R1" : "");
    }
  } else if(c->speed && c->mail==ALL_MAIL) caption(217,TEAL,"ARRIVING AT DEPOT");
  else if(c->speed && !public && hudStyle!=HUD_QUIET) caption(217,WHITE,"X REVERSE   L2 BRAKE   B OFF");
  if (p->ttl) caption(55,c->flash ? GOLD : WHITE,p->note);
  else if (!c->speed) caption(55,GOLD,home ?
      "A START MAIL RUN   B OFF   SELECT GUIDE" : "A GO   X REVERSE   B OFF   SELECT GUIDE");
  else if (p->food<=2 && (s.mode==0 || s.mode==3)) caption(57,PINK,"LOW FOOD   B STEP OFF TO EAT");
  combat_hud(-1,centerPixel);
}
