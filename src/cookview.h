#pragma once
#include "pan.h"
#include "dishart.h"
static void cook_star(int x,int y,int scale,bool good) {
  static const int star[]={0x010,0x010,0x038,0x1ff,0x0fe,0x07c,0x06c,0x0c6,0x082};
  for(int j=0;j<9;j++) for(int i=0;i<9;i++) if (star[j]&(1<<i))
    box(x+(i-4)*scale,y+(j-4)*scale,scale,scale,good ? j<4 ? 0xfff2ac : GOLD : 0x47607b);
}
static void pantry_row(int row,int item,int n,int fish) {
  int y=79+row*20,have=item ? self()->inv[item] : basket(&s,me,fish);
  D color=have<n && s.mode!=2 ? PINK : TEAL;
  if (item) icon(167,y,item,1);
  else {
    box(167,y+2,6,5,shoal[fish].scales);
    box(173,y+1,2,7,shoal[fish].fin);
    box(168,y+3,2,2,INK);
  }
  text(180,y,WHITE,1,"%d %s",n,item==BEAN && n==1 ? "SEED" : item ? names[item] : shoal[fish].name);
  if (s.mode==2) text(278,y,TEAL,1,"FREE");
  else text(284,y,color,1,"%3d",have);
}
static void plate_card(D now) {
  const Serving *a=&kitchen.order;
  int d=a->dish;
  const Dish *food=dishes+d;
  bool unlocked=cook_ready(&s,d);
  text(11,10,GOLD,2,"COOKBOOK");
  for(int j=0;j<DISHES;j++) {
    int x=144+j*18;
    box(x,12,14,8,j==d ? dishes[j].color : cook_ready(&s,j) ? 0x465478 : 0x23324b);
    if (j==d) box(x+4,22,6,2,WHITE);
  }
  text(227,13,DIM,1,"SERVED   %d/4",dishes_served(&s));
  panel(10,32,300,112);
  pan_scene(85,103,142,now);
  box(20,43,49,13,INK);
  for(int i=0;i<FLIPS;i++) cook_star(30+14*i,49,1,s.cook[me].best[d]>i+1);
  text(166,43,food->color,2,"%s",food->name);
  text(167,64,DIM,1,"INGREDIENTS");
  text(278,64,DIM,1,"PACK");
  pantry_row(0,food->a,food->na,0);
  pantry_row(1,food->b,food->nb,a->fish);
  pantry_row(2,BOARD,1,0);
  text(-1,153,WHITE,1,"%s",food->effect);
  if (!unlocked) text(-1,168,GOLD,1,"%s",d==REEF_POT ? "UNLOCK   FEED THE HARVEST CREW" : "UNLOCK   LIGHT THE NIGHT MARKET");
  else if (s.cook[me].meal) {
    int seconds=(s.cook[me].left+29)/30;
    text(-1,168,GOLD,1,"REPLACES %s   %d:%02d LEFT",dishes[s.cook[me].meal-1].name,seconds/60,seconds%60);
  } else text(-1,168,TEAL,1,"+5 FOOD   +2 HEALTH   2:00 TO 3:30");
  if (*notice) text(-1,187,PINK,1,"%s",notice);
  else if (d==REEF_POT && unlocked) text(-1,187,TEAL,1,"X CHANGE FISH   ONLY THE ONE SHOWN IS USED");
  else text(-1,187,DIM,1,"%s",kitchen.slow ? "SLOW TIMING   SAME REWARDS" :
            dishes_served(&s)==DISHES ? "PASTRY CHEF   X THEN X THEN Y IN PLAY" : "SERVE ALL FOUR TO EARN THE PASTRY CHEF");
  box(12,203,296,1,0x344664);
  text(-1,217,GOLD,1,"< > DISH   Y %s   A COOK   B BACK",kitchen.slow ? "NORMAL" : "SLOW");
}
static void cook_panel(D now) {
  Kitchen *p=&kitchen;
  const Serving *a=&p->order;
  const Dish *dish=dishes+a->dish;
  box(0,0,SW,SH,0x091423);
  if (p->screen==MENU_CARD) { plate_card(now);return; }
  bool finished=p->screen==TASTE;
  text(11,10,dish->color,2,"%s",dish->name);
  for(int i=0;i<FLIPS;i++) {
    int x=239+i*26;
    cook_star(x,16,2,i<p->step && flip_star(a,i));
    if (!finished && i==p->step) box(x-7,28,16,2,TEAL);
  }
  panel(10,32,300,112);
  pan_scene(160,105,292,now);
  box(22,44,90,15,INK);
  if (finished) text(28,48,GOLD,1,"READY TO EAT");
  else text(28,48,WHITE,1,"%d/3 %s",p->step+1,dish->step[p->step]);
  if (p->step && now-p->start<TOSS_MS) {
    bool hit=flip_star(a,p->step-1);
    box(218,45,78,14,INK);
    text(224,48,hit ? GOLD : WHITE,1,"%s",hit ? "GOLD   +30S" : "COOKED");
  }
  if (finished) {
    int stars=flip_count(a),seconds=meal_seconds(stars);
    text(-1,152,WHITE,1,"%s",dish->effect);
    text(-1,167,GOLD,1,"%d/3 STARS   %d:%02d   +5 FOOD   +2 HEALTH",stars,seconds/60,seconds%60);
    const char *error=*notice ? notice : order_problem(self(),a);
    if (error) text(-1,187,PINK,1,"%s",error);
    else if (s.cook[me].meal) text(-1,187,DIM,1,"EATING REPLACES %s",dishes[s.cook[me].meal-1].name);
    else text(-1,187,DIM,1,"INGREDIENTS ARE USED WHEN YOU EAT");
    if (visit_open(a->dish)) {
      text(-1,201,dish->color,1,"SHARE WITH %s TO LEARN %s",resident(6+a->dish),shapes[MOSS_MILL+a->dish]);
      text(-1,219,TEAL,1,"A EAT   X EAT AND TRACK   B CANCEL FREE");
    } else text(-1,216,TEAL,1,"A SERVE AND EAT   B CANCEL FREE");
    return;
  }
  int middle=flip_target(a,p->step),radius=flip_margin(p->step),x=60+2*pan_mark(now);
  bool hit=pan_in_band(now);
  int low=60+2*(middle-radius);
  plate(52,157,217,23,hit ? TEAL : 0x425973);
  box(60,165,202,7,0x385471);
  box(low,162,2*(radius*2+1),13,GOLD);
  box(low+3,164,2*(radius*2-2),2,0xffeb98);
  box(x-2,155,6,26,INK);
  box(x,156,2,24,WHITE);
  for(int j=0;j<4;j++) box(x-3+j,151+j,8-2*j,1,hit ? TEAL : WHITE);
  text(-1,191,WHITE,1,"TAP A IN GOLD   +30S PER STAR");
  text(-1,206,DIM,1,"%s   %s",p->slow ? "SLOW" : "NORMAL",
       client || listenfd>=0 ? "ONLINE   WORLD MOVING" : "NO TIME LIMIT");
  text(-1,223,TEAL,1,"B CANCEL WITHOUT SPENDING");
}
