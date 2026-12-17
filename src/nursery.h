#pragma once
// Y selects the visible body. The host repeats the aim test before
// transferring a hatchling to a new swimmer.
enum { SHELL_HANDS=USE|ACT|DIG|(DIG<<TAP_SHIFT)|CONTACT_MASK|BUILD_MASK };
enum { SHELL_WAIT=16, LOST_SWIMMER=1, PATH_CLOSED, WAIT_AT_CELL };
static int turtle_view(Player *p,int id) {
  int c=cove_number(p->pos);
  if(!in_cove(c,p->pos,6) || s.far.sailing[id] || challenging(id) ||
     s.anglers[id].timer || running_course(id) || riding(id) || aloft(id)) return -1;
  V o=eyes(p),f=dir(p);
  int found=-1;
  float best=1e6f;
  for(int j=0;j<=YOUNG;j++) {
    V q;
    if(!turtle_at(c,j,1,&q)) continue;
    V d=add(q,mul(o,-1));
    if(!j) d.y+=.402f;
    float z=dot(d,f),sq=dot(d,d);
    if(z<.05f || sq>25 || (j && get(o)!=SEA && (reunited(c,j) || !open_column(c,q)))) continue;
    float r=j ? .43f+.055f*z : .83f+.035f*z;
    float miss=fmaxf(0,sq-z*z);
    if(miss>r*r) continue;
    float score=miss/(r*r)+.07f*z;
    if(score*.3f>=best) continue;
    float len=sqrtf(sq);
    V n=mul(d,1/len);
    if(trace(o,n,len,USE_RAY).k>=0 || clip_players(id,o,n,len)<len ||
       clip_dock(o,n,len,NULL)<len) continue;
    if(body_range(o,f,q,shell_body(j),5)>=0) score*=.3f;
    if(score<best) { found=j;best=score; }
  }
  return found;
}
static int turtle_focus(Player *p) { return turtle_view(p,p-s.p); }
static int wave_delay(void) { return BURST_WAIT-8*max(0,swimmer_count(&s)-1); }
static bool wave_ready(int id) {
  Player *p=s.p+id;
  return s.reef.home && swimmer_count(&s) && !p->fly && !down(id) &&
    !riding(id) && !s.far.sailing[id] && !aloft(id) && get(p->pos)==SEA;
}
static bool shell_request(int request) {
  return (request>=1 && request<=COVES*YOUNG) ||
         (request>SHELL_WAIT && request<=SHELL_WAIT+COVES*YOUNG);
}
static void turtle_call(Player *p,int request) {
  int id=p-s.p;
  Escort *e=s.reef.lead+id;
  if(!shell_request(request)) return;
  int key=request>SHELL_WAIT ? request-SHELL_WAIT : request;
  int c=family_of(key),j=child_no(key);
  if(!cove_exists(&s,c) || reunited(c,j) || down(id)) return;
  char line[44];
  if(request>SHELL_WAIT) {
    if(e->child!=key) return;
    // Finish the current stroke. Snapping to a cell centre halfway
    // through a dive is visible and can cross another swimmer.
    if(e->phase) { e->wait=WAIT_AT_CELL;return; }
    s.reef.site[c][j-1]=e->from;
    *e=(Escort){0};
    snprintf(line,sizeof line,"%s WILL WAIT HERE",kin(c,j));
    msg(p,line);milestone=true;
    return;
  }
  if(cove_number(p->pos)!=c || turtle_focus(p)!=j) {
    msg(p,"FACE THE HATCHLING AND PRESS Y");
    return;
  }
  if(e->child) { msg(p,"ALREADY LEADING A HATCHLING");return; }
  int owner=leading(key);
  if(owner>=0) {
    if(s.p[owner].active) { msg(p,"FOLLOWING A FRIEND"); return; }
    *e=s.reef.lead[owner];e->wait=0;
    s.reef.lead[owner]=(Escort){0};
  } else {
    if(!settle_cove(c)) { msg(p,"CLEAR A CHANNEL TO THE NEST");return; }
    int cell=s.reef.site[c][j-1];
    *e=(Escort){.from=cell,.to=cell,.child=key};
    s.reef.site[c][j-1]=0;
  }
  snprintf(line,sizeof line,"SWIM WITH %s TO %s",kin(c,j),kin(c,0));
  msg(p,line);milestone=true;
}
static void reward_family(int id) {
  Escort *e=s.reef.lead+id;
  int key=e->child,c=family_of(key),j=child_no(key);
  Player *p=s.p+id;
  s.reef.home|=1<<(key-1);
  *e=(Escort){0};
  int n=home_count(&s,c);
  p->score+=n==YOUNG ? 180 : 60;
  s.anglers[id].airUsed=0;
  // A complete den becomes a permanent source of air for any diver.
  char line[44];
  if(n==YOUNG) {
    int full=swimmer_count(&s);
    if(full==1) allmsg("EARNED SHELLBACK AND SEL+L1 WAVE DASH");
    else if(full==COVES) allmsg("ALL TWELVE HOME   A SEA OF STARS");
    else {
      snprintf(line,sizeof line,"%s FAMILY HOME   FASTER WAVE DASH",kin(c,0));
      allmsg(line);
    }
  } else {
    snprintf(line,sizeof line,"%s IS HOME   %d/3   AIR REFILLED",kin(c,j),n);
    msg(p,line);
  }
  milestone=true;
}
// Mark all water cell centres whose small shell box would overlap an
// actor. This includes a neighbour's next step and a second diver.
static void avoid_swimmer(U *open,int c,V q,Body b) {
  if(!in_cove(c,q,3)) return;
  float side=b.radius+terrapin.radius;
  int left=fl(q.x-side+.5f),right=fl(q.x+side-.5f);
  int near=fl(q.z-side+.5f),far=fl(q.z+side-.5f);
  int bottom=fl(q.y+b.low-terrapin.high+.5f),top=fl(q.y+b.high-terrapin.low-.5f);
  for(int y=bottom;y<=top;y++) for(int z=near;z<=far;z++) for(int x=left;x<=right;x++)
    open[pool_at(c,v(x,y,z))]=0;
}
static int swim_step(const Cove *m,Escort *e,V target,int berthKey) {
  int c=family_of(e->child);
  U first[POOL_CELLS+1];
  memcpy(first,m->open,sizeof first);
  for(int j=1;j<=YOUNG;j++) {
    int key=escort_id(c,j);
    if(e->child==key) continue;
    first[berth(m->mother,j)]=0;
    int other=leading(key);
    if(other>=0) {
      first[s.reef.lead[other].from]=0;
      first[s.reef.lead[other].to]=0;
    } else first[resting_site(m,c,j)]=0;
  }
  for(int i=0;i<N;i++) if(present_player(i))
    avoid_swimmer(first,c,s.p[i].pos,traveler(i));
  for(int i=0;i<M;i++) if(visible_mob(s.crit+i))
    avoid_swimmer(first,c,s.crit[i].pos,body(s.crit+i));
  if(berthKey && !first[berthKey]) return -1;
  // Breadth first with a 1-byte first move. Stop as soon as a reachable
  // cell is in the wake. No diagonal motion through a solid corner.
  int used=1;
  swimQueue[0]=e->from;
  first[e->from]=0;
  for(int i=0;i<used;i++) {
    int k=swimQueue[i];
    for(int side=0;side<6;side++) {
      int next=pool_step(k,side);
      if(first[next]!=1) continue;
      first[next]=i ? first[k] : side+2;
      bool goal=next==berthKey;
      if(!berthKey) {
        V d=add(pool_pos(c,next),mul(target,-1));
        goal=dot(d,d)<=2.65f;
      }
      if(goal) return first[next]-2;
      swimQueue[used++]=next;
    }
  }
  return -1;
}
static void lead_swim(int id) {
  Escort *e=s.reef.lead+id;
  int c=family_of(e->child),j=child_no(e->child);
  Player *p=s.p+id;
  if(e->phase) {
    if(++e->phase<=SHELL_STEPS) return;
    e->facing=1+stroke_side(e);
    e->from=e->to;e->phase=0;
    if(e->wait==WAIT_AT_CELL) { turtle_call(p,SHELL_WAIT+e->child);return; }
  }
  if(e->wait && (s.tick+id)%6!=0) return;
  e->wait=0;
  V here=pool_pos(c,e->from),leader=add(p->pos,v(0,.78f,0));
  if(!in_cove(c,p->pos,2) || dist(leader,here)>8 || riding(id) || aloft(id) || s.far.sailing[id]) {
    e->wait=LOST_SWIMMER;return;
  }
  const Cove *m=cove_map(c);
  V nest=pool_pos(c,m->mother);
  bool greeting=dist(nest,leader)<=4.7f && dist(nest,here)<=6.2f;
  int home=greeting ? berth(m->mother,j) : 0;
  if(home==e->from) { reward_family(id);return; }
  leader.y=limit(leader.y,pool_top(c)-POOL_HIGH+1.5f,pool_top(c)+.5f);
  if(!home && dist(leader,here)<=1.68f) return;
  int side=swim_step(m,e,leader,home);
  if(side<0) { e->wait=PATH_CLOSED;return; }
  e->to=pool_step(e->from,side);e->phase=1;
}
static void reef_tick(void) {
  for(int i=0;i<N;i++) {
    if(s.reef.rest[i]) s.reef.rest[i]--;
    if(s.reef.glide[i]) s.reef.glide[i]--;
    if(s.reef.lead[i].child && present_player(i)) lead_swim(i);
  }
}
static bool shelter_air(Player *p) {
  V o=eyes(p);
  int c=cove_number(o);
  if(home_count(&s,c)<YOUNG || !in_cove(c,o,1)) return false;
  V d=add(pool_pos(c,s.reef.den[c]),mul(o,-1));
  float len=sqrtf(dot(d,d));
  return len<3.5f && (len<.05f || trace(o,mul(d,1/len),len,USE_RAY).k<0);
}
