#pragma once
// Separate cart commands keep late throttle packets from becoming
// attacks after a dismount. Steer at any time before the next junction.
enum {
  CART_GO=1, CART_FAST=2, CART_BRAKE=4, CART_FLIP=8, CART_OFF=16,
  CART_LEFT=32, CART_RIGHT=64, CART_AHEAD=128, CART_TOOT=256,
  CART_CENTER_VIEW=512, CART_KEYS=1023
};
// Several samples may arrive before one host tick. Edges accumulate,
// but only the driver's latest direction belongs to the next switch.
static int combine_cart_keys(int old,int now) {
  int turns=CART_LEFT|CART_RIGHT|CART_AHEAD;
  if(now&turns) old&=~turns;
  return (old|now)&CART_KEYS;
}
enum { TRACK_OK, TRACK_END, TRACK_BUSY, TRACK_BLOCKED };
enum { TURN_AUTO, TURN_LEFT, TURN_RIGHT, TURN_AHEAD };
static const char *mailbox_names[LINE_GATES]={"LILY POOLS","SNOW BELLS","COPPER KILN"};
static int rail_links(int x,int y,int z) {
  int ways=0;
  for(int i=0;i<4;i++) if(rail(at(x+railX[i],y,z+railZ[i]))) ways|=1<<i;
  return ways;
}
static int rail_paths(D tie,bool mail) {
  int x=tie&255,y=tie>>16,z=(tie>>8)&255;
  if(!mail) return rail_links(x,y-1,z);
  // Players may join their own line to any public track. A timed
  // delivery keeps priority through that junction. A free ride can
  // still follow the new spur in either direction.
  RailMap m=line_map(s.seed);
  int ways=0;
  for(int i=0;i<4;i++) if(line_point(m,x+railX[i],z+railZ[i])) ways|=1<<i;
  return ways;
}
static int rail_outlets(D tie,int enter,bool mail) {
  return rail_paths(tie,mail) & ~(1<<((enter+2)&3));
}
static bool rail_fork(int outlets) { return (outlets&(outlets-1))!=0; }
static int rail_choose(int ways,int enter,int turn) {
  int left=(enter+3)&3,right=(enter+1)&3;
  if(turn==TURN_LEFT && (ways&(1<<left))) return left;
  if(turn==TURN_RIGHT && (ways&(1<<right))) return right;
  if(ways&(1<<enter)) return enter;
  if(ways&(1<<left)) return left;
  if(ways&(1<<right)) return right;
  return (enter+2)&3;
}
static D rail_neighbor(D tie,int d) {
  D next=paw_tile((int)(tie&255)+railX[d],tie>>16,(int)((tie>>8)&255)+railZ[d]);
  return rail(paw_floor(next)) ? next : 0;
}
static bool at_depot(D tie) {
  return has_line(&s) && tie==paw_tile(LINE_X,LINE_Y,LINE_Z);
}
static void end_run(Player *p,Cart *c) {
  int id=p-s.p;
  RailLog *h=s.railway.log+id;
  D ticks=c->clock;
  bool first=!h->trips,best=first || ticks<h->best;
  if (h->trips<UINT16_MAX) h->trips++;
  int rank=line_rating(ticks,s.seed);
  if (best) { h->best=ticks; h->medals=rank; }
  p->score+=first ? 200 : best ? 80 : 20;
  c->clock=c->mail=0;
  c->flash=CART_GLOW;
  c->whistle=CART_WHISTLE;
  milestone=true;
  char line[44];
  snprintf(line,sizeof line,"P%c  %s   %u.%02u S   %s",'1'+id,
    rank==3 ? "GOLD" : rank==2 ? "SILVER" : "BRONZE",(ticks/30)%1000,(ticks%30*100+15)/30,
    first ? "NEW OUTFIT" : best ? "PERSONAL BEST" : "DELIVERED");
  allmsg(line);
}
static void reverse_cart(Cart *c);
static void pass_signal(Player *p,Cart *c) {
  int x=c->tie&255,z=(c->tie>>8)&255;
  if(c->clock) {
    int i=signal_at(line_map(s.seed),x,z);
    if (i>=0 && !(c->mail&(1<<i))) {
      c->mail|=1<<i;
      s.railway.log[p-s.p].dispatches|=1<<i;
      c->flash=CART_GLOW;
      c->bell=CART_BELL;
      msg(p,c->mail==ALL_MAIL ? "ALL THREE   BACK TO THE DEPOT" : mailbox_names[i]);
      p->ttl=42;
      milestone=true;
    }
  }
  int type=paw_floor(c->tie);
  if(type==SUN_RAIL) c->charge=CART_CHARGE;
  bool end=!rail_neighbor(c->tie,c->exit);
  if(type!=BELL_STOP && !end) return;
  c->cruise=c->speed=c->charge=0;
  c->stuck=end ? TRACK_END : TRACK_OK;
  c->bell=CART_BELL;
  if(at_depot(c->tie)) {
    if(c->mail==ALL_MAIL) end_run(p,c);
    else msg(p,c->clock ? "MAIL LEFT   A CONTINUE" : "A DEPART   B STEP OFF");
  } else msg(p,end ? "END OF TRACK   A RETURN" : "BELL STOP   A DEPART   B LEAVE");
  if(end) {
    reverse_cart(c);
    c->stuck=TRACK_END;
  }
}
static D track_under(const Player *p) {
  if (training || p->fly || fabsf(p->pos.y-roundf(p->pos.y))>.042f || fabsf(p->vy)>.06f) return 0;
  D tie=paw_tile(fl(p->pos.x),(int)roundf(p->pos.y),fl(p->pos.z));
  return rail(paw_floor(tie)) ? tie : 0;
}
static int cart_obstacle(Player *p,V q) {
  if (!cart_clear(q,W,(BlockRead){.blocks=world})) return TRACK_BLOCKED;
  return actor_collision(q,cartBody,p,NULL) ? TRACK_BUSY : TRACK_OK;
}
// A disconnected guest keeps the active mailbag, position, steering
// and time. Stop the motor while there is no driver at the controls.
static void park_cart(int id) {
  Cart *c=s.railway.cart+id;
  c->speed=c->cruise=c->whistle=c->bell=c->flash=0;
}
// A crew member can be occupying the spot where a returning rider
// parked. Back up along the same track. Never skip ahead past a gate.
static bool reboard_nearby(int id) {
  Player *p=s.p+id;
  Cart *c=s.railway.cart+id;
  D tie=c->tie;
  int back=(c->enter+2)&3;
  for(int k=0;k<3;k++) {
    if(!(rail_paths(tie,c->clock)&(1<<back))) {
      if(k || !at_depot(tie)) break;
      back=0;
    }
    tie=rail_neighbor(tie,back);
    if(!tie) break;
    V q=paw_center(tie);
    int obstacle=cart_obstacle(p,q);
    if(!obstacle) {
      park_cart(id);
      c->tie=tie;
      c->enter=c->exit=(back+2)&3;
      c->phase=CART_CENTER;
      p->pos=q;
      msg(p,"TRACK BUSY   PARKED NEARBY   A GO");
      return true;
    }
    if(obstacle==TRACK_BLOCKED) break;
    int ways=rail_outlets(tie,back,c->clock);
    if(!ways || rail_fork(ways)) break;
    back=rail_choose(ways,back,TURN_AUTO);
  }
  return false;
}
static void board_cart(Player *p) {
  int id=p-s.p;
  if (riding(id)) return;
  if (s.far.sailing[id] || challenging(id) || s.anglers[id].timer || aloft(id) || training) {
    msg(p,"FINISH YOUR ACTIVITY FIRST");return;
  }
  D tile=track_under(p);
  if(!tile) { msg(p,"STAND STILL ON THE TRACK");return; }
  V q=paw_center(tile);
  // Check both ends and intermediate poses when centering the cart.
  // The player's narrower body may have fitted where a cart will not.
  for(int j=0;j<=5;j++) {
    V a=add(p->pos,mul(add(q,mul(p->pos,-1)),j*.2f));
    a.y=q.y;
    if(cart_obstacle(p,a)) { msg(p,"CART NEEDS ROOM   MOVE TO CENTER");return; }
  }
  int ways=rail_links(fl(q.x),fl(q.y)-1,fl(q.z));
  if(!ways) { msg(p,"JOIN ANOTHER RAIL BESIDE THIS ONE");return; }
  int facing=(int)lroundf(remainderf(p->yaw,2*PI)*2/PI)&3;
  int d=at_depot(tile) ? 0 : rail_choose(ways,facing,TURN_AUTO);
  s.railway.cart[id]=(Cart){.tie=tile,.phase=CART_CENTER,.enter=d,.exit=d,.bell=CART_BELL};
  p->pos=q;
  p->pitch=DRIVER_PITCH;
  p->mine=p->fly=p->ground=p->cool=0;
  p->vy=0;
  s.jump[id]=(JumpWindow){0};
  s.anglers[id].airUsed=0;
  p->ttl=0;
  milestone=dirty=true;
}
static void leave_cart(Player *p) {
  int id=p-s.p;
  bool lost=!!s.railway.cart[id].clock;
  stow_cart(id);
  p->ground=1;
  p->mine=0;
  p->vy=0;
  s.jump[id]=(JumpWindow){0};
  msg(p,lost ? "MAIL RUN ENDED   RESTART AT DEPOT" : "CART STOWED");
  p->ttl=40;
  milestone=dirty=true;
}
// Evaluate steering only at the next *choice*. A bend with one
// outlet never consumes a turn buffered for a fork beyond it.
static void enter_tie(Cart *c,D next) {
  c->tie=next;
  c->phase=0;
  c->enter=c->exit;
  int ways=rail_outlets(next,c->enter,c->clock!=0);
  bool fork=rail_fork(ways);
  if (ways) c->exit=rail_choose(ways,c->enter,c->turn);
  if (fork) c->turn=TURN_AUTO;
}
static void cart_stop(Player *p,Cart *c,int cause) {
  c->speed=c->cruise=0;
  if(c->stuck!=cause) {
    msg(p,cause==TRACK_BUSY ? "TRACK BUSY   A RETRY   X REVERSE" :
          cause==TRACK_END ? "TRACK ENDS   X REVERSE" : "TRACK BLOCKED   X REVERSE");
    c->bell=CART_BELL;
  }
  c->stuck=cause;
}
// No move crosses an unchecked tile midpoint or an entire voxel. The
// maximum advance per test is one eighth of a block, even under power.
static void roll_cart(Player *p,Cart *c) {
  int left=c->speed;
  while(left && c->speed) {
    Cart trial=*c;
    if(trial.phase==CART_STEP) {
      D next=rail_neighbor(trial.tie,trial.exit);
      if(!next) { cart_stop(p,c,TRACK_END); break; }
      enter_tie(&trial,next);
    }
    int edge=trial.phase<CART_CENTER ? CART_CENTER : CART_STEP;
    int take=min(left,min(128,edge-trial.phase));
    trial.phase+=take;
    V q=cart_pos(&trial);
    int obstacle=cart_obstacle(p,q);
    if(obstacle) { cart_stop(p,c,obstacle);break; }
    if(trial.clock && trial.tie!=c->tie &&
       !on_line(trial.tie&255,trial.tie>>16,(trial.tie>>8)&255)) {
      trial.clock=trial.mail=0;
      msg(p,"OFF THE LINE   MAIL RUN ENDED");
    }
    trial.stuck=TRACK_OK;
    left-=take;
    *c=trial;
    p->pos=q;
    if(c->phase==CART_CENTER) pass_signal(p,c);
  }
}
static float rail_angle(int d) { return d*(PI*.5f); }
static float cart_yaw(const Cart *c) {
  float t=c->phase*(1.f/CART_STEP);
  return rail_angle(c->enter)+t*remainderf(rail_angle(c->exit)-rail_angle(c->enter),2*PI);
}
static void cart_view(Player *p,Cart *c,Cmd input,int keys) {
  if(input.yaw) c->look=CART_GRACE;
  if(keys&CART_CENTER_VIEW) { c->look=0;p->pitch=DRIVER_PITCH; }
  if(c->look) { c->look--;return; }
  float angle=cart_yaw(c);
  // Spread the yaw over the three ties before a bend and the curve
  // itself. Aim through the turn before the front rail leaves view.
  // Only one pending switch is predicted. A buffered second choice
  // must not influence an earlier turn on a compact player-made loop.
  float along=c->phase*(1.f/CART_STEP);
  const float preview=2.5f;
  if(c->enter!=c->exit) {
    float arc=remainderf(rail_angle(c->exit)-rail_angle(c->enter),2*PI);
    angle=rail_angle(c->enter)+arc*smooth((preview+along)/(preview+1));
  } else if(c->speed) {
    D tie=c->tie;
    int turn=c->turn;
    for(int i=1;i<=3;i++) {
      tie=rail_neighbor(tie,c->exit);
      if(!tie || paw_floor(tie)==BELL_STOP) break;
      int ways=rail_outlets(tie,c->exit,c->clock!=0);
      if(!ways) break;
      int d=rail_choose(ways,c->exit,turn);
      if(d!=c->exit) {
        float lead=smooth(limit((preview+along-i)/(preview+1),0,1));
        angle+=remainderf(rail_angle(d)-angle,2*PI)*lead;
        break;
      }
      if(rail_fork(ways)) turn=TURN_AUTO;
    }
  }
  float delta=remainderf(angle-p->yaw,2*PI);
  // Limit the sideways sweep of the chase camera at speed. A stopped
  // cart can still turn around promptly on a reversal.
  float rate=c->speed ? .136f : .171f;
  p->yaw=remainderf(p->yaw+limit(delta*.34f,-rate,rate),2*PI);
}
static void reverse_cart(Cart *c) {
  int old=c->enter;
  c->enter=(c->exit+2)&3;
  c->exit=(old+2)&3;
  c->phase=CART_STEP-c->phase;
  c->turn=c->look=c->charge=c->stuck=0;
  c->speed=c->cruise=0;
}
static void drive_cart(Player *p,Cmd input) {
  int id=p-s.p;
  Cart *c=s.railway.cart+id;
  if(!c->tie) {
    if(input.op==BOARD_CART) board_cart(p);
    return;
  }
  int keys=input.op==DRIVE_CART ? input.item&CART_KEYS : 0;
  if(input.op && input.op!=DRIVE_CART && input.op!=BOARD_CART) msg(p,"B STEP OFF FIRST");
  if((keys&CART_OFF) || !rail(paw_floor(c->tie))) { leave_cart(p);return; }
  if(c->bell) c->bell--;
  if(c->whistle) c->whistle--;
  if(c->flash) c->flash--;
  if(c->charge) c->charge--;
  if(c->clock && ++c->clock>LINE_LIMIT) {
    msg(p,"TIME UP   A NEW RUN AT THE DEPOT");
    c->clock=c->mail=0;
  }
  if((keys&CART_TOOT) && c->whistle<7) c->whistle=CART_WHISTLE;
  if((keys&CART_LEFT) || input.dx<-.54f) c->turn=TURN_LEFT;
  if((keys&CART_RIGHT) || input.dx>.54f) c->turn=TURN_RIGHT;
  if(keys&CART_AHEAD) c->turn=TURN_AHEAD;
  if(keys&CART_FLIP) {
    reverse_cart(c);
    c->bell=CART_BELL;
    msg(p,"REVERSED   A GO");
    p->ttl=32;
  } else {
    if(keys&CART_BRAKE || input.dz<-.55f) c->cruise=0;
    else if(keys&CART_GO) {
      if(!c->cruise && !c->speed && c->phase==CART_CENTER && c->enter==c->exit) {
        int ways=rail_paths(c->tie,c->clock || at_depot(c->tie));
        if(ways) {
          int forward=ways & ~(1<<((c->enter+2)&3));
          int d=rail_choose(forward ? forward : ways,c->exit,c->turn);
          if(rail_fork(forward)) c->turn=TURN_AUTO;
          c->enter=c->exit=d;
        }
        if(at_depot(c->tie) && !c->clock && c->exit==0) {
          c->clock=1;
          c->whistle=CART_WHISTLE;
          msg(p,"THREE DROPS THEN HOME");
          p->ttl=28;
        }
      }
      c->cruise=1;
    }
    if(c->cruise) {
      int target=c->charge ? CART_TOP : (keys&CART_FAST || input.dz>.55f) ? 320 : 206;
      // Ease into a turn before reaching the edge. At max speed there
      // may be only two ticks of advance warning on the straight.
      if(c->enter!=c->exit) target=min(target,175);
      else if(target>175) {
        D tile=rail_neighbor(c->tie,c->exit);
        if(tile) {
          int ways=rail_outlets(tile,c->exit,c->clock!=0);
          if(!ways || paw_floor(tile)==BELL_STOP || rail_choose(ways,c->exit,c->turn)!=c->exit)
            target=min(target,175+(CART_STEP-c->phase)/6);
        }
      }
      c->speed+=max(-99,min(target-c->speed,c->charge ? 44 : 22));
    } else {
      // A tap sets the brake until rest. Neither a short press nor
      // a sparse guest update may strand the cart coasting forever.
      c->speed=max(0,c->speed-64);
    }
    if(c->speed) {
      roll_cart(p,c);
      c->spin=(c->spin+c->speed/16)%CART_SPIN;
    }
  }
  cart_view(p,c,input,keys);
}
