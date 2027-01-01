#pragma once
// Keep the cursor on the original item/recipe ID. A guest's stock can
// change while the panel is open, so rebuild visible rows on demand.
static bool inventory_page(void) { return page>=BAG && page<=VAULT; }
static bool stocked(int t) {
  return self()->inv[t] || (t==BEAN && (s.anglers[me].fish || lure()));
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
// A pin is a local preference and never claims ingredients. Both this
// display and the workbench ask the simulation whether a batch will fit.
static const char *supply_hint(int mat) {
  switch (mat) {
    case COPPER: return "COPPER   MINE THE ORANGE ORE BELOW CAMP";
    case STAR: return "SUNSTONE   DRILL BLUE ORE OR DEFEAT WISPS";
    case WOOL: return "FLEECE   OFFER A BERRY TO A GRAZER WITH L2";
    case LOG: return "CEDAR   HOLD R2 ON A TREE TRUNK";
    case BOARD: return "PLANK   ONE CEDAR MAKES FIVE PLANKS";
    case BUSH: return "BERRIES   PICK RIPE RED CANES WITH L2";
    case FRUIT: return "SUNFRUIT   L2 HARVEST A GOLDEN CROP";
    case SAND: return "SAND   DIG ALONG THE SHORE";
    case ROCK: return "STONE   DIG IN A CLIFF OR CAVE";
    case BLOCK: return "CUT STONE   THREE STONE MAKE FOUR";
    case GLASS: return "GLASS   CRAFT WITH SAND AND STONE";
    case DIRT: return "EARTH   DIG A MEADOW OR THE SOIL BELOW";
    case BEAN: return "SEEDS   CRAFT FOUR FROM ONE BERRY";
    default: return "MAKE UP TO FIVE BATCHES WITH Y";
  }
}
static const char *recipe_hint(Player *p,int i) {
  Recipe r=recipes[i];
  if (!recipe_known(i)) return "COMPLETE THREE JOBS IN ONE VILLAGE";
  if (p->inv[r.out]+r.num>999) return "FREE SOME SPACE IN YOUR PACK";
  if (s.mode!=2) {
    if (p->inv[r.a]<r.na) return supply_hint(r.a);
    if (r.nb && p->inv[r.b]<r.nb) return supply_hint(r.b);
    if (needs_oven(i) && !nearby(p,OVEN)) return "STAND BY AN IDLE OVEN   LOOK IN A VILLAGE";
  }
  return "READY   Y MAKES UP TO FIVE BATCHES";
}
static void recipe_hud(Player *p,int i) {
  Recipe r=recipes[i];
  bool kiln=!needs_oven(i) || s.mode==2 || nearby(p,OVEN);
  int count=craft_batches(p,i,kiln);
  int y=67;
  box(31,y,258,14,INK);
  icon(37,y+3,r.out,1);
  text(49,y+3,GOLD,1,"%s",names[r.out]);
  const char *reason=count ? "READY   DOWN TO CRAFT" :
    !recipe_known(i) ? "NEED VILLAGE TRUST 3" :
    p->inv[r.out]+r.num>999 ? "STACK FULL" :
    !kiln && p->inv[r.a]>=r.na && p->inv[r.b]>=r.nb ? "FIND AN IDLE OVEN" : NULL;
  if (reason) text(116,y+3,count ? TEAL : PINK,1,"%s",reason);
  else for (int j=0;j<=!!r.nb;j++) {
    int t=j ? r.b : r.a,need=j ? r.nb : r.na;
    text(115+j*86,y+3,p->inv[t]>=need ? TEAL : WHITE,1,"%s %d/%d",names[t],min(p->inv[t],need),need);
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
  text(174,35,DIM,1,"< > TABS");
  bool kitShortcut=kitPin.kit.count || (page==BOOK && planReturn>=0);
  if(kitShortcut || page!=BOOK || (tradeReturn<0 && paletteReturn<0))
    text(236,35,kitShortcut ? GOLD : TEAL,1,"SEL+L1 %s",kitShortcut ? "LIST" : "PLANS");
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
      if (pinnedRecipe==id) box(13,y+2,3,5,TEAL);
      int count=craft_batches(p,id,kiln);
      text(106,y,count ? TEAL : DIM,1,"%s  X%d",needs_oven(id) ? "OVEN" : "    ",count);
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
      else if (needs_oven(cur) && !kiln) text(181,119,PINK,1,"NEED IDLE OVEN");
      else if (!batches) text(181,119,PINK,1,"%s",p->inv[t]+r.num>999 ? "STACK FULL" : "NEED MATERIALS");
      else text(181,119,TEAL,1,"A +%d    Y +%d",r.num,batches*r.num);
    } else if (page==VAULT) {
      text(181,88,GOLD,1,"VAULT   %d",s.vault[t]);
      text(181,105,DIM,1,"ROOM    %d",999-s.vault[t]);
      bool near=nearby(p,CHEST);
      text(181,121,near ? TEAL : PINK,1,"%s",s.mode==2 ? "CREATIVE STOCK" : near ? "CONNECTED" : "MOVE NEAR A VAULT");
    } else {
      text(181,92,TEAL,1,"%s",pack_hint(t));
      if (t==BEAN) text(181,106,WHITE,1,"FISH %d%s",s.anglers[me].fish,lure() ? "  LURE" : "");
      text(181,122,DIM,1,"%s",!stocked(t) ? "OUT OF STOCK" :
           t==PICK || t==BOOTS || t==COAT ? "AUTO EQUIPPED" :
           can_pin(t) ? "A PIN TO BELT" : "STAYS IN PACK");
    }
  }
  belt_strip(p);
  if (coach.active && page==BOOK && coach.stage==CRAFT_LESSON && self()->inv[BOARD]>=2)
    text(-1,187,GOLD,1,"%s",recipes[cur].out==STEPS ? "LESSON   TAP A TO CRAFT THE LADDER" : "LESSON   UP DOWN TO LADDER   A TO CRAFT");
  else if (coach.active && page==BAG && coach.stage==EQUIP_LESSON)
    text(-1,187,GOLD,1,"LESSON   UP DOWN TO LADDER   A TO EQUIP");
  else if (coach.active && page==BAG && coach.stage==GEAR_LESSON)
    text(-1,187,GOLD,1,"LESSON   PRESS X AGAIN TO CHECK YOUR GEAR");
  else text(-1,187,p->ttl ? GOLD : WHITE,1,"%s",p->ttl ? p->note :
       page==BOOK ? (n ? recipe_hint(p,cur) : "SELECT TO CLEAR THE FILTER") :
       page==VAULT ? "TEAL PACK    GOLD SHARED VAULT" : "X GEAR    GOLD FRAME IS ACTIVE SLOT");
  text(-1,204,TEAL,1,"%s",page==BAG ? "L1 R1 SLOT   A PIN   Y NEXT STOCK   R2 BELTS" :
       page==BOOK ? (pinnedRecipe==cur ? "A CRAFT   Y BATCH   X UNPIN RECIPE" : "A CRAFT   Y BATCH   X PIN RECIPE") :
       "A MOVE ALL   Y TAKE ALL   L1 STORE 1   R1 TAKE 1");
  text(-1,222,DIM,1,"UP DOWN BROWSE   SELECT FILTER   B %s",
       page==BOOK && planReturn>=0 ? "BACK TO PLANS" :
       page==BOOK && tradeReturn>=0 ? "BACK TO TRADE" : "BACK");
}

