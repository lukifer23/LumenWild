#pragma once
// Flood real water, not a height map. A roof, doorway or wall over one
// layer can leave a perfectly good channel on the layer below.
enum {
  POOL_U=31,POOL_D=20,POOL_HIGH=8,POOL_LAYER=POOL_U*POOL_D,
  POOL_CELLS=POOL_LAYER*POOL_HIGH,POOL_LEFT=49,POOL_BACK=80,
  BURST_TICKS=10,BURST_WAIT=76
};
_Static_assert(POOL_CELLS<65535 && COVES*YOUNG<=16,"cove cell and family masks");
typedef struct {
  D edit,seed;
  int stride;
  U open[POOL_CELLS+1];
  uint16_t anchor,mother,young[YOUNG],distance[POOL_CELLS+1];
} Cove;
static const Body terrapin={.30f,-.19f,.19f},motherBody={.78f,-.12f,.84f};
static const char *const kinNames[][4]={
  {"NORI","PIPPA","KELP","BUBBLE"},
  {"SAFFRON","FLAX","HONEY","FIG"},
  {"LILY","RUSH","MOSSY","TEA"},
  {"AURORA","RIME","FLAKE","MINT"},
  {"IVORY","BEAN","FERNIE","PLUM"},
  {"EMBER","COAL","FLICK","SPARK"},
  {"PEONY","PETAL","BERRY","BLUSH"}
};
static const D shellColors[]={0x44c8ac,0xffad50,0x9bc951,0x86ddff,0x40e895,0xf96b5b,0xff78ac};
_Static_assert(LEN(kinNames)==THEMES+1 && LEN(shellColors)==LEN(kinNames),"local turtle families");
static bool cove_exists(const State *t,int c) {
  return (unsigned)c<COVES && (c ? t->far.layout!=0 : t->lagoon!=0);
}
static int kin_style(int c) { return c ? 1+coast_kind(s.far.layout,c-1) : 0; }
static const char *kin(int c,int member) { return kinNames[kin_style(c)][member]; }
static int family_mask(const State *t,int c) { return (t->reef.home>>(c*YOUNG))&7; }
static int home_count(const State *t,int c) { return __builtin_popcount(family_mask(t,c)); }
static int swimmer_count(const State *t) {
  int count=0;
  for(int c=0;c<COVES;c++) count+=home_count(t,c)==YOUNG;
  return count;
}
static int cove_number(V p) { return shore_id(fl(p.x),fl(p.z))+1; }
static int pool_top(int c) { return c ? SEA_LINE-1 : 17; }
static int pool_start(int c) { return c ? 0 : POOL_BACK; }
// Keys use one-based cells so an unmarked slot is all zeroes.
// A lamp turning on elsewhere on the island must not schedule a full
// flood of the lagoon. Include the two air cells used for dive access.
static int cove_area(int x,int y,int z) {
  if(y>19 || y<SEA_LINE-POOL_HIGH) return -1;
  int c=shore_id(x,z)+1;
  int u=c ? shore_u(c-1,x,z) : x,d=c ? shore_d(c-1,x,z) : z;
  if((unsigned)(u-POOL_LEFT)<POOL_U && (unsigned)(d-pool_start(c))<POOL_D &&
     y>pool_top(c)-POOL_HIGH && y<=pool_top(c)+2) return c;
  return -1;
}
static void cove_edit(int x,int y,int z) {
  int c=cove_area(x,y,z);
  if(c>=0) coveRevision[c]++;
}
static int pool_key(int c,int u,int y,int d) {
  int a=u-POOL_LEFT,b=d-pool_start(c),h=pool_top(c)-y;
  if((unsigned)a>=POOL_U || (unsigned)b>=POOL_D || (unsigned)h>=POOL_HIGH) return 0;
  return 1+a+b*POOL_U+h*POOL_LAYER;
}
static int pool_u(int k) { return POOL_LEFT+(k-1)%POOL_U; }
static int pool_d(int c,int k) { return pool_start(c)+(k-1)/POOL_U%POOL_D; }
static int pool_y(int c,int k) { return pool_top(c)-(k-1)/POOL_LAYER; }
static int pool_x(int c,int u,int d) { return c ? shore_x(c-1,u,d) : u; }
static int pool_z(int c,int u,int d) { return c ? shore_z(c-1,u,d) : d; }
static V pool_pos(int c,int k) {
  int u=pool_u(k),d=pool_d(c,k);
  return v(pool_x(c,u,d)+.5f,pool_y(c,k)+.5f,pool_z(c,u,d)+.5f);
}
static int pool_at(int c,V v) {
  int x=fl(v.x),z=fl(v.z);
  if(shore_id(x,z)+1!=c) return 0;
  int u=c ? shore_u(c-1,x,z) : x,d=c ? shore_d(c-1,x,z) : z;
  return pool_key(c,u,fl(v.y),d);
}
// Removing a wall in an open cove should restore its water passage.
// Only the freshly mined cell can fill, never an existing room, never
// uphill from below and never through a diagonal contact.
static int mined_space(int k) {
  int x=k%W,z=k/W%W,y=k/(W*W),c=shore_id(x,z)+1;
  if(y>pool_top(c) || !cove_exists(&s,c) || !pool_at(c,v(x,y,z))) return AIR;
  return at(x,y+1,z)==SEA || at(x+1,y,z)==SEA || at(x-1,y,z)==SEA ||
         at(x,y,z+1)==SEA || at(x,y,z-1)==SEA ? SEA : AIR;
}
static int pool_step(int key,int side) {
  int i=key-1;
  switch(side) {
  case 0:return i%POOL_U ? key-1 : 0;
  case 1:return i%POOL_U<POOL_U-1 ? key+1 : 0;
  case 2:return i/POOL_U%POOL_D ? key-POOL_U : 0;
  case 3:return i/POOL_U%POOL_D<POOL_D-1 ? key+POOL_U : 0;
  case 4:return i>=POOL_LAYER ? key-POOL_LAYER : 0;
  default:return i<POOL_CELLS-POOL_LAYER ? key+POOL_LAYER : 0;
  }
}
// The turn starts at the last completed direction. Both endpoints
// already travel in the save and wire state, including mid-stroke.
static int stroke_side(const Escort *e) {
  int d=e->to-e->from;
  if(d==1 || d==-1) return d>0;
  if(d==POOL_U || d==-POOL_U) return 2+(d>0);
  if(d==POOL_LAYER || d==-POOL_LAYER) return 4+(d>0);
  return -1;
}
static bool in_cove(int c,V q,float margin) {
  int x=fl(q.x),z=fl(q.z);
  if(!cove_exists(&s,c) || cove_number(q)!=c) return false;
  int u=c ? shore_u(c-1,x,z) : x,d=c ? shore_d(c-1,x,z) : z;
  int h=pool_top(c);
  return abs(u-64)<=15+margin && d>=pool_start(c)-margin && d<pool_start(c)+POOL_D+margin &&
         q.y>=h-POOL_HIGH-margin && q.y<h+1+margin;
}
static bool pool_surface(int c,int u,int d) {
  int y=pool_top(c);
  for(int i=u-1;i<=u+1;i++) for(int j=d-1;j<=d+1;j++) {
    int x=pool_x(c,i,j),z=pool_z(c,i,j);
    if(at(x,y,z)!=SEA || at(x,y-1,z)!=SEA || at(x,y+1,z)!=AIR) return false;
  }
  return true;
}
static int safe_nest(int c) {
  // Leave both the finish approach and all four launch lanes open.
  // The second jetty runs alongside the eastbound leg of the race.
  int d=c==2 ? 7 : c ? 6 : 85,center=c==1 ? 58 : 67;
  for(int r=0;r<=5;r++) for(int z=d-r;z<=d+r;z++) for(int u=center-r;u<=center+r;u++) {
    if(max(abs(z-d),abs(u-center))!=r || z<=pool_start(c) || z>=pool_start(c)+POOL_D-1) continue;
    if((c==1 && u>59) || (c==2 && z<7)) continue;
    if(pool_surface(c,u,z)) return pool_key(c,u,pool_top(c),z);
  }
  return 0;
}
// Choose three distinct dive sites. Use only the connected component of
// the mother's surface pool. A free vertical column gives a direct escape
// for breath even on an Expedition without fins.
static uint16_t swimQueue[POOL_CELLS];
static int dive_site(int c,const Cove *m,int j) {
  D h=hash(s.seed+11*c+j*8051u);
  int u=(c ? (int[]){53,75,64} : (int[]){57,73,64})[j]+(int)(h%5)-2;
  int d=(c ? (int[]){7,10,2} : (int[]){88,89,95})[j]+(int)((h>>8)%5)-2;
  int low=(c ? (int[]){1,3,5} : (int[]){1,3,4})[j];
  int best=10000,chosen=0;
  for(int z=pool_start(c)+1;z<pool_start(c)+POOL_D-1;z++) {
    for(int x=POOL_LEFT+1;x<POOL_LEFT+POOL_U-1;x++) {
      int delta=abs(x-u)+abs(z-d);
      if(5*delta>=best) continue;
      int top=pool_top(c),a=pool_x(c,x,z),b=pool_z(c,x,z);
      if(at(a,top+1,b)!=AIR || at(a,top+2,b)!=AIR) continue;
      for(int h=0;h<POOL_HIGH;h++) {
        int cell=pool_key(c,x,top-h,z);
        if(!m->distance[cell]) break;
        if(!h || m->distance[cell]<6) continue;
        bool apart=true;
        for(int i=0;i<j;i++) if(m->young[i] &&
            abs(x-pool_u(m->young[i]))+abs(z-pool_d(c,m->young[i]))<4) apart=false;
        if(!apart) continue;
        int cost=5*delta+4*abs(h-low);
        if(cost<best) {best=cost;chosen=cell;}
      }
    }
  }
  return chosen;
}
static const Cove *cove_map(int c) {
  static Cove bays[COVES];
  static const Cove empty;
  if(!cove_exists(&s,c)) return &empty;
  Cove *m=bays+c;
  if(m->stride==W && m->edit==coveRevision[c] && m->seed==s.seed && m->anchor==s.reef.den[c]) return m;
  memset(m,0,sizeof *m);
  m->stride=W;m->edit=coveRevision[c];m->seed=s.seed;
  m->anchor=s.reef.den[c];
  m->mother=m->anchor ? m->anchor : safe_nest(c);
  if(!m->mother) return m;
  U *wet=m->open;
  for(int d=0;d<POOL_D;d++) for(int u=0;u<POOL_U;u++) {
    int z=pool_z(c,u+POOL_LEFT,d+pool_start(c)),x=pool_x(c,u+POOL_LEFT,d+pool_start(c));
    int top=idx(x,pool_top(c),z);
    for(int h=0;h<POOL_HIGH;h++)
      wet[1+u+d*POOL_U+h*POOL_LAYER]=(world[top-h*W*W]==SEA);
  }
  int used=1;
  swimQueue[0]=m->mother;
  m->distance[m->mother]=1;
  for(int i=0;!m->anchor && i<used;i++) {
    int k=swimQueue[i];
    for(int dir=0;dir<6;dir++) {
      int next=pool_step(k,dir);
      if(!wet[next] || m->distance[next]) continue;
      m->distance[next]=m->distance[k]+1;
      swimQueue[used++]=next;
    }
  }
  for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++) wet[m->mother+i*POOL_U+j]=0;
  if(!m->anchor) for(int j=0;j<YOUNG;j++) m->young[j]=dive_site(c,m,j);
  return m;
}
static int escort_id(int c,int member) { return c*YOUNG+member; }
static int leading(int key) {
  for(int i=0;i<N;i++) if(s.reef.lead[i].child==key) return i;
  return -1;
}
static int family_of(int key) { return (key-1)/YOUNG; }
static int child_no(int key) { return 1+(key-1)%YOUNG; }
static bool reunited(int c,int member) {
  return (family_mask(&s,c)>>(member-1))&1;
}
static bool under_mother(int c,int den,int k) {
  return k<=POOL_LAYER && abs(pool_u(k)-pool_u(den))<=1 && abs(pool_d(c,k)-pool_d(c,den))<=1;
}
static int berth(int den,int member) {
  return den+POOL_LAYER+(int[]){-1,1,POOL_U}[member-1];
}
static int resting_site(const Cove *m,int c,int member) {
  if(!member) return m->mother;
  if(!reunited(c,member)) return m->anchor ? s.reef.site[c][member-1] : m->young[member-1];
  return m->mother ? berth(m->mother,member) : 0;
}
static V swimming_at(const Escort *e,float fraction) {
  int c=family_of(e->child);
  V q=pool_pos(c,e->from);
  if(e->to==e->from) return q;
  float t=limit((e->phase+fraction-1)/SHELL_STEPS,0,1);
  V end=pool_pos(c,e->to);
  return add(q,mul(add(end,mul(q,-1)),t));
}
// Above the water the same clear column drives both the surface ripple
// and the Y prompt. Never offer a call on a body hidden under a roof.
static bool open_column(int c,V q) {
  int x=fl(q.x),z=fl(q.z),top=pool_top(c);
  for(int y=fl(q.y);y<=top;y++) if(at(x,y,z)!=SEA) return false;
  return at(x,top+1,z)==AIR;
}
static bool turtle_at(int c,int member,float fraction,V *out) {
  int seat=member ? leading(escort_id(c,member)) : -1;
  if(seat>=0) {
    *out=swimming_at(s.reef.lead+seat,fraction);
    return get(*out)==SEA;
  }
  int k=resting_site(cove_map(c),c,member);
  if(!k) return false;
  *out=pool_pos(c,k);return true;
}

