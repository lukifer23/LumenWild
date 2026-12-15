#pragma once
static void paw_window(int i,int collar,float beat) {
  // Leave the depth outside the window at zero. Even the near ear and
  // the longest tail animation then stay inside the gilt frame.
  plate(10,32,151,108,0xce9b69);
  memset(depth,0,sizeof depth);
  for(int y=35;y<137;y++) {
    D sky=mix(0x83bed5,0xffd18b,min(255,(y-35)*4));
    for(int x=13;x<158;x++) {
      pixels[y][x]=sky;
      depth[y][x]=8;
    }
  }
  box(33,51,17,21,0xfff4be); box(30,54,23,15,0xfff4be);
  box(27,57,29,9,0xfff4be);
  int drift=3*sinf(beat*.009f);
  box(20+drift,63,26,3,0xffdc9c); box(46+drift,60,21,3,0xffebbf);
  box(107-drift,50,36,4,0xffe6be); box(121-drift,46,13,4,0xffe6be);
  for(int n=0;n<29;n++) {
    int x=13+5*n;
    int h=18+min(abs(n-11),abs(n-23))*3+hash(n)%5;
    box(x,58+h,5,49-h,0x887895);
    int y=92+6*sinf(n*.41f)-abs(n-18)/3;
    box(x,y,5,110-y,0x426576);
    if (n==0 || n==4 || n==25 || n==27) {
      int j=x<20 ? 21 : min(149,x);
      box(j,83,3,25,0x513e4a);
      for(int k=0;k<4;k++) box(j-2*k,64+k*7,3+k*4,11,0x28575b);
    }
  }
  box(13,106,145,31,0x91bb57);
  box(13,114,145,23,0x679c4d);
  box(13,126,145,11,0x457e49);
  for(int n=0;n<4;n++) {
    int x=15+n*39;
    box(x,97,26,4,0x925b42); box(x,97,26,1,0xebad64);
    box(x+6,91,5,19,0xa56541); box(x+6,91,5,2,0xffc06b);
  }
  for(int n=0;n<29;n++) {
    int x=14+n*5,y=111+hash(n*928u)%25;
    box(x,y,4,2,mix(pixels[y][x],0xd3ee73,99));
    if(n%5==0) {
      box(x+2,y-6,1,6,0x306449); box(x,y-7,4,3,n%2 ? WHITE : GOLD);
    }
  }
  box(46,121,80,6,0x38644a);
  box(54,118,64,12,0x38644a);
  Lens l={.right={1,0,0},.up={0,1,0},.forward={0,0,-1}};
  float z=3.09f;
  Joint root=upright(v(-77*z/195,-.042f,-z),2.28f+.24f*sinf(beat*.033f));
  // Pitch the lens down into the paddock, independent of the player's
  // head. Keep the feet anchored on the shadow as the animal turns.
  float a=.31f;
  l.up=v(0,cosf(a),-sinf(a));
  l.forward=v(0,-sinf(a),-cosf(a));
  root.pos=add(v(root.pos.x,0,0),add(mul(l.up,root.pos.y),mul(l.forward,z)));
  float old=focal;
  set_projection(195);
  grazer_pose(l,root,s.crit[i],i,beat,collar,true,0);
  set_projection(old);
}
static void bond_icon(int x,int y,D color) {
  box(x+1,y,3,2,color); box(x+5,y,3,2,color);
  box(x,y+1,9,3,color);
  for(int j=1;j<=4;j++) box(x+j,y+3+j,9-2*j,1,color);
  box(x+1,y+1,2,1,lit(color,330));
}
static void pasture_tips(void) {
  text(13,11,GOLD,2,"TRAIL FRIENDS");
  static const char *lines[][3]={
    {"MAKE FRIENDS", "Y AT A GRAZER   A COSTS ONE BERRY",
     "ONE FOLLOWER EACH   L2 WITH BERRIES TRADES"},
    {"SEARCH", "FOLLOW THE GOLD DUST   L2 AT THE FIND",
     "WALK 16 BLOCKS TOGETHER TO PICK UP A SCENT"},
    {"BOND", "ONE FIND   TWO FLEECE FOR ONE BERRY",
     "THREE FINDS   DOUBLE THE NEXT REWARDS"},
    {"SHELTER", "BUILD A DEN   STAND ON FLEECE   Y SET MAT",
     "ROOF 2 TO 5 ABOVE   ONE FLEECE PER DAWN"}
  };
  for(int j=0;j<4;j++) {
    int y=34+j*45;
    box(10,y,300,42,0x142b40);
    text(17,y+5,TEAL,1,"%s",lines[j][0]);
    text(17,y+17,WHITE,1,"%s",lines[j][1]);
    text(17,y+28,WHITE,1,"%s",lines[j][2]);
  }
  harbor_button(132,221,"B","BACK",PINK);
}
static const char *care_hint(int i,int op) {
  const Bond *b=s.herd+i;
  switch(op) {
    case BEFRIEND: return s.mode==2 ? "FREE IN CREATIVE   ONE FOLLOWER EACH" :
                          "SPEND ONE BERRY   ONE FOLLOWER EACH";
    case LEAD: return "COME WITH ME   PREVIOUS FOLLOWER WILL STAY";
    case WAIT_HERE: return b->order>=SEARCHING ? "CANCEL THIS SEARCH AND WAIT HERE" :
                            "WAIT HERE   SELECT MAP TO FIND ME";
    case SEEK_CACHE: return "FOLLOW ME   TAP L2 WHEN I DIG";
    case OPEN_CACHE: return "TAKE THE FIND AND SET OFF TOGETHER";
    case SHOW_DEN: return "VIEW DEN PLAN OR STAND ON FLEECE TO SET MAT";
    case SET_MAT: return "MARK THE FLEECE UNDERFOOT   THEN STEP OFF";
    case GO_HOME: return "WALK BACK TO THE MAT   WITHIN 24 BLOCKS";
    case CHANGE_COLLAR: return "LEFT RIGHT PREVIEW   A WEAR THIS COLOUR";
    case TAKE_WOOL: return "TAKE THE FLEECE   THE MAT STAYS IN PLACE";
    case FEED_BERRY: return grazer_rank(b)>=2 ? "ONE BERRY FOR TWO FLEECE" : "ONE BERRY FOR ONE FLEECE";
    case FORGET_MAT: return "LEAVE THE BLOCK AND FREE IT FOR BUILDING";
  }
  return "";
}
static void care_lines(int i) {
  const char *labels[CARE_ACTIONS+1]={"BEFRIEND","FOLLOW ME","STAY HERE","SEARCH","TAKE FIND",
    "SET MAT","GO HOME","COLLAR","TAKE FLEECE","TRADE","FREE MAT","BUILD A DEN"};
  const Bond *b=s.herd+i;
  bool wild=!b->order;
  if (!pasture.count) {
    V q=s.crit[i].pos;
    text(174,46,GOLD,1,"%s GRAZER",grazer_order(b));
    text(174,64,WHITE,1,"X%d  Y%d  Z%d",fl(q.x),fl(q.y),fl(q.z));
    if (b->keeper) text(174,82,TEAL,1,s.p[b->keeper-1].active ? "WITH PLAYER %d" : "PLAYER %d AWAY",b->keeper);
    else text(174,82,TEAL,1,"%s",wild ? "BRING A BERRY" : "WAITING HERE");
    if (b->home) {
      V h=paw_center(b->home);
      text(174,105,GOLD,1,"HOME MAT");
      text(174,119,WHITE,1,"X%d  Y%d  Z%d",fl(h.x),fl(h.y),fl(h.z));
    } else {
      text(174,105,GOLD,1,"Y UP CLOSE");
      text(174,119,WHITE,1,"%s",wild ? "MAKE FRIENDS" : "GIVE ORDERS");
    }
    if (pasture.remote) text(174,153,DIM,1,"L1 R1   GRAZERS");
    return;
  }
  if (wild) {
    text(174,44,GOLD,1,"WILD GRAZER");
    text(174,61,WHITE,1,"WALKS WITH YOU");
    text(174,74,WHITE,1,"DIGS FOR TREASURE");
    text(174,87,WHITE,1,"GROWS FLEECE AT HOME");
    text(174,119,TEAL,1,"BERRIES   %d",self()->inv[BUSH]);
  }
  for (int j=0;j<pasture.count;j++) {
    int spacing=pasture.count>7 ? 18 : 21;
    int op=pasture.op[j],y=wild ? 139 : 35+j*spacing;
    bool focus=j==cur;
    D ink=focus ? INK : WHITE;
    box(168,y,142,spacing-2,focus ? TEAL : 0x182d45);
    if (spacing==18) y-=2;
    text(175,y+6,ink,1,"%s",labels[op]);
    if (op==CHANGE_COLLAR) {
      for(int k=0;k<COLLARS;k++) {
        int x=226+13*k;
        if (k==pasture.collar) box(x-2,y+3,13,13,ink);
        box(x,y+5,9,9,ribbons[k]);
      }
    } else if (op==FEED_BERRY && s.crit[i].wait)
      text(271,y+6,ink,1,"%2dS",(s.crit[i].wait+29)/30);
    else if (op==TAKE_WOOL) text(278,y+6,ink,1,"+%d",b->gifts);
    else if (op==OPEN_CACHE) {
      CacheLoot gift=buried_gift(i);
      text(237,y+6,ink,1,"%d %s",gift.amount,names[gift.item]);
    }
  }
}
static void grazer_panel(float beat) {
  box(0,0,SW,SH,0x0b1729);
  int i=pasture.id;
  if (pasture.tips) { pasture_tips(); return; }
  if (!grazer_id(i)) { caption(103,GOLD,"GRAZER MOVED   B BACK"); return; }
  const Bond *b=s.herd+i;
  int op=pasture.count ? pasture.op[cur] : -1;
  int collar=op==CHANGE_COLLAR ? pasture.collar : b->collar;
  text(12,10,GOLD,2,"%s",grazer_name(i));
  const char *coat=coats[wool_kind(i)].coat;
  text(304-6*strlen(coat),14,DIM,1,"%s",coat);
  if (b->order) for(int j=0;j<3;j++)
    bond_icon(205+13*j,13,j<grazer_rank(b) ? PINK : 0x3a4b69);
  paw_window(i,b->order ? collar : -1,beat);
  if (!b->order) {
    text(14,149,TEAL,1,"L2 WITH BERRIES");
    text(14,166,WHITE,1,"TRADE FOR FLEECE");
  } else {
    text(13,144,TEAL,1,"%s",grazer_order(b));
    text(78,144,WHITE,1,"FINDS %d",b->finds);
    text(13,157,WHITE,1,"SCENT");
    box(51,157,106,7,0x243854);
    box(51,157,106*b->walked/TRAIL_FULL,7,b->walked==TRAIL_FULL ? GOLD : TEAL);
    text(13,170,b->gifts ? GOLD : DIM,1,"%s",b->gifts ? "FLEECE READY" : !b->home ? "NO MAT YET" :
         !roofed(b->home) ? "MAT NEEDS A ROOF" : sheltered_grazer(i) ? (sun()<.255f ? "ASLEEP" : "SHELTERED") : "MAT ROOFED");
  }
  care_lines(i);
  box(10,185,300,1,0x29445c);
  const char *tip=pasture.remote ? "FOLLOW A LIVE MARKER ON YOUR COMPASS" :
            op<0 ? "ANOTHER PLAYER IS LEADING THIS GRAZER" : care_hint(i,op);
  text(-1,195,notice[0] ? PINK : GOLD,1,"%s",notice[0] ? notice : tip);
  box(0,211,SW,29,0x182d44);
  if (pasture.remote)
    harbor_button(16,220,"X",herd_outing(i) ? "OUTING" : tracking==TRACK_PLACE+HERD_ROUTE+i ? "UNTRACK" : "TRACK",TEAL);
  else if (op>=0) {
    harbor_button(16,220,"A","CHOOSE",TEAL);
    if (b->order) harbor_button(98,220,"X","NAME",0x83baff);
  }
  harbor_button(177,220,"Y","TIPS",GOLD);
  harbor_button(257,220,"B","BACK",PINK);
}
