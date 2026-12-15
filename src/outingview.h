#pragma once
// A cut-paper stamp and a clear silhouette even on displays where gold
// and teal are hard to distinguish.
static void sun_stamp(int x,int y,int scale,bool litUp) {
  static const char *shape[]={
    "    1    "," 1 121 1 ","  12221  "," 1223221 ","112333211",
    " 1223221 ","  12221  "," 1 121 1 ","    1    "};
  D ink[4]={0,litUp ? 0xff974e : 0x3c536d,litUp ? GOLD : 0x3c536d,litUp ? WHITE : 0x253650};
  for(int j=0;j<9;j++) for(int i=0;i<9;i++) {
    int n=shape[j][i]-'0';
    if (n>0) box(x+scale*i,y+scale*j,scale,scale,ink[n]);
  }
}
static void outing_head(const char *title) {
  box(0,0,SW,SH,0x081322);
  text(11,10,GOLD,2,"%s",title);
  int n=stamp_count();
  for(int i=0;i<TRIP_COUNT;i++) sun_stamp(133+i*13,13,1,i<n);
  text(247,14,n==TRIP_COUNT ? GOLD : TEAL,1,"%d/8 STAMPS",n);
}
static void outing_rewards(float beat) {
  outing_head("REWARDS");
  int n=stamp_count();
  for (int j=0;j<2;j++) {
    int y=32+69*j;
    bool chosen=journal.reward==j;
    int id=j ? GLASS_SPIRE : TRAIL_TENT;
    int need=stamp_cost(id);
    plate(9,y,113,63,chosen ? TEAL : 0x415476);
    if (chosen) {
      box(11,y+3,109,57,0x1a3851);
      box(11,y+3,3,57,TEAL);
    }
    text(21,y+10,chosen ? GOLD : WHITE,1,"%s",shapes[id]);
    text(21,y+26,DIM,1,"%d STAMPS",need);
    if (unlocked(id)) text(21,y+43,TEAL,1,"%s",n>=need ? "UNLOCKED" : "CREATIVE");
    else text(21,y+43,0xffb580,1,"%d MORE TO GO",need-n);
    sun_stamp(90,y+24,2,n>=need);
  }
  int plan=reward_plan();
  plate(129,32,182,132,0x627b95);
  text(140,41,TEAL,1,"3X4    %s",shapes[plan]);
  Blueprint b=blueprint(plan);
  plan_diorama(&b,0);
  text(139,143,WHITE,1,"%s",plan==TRAIL_TENT ? "L2 ON COT   SET YOUR HOME" : "HOLD A TO CLIMB   L2 CLOCK");
  plate(9,172,302,33,n==8 ? GOLD : 0x546884);
  sun_stamp(20,179,2,n==8);
  text(49,179,GOLD,1,"GOLD CREST    8 STAMPS");
  text(49,191,WHITE,1,"%s",n==8 ? "EQUIPPED ON YOUR WRIST AND PACK" : "EARN A SUN CLASP FOR YOUR WRIST AND PACK");
  if (n==8) glimmer(19,180,2+(sinf(beat*.15f)>.5f),GOLD);
  harbor_button(12,218,"<>","CHOOSE",TEAL);
  harbor_button(103,218,"A","VIEW PLAN",GOLD);
  harbor_button(210,218,"B","OUTINGS",PINK);
}
static void outing_panel(float beat) {
  if (journal.spread) { outing_rewards(beat); return; }
  outing_head("OUTINGS");
  plate(8,31,122,174,0x4b6784);
  for(int i=0;i<TRIP_COUNT;i++) {
    int y=41+21*i;
    bool done=trip_done(i),active=tracked_trip()==i;
    if (i==cur) {
      box(11,y-5,116,17,0x264b61);
      box(11,y-5,3,17,TEAL);
    }
    if (done) sun_stamp(18,y-1,1,true);
    else if (active) {
      for (int d=-4;d<=4;d++) {
        int w=(4-abs(d))/2;
        box(20-w+(d+4)/2,y+3+d,2*w+2,1,TEAL);
      }
    } else {
      box(19,y,7,7,0x60809e);
      box(20,y+1,5,5,INK);
    }
    text(33,y,i==cur ? GOLD : done ? 0xc7ba9b : WHITE,1,"%s",outing_name(i));
    if (i==cur) text(117,y,TEAL,1,">");
  }
  plate(136,31,176,88,0x677e9f);
  postcard(cur,beat);
  bool active=tracked_trip()==cur;
  bool done=trip_done(cur);
  if (done || active) {
    plate(144,39,59,13,done ? GOLD : TEAL);
    text(150,42,done ? GOLD : TEAL,1,"%s",done ? "STAMPED" : "TRACKING");
  }
  TripCard c=trip_card(cur);
  plate(136,124,176,81,0x415678);
  text(145,133,done ? GOLD : TEAL,1,"%s",c.goal);
  char counter[12];
  snprintf(counter,sizeof counter,"%d/%d",c.amount,c.total);
  text(304-6*(int)strlen(counter),133,WHITE,1,"%s",counter);
  for(int i=0;i<c.total;i++)
    box(145+159*i/c.total,145,159*(i+1)/c.total-159*i/c.total-1,3,
        i<c.amount ? done ? GOLD : TEAL : 0x354b65);
  for(int i=0;i<3;i++) text(145,156+15*i,i==2 ? 0xffdb92 : WHITE,1,"%s",c.steps[i]);
  if (notice[0]) text(-1,220,PINK,1,"%s",notice);
  else {
    harbor_button(10,218,"A",active ? "STOP" : done ? "PRIZES" : "TRACK",TEAL);
    harbor_button(80,218,"X",trip_action(cur).name,0x95c5ff);
    harbor_button(170,218,"Y","REWARDS",GOLD);
    harbor_button(251,218,"B","CAMP",PINK);
  }
}