// Before the first call a cove can adapt to an older island full of
// houses. From then on each child keeps its own position until it moves.
static bool settle_cove(int c) {
  const Cove *m=cove_map(c);
  if(!m->mother) return false;
  if(m->anchor) return true;
  for(int j=0;j<YOUNG;j++) if(!m->young[j]) return false;
  memcpy(s.reef.site[c],m->young,sizeof m->young);
  s.reef.den[c]=m->mother;
  s.reef.visited|=1<<c;
  return true;
}
// A build above a hatchling, or a new wall elsewhere in the same
// connected pool, can change the generated sites. Preserve the original
// cells before the first water or headroom edit, even before a Y call.
// Loading a legacy island or opening the log never changes its format.
static void keep_cove(int k,int old,int block) {
  int y=k/(W*W),c=cove_area(k%W,y,k/W%W);
  if(c<0 || s.reef.den[c] || !cove_exists(&s,c)) return;
  int habitat=y<=pool_top(c) ? SEA : AIR;
  if((old==habitat)!=(block==habitat)) settle_cove(c);
}
static Body shell_body(int member) { return member ? terrapin : motherBody; }
static bool shell_contact(V q,Body b,const V *from) {
  if(q.y+b.low>=19 || q.y+b.high<=7) return false;
  int c=cove_number(q);
  if(!in_cove(c,q,2)) return false;
  for(int j=0;j<=YOUNG;j++) {
    V a;
    if(!turtle_at(c,j,1,&a)) continue;
    Body shape=shell_body(j);
    int seat=j ? leading(escort_id(c,j)) : -1;
    if(seat>=0 && s.reef.lead[seat].phase) {
      V next=pool_pos(c,s.reef.lead[seat].to);
      if(from ? approaching_body(*from,q,next,shape) : overlaps(q,b,next,shape)) return true;
    }
    if(from ? approaching_body(*from,q,a,shape) : overlaps(q,b,a,shape)) return true;
  }
  return false;
}
static const char *shell_site(int x,int y,int z,int xx,int yy,int zz) {
  if(y>18 || yy<SEA_LINE-POOL_HIGH) return NULL;
  for(int c=0;c<COVES;c++) {
    int u=POOL_LEFT,d=pool_start(c);
    if(!cove_exists(&s,c) || y>pool_top(c)+1 || yy<=pool_top(c)-POOL_HIGH ||
       x>pool_x(c,u+POOL_U-1,d+POOL_D-1) || z>pool_z(c,u+POOL_U-1,d+POOL_D-1) ||
       xx<pool_x(c,u,d) || zz<pool_z(c,u,d)) continue;
    const Cove *m=cove_map(c);
    if(m->mother && in_volume(pool_pos(c,m->mother),(Body){1.5f,-1.5f,1.5f},x,y,z,xx,yy,zz))
      return "KEEP THE NEST CLEAR";
    for(int j=1;j<=YOUNG;j++) {
      int seat=leading(escort_id(c,j));
      if(seat>=0) {
        const Escort *e=s.reef.lead+seat;
        if(in_volume(pool_pos(c,e->from),terrapin,x,y,z,xx,yy,zz) ||
           in_volume(pool_pos(c,e->to),terrapin,x,y,z,xx,yy,zz)) return "TURTLE IN THE WAY";
      } else {
        V a;
        if(turtle_at(c,j,1,&a) && in_volume(a,terrapin,x,y,z,xx,yy,zz)) return "TURTLE IN THE WAY";
      }
    }
  }
  return NULL;
}
