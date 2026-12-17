#pragma once
// Keep article numbers stable for shortcuts (e.g. the new-island tour).
// The index arranges those articles by activity instead of release order.
enum { GUIDE_ROWS=12, GUIDE_TABS=4, GUIDE_PAGES=GUIDE_ROWS*GUIDE_TABS };
typedef struct { int id,art; const char *name,*tip; } Article;
static const char *const chapters[]={"PLAY","EXPLORE","BUILD","ISLAND"};
static const Article contents[]={
  { 0,BOOTS,"CONTROLS","MOVE LOOK AND USE"},
  {12,FRUIT,"READ THE HUD","HEALTH FOOD AND AIM"},
  {24,CHEST,"TOOL BELTS","X PACK THEN R2"},
  {25,PICK,"STICK TUNING","SETTINGS THEN Y X"},
  { 3,STAR,"NIGHT WISPS","R2 TO FIGHT"},
  {40,BEAM,"LANTERN WATCH","X THEN Y AT TITLE"},
  {26,COPPER,"SUNBRACE","X X AT TITLE"},
  {10,BED,"REST AND RESPAWN","L2 ON A COT"},
  {13,GLASS,"FIELD LENS","PAUSE R2 THEN A"},
  {34,BOARD,"AT SEA","FERRIES AND SKIFFS"},
  {36,STEPS,"FOOTWORK","HOLD B AT EDGES"},
  {44,MOON_STAR,"FLOOR MAP","Y INSIDE A HOLLOW"},
  { 1,RELIC,"RESTORE DAWN","THE THREE SEALS"},
  { 4,RUNE,"STARRY COURTS","FOLLOW THE BELLS"},
  {11,HEART,"GUARDIANS","RETURN WITH A SEAL"},
  { 5,LEAF,"COPPERLEAF","MEET FERN"},
  { 6,PARCEL,"SIDE ROADS","LOST PARCELS"},
  {14,SKY_PAD,"CLOUD HARBORS","SEL+L1 IN ATLAS"},
  {22,BEND_E,"PRISM VAULTS","WEST OF GLOWDEEP"},
  { 7,BEAM,"SKY TRAILS","Y AT TITLE"},
  {33,SEA,"SWIMMING","AIR AND WAVE DASH"},
  {41,ROSE,"WISP TRAILS","READ THE FLASH"},
  {37,RUNE,"WAYPOINTS","A IN THE ATLAS"},
  {45,MOON_LAMP,"MOONWING HOLLOWS","BEYOND THE SUN LENS"},
  { 8,BOARD,"BUILD PLANS","START THEN L1"},
  {30,BLOCK,"BUILD LISTS","SEL+L1 ON A PLAN"},
  {31,OVEN,"PREPARE STOCK","CRAFT A WHOLE LIST"},
  { 9,BRICK,"BUILDER MODE","PAUSE R2   BUILDER"},
  {15,TILES,"MY PLANS","SEL+R1 IN BUILD PLANS"},
  {19,RAIL,"RAILWAYS","START THEN LEFT"},
  {23,SUN_E,"LIGHTWORKS","LAMPS AND PRISMS"},
  {27,MUSIC_BOX,"MUSIC ROOM","WRITE A MELODY"},
  {35,GLASS,"BUILD UNDERWATER","OPEN A CHANNEL"},
  {42,BRICK,"COVER AND DOORS","CLOSE THE GAPS"},
  {38,LAMP,"TRAIL POSTS","START THEN L2"},
  {46,COPPER,"ORE SCOUTS","FOLLOW THE WINGS"},
  { 2,LOG,"VILLAGES","FOLLOW THE CAMP ROAD"},
  {18,LAMP,"OUTINGS","START THEN RIGHT"},
  {17,WOOL,"GRAZERS","SELECT THEN L2"},
  {16,SEA,"TIDE LOG","PAUSE R2   TIDE LOG"},
  {20,ROOT,"TOWN JOBS","WIND AND HEARTH"},
  {21,FOOD,"SHARE A MEAL","EARN NEW PLANS"},
  {28,BLOOM,"LANTERN LODGE","Y AT A COT"},
  {29,RUN_BELL,"BELL RUN","BUILD A RACE"},
  {32,SEA,"TURTLE COVE","SEL+R1 IN THE TIDE LOG"},
  {43,CHAR,"ECLIPSE","WIN A LANTERN WATCH"},
  {39,CHEST,"SAVE AND COPY","X IN WORLD SELECT"},
  {47,MOON_RIM,"ADD HOLLOWS","L2 ON A WIDE COPY"}
};
_Static_assert(LEN(contents)==GUIDE_PAGES && LEN(chapters)==GUIDE_TABS,"FIELD GUIDE INDEX");
static int indexCursor=-1;
static int guide_position(int id) {
  for(int i=0;i<GUIDE_PAGES;i++) if(contents[i].id==id) return i;
  return 0;
}
static void guide_title(const Article *a) {
  box(0,0,SW,SH,0x091423);
  box(0,0,SW,32,0x17273f);
  if(a) icon(11,8,a->art,2);
  else {
    // A book with two leaves and a ribbon.
    box(10,11,18,13,0x496583);
    box(11,9,7,13,TEAL);box(19,9,8,13,TEAL);
    box(21,8,3,10,GOLD);
  }
  text(34,9,WHITE,2,"%s",a ? a->name : "FIELD GUIDE");
  if(a) text(267,13,GOLD,1,"%02d/%d",a->id+1,GUIDE_PAGES);
  else text(219,13,GOLD,1,"%d TOPICS",GUIDE_PAGES);
  box(0,212,SW,1,0x304968);
}
static void guide_index(int article) {
  guide_title(NULL);
  int tab=indexCursor/GUIDE_ROWS;
  for(int i=0;i<GUIDE_TABS;i++) {
    int x=10+i*76;
    box(x,37,72,18,tab==i ? 0x234558 : INK);
    if(tab==i) box(x,53,72,2,TEAL);
    text(x+36-3*(int)strlen(chapters[i]),42,tab==i ? WHITE : DIM,1,"%s",chapters[i]);
  }
  for(int i=0;i<GUIDE_ROWS;i++) {
    int row=tab*GUIDE_ROWS+i,y=56+i*13;
    const Article *a=contents+row;
    bool sel=row==indexCursor;
    if(sel) box(10,y,300,13,0x304661);
    if(a->id==article) box(10,y,2,13,TEAL);
    icon(17,y+3,a->art,1);
    text(32,y+3,sel ? GOLD : WHITE,1,"%s",a->name);
    text(165,y+3,sel ? WHITE : DIM,1,"%s",a->tip);
  }
  text(-1,222,WHITE,1,"< > TAB    UP DOWN TOPIC    A READ    B BACK");
}
