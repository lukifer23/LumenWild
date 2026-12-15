#pragma once
// A lodge is a short dry path under cover. The two anchors and the
// ceiling are actual blocks. No structure IDs, ownership grid or timer.
enum { RILL, NOLL, BRIO, CRESS };
enum { ROOM_RANGE=3, ROOF_LOW=3, ROOF_HIGH=5 };
enum RoomCheck {
  ROOM_OK, ROOM_DIM, ROOM_ROOF, ROOM_PATH, ROOM_HEAD, ROOM_BASE,
  ROOM_BUSY, ROOM_CLAIMED, ROOM_DESK, ROOM_COT
};
static const char *const lodgerName[LODGERS]={"RILL","NOLL","BRIO","CRESS"};
static const D lodgeHue[LODGERS]={0x65dcf5,0xcb9cff,0xffb24c,0x9edf59};
static int cot_owner(int k) {
  for(int j=0;j<LODGERS;j++) if(s.guests[j].cot && tie_index(s.guests[j].cot,W)==k) return j;
  return -1;
}
static int desk_owner(int k) {
  for(int j=0;j<LODGERS;j++) if(s.guests[j].desk && tie_index(s.guests[j].desk,W)==k) return j;
  return -1;
}
static bool room_furniture(int a) { return a==CHEST || a==SHELF; }
static int floor_steps(D a,D b) {
  return abs((int)(a&255)-(int)(b&255))+abs((int)((a>>8)&255)-(int)((b>>8)&255));
}
static bool valid_lodgers(const State *t) {
  int w=side_of(t);
  for(int j=0;j<LODGERS;j++) {
    Lodger g=t->guests[j];
    if(g.revision>0x7fffffffu || g.orders>g.revision ||
       (g.orders && g.revision==g.orders) || g.recipient>N ||
       (g.recipient && (!g.orders || !g.cot)) || (!!g.cot!=!!g.desk)) return false;
    // Every invitation and every departure toggles occupancy. Each
    // fulfilled order advances both counters, even on a return visit.
    if(((g.revision-g.orders)&1u)!=(D)!!g.cot) return false;
    if(!g.cot) continue;
    if(!g.revision || !paw_inside(g.cot,w) || !paw_inside(g.desk,w) ||
       (g.cot>>16)!=(g.desk>>16) || (g.cot>>16)<2 || (g.cot>>16)>H-ROOF_LOW ||
       g.cot==g.desk || floor_steps(g.cot,g.desk)>ROOM_RANGE) return false;
    for(int i=0;i<j;i++) if(t->guests[i].cot==g.cot || t->guests[i].desk==g.desk ||
       t->guests[i].desk==g.cot || t->guests[i].cot==g.desk) return false;
  }
  return true;
}
// Follow one elbow from cot to desk, including both ends. A lamp can
// be part of the ceiling or stand beside the path inside the room.
static int roof_walk(BlockRead map,int w,D cot,D desk,bool acrossX) {
  int x=cot&255,z=(cot>>8)&255,y=(int)(cot>>16)-1;
  int u=desk&255,v=(desk>>8)&255,lane=w*w;
  bool lit=false;
  for(int step=0;;step++) {
    int k=x+w*z+y*lane;
    bool end=x==u && z==v;
    int base=final_block(map,k-lane);
    if(!solid(base) || door(base)) return ROOM_BASE;
    if(step && !end && final_block(map,k)!=AIR) return ROOM_PATH;
    if(final_block(map,k+lane)!=AIR || final_block(map,k+2*lane)!=AIR)
      return !step || end ? ROOM_HEAD : ROOM_PATH;
    int roof=0;
    for(int h=ROOF_LOW;h<=ROOF_HIGH && y+h<H;h++) {
      int a=final_block(map,k+h*lane);
      if(solid(a) && !door(a)) { roof=h;lit|=a==LAMP;break; }
    }
    if(!roof) return ROOM_ROOF;
    for(int h=0;!lit && h<=roof;h++) {
      int q=k+h*lane;
      lit=(x>0 && final_block(map,q-1)==LAMP) || (x+1<w && final_block(map,q+1)==LAMP) ||
          (z>0 && final_block(map,q-w)==LAMP) || (z+1<w && final_block(map,q+w)==LAMP);
    }
    if(end) return lit ? ROOM_OK : ROOM_DIM;
    if(x!=u && (acrossX || z==v)) x+=x<u ? 1 : -1;
    else z+=z<v ? 1 : -1;
  }
}
static int room_check(BlockRead map,int w,D cot,D desk) {
  if(final_block(map,tie_index(cot,w))!=BED) return ROOM_COT;
  if(!room_furniture(final_block(map,tie_index(desk,w)))) return ROOM_DESK;
  int result=roof_walk(map,w,cot,desk,true);
  if(result && (cot&255)!=(desk&255) && ((cot>>8)&255)!=((desk>>8)&255))
    result=min(result,roof_walk(map,w,cot,desk,false));
  return result;
}
static bool valid_rooms(const State *t,BlockRead map) {
  int w=side_of(t);
  for(int j=0;j<LODGERS;j++) {
    Lodger g=t->guests[j];
    if(!g.desk) continue;
    if(room_check(map,w,g.cot,g.desk)) return false;
    // Inactive crew may have stood on the desk. The normal safe-join
    // search will give them a clear spot when they return.
    V q=perch(g.desk);
    for(int i=0;i<N;i++) if(t->p[i].active && t->p[i].hp>0 &&
        overlaps(q,perchBody,t->p[i].pos,t->railway.cart[i].tie ? cartBody :
          t->far.sailing[i] ? boardBody : person)) return false;
  }
  return true;
}
static void leave_room(Lodger *g) {
  g->desk=g->cot=g->recipient=0;
  g->revision++;
}
// Only edits close enough to affect a wall, floor or light visit the
// room checker. Keep progress if a player takes the building apart.
static void room_edit(int k) {
  for(int j=0;j<LODGERS;j++) {
    Lodger *g=s.guests+j;
    if(!g->cot) continue;
    int dy=k/(W*W)+1-(int)(g->cot>>16);
    if(dy< -1 || dy>ROOF_HIGH || abs(k%W-(int)(g->cot&255))>ROOM_RANGE+1 ||
       abs(k/W%W-(int)((g->cot>>8)&255))>ROOM_RANGE+1) continue;
    if(room_check((BlockRead){.blocks=world},W,g->cot,g->desk)) {
      leave_room(g);
      char note[44];
      snprintf(note,sizeof note,"%s LEFT   REPAIR AND INVITE AGAIN",lodgerName[j]);
      allmsg(note);
    }
  }
}
