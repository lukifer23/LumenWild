#pragma once
// The host binds a pulse to this room, this numbered move and a player
// standing inside it. Two confirmations of the same move advance once.
static bool valid_moon_order(Cmd c) {
  return (unsigned)c.item<MOON_BOARDS*8 && (c.item&7)>=1 &&
         (c.item&7)<=MOON_AGAIN && c.surface<0x7fffffffu;
}
static Cmd moon_order(int id,int action) {
  return (Cmd){.op=MOON_PLAY,.slot=-1,.item=8*id+action,
               .surface=s.hollow.game[id].revision};
}
static bool moon_moving(const MoonGame *b) {
  return b->revision && s.tick-b->when<MOON_SLIDE_TICKS;
}
static bool moon_turn(Player *p,Cmd c) {
  if (!valid_moon_order(c)) return false;
  int id=c.item/8,action=c.item&7;
  if (near_moon(p->pos)!=id || !p->hp || riding(p-s.p) || aloft(p-s.p)) {
    msg(p,"STEP INSIDE THE ROOM");return false;
  }
  if (!moon_ready(&s,id)) { msg(p,"L2 TAKE THE LENS ON THE LANDING");return false; }
  MoonGame *b=s.hollow.game+id;
  if (b->revision!=c.surface || moon_moving(b)) {
    msg(p,"STONE IN MOTION   WAIT A MOMENT");return false;
  }
  const MoonMap *a=moonMaps+id;
  int from=b->cell,before=b->petals;
  if (action==MOON_AGAIN) {
    b->cell=a->start;b->petals=0;b->slides=0;
  } else if (moon_done(a,*b)) {
    msg(p,"STAR LIT   Y FOR ANOTHER RUN");return false;
  } else if (action==MOON_UNDO) {
    if (!b->action || b->action>4 || !b->slides) {
      msg(p,"NO SLIDE TO UNDO");return false;
    }
    b->cell=b->from;b->petals=b->before;b->slides--;
  } else {
    int petals=b->petals;
    action=1+moon_direction(action-1,moon_mirror(&s,id));
    int to=moon_step(a,b->cell,action-1,&petals);
    if(to==b->cell) { msg(p,"BLOCKED   AIM ANOTHER WAY");return false; }
    b->cell=to;b->petals=petals;
    if(b->slides<255) b->slides++;
  }
  b->from=from;b->before=before;b->action=action;b->author=p-s.p;
  b->revision++;
  b->when=s.tick;
  dirty=true;
  p->mine=0;
  if(moon_done(a,*b)) {
    bool first=!b->best;
    if(first || b->slides<b->best) {
      b->best=b->slides;
      milestone=true;
    }
    if(first) p->score+=100;
    if(first && moon_stars(&s,id/3)==3) {
      int rank=wings(&s);
      allmsg(rank==1 ? "MOONWING   FIND COPPER UNDERGROUND" :
             rank==2 ? "TWIN WINGS   FIND SUNSTONE TOO" : "THREE WINGS   FAST MINING");
    } else {
      char note[44];
      snprintf(note,sizeof note,"%s   %d SLIDES   %s",a->name,b->slides,
               moon_grade(a,b->slides)==3 ? "GOLD" : moon_grade(a,b->slides)==2 ? "SILVER" : "BRONZE");
      msg(p,note);
    }
  } else if(action==MOON_AGAIN) msg(p,"FRESH START   BEST KEPT");
  else if(action==MOON_UNDO) msg(p,"LAST SLIDE UNDONE");
  else if (b->petals!=before) msg(p,b->petals==a->flowers ? "ALL FLOWERS LIT   STOP ON THE STAR" : "FLOWER LIT   FIND THE NEXT");
  else if(b->cell==a->nest) msg(p,"CROSS EVERY FLOWER FIRST");
  else p->ttl=0;
  return true;
}
// Use true camera direction, including eastbound and southbound mines.
// On the map, up always leads away from the entry arch.
static int moon_heading(Player *p,int id) {
  int i=id/3;
  float x=sinf(p->yaw),z=-cosf(p->yaw);
  float right=i ? -x : z,up=i ? z : x;
  return fabsf(up)>=fabsf(right) ? (up>0 ? 0 : 2) : (right>0 ? 1 : 3);
}
static int moon_focus(Player *p,Hit h) {
  if(!s.hollow.built || !valid_cell(h.k) || !moon_tile(world[h.k])) return -1;
  int id=near_moon(p->pos);
  if(id<0) return -1;
  int x=h.k%W,z=h.k/W%W,i=shore_id(x,z);
  if(i!=id/3) return -1;
  return moon_room(i,shore_u(i,x,z),shore_d(i,x,z))==id ? id : -1;
}