static void gear_panel(void) {
  Player *p=self();
  box(0,0,SW,SH,0x091423);
  text(13,11,GOLD,2,"GEAR");
  text(174,15,TEAL,1,"L1 R1   WISP CHARMS >");
  for(int n=0;n<LEN(gear);n++) {
    int y=41+n*20;
    box(12,y-3,148,19,cur==n ? 0x28465f : INK);
    if(cur==n) box(12,y-3,3,19,GOLD);
    icon(19,y-1,gear[n].icon,2);
    text(42,y+3,n==cur ? GOLD : WHITE,1,"%s",gear[n].name);
    text(124,y+3,wearing(p,n) ? TEAL : DIM,1,"%s",wearing(p,n) ? "ON" : "MAKE");
  }
  panel(166,39,142,114);
  Recipe r=gear_cost(cur);
  bool have=wearing(p,cur);
  text(176,49,GOLD,1,"%s",have ? "EQUIPPED" : "MATERIALS");
  for(int j=0;j<2;j++) {
    int t=j ? r.b : r.a,need=j ? r.nb : r.na;
    icon(177,68+18*j,t,1);
    text(192,68+18*j,have ? DIM : p->inv[t]>=need ? TEAL : PINK,1,
         "%-9s %3d/%d",names[t],p->inv[t],need);
  }
  text(176,110,WHITE,1,"%s",gear[cur].flag ? "FITTED TO YOU" : "STAYS IN PACK");
  text(176,129,TEAL,1,"%s",have ? "ACTIVE" : "A MAKE AND EQUIP");
  text(-1,162,WHITE,1,"%s",gear[cur].effect);
  if(gear[cur].flag==SUNBRACE) {
    Sunbrace f=s.brace[me];
    text(-1,177,GOLD,1,"GOLD TIMING   RESTORE 1 HP   CLEAR WISP");
    text(-1,191,TEAL,1,"YOU   %u CAUGHT     %u PERFECT",f.catches,f.perfect);
    text(-1,207,GOLD,1,"%s",p->ttl ? p->note : sunrise_count(&s)>=SUN_GOAL ?
         "DAYBREAK OUTFIT UNLOCKED" : "CATCH SIX TO UNLOCK DAYBREAK");
    text(-1,224,WHITE,1,"A MAKE   Y OUTFIT   X PACK   B PLAY");
    return;
  }
  for(int i=0;i<4;i++) {
    int x=15+149*(i%2),y=178+i/2*13;
    box(x,y,7,7,boon(i) ? TEAL : PURPLE);
    text(x+13,y,boon(i) ? TEAL : DIM,1,"%s",boons[i]);
  }
  text(-1,207,p->ttl ? GOLD : DIM,1,"%s",p->ttl ? p->note : "GOLD SEALS GRANT CREW BLESSINGS");
  text(-1,224,WHITE,1,"A MAKE   Y OUTFIT   X PACK   B PLAY");
}
static int gearRow,outfitTurn;
static void style_panel(void) {
  box(0,0,SW,SH,0x091423);
  text(13,10,GOLD,2,"OUTFITS");
  text(176,14,TEAL,1,"PLAYER %d   %d / %d",me+1,cur+1,style_count());
  panel(12,34,155,156);
  // Use the actual in-world model and its equipment, with a private
  // camera and pose. The preview does not touch the player's inventory.
  for(int y=38;y<186;y++) for(int x=16;x<163;x++) {
    pixels[y][x]=mix(0x254056,INK,y-35);
    depth[y][x]=100;
  }
  int style=style_id(cur);
  D color=jacket(style,me);
  for(int x=-54;x<=54;x++) {
    int h=10-abs(x)*10/54;
    box(91+x,172-h,1,2*h+4,0x0c1b2d);
    box(91+x,171-h,1,2*h+1,lit(color,73));
    box(91+x,172+h,1,1,lit(color,205));
    if (h>=5) box(91+x,175-h,1,2*h-8,0x0c1624);
  }
  Player pose=*self(),cam={.pos={64,18,64}};
  pose.pos=v(62.98f,18.70f,61.04f);
  pose.yaw=PI+.36f+outfitTurn*PI*.25f;
  pose.pitch=0;
  pose.mine=0;
  pose.ground=1;
  explorer_model(&cam,&pose,me,style,NULL);
  int gap=min(17,156/style_count());
  for(int row=0;row<style_count();row++) {
    int y=35+row*gap,i=style_id(row);
    box(176,y,131,gap-1,style==i ? 0x28465f : INK);
    if (style==i) box(176,y,3,gap-1,GOLD);
    int ht=min(11,gap-3),sy=y+(gap-ht)/2,ty=y+(gap-7)/2;
    box(184,sy,12,ht,jacket(i,me));
    box(184,sy+ht-3,12,3,outfits[i].scarf);
    text(202,ty,style==i ? GOLD : outfit_ready(i) ? WHITE : DIM,1,"%s",outfits[i].name);
    if (s.outfit[me]==i) text(282,ty,TEAL,1,"ON");
    else if (!outfit_ready(i)) icon(284,y+(gap-8)/2,RELIC,1);
  }
  if(style==SHELLBACK && !outfit_ready(style)) text(-1,198,GOLD,1,"BRING THREE HATCHLINGS HOME TO ONE NEST");
  else if(style==SHELLBACK) text(-1,198,TEAL,1,"FAMILIES %d   WAVE DASH   %.1f SEC",swimmer_count(&s),wave_delay()/30.f);
  else if(style==LAMPLIGHTER) text(-1,198,GOLD,1,"LIGHTS YOUR WAY   %d/3 VAULT CACHES",claimed_rooms(&s));
  else if (style==PASTRY_CHEF && !outfit_ready(style)) text(-1,198,GOLD,1,"SERVE ALL FOUR DISHES   %d/4",dishes_served(&s));
  else if (style==CONDUCTOR && !outfit_ready(style)) text(-1,198,GOLD,1,"FINISH A MAIL RUN   START THEN LEFT");
  else if(style==SKYRUNNER && !outfit_ready(style)) text(-1,198,GOLD,1,"EARN 3 RIBBONS   Y AT THE RUN CLOCK");
  else if (style==INNKEEPER && !outfit_ready(style)) text(-1,198,GOLD,1,"FINISH 3 WISHES EACH   %d / 4 FRIENDS",friends_home(&s));
  else if (style==DAYBREAK && !outfit_ready(style)) text(-1,198,GOLD,1,"CATCH %d MORE WISPS   B ON FLASH",SUN_GOAL-sunrise_count(&s));
  else if (style==MARINER && !outfit_ready(style)) text(-1,198,GOLD,1,"LOG 4 SPECIES   PAUSE R2   TIDE LOG");
  else if (!outfit_ready(style)) text(-1,198,GOLD,1,"EARN THE SEAL AT %s",courts[style-4]);
  else text(-1,198,TEAL,1,"%s",self()->ttl ? self()->note :
            s.outfit[me]==style ? "CURRENT OUTFIT" : "PREVIEW WITH YOUR GEAR");
  text(-1,221,WHITE,1,"UP DOWN PICK   L1 R1 TURN   A WEAR   B GEAR");
}
