#pragma once
static bool hearth_shelter(V pos);
#include "pawpath.h"
enum { BEFRIEND, LEAD, WAIT_HERE, SEEK_CACHE, OPEN_CACHE, SET_MAT, GO_HOME,
       CHANGE_COLLAR, TAKE_WOOL, FEED_BERRY, FORGET_MAT, CARE_ACTIONS };
enum { PET_NAME_PACKET=5 };
typedef struct { int item,amount; } CacheLoot;
static CacheLoot buried_gift(int i) {
  const Bond *b=s.herd+i;
  // Terrain determines the contents. The first find always helps with
  // a drill, even if the player has settled far away from the grove.
  int material=COPPER,n=2;
  if (b->finds) switch (paw_floor(b->scent)) {
    case DIRT: material=BEAN; n=6; break;
    case GRASS: material=FRUIT; n=3; break;
    case SAND: material=GLASS; n=5; break;
    case SNOW: material=WOOL; n=3; break;
    case CHAR: material=BRICK; n=4; break;
    default: break;
  }
  return (CacheLoot){material,grazer_rank(b)==3 ? 2*n : n};
}
static int paw_focus(Player *p) {
  int seat=p-s.p;
  if (training || s.loss || down(seat) || aloft(seat) || s.far.sailing[seat] ||
      s.anglers[seat].timer || guide_aim(p)>=0) return -1;
  int i=aimed_mob(p,aim(p));
  if (!grazer_id(i)) return -1;
  float t=target_range(eyes(p),dir(p),s.crit+i,4);
  return t>=0 && clip_friends(seat,eyes(p),dir(p),t)>=t ? i : -1;
}
static bool lead_free(int id,int i) {
  int seat=s.herd[i].keeper;
  return !seat || seat==id+1 || !s.p[seat-1].active;
}
static void start_leading(int id,int i) {
  for(int j=0;j<HERD;j++) if(j!=i && s.herd[j].keeper==id+1)
    settle_order(s.herd+j,STAYING,0);
  settle_order(s.herd+i,LEADING,id+1);
}
// The host checks the targeted animal, its current order and the last
// reward count. A queued command from an old menu cannot retarget a
// different animal or charge a second player for a bond.
static int care_request(int i,int op,int value) {
  const Bond *b=s.herd+i;
  return i|(op<<3)|(value<<7)|(b->order<<11)|(b->keeper<<14)|(b->collar<<17)|((b->finds&255)<<20);
}
static D mat_here(Player *p) {
  D tile=paw_under(p->pos);
  if (!tile || paw_floor(tile)!=WOOL || fabsf(paw_center(tile).y-p->pos.y)>.12f) return 0;
  V q=paw_center(tile);
  return get(q)==AIR && get(add(q,v(0,1,0)))==AIR ? tile : 0;
}
static void grazer_trade(Player *p,int i) {
  Mob *m=s.crit+i;
  Bond *b=s.herd+i;
  int amount=grazer_rank(b)>=2 ? 2 : 1;
  if (!lead_free(p-s.p,i)) { msg(p,"A FRIEND IS LEADING THIS GRAZER"); return; }
  if (m->wait) { msg(p,"GRAZER IS RESTING"); return; }
  if ((s.mode!=2 && !p->inv[BUSH]) || p->inv[WOOL]>999-amount) {
    msg(p,"NEED BERRIES AND FLEECE SPACE"); return;
  }
  if(s.mode!=2) p->inv[BUSH]--;
  give(p,WOOL,amount);
  m->wait=900;
  if (companion(i)) b->joy=40;
  msg(p,amount==1 ? "GRAZER GIFT - FLEECE" : "FRIEND GIFT   +2 FLEECE");
  milestone=true;
}
static void care_for(Player *p,int request) {
  int i=request&7,id=p-s.p,op=((D)request>>3)&15,value=((D)request>>7)&15;
  if (i>=HERD || op>=CARE_ACTIONS || value>=(op==CHANGE_COLLAR ? COLLARS : 1) ||
      request!=care_request(i,op,value) || paw_focus(p)!=i) {
    msg(p,"AIM AT THE SAME GRAZER AND TRY AGAIN"); return;
  }
  Bond *b=s.herd+i;
  if (!lead_free(id,i)) { msg(p,"A FRIEND IS LEADING THIS GRAZER"); return; }
  if (op==FEED_BERRY) { grazer_trade(p,i); return; }
  if (companion(i)==(op==BEFRIEND)) { msg(p,"GRAZER CHANGED   TRY AGAIN"); return; }
  switch(op) {
    case BEFRIEND: {
      if (s.mode!=2 && !p->inv[BUSH]) { msg(p,"BRING ONE BERRY TO MAKE FRIENDS"); return; }
      if (!s.crit[i].wait && p->inv[WOOL]==999) { msg(p,"MAKE ROOM FOR A FLEECE"); return; }
      if (s.mode!=2) p->inv[BUSH]--;
      if (!s.crit[i].wait) { give(p,WOOL,1); s.crit[i].wait=900; }
      snprintf(b->name,sizeof b->name,"%s",grazer_name(i));
      b->collar=i%COLLARS;
      b->walked=TRAIL_FULL;
      b->joy=60;
      s.crit[i].hp=3;
      start_leading(id,i);
      msg(p,"NEW FRIEND   Y AT GRAZER TO SEARCH");
      break;
    }
    case LEAD:
      start_leading(id,i);
      msg(p,"FOLLOWING   SELECT MAP TO FIND ME");
      break;
    case WAIT_HERE:
      settle_order(b,STAYING,0);
      msg(p,"STAYING HERE   SELECT MAP TO TRACK");
      break;
    case SET_MAT: {
      D mat=mat_here(p);
      if (!mat) { msg(p,"STAND ON A FLEECE BLOCK"); return; }
      int other=bed_owner(mat);
      if (other>=0 && other!=i) { msg(p,"A FRIEND ALREADY SLEEPS HERE"); return; }
      b->home=mat;
      settle_order(b,AT_HOME,0);
      msg(p,roofed(mat) ? "MAT SET   STEP OFF FOR YOUR FRIEND" : "MAT SET   BUILD A ROOF FOR FLEECE");
      break;
    }
    case GO_HOME:
      if (paw_floor(b->home)!=WOOL) { msg(p,"ASSIGN A FLEECE MAT FIRST"); return; }
      if (dist(paw_center(b->home),s.crit[i].pos)>24) { msg(p,"LEAD ME CLOSER TO HOME"); return; }
      settle_order(b,AT_HOME,0);
      msg(p,"HEADING HOME   LEAVE A CLEAR PATH");
      break;
    case FORGET_MAT:
      b->home=0;
      if (b->order==AT_HOME) settle_order(b,STAYING,0);
      msg(p,"MAT FREE   PLACE NEW FLEECE ANYWHERE");
      break;
    case TAKE_WOOL:
      if (!b->gifts) { msg(p,"REST UNDER A ROOF UNTIL DAWN"); return; }
      if (p->inv[WOOL]>999-b->gifts) { msg(p,"MAKE ROOM FOR FLEECE"); return; }
      give(p,WOOL,b->gifts);
      b->gifts=0;
      b->joy=48;
      msg(p,"COLLECTED MORNING FLEECE");
      break;
    case CHANGE_COLLAR:
      b->collar=value;
      b->joy=32;
      msg(p,"COLLAR CHANGED");
      break;
    case SEEK_CACHE: {
      if (b->walked<TRAIL_FULL) { msg(p,"WALK TOGETHER TO FIND A SCENT"); return; }
      if (b->scent) { msg(p,"ALREADY ON THE TRAIL"); return; }
      D tile=paw_route(s.crit+i,SEARCHING,v(0,0,0),true);
      if (!tile) { msg(p,"TRY AGAIN ON OPEN NATURAL GROUND"); return; }
      start_leading(id,i);
      b->order=SEARCHING;
      b->scent=tile;
      msg(p,"FOLLOW YOUR GRAZER   L2 AT THE FIND");
      break;
    }
    case OPEN_CACHE: {
      if (b->order!=POINTING || !natural_floor(paw_floor(b->scent)) ||
          dist(paw_center(b->scent),s.crit[i].pos)>.12f) {
        msg(p,"NO CACHE HERE"); return;
      }
      CacheLoot gift=buried_gift(i);
      if(p->inv[gift.item]>999-gift.amount) { msg(p,"MAKE ROOM IN YOUR PACK"); return; }
      give(p,gift.item,gift.amount);
      if (b->finds<UINT16_MAX) b->finds++;
      b->walked=0;
      b->joy=60;
      start_leading(id,i);
      p->score+=25;
      char line[44];
      snprintf(line,sizeof line,"+%d %s   %s",gift.amount,names[gift.item],
           b->finds==1 ? "BOND 2   DOUBLE FLEECE" : b->finds==3 ? "BOND 3   DOUBLE FINDS" : "WALK FOR A NEW SCENT");
      msg(p,line);
      break;
    }
  }
  p->ttl=105;
  milestone=dirty=true;
}
// A rename is a separate, infrequent message. Include the name the
// guest saw so two people cannot silently overwrite each other's edit.
static bool name_grazer(Player *p,int i,const char *old,const char *name) {
  if (!companion(i) || !name_ok(name) || !*name || !name_ok(old) ||
      !lead_free(p-s.p,i) || paw_focus(p)!=i || strcmp(s.herd[i].name,old)) return false;
  memcpy(s.herd[i].name,name,ISLE_NAME);
  s.herd[i].joy=36;
  milestone=dirty=true;
  msg(p,"GRAZER NAMED");
  return true;
}
