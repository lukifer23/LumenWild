#pragma once
typedef struct {
  const char *goal,*steps[3];
  int amount,total;
} TripCard;
static TripCard trip_card(int trip) {
  Player *p=self();
  bool finished=trip_done(trip);
  int i;
  switch(trip) {
    case TRIP_FRIEND: {
      i=trip_grazer();
      const Bond *b=i<0 ? NULL : s.herd+i;
      if (finished) return (TripCard){"FIND RECOVERED",{
        "FIRST FIND   EXTRA FLEECE","WALK 16 BLOCKS TO SEARCH","AGAIN WITH YOUR FRIEND"},1,1};
      if (!b || !b->order) return (TripCard){"BRING HOME A FIND",{
        p->inv[BUSH] || s.mode==2 ? "FACE A WILD GRAZER" : "R2 MINE A BERRY BUSH",
        "Y THEN A   GIVE A BERRY","Y SEARCH   L2 AT THE FIND"},0,3};
      if (b->order==POINTING || b->order==SEARCHING) return (TripCard){"BRING HOME A FIND",{
        "FOLLOW THE GOLD DUST","FACE YOUR GRAZER","L2 TO TAKE THE FIND"},2,3};
      return (TripCard){"BRING HOME A FIND",{
        b->walked==TRAIL_FULL ? "FACE YOUR GRAZER" : "WALK 16 BLOCKS TOGETHER",
        "Y THEN PICK SEARCH","L2 WHEN THEY START DIGGING"},1,3};
    }
    case TRIP_FISH:
      if (finished) return (TripCard){"FIRST CATCH",{
        "TRY THE PIER AFTER DARK","CHECK THE TIDE LOG FOR","BEST SIZES AND REWARDS"},1,1};
      return (TripCard){"LAND ONE FISH",{
        s.anglers[me].timer ? "YOUR LINE IS IN THE WATER" :
          p->inv[BEAN] || s.mode==2 ? "TAKE SEEDS TO DEEP WATER" : "ONE BERRY MAKES FOUR SEEDS",
        "L2 CAST   WAIT FOR A BITE","AT THE SPLASH TAP L2"},0,1};
    case TRIP_HOME:
      if (!s.deeds[4]) return (TripCard){"BLOCKS PLACED",{
        p->inv[CHEST] ? "X EQUIP YOUR VAULT" : p->inv[COPPER] || !glowdeep() ?
          "VAULT   6 PLANKS  1 COPPER" : "GET COPPER IN GLOWDEEP",
        p->inv[CHEST] ? "AIM AT OPEN GROUND" : "CRAFT A VAULT AT THE BENCH",
        "PLACE IT AMONG 12 BLOCKS" },s.deeds[0],goals[0]};
      return (TripCard){"BLOCKS PLACED",{
        finished ? "YOUR VAULT IS READY" : "PLACE 12 BLOCKS IN TOTAL",
        finished ? "L2 TO STORE YOUR TREASURE" : "A WALL ADDS SIX AT ONCE",
        finished ? "ALL VAULTS SHARE ONE HOLD" : "START L1   PICK A PLAN"},s.deeds[0],goals[0]};
    case TRIP_VILLAGE:
      if (s.crit[6].kind!=FARMER) return (TripCard){"SKY SEALS",{
        "FOLLOW THE SHRINE MARKER","FACE THE GOLDEN SEAL","L2 TO COLLECT"},min(s.seals,3),3};
      if (finished) return (TripCard){"CANAL REPAIRED",{
        "CHECK TOWN REQUESTS","TRADE WITH BOTH VILLAGES","FOR MORE BUILD PLANS"},1,1};
      return (TripCard){"REPAIR ONE CANAL",{
        p->inv[BLOCK]>=4 ? "EQUIP YOUR CUT STONE" : "R2 MINE THREE STONE",
        p->inv[BLOCK]>=4 ? "FIND MOSS OR IVY" : "CRAFT FOUR CUT STONE",
        "L2 GIVE TO MOSS OR IVY"},0,1};
    case TRIP_WINGS:
      if (!glowdeep()) return (TripCard){"SUNFRUIT CROPS",{
        "PLANT SEEDS NEAR WATER","WAIT FOR FRUIT TO RIPEN","FACE A CROP AND TAP L2"},s.deeds[1],goals[1]};
      if (finished) return (TripCard){"MOTHS FED",{
        "YOUR CREW GLOWS BELOW Y13","HUNGER SLOWS UNDERGROUND","TRY A TRADE WITH PIP"},2,2};
      return (TripCard){"FEED BOTH MOTHS",{
        p->inv[BUSH]>=2-glow_rank() || s.mode==2 ? "EQUIP BERRIES" : "R2 MINE A BERRY BUSH",
        "DESCEND THE LIT STAIRS","L2 OFFER ONE TO EACH MOTH"},glow_rank(),2};
    case TRIP_POST:
      if (!original_mail()) return (TripCard){"CRAFT ONE DRILL",{
        "MINE THREE COPPER","MAKE PLANKS FROM CEDAR","FOUR PLANKS AND THE ORE"},finished,1};
      if (finished) return (TripCard){"PARCELS FOUND",{
        "CINDER TRAVELS WITH YOU","HUNGER SLOWS OUTDOORS","CHECK YOUR CREW JOURNAL"},4,4};
      return (TripCard){"FIND LOST PARCELS",{
        "TAKE THE SIDE TRAILS","L2 OPEN A STRIPED PARCEL","FIND FOUR TO MEET CINDER"},parcel_count(),4};
    case TRIP_LENS:
      if (!lens_ready()) return (TripCard){"NEW SUBJECTS",{
        "FIELD LENS IS SOLO ONLY","SAVE AND OPEN THIS ISLAND","IN LOCAL WORLD"},min(studied(&s.book),3),3};
      return (TripCard){"PHOTO SUBJECTS",{
        finished ? "MEET THE OTHER SPECIES" : "FIND THREE DIFFERENT KINDS",
        "PAUSE R2 A   CENTER ONE","A SAVE   Y FIELD JOURNAL"},min(studied(&s.book),3),3};
    default:
      if (finished) return (TripCard){"BEACON LIT",{
        "THE ISLAND IS SAFE","FINISH SIX CREW DEEDS","FOR THE POWER OF FLIGHT"},1,1};
      if (!p->inv[CORE]) return (TripCard){"STAR CORE",{
        p->inv[PICK] ? "R2 MINE THREE SUNSTONE" : "MAKE A DRILL FOR SUNSTONE",
        "3 SUNSTONE AND 3 COPPER","CRAFT A CORE AT THE BENCH"},min(3,p->inv[COPPER])+min(3,p->inv[STAR]),6};
      return (TripCard){"SKY SEALS",{
        "FOLLOW THE SHRINE MARKER","BRING A CORE AND 3 SEALS","L2 AT THE CAMP HEARTH"},min(3,s.seals),3};
  }
}
