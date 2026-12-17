#pragma once
// Lessons observe ordinary solo play. No scripted camera, free materials,
// simulated inputs, or changes to the shared world format.
enum {
  WALK_LESSON, LOOK_LESSON, JUMP_LESSON, GUARD_LESSON, RUN_LESSON,
  BELT_LESSON, PLANK_LESSON, BUILD_LESSON, PICK_LESSON, DIG_LESSON,
  PACK_LESSON, GEAR_LESSON, CRAFT_LESSON, EQUIP_LESSON, MAP_LESSON, ZOOM_LESSON, JOURNAL_LESSON,
  PLAN_LESSON, LENS_LESSON, PHOTO_LESSON, TALK_LESSON, TRIP_LESSON, LESSON_COUNT
};
typedef struct { const char *action,*hint; } Lesson;
static const Lesson lessons[]={
  {"LEFT STICK   WALK TWO BLOCKS","WALK OUT OF CAMP OR TRY A FEW SIDE STEPS"},
  {"RIGHT STICK   TURN TO LOOK AROUND","AIM WITH THE CROSS IN THE MIDDLE"},
  {"TAP A TO JUMP","LAND FIRST   HOLD A TO SWIM UP IN WATER"},
  {"HOLD B AND WALK SLOWLY","B GUARDS LEDGES AND DIVES IN WATER"},
  {"SPRINT   HOLD SELECT THEN HOLD L1","LET GO OF SELECT   KEEP L1 DOWN AND WALK"},
  {"TAP R1 FOR THE NEXT BELT SLOT","THE BRIGHT FRAME SHOWS YOUR ACTIVE ITEM"},
  {"L1 GOES BACK   FIND PLANK","OR X FOR PACK   CHOOSE PLANK WITH A"},
  {"L2   PLACE A PLANK ON OPEN GROUND","LOOK DOWN A FEW STEPS AHEAD OF YOUR FEET"},
  {"AIM AT A PLANK   HOLD SELECT AND TAP R1","MATCH A BLOCK YOU HAVE IN YOUR PACK"},
  {"HOLD R2 UNTIL A BLOCK BREAKS","TRY YOUR PLANK OR A PATCH OF MEADOW"},
  {"X   OPEN YOUR PACK","THE PACK HOLDS MORE THAN YOUR BELT"},
  {"X FOR PACK   X AGAIN FOR GEAR","CHECK YOUR BOOTS AND CLOAK   B TO RETURN"},
  {"DOWN ON THE PAD   CRAFT A LADDER","CHOOSE LADDER AND TAP A   COSTS 2 PLANKS"},
  {"X FOR PACK   A ON LADDER TO EQUIP","L1 R1 IN PACK CHANGES THE SLOT YOU FILL"},
  {"TAP AND RELEASE SELECT FOR THE ATLAS","YOUR MARKER IS WHITE   CAMP IS PINK"},
  {"OPEN ATLAS   HOLD SELECT AND TAP R1","ZOOM IN TO SEE NEARBY LANDMARKS"},
  {"TAP SELECT   RIGHT FOR CREW JOURNAL","SEE SIX DEEDS   B RETURNS TO PLAY"},
  {"START TO PAUSE   THEN L1 FOR PLANS","BROWSE A SHAPE   B GOES BACK"},
  {"START TO PAUSE   THEN R2 FOR CAMP TOOLS","CHOOSE FIELD LENS AND PRESS A"},
  {"TAKE A PHOTO   PAUSE THEN R2 THEN A","A SAVES THE PICTURE   START RESUMES PLAY"},
  {"Y TO TALK   TRY PIP AT THE CAMP HEARTH","OR FOLLOW THE ROAD TO EITHER VILLAGE"},
  {"START THEN RIGHT   CHOOSE AN OUTING","A TRACKS IT   FOLLOW THE COMPASS"}
};
_Static_assert(LEN(lessons)==LESSON_COUNT,"lesson count");
static struct {
  int stage;
  bool active,pending,changed;
  float travel;
} coach;

