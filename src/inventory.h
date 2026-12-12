#pragma once
// Keep the cursor on the original item/recipe ID. A guest's stock can
// change while the panel is open, so rebuild visible rows on demand.
static bool inventory_page(void) { return page>=BAG && page<=VAULT; }
static bool stocked(int t) {
  return self()->inv[t] || (t==BEAN && s.anglers[me].fish);
}
static bool visible_item(int i,bool kiln) {
  if (!filtered) return true;
  if (page==BOOK) return craft_batches(self(),i,kiln)>0;
  return stocked(i+1) || (page==VAULT && s.vault[i+1]);
}
static bool inventory_move(int delta) {
  bool kiln=page==BOOK && (s.mode==2 || nearby(self(),OVEN));
  for (int i=0;i<entries();i++) {
    if (delta || i) cur=nav(delta<0 ? -1 : 1);
    if (visible_item(cur,kiln)) return true;
  }
  return false;
}
static void belt_strip(Player *p) {
  for (int i=0;i<8;i++) {
    int x=13+i*37, t=p->belt[i];
    box(x,149,34,30,p->slot==i ? GOLD : 0x334962);
    box(x+1,150,32,28,p->slot==i ? 0x37445b : INK);
    icon(x+9,151,t,2);
    text(x+8,169,p->inv[t] ? WHITE : DIM,1,"%3d",p->inv[t]);
  }
}
static const char *pack_hint(int t) {
  switch (t) {
    case PICK: return "FASTER MINING";
    case BOOTS: return "JUMP AND RUN";
    case COAT: return "COLD PROTECTION";
    case CORE: return "USE CAMP ALTAR";
    case LAMP: return "WARDS OFF WISPS";
    case CHEST: return "SHARED STORAGE";
    case BED: return "SET RESPAWN";
    case FOOD: return "RESTORES HEALTH";
    case BUSH: return "FEED OR TRADE";
    case FRUIT: return "BAKE OR TRADE";
    case BEAN: return "PLANT OR FISH";
    case BRICK: return "BUILD AN OVEN";
    case STEPS: return "CLIMB WALLS";
    default: return construction(t) ? "BUILD MATERIAL" : placeable(t) ? "PLACE OR USE" : "CRAFT MATERIAL";
  }
}
static void inventory_panel(void) {
  Player *p=self();
  bool kiln=page==BOOK && (s.mode==2 || nearby(p,OVEN));
  int rows[ITEMS+LEN(recipes)], n=0, selected=0;
  for (int i=0;i<entries();i++) if (visible_item(i,kiln)) {
    if (i<=cur) selected=n;
    rows[n++]=i;
  }
  if (n) cur=rows[selected];
  box(0,0,SW,SH,0x091423);
  for (int i=0;i<3;i++) {
    int x=10+i*101;
    bool active=page==BAG+i;
    box(x,8,98,20,active ? 0x234558 : INK);
    if (active) box(x,26,98,2,TEAL);
    const char *name=labels[BAG+i];
    text(x+49-3*(int)strlen(name),14,active ? WHITE : DIM,1,"%s",name);
  }
  text(14,35,filtered ? TEAL : DIM,1,"SELECT  %s",!filtered ? "ALL" : page==BOOK ? "READY" : "STOCKED");
  text(128,35,WHITE,1,"%2d/%02d",n ? selected+1 : 0,n);
  text(184,35,DIM,1,"LEFT RIGHT   TABS");
  int start=max(0,min(n-7,selected-3));
  for (int i=start;i<min(n,start+7);i++) {
    int y=51+13*(i-start), id=rows[i], t=page==BOOK ? recipes[id].out : id+1;
    if (i==selected) {
      box(10,y-2,151,12,0x28465f);
      box(10,y-2,3,12,GOLD);
    }
    icon(17,y,t,1);
    text(30,y,i==selected ? GOLD : WHITE,1,"%s",names[t]);
    if (page==BOOK) {
      int count=craft_batches(p,id,kiln);
      text(106,y,count ? TEAL : DIM,1,"%s  X%d",id>=KILN_GLASS ? "OVEN" : "    ",count);
    } else {
      text(101,y,p->inv[t] ? TEAL : DIM,1,"%3d",p->inv[t]);
      if (page==VAULT) text(128,y,GOLD,1,"%3d",s.vault[t]);
      else if (t==BEAN && s.anglers[me].fish) text(126,y,GOLD,1,"F%02d",s.anglers[me].fish);
    }
  }
  if (n>7) {
    box(164,49,2,90,0x263953);
    box(164,49+start*90/n,2,630/n,TEAL);
  }
  if (!n) {
    text(-1,83,GOLD,1,"%s",page==BOOK ? "NO RECIPES READY" : "NO STOCK");
    text(-1,102,WHITE,1,"SELECT TO SHOW ALL");
  } else {
    int t=page==BOOK ? recipes[cur].out : cur+1;
    panel(173,47,137,94);
    icon(181,55,t,3);
    text(212,58,GOLD,1,"%s",names[t]);
    text(212,71,DIM,1,"PACK  %d",p->inv[t]);
    if (page==BOOK) {
      Recipe r=recipes[cur];
      int batches=craft_batches(p,cur,kiln);
      for (int i=0;i<=!!r.nb;i++) {
        int mat=i ? r.b : r.a, need=i ? r.nb : r.na;
        text(181,86+i*12,s.mode==2 || p->inv[mat]>=need ? TEAL : PINK,1,
             "%-9s %3d / %d",names[mat],p->inv[mat],need);
      }
      if (!recipe_known(cur)) text(181,119,PINK,1,"NEED VILLAGE TRUST 3");
      else if (cur>=KILN_GLASS && !kiln) text(181,119,PINK,1,"NEED IDLE OVEN");
      else if (!batches) text(181,119,PINK,1,"%s",p->inv[t]+r.num>999 ? "STACK FULL" : "NEED MATERIALS");
      else text(181,119,TEAL,1,"A +%d    Y +%d",r.num,batches*r.num);
    } else if (page==VAULT) {
      text(181,88,GOLD,1,"VAULT   %d",s.vault[t]);
      text(181,105,DIM,1,"ROOM    %d",999-s.vault[t]);
      bool near=nearby(p,CHEST);
      text(181,121,near ? TEAL : PINK,1,"%s",s.mode==2 ? "CREATIVE STOCK" : near ? "CONNECTED" : "MOVE NEAR A VAULT");
    } else {
      text(181,92,TEAL,1,"%s",pack_hint(t));
      if (t==BEAN) text(181,106,WHITE,1,"SUNFIN  %d",s.anglers[me].fish);
      text(181,122,DIM,1,"%s",!stocked(t) ? "OUT OF STOCK" :
           t==PICK || t==BOOTS || t==COAT ? "AUTO EQUIPPED" :
           can_pin(t) ? "A PIN TO BELT" : "STAYS IN PACK");
    }
  }
  belt_strip(p);
  text(-1,187,p->ttl ? GOLD : WHITE,1,"%s",p->ttl ? p->note :
       page==BOOK ? "BATCHES SHOWN UP TO 5" :
       page==VAULT ? "TEAL PACK    GOLD SHARED VAULT" : "GOLD FRAME SHOWS ACTIVE BELT SLOT");
  text(-1,204,TEAL,1,"%s",page==BAG ? "L1 R1 SLOT    A PIN    Y NEXT STOCK" :
       page==BOOK ? "A CRAFT ONCE     Y MAKE UP TO 5 BATCHES" :
       "A MOVE ALL   Y TAKE ALL   L1 STORE 1   R1 TAKE 1");
  text(-1,222,DIM,1,"UP DOWN BROWSE     SELECT FILTER     B BACK");
}
