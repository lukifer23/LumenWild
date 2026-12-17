#pragma once
// The simulations share a sky island but each participant owns their clock,
// collected marks, lenses and position. No animation frame awards a win.
static const char *port_gift[]={"WINDSTEP","FEATHERFALL","POCKET FERRY"};
static const char *port_power[]={"TAP SEL+L1 IN MIDAIR TO DASH","LAND ANY FALL WITHOUT DAMAGE","CALL A FERRY OUTSIDE ON DRY LAND"};
static int ports_won(void) { return three_count(s.cloud.won); }
static void dock_routine(void) {
  for(int i=0;i<SHORES;i++) {
    Mob *m=s.cloud.guide+i;
    V near={0};
    float best=25;
    for(int j=0;j<N;j++) if (present_player(j)) {
      V d=add(s.p[j].pos,mul(m->pos,-1));
      if (dot(d,d)<best) { best=dot(d,d); near=d; }
    }
    if (best<25) {
      float da=remainderf(atan2f(near.x,-near.z)-m->a,2*PI);
      m->a+=limit(da,-.14f,.14f);
      m->wait=60;
    } else if (m->wait) m->wait--;
    else {
      float *d=i ? &m->pos.z : &m->pos.x;
      float end=128.5f+((solar_tick()/650+i)%2 ? 16 : 15);
      float delta=limit(end-*d,-.042f,.042f);
      V q=m->pos;
      if(i) q.z+=delta; else q.x+=delta;
      if(delta && !mob_blocked(m,q) && get(add(q,v(0,-.1f,0)))==QUAY) {
        m->a=i ? delta>0 ? PI : 0 : delta>0 ? PI*.5f : -PI*.5f;
        m->pos=q;
      } else {
        int u=shore_u(i,fl(m->pos.x),fl(m->pos.z));
        m->a=i ? (u>64 ? -PI*.5f : PI*.5f) : (u>64 ? 0 : PI);
        m->wait=30;
      }
    }
  }
}
static int guide_in_view(Player *p,int seat) {
  if (!harbors() || aloft(seat) || coast_at(p->pos)<0) return -1;
  V o=eyes(p),d=dir(p);
  int i=-1;
  float t=clip_dock(o,d,4.6f,&i);
  if (i<0 || clip_perch(o,d,t,NULL)<t || trace(o,d,t,BODY_RAY).k>=0 || clip_players(seat,o,d,t)<t ||
      victim(p,t)>=0) return -1;
  return i;
}
static int guide_aim(Player *p) { return guide_in_view(p,p-s.p); }
static bool can_board(Player *p,int i) {
  if (!harbors() || (unsigned)i>=SHORES || challenging(p-s.p) ||
      s.far.time[p-s.p] || down(p-s.p) || s.loss) return false;
  V o=eyes(p),d=add(add(s.cloud.guide[i].pos,v(0,1.2f,0)),mul(o,-1));
  return dot(d,d)<39 && trace(o,d,1,BODY_RAY).k<0;
}
// The center road stays free for building. On arrival the pilot is at
// the edge of the view. Y can start a conversation without precision aim.
// Only the direct ray can intercept a trigger or block a terrain preview.
static int pilot_talk(Player *p) {
  int i=guide_aim(p);
  if(i>=0 || !harbors()) return i;
  i=coast_at(p->pos);
  if(i<0 || !can_board(p,i) || s.anglers[p-s.p].timer) return -1;
  int x=fl(p->pos.x),z=fl(p->pos.z);
  if(abs(shore_u(i,x,z)-64)>1 || abs(shore_d(i,x,z)-12)>1) return -1;
  V o=eyes(p),d=add(add(s.cloud.guide[i].pos,v(0,1.3f,0)),mul(o,-1));
  if(dot(d,dir(p))<.76f*sqrtf(dot(d,d)) || clip_players(p-s.p,o,d,1)<1) return -1;
  return i;
}
static Tile entry_pad(int kind) {
  return kind==GLACIER ? (Tile){0,8} : kind==JADE_HILLS ? (Tile){0,9} : (Tile){0,10};
}
static const Tile cardinal[]={{0,-1},{1,0},{0,1},{-1,0}};
static bool skating(int id) {
  return aloft(id) && port_kind(s.cloud.run[id].isle-1)==GLACIER;
}
// Once a skater leaves a center, its next center is reserved. Check this
// when a second player boards or approaches from a perpendicular lane.
static bool rink_busy(Player *p,V q) {
  for(int j=0;j<N;j++) {
    if(s.p+j==p || !present_player(j) || !skating(j) || !s.cloud.run[j].slide) continue;
    Tile d=cardinal[s.cloud.run[j].slide-1];
    V u=add(q,mul(s.p[j].pos,-1));
    float along=u.x*d.x+u.z*d.z;
    if(along>0 && along<4 && u.x*d.z==u.z*d.x) return true;
  }
  return false;
}
static bool berth_at(Player *p,int i,V *result) {
  Tile c=cloud_center(i);
  int kind=port_kind(i);
  Tile pad=entry_pad(kind);
  // Try the center, then the other standing places on the arrival deck.
  // Skaters always enter the middle of a lane.
  for(int n=0;n<12;n++) {
    int x=(int[]){0,1,-1,1,0,-1,-1,0,1,2,-2,2}[n];
    int z=(int[]){0,0,0,1,1,1,-1,-1,-1,0,0,1}[n];
    if(kind==GLACIER) {
      x*=4; z*=4;
      if(ice_rock(pad.x+x,pad.z+z)) continue;
    }
    V q=v(c.x+pad.x+x+.5f,kind==REEF ? 39 : SKY_FEET,c.z+pad.z+z+.5f);
    if (kind==GLACIER && rink_busy(p,q)) continue;
    if (get(q)==AIR && !blocked(q) && solid(get(add(q,v(0,-.1f,0)))) &&
        !actor_collision(q,person,p,NULL)) { *result=q; return true; }
  }
  return false;
}
static void port_arrival(Player *p,V q) {
  int id=p-s.p;
  disembark(id);
  p->vy=0; p->ground=1; p->mine=p->cool=0;
  p->pos=q; p->hurt=max(45,p->hurt);
  p->pitch=-.18f;
  s.jump[id]=(JumpWindow){0};
  cut_line(id);
  s.anglers[id].airUsed=0;
  s.journey.charm[id].flight=0;
  s.cloud.gust[id]=0;
  milestone=dirty=true;
}
static void sail_sky(Player *p,int ticket) {
  int id=p-s.p;
  CloudRun *r=s.cloud.run+id;
  if (!harbors() || s.loss || down(id)) return;
  if (!ticket && r->isle) {
    int i=r->isle-1;
    V q;
    if(!landing(p,shore_x(i,64,12),16,shore_z(i,64,12),&q)) {
      msg(p,"DOCK OCCUPIED   TRY AGAIN"); return;
    }
    port_arrival(p,q);
    p->fly=r->flying;
    p->yaw=i ? PI : PI*.5f;
    msg(p,r->finished ? "BACK AT THE PIER   BEST TIME KEPT" : "RETURNED TO PIER   RUN ENDED");
    *r=(CloudRun){0};
    return;
  }
  if(ticket<1 || ticket>SHORES) return;
  int i=ticket-1;
  if(r->isle ? ticket!=r->isle : !can_board(p,i)) {
    msg(p,"TALK TO THE GUIDE AT THE PIER"); return;
  }
  V q;
  if(!berth_at(p,i,&q)) { msg(p,"CLEAR THE ARRIVAL DECK"); return; }
  int fly=r->isle ? r->flying : p->fly;
  *r=(CloudRun){.isle=ticket,.flying=fly};
  if (port_kind(i)==SAFFRON)
    for (int j=0;j<3;j++) r->dial[j]=(j+1+hash(s.seed+i*97+j*13)%3)&3;
  s.far.visits|=1<<i;
  port_arrival(p,q);
  int kind=port_kind(i);
  p->yaw=kind==SAFFRON || kind==CINDER_RIFT ? -.79f : kind==FEN ? -.36f : 0;
  p->pitch=kind==FEN ? -.30f : kind==REEF ? -.42f : kind==JADE_HILLS ? -.086f : -.164f;
  p->fly=0;
  msg(p,ports[port_kind(i)].tip);
  p->ttl=112;
}
static D course_time(const CloudRun *r);
static void cloud_win(Player *p,CloudRun *r) {
  if(r->finished || r->marks!=7) return;
  int i=r->isle-1;
  r->finished=1;
  r->slide=r->returning=r->breath=r->heat=0;
  p->vy=0;
  bool first=!(s.cloud.won&(1<<i));
  bool best=first || course_time(r)<s.cloud.best[i];
  r->record=best;
  if(best) s.cloud.best[i]=course_time(r);
  if(first) {
    p->score+=250;
    s.cloud.won|=1<<i;
    r->reward=ports_won();
    char note[44];
    snprintf(note,sizeof note,"%s WON   %s",ports[port_kind(i)].name,port_gift[ports_won()-1]);
    allmsg(note);
  }
  msg(p,first ? "+250 SCORE   CREW GIFT" : best ? "NEW ISLAND RECORD" : "COURSE CLEAR");
  milestone=true;
}
static void cloud_mark(Player *p,CloudRun *r,int j) {
  if (r->marks&(1<<j)) return;
  r->marks|=1<<j;
  r->flash=24;
  msg(p,three_count(r->marks)==1 ? "FIRST LIGHT   TWO LEFT" : "TWO LIGHTS   ONE LEFT");
  p->ttl=39;
  cloud_win(p,r);
}
static int sun_focus(Player *p,Tile c) {
  Hit h=aim(p);
  if (h.k<0 || world[h.k]!=MIRROR || clip_players(p-s.p,eyes(p),dir(p),h.t)<h.t) return -1;
  for(int j=0;j<3;j++) {
    Tile q=ports[SAFFRON].mark[j];
    if (h.k==idx(c.x+q.x,37,c.z+q.z)) return j;
  }
  return -1;
}
static void sun_toggle(Player *p,CloudRun *r,Tile c) {
  int chosen=sun_focus(p,c);
  if (chosen<0) { msg(p,"AIM AT A BLUE MIRROR"); return; }
  r->dial[chosen]=(r->dial[chosen]+1)%4;
  int connected=0;
  for(int j=0;j<3 && r->dial[j]==j;j++) connected|=1<<j;
  r->marks=connected; r->flash=15;
  const char *direction[]={"NORTH","EAST","SOUTH","WEST"};
  char line[44];
  snprintf(line,sizeof line,"MIRROR %d   %s   %d/3 LIT",chosen+1,direction[r->dial[chosen]],three_count(connected));
  msg(p,line);
  cloud_win(p,r);
}
// North-up board. A fresh stick flick or a D-pad edge starts a
// slide. Complete the lane even if the stick is released mid-slide.
static void skate(Player *p,Cmd c,CloudRun *r,Tile center) {
  float x=p->pos.x-center.x-.5f,z=p->pos.z-center.z-.5f;
  float size=c.dx*c.dx+c.dz*c.dz;
  if(size<.16f) r->wait=0;
  if(!r->slide) {
    int tap=(c.bits&SKATE_KEYS)>>20;
    if(tap) r->slide=1+__builtin_ctz((unsigned)tap);
    else if (!r->wait && size>.32f)
      r->slide=1+(fabsf(c.dx)>fabsf(c.dz) ? (c.dx>0 ? 1 : 3) : (c.dz<0 ? 2 : 0));
    if(!r->slide) return;
    r->wait=1;
  }
  Tile d=cardinal[r->slide-1];
  int u=(int)roundf(x*.25f)*4,w=(int)roundf(z*.25f)*4;
  p->yaw=(r->slide-1)*PI*.5f;
  p->pitch=0;
  bool centerTile=x==u && z==w;
  if(centerTile) {
    if(r->returning || ice_rock(u+d.x*4,w+d.z*4)) {
      r->slide=r->returning=0;
      return;
    }
    V goal=add(p->pos,v(d.x*4,0,d.z*4));
    if(player_contact(p,goal) || rink_busy(p,goal)) {
      r->slide=0;
      msg(p,"LANE BUSY   TRY ANOTHER DIRECTION");
      return;
    }
  }
  V next=add(p->pos,v(d.x*.25f,0,d.z*.25f));
  if(blocked(next) || player_contact(p,next)) {
    // A non-skater can fly into a lane mid-move. Rebound along that
    // lane without snapping through another body or losing grid alignment.
    r->slide=centerTile ? 0 : 1+((r->slide+1)&3);
    r->returning=!centerTile;
    msg(p,"LANE BLOCKED   SELECT TO RETRY");
    return;
  }
  p->pos=next;
}
enum { VENT_COOL, VENT_WARN, VENT_HOT };
static int vent_cycle(const CloudRun *r,int j) {
  int n=(r->time+j*53)%150;
  return n<73 ? VENT_COOL : n<106 ? VENT_WARN : VENT_HOT;
}
static void forge_trial(Player *p,CloudRun *r,int x,int z) {
  for(int j=0;j<3;j++) {
    Tile a=ports[CINDER_RIFT].mark[j];
    int d=max(abs(a.x-x),abs(a.z-z));
    if(d>2 || (r->marks&(1<<j))) continue;
    int state=vent_cycle(r,j);
    if(state==VENT_HOT && p->pos.y<36.9f) {
      if (!r->wait) {
        r->strikes=min(255,r->strikes+1);
        r->wait=45;
        msg(p,"TOO HOT   2 SEC PENALTY");
      }
      r->heat=0;
    } else if (!d && p->ground && state==VENT_COOL) {
      if(++r->heat>=16) {
        r->heat=0;
        cloud_mark(p,r,j);
      }
    } else r->heat=0;
    return;
  }
  r->heat=0;
}
// Time penalties do not move the vents or shorten the breathing window.
static D course_time(const CloudRun *r) { return r->time+60u*r->strikes; }
static void walk_or_swim(Player *p,Cmd c);
static void sky_trial_tick(Player *p,Cmd c) {
  CloudRun *r=s.cloud.run+(p-s.p);
  if(r->finished) return;
  int i=r->isle-1,kind=port_kind(i);
  Tile center=cloud_center(i);
  // Leave one full cycle of headroom even after a 24-hour run.
  if(r->time==2592000u) r->time-=150;
  r->time++;
  if(r->flash) r->flash--;
  if(kind==GLACIER) skate(p,c,r,center);
  else {
    if(r->wait) r->wait--;
    c.bits&=~FLY;
    walk_or_swim(p,c);
  }
  int x=fl(p->pos.x)-center.x,z=fl(p->pos.z)-center.z;
  if(abs(x)>13 || abs(z)>13 || p->pos.y<KEEL) {
    // A player leaving over the rail must remain able to move and save.
    // Keep their position and normal controls. Never recall without input.
    p->fly=r->flying;
    *r=(CloudRun){0};
    msg(p,"LEFT THE SKY PORT   RUN ENDED");
    return;
  }
  if(kind==SAFFRON) {
    if(c.bits&USE) sun_toggle(p,r,center);
    return;
  }
  if(kind==CINDER_RIFT) { forge_trial(p,r,x,z); return; }
  if(kind==REEF) {
    if(get(eyes(p))!=SEA || relic_on(p-s.p,PEARL)) r->breath=0;
    else if (!(r->time%2)) {
      if(r->breath<180) r->breath++;
      if(r->breath>=180) {
        V q;
        if (berth_at(p,i,&q)) {
          port_arrival(p,q);
          p->yaw=0;
          r->strikes=min(255,r->strikes+1);
          r->breath=0;
          msg(p,"OUT OF AIR   RAFT RESCUE   +2 SEC");
        }
        return;
      }
    }
  }
  for(int j=0;j<3;j++) {
    Tile q=ports[kind].mark[j];
    if(kind==GLACIER && (p->pos.x!=center.x+.5f+q.x || p->pos.z!=center.z+.5f+q.z)) continue;
    if(x==q.x && z==q.z && p->pos.y<=(kind==REEF ? 33.72f : 36.28f)) cloud_mark(p,r,j);
  }
}