static void lesson_set(int stage,bool active) {
  if (stage==ZOOM_LESSON && !s.far.layout)
    stage=coach.stage>ZOOM_LESSON ? MAP_LESSON : JOURNAL_LESSON;
  coach.stage=stage;
  coach.active=active && stage<LESSON_COUNT;
  coach.travel=0;
  coach.changed=true;
}
static void lesson_pass(int stage) {
  if (!coach.active || coach.stage!=stage) return;
  lesson_set(stage+1,true);
  if (!coach.active) msg(self(),"CAMP COMPLETE   FOLLOW YOUR OUTING");
}
static void lesson_page(int dest) {
  if (!coach.active) return;
  switch (dest) {
    case BAG: lesson_pass(PACK_LESSON); break;
    case GEAR: lesson_pass(GEAR_LESSON); break;
    case MAP: lesson_pass(MAP_LESSON); break;
    case PLANS: lesson_pass(PLAN_LESSON); break;
    case FIELD_LENS: lesson_pass(LENS_LESSON); break;
    case TALK: lesson_pass(TALK_LESSON); break;
  }
}
static void lesson_tick(Cmd c,V before,int oldSlot) {
  if (!coach.active || page!=PLAY || down(me) || s.loss) return;
  Player *p=self();
  bool moving=(c.dx || c.dz) && (p->pos.x!=before.x || p->pos.z!=before.z);
  switch (coach.stage) {
    case WALK_LESSON:
      if (moving) coach.travel+=hypotf(p->pos.x-before.x,p->pos.z-before.z);
      if (coach.travel>=2) lesson_pass(WALK_LESSON);
      break;
    case LOOK_LESSON:
      coach.travel+=fabsf(c.yaw);
      if (coach.travel>.5f) lesson_pass(LOOK_LESSON);
      break;
    case JUMP_LESSON: if ((c.bits&JUMP) && p->vy>0) lesson_pass(JUMP_LESSON); break;
    case GUARD_LESSON: if (moving && (c.bits&DOWN)) lesson_pass(GUARD_LESSON); break;
    case RUN_LESSON: if (moving && (c.bits&SPRINT)) lesson_pass(RUN_LESSON); break;
    case BELT_LESSON: if (p->slot!=oldSlot) lesson_pass(BELT_LESSON); break;
    case PLANK_LESSON: if (p->belt[p->slot]==BOARD && p->inv[BOARD]) lesson_pass(PLANK_LESSON); break;
    case BUILD_LESSON:
      if (c.bits&USE) for (int i=0;i<nc;i++) if (world[changes[i]]==BOARD) {
        lesson_pass(BUILD_LESSON);
        break;
      }
      break;
    case DIG_LESSON:
      if (c.bits&DIG) for (int i=0;i<nc;i++) if (changes[i]==p->aim && world[p->aim]==AIR) {
        lesson_pass(DIG_LESSON);
        break;
      }
      break;
  }
}
static void lesson_hud(void) {
  if (!coach.active || down(me) || s.loss || draftMode || builder.on || riding(me) ||
      aloft(me) || (self()->hurt && s.impact[me].cause) || self()->fly || get(self()->pos)==SEA || self()->mine ||
      s.anglers[me].timer || s.runs.run[me].mode || challenging(me)) return;
  int n=coach.stage;
  Lesson l=lessons[n];
  Player *p=self();
  if(n==RUN_LESSON && toggleSprint) {
    l.action="HOLD SELECT   TAP L1   THEN WALK";
    l.hint="SPRINT STOPS WHEN YOU STOP MOVING";
  }
  if ((n==CRAFT_LESSON && p->inv[BOARD]<2) ||
      ((n==PLANK_LESSON || n==BUILD_LESSON) && !p->inv[BOARD]))
    l.hint="R2 MINE CEDAR   DOWN TO CRAFT PLANKS";
  if(n==BUILD_LESSON && p->belt[p->slot]!=BOARD) l.action="L1 OR R1 TO PLANK   L2 TO PLACE";
  if(n==EQUIP_LESSON && !p->inv[STEPS]) l.hint="DOWN   MAKE A LADDER FROM TWO PLANKS";
  if(n==PICK_LESSON && !p->inv[BOARD]) l.hint="MINE A PLANK FIRST TO STOCK YOUR PACK";
  plate(6,49,308,30,0x51868f);
  int number=n+1-(!s.far.layout && n>ZOOM_LESSON);
  int total=LESSON_COUNT-!s.far.layout;
  text(13,55,GOLD,1,"%02d/%02d",number,total);
  text(51,55,WHITE,1,"%s",l.action);
  text(51,67,TEAL,1,"%s",l.hint);
  box(13,69,29,3,0x35506a);
  box(13,69,29*number/total,3,TEAL);
}
