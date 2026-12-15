#pragma once
// The line passes below the northern part of home, between the two
// courts. Build one vertical column at a time. Untouched cells stay 255.
static int bar_distance(int value,int lo,int hi) { return max(0,max(lo-value,value-hi)); }
static void line_chamber(U cells[H],int area,int x,int z,D seed) {
  int dx=abs(x),dz=abs(z),radius=dx*dx+dz*dz;
  int casing=area==POOLS ? JADE : area==BELFRY ? ICE : BRICK;
  int accent=area==POOLS ? LEAF : area==BELFRY ? SNOW : CHAR;
  D a=noise(x,z,seed+1341);
  int roof=10-radius/9;
  for (int y=LINE_Y;y<roof;y++) cells[y]=AIR;
  cells[roof]=(a%17==0 ? GLASS : radius>=21 ? casing : CHAR);
  cells[3]=dx<=1 ? (dz%2 ? BOARD : LOG) : casing;
  if(radius>=24 && dx>=3) {
    for(int y=4;y<=roof;y++) cells[y]=a%7==0 && y==6 ? LAMP : casing;
  } else if(dx>=2) {
    if(area==POOLS) {
      cells[2]=JADE;
      cells[3]=SEA;
      if(dx==3 && dz==2) {
        cells[3]=ROCK;
        for(int i=0;i<4;i++) cells[4+i]=i==3 ? LEAF : LOG;
      } else if(dx<5 && (dx==3 || dz==2)) cells[7]=a%3 ? LEAF : LAMP;
      if(dx==4 && !dz) for(int y=4;y<roof;y++) cells[y]=SEA;
      else if(a%7==0) cells[3]=LEAF;
    } else if(area==BELFRY) {
      int height=dx>=3 ? 1+(int)(a%4) : 0;
      for(int y=0;y<height;y++) cells[4+y]=y==height-1 ? SNOW : ICE;
      if(dx==3 && dz==1) { cells[6]=LAMP; cells[7]=GLASS; }
      if(!height && !dz) cells[5]=GLASS;
    } else {
      // Fire boxes and chimney pots under the arch.
      cells[3]=CHAR;
      if(dx==3 || dx==4) {
        cells[4]=BRICK; cells[5]=dz%3 ? LAMP : CHAR;
        cells[6]=BRICK;
        if(dz==0) for(int y=7;y<roof;y++) cells[y]=CHAR;
      }
    }
  }
  if (!dz && dx<=2) {
    if(dx==2) {
      cells[3]=casing;
      cells[4]=cells[6]=accent;
      cells[5]=LAMP;
    }
    // The chase camera passes 2.55 blocks above the ties. Allow one
    // more block for the swinging bells, gearing and flower heads.
    if(dx==2) cells[LINE_BEAM-1]=casing;
    cells[LINE_BEAM]=dx==1 ? LAMP : casing;
  }
}
static bool line_column(RailMap m,int x,int z,D seed,U cells[H]) {
  memset(cells,255,H);
  // Enter at the open part of the fork wall, two cells east of
  // Glowdeep's guaranteed sunstone. Stay clear of both moth chambers.
  int dx=abs(x-LINE_X);
  if(z>=38) {
    // Flare the foot of the staircase. The eye swings nearly three
    // blocks behind the cart as it turns around after a delivery.
    int width=z==38 ? 3 : z==39 ? 2 : 1;
    if (dx>width || z>41) return false;
    int h=LINE_Y+z-38;
    cells[h-1]=dx ? BLOCK : TILES;
    for(int y=h;y<h+4;y++) cells[y]=AIR;
    if(dx==width && (z==41 || z==38)) {
      cells[h]=BRICK; cells[h+1]=LAMP;
    }
    cells[h+4]=dx ? CHAR : BOARD;
    return true;
  }
  // The natural caves sometimes cut right through an outside wall.
  // Set each board into a real three-block pier, down to the rock
  // beneath the deepest cave. Leave the chase camera's swing clear.
  int across=min(abs(x-m.west),abs(x-m.east));
  int cross=min(abs(z-m.north),abs(z-m.fork));
  if(((x==m.west-4 || x==m.east+4) && cross<=1) ||
     ((z==m.north-4 || z==m.fork+4) && across<=1)) {
    bool post=min(across,cross)==1;
    cells[2]=cells[3]=BLOCK;
    cells[4]=cells[6]=post ? BRICK : CHAR;
    cells[5]=post ? TILES : LAMP;
    return true;
  }
  int xx=bar_distance(x,m.west,m.east);
  int eastWest=max(xx,min(abs(z-m.north),abs(z-m.fork)));
  int northSouth=min(max(dx,bar_distance(z,m.north,LINE_Z)),
                     max(min(abs(x-m.west),abs(x-m.east)),bar_distance(z,m.north,m.fork)));
  int d=min(eastWest,northSouth);
  int room=-1;
  for(int i=0;i<LINE_GATES;i++) {
    int vx=x-line_x(m,i),vz=z-m.gate[i];
    if (vx*vx+vz*vz<=27) room=i;
  }
  bool station=z>=33 && dx<=4;
  if(d>3 && room<0 && !station) return false;
  D a=noise(x,z,seed+53);
  int offset=eastWest<northSouth ? x : z;
  if(room>=0) line_chamber(cells,room,x-line_x(m,room),z-m.gate[room],seed);
  else if (station) {
    cells[3]=dx<=1 ? TILES : BOARD;
    for(int i=4;i<=8;i++) cells[i]=AIR;
    if(dx==4) {
      cells[4]=LOG;cells[5]=z%2 ? LAMP : BRICK;
      cells[6]=LOG;cells[7]=LOG;
    }
    cells[8]=dx ? BOARD : z%2 ? LAMP : BLOCK;
    if(z==35 && dx<=3) cells[7]=dx==1 ? GLASS : dx==3 ? LAMP : BRICK;
  } else {
    // A crosscut meets the side of a long gallery. Only run
    // posts across its width. Otherwise six adjacent lamps obscure
    // the exit of a bend, all reading as one flat wall.
    bool along=eastWest<northSouth ? !xx : (x>=m.west-2 && x<=m.east+2 &&
        z>=m.north && (z<=m.fork || dx<=2));
    bool sight=eastWest<=3 && northSouth<=3;
    bool post=along && max(eastWest,northSouth)>4 && (offset+2)%6==0;
    int stone=z<m.north+2 || (dx<=2 && z<m.fork-2) ? BLOCK : x<LINE_X-4 ? JADE :
              x>LINE_X+4 && a%3 ? BRICK : CHAR;
    cells[3]=d==1 ? (post ? BLOCK : BOARD) : stone;
    // One extra block of clearance outside a turn lets the chase
    // camera pivot around the cart without grazing the back wall.
    for(int y=4;y<=8;y++)
      cells[y]=d==3 && !sight ? (a%5==0 && y==5 ? ROCK : a%4==0 ? CHAR : stone) : AIR;
    cells[8]=CHAR;
    if(d==2 && post) {
      cells[4]=LOG;cells[5]=LAMP;cells[6]=LOG;
    }
    if(d<3 && post) cells[7]=BOARD;
    if (d==2 && !post && !sight && a%5==0) cells[4]=ROCK;
    if ((d==0 && (offset+2)%6==3) || (!eastWest && !northSouth)) cells[7]=LAMP;
  }
  if (line_point(m,x,z)) cells[3]=line_rail(m,x,z);
  return true;
}
// A natural tunnel can already contain roaming wildlife. On the new
// copy only, find open ground above the roof. Grazers need a way off
// the landing, not a treetop, fenced ledge or someone else's track.
static bool open_pasture(const U *data,int k,int w) {
  int floor=data[k-w*w];
  return (floor==GRASS || floor==SNOW || floor==SAND || floor==ROSE || floor==DIRT) &&
         data[k]==AIR && data[k+w*w]==AIR;
}
static bool wildlife_perch(State *t,const U *data,int id) {
  Mob *g=t->crit+id;
  int w=side_of(t),x=fl(g->pos.x),z=fl(g->pos.z);
  bool grazing=g->kind==1;
  Body b=grazing ? (Body){.4f,0,1.12f} : (Body){.32f,0,1.16f};
  for(int d=0;d<=24;d++) for(int u=x-d;u<=x+d;u++) for(int v0=z-d;v0<=z+d;v0++) {
    if (max(abs(u-x),abs(v0-z))!=d || u<0 || u>=w || v0<0 || v0>=w) continue;
    int y=H,k=u+v0*w;
    while(y>0 && data[k+(y-1)*w*w]==AIR) y--;
    if(y<1 || y>H-2 || !solid(data[k+(y-1)*w*w])) continue;
    if(grazing) {
      k+=y*w*w;
      if(!u || !v0 || u>=w-1 || v0>=w-1 || !open_pasture(data,k,w)) continue;
      int exits=0;
      for(int i=0;i<4;i++) exits+=open_pasture(data,k+railX[i]+w*railZ[i],w);
      if(exits<2) continue;
    }
    V q=v(u+.5f,y,v0+.5f);
    bool free=true;
    for(int j=0;j<N;j++) if(overlaps(q,b,t->p[j].pos,boardBody) ||
        (t->p[j].homeX==u && t->p[j].homeZ==v0)) free=false;
    for(int j=0;j<M;j++) if(j!=id && overlaps(q,b,t->crit[j].pos,(Body){.46f,0,1.85f})) free=false;
    if(free) { g->pos=q;return true; }
  }
  return false;
}
// Only modified columns in the independent destination are ever
// written here. A veto discards that scratch image before publication.
static bool lay_line(State *t,U *data,const U *natural) {
  RailMap m=line_map(t->seed);
  int w=side_of(t);
  U cells[H];
  bool dormant=t->won || t->mode==1 || t->mode==2 ||
               sun_at(t->tick/(t->far.rules&LONG_DAYS ? 2 : 1))>=.36f;
  bool move[M]={0};
  for(int z=m.north-4;z<=41;z++) for(int x=m.west-5;x<=m.east+5;x++) {
    if(!line_column(m,x,z,t->seed,cells)) continue;
    for(int y=2;y<=11;y++) if(cells[y]!=255) {
      int k=x+z*w+y*w*w;
      if(natural && data[k]!=natural[x+z*HOME_SIDE+y*HOME_SIDE*HOME_SIDE]) return false;
      if(data[k]==cells[y]) continue;
      if(natural) {
        // Also protect the support of an occupant standing just over
        // a block which excavation would turn into an open shaft.
        bool removes_floor=solid(data[k]) && !solid(cells[y]);
        for (int i=0;i<N;i++) {
          const Player *p=t->p+i;
          Body b=t->far.sailing[i] ? boardBody : t->railway.cart[i].tie ? cartBody : person;
          if(removes_floor) b.low-=.08f;
          if (in_cell(p->pos,b,x,y,z) ||
              (p->homeX==x && p->homeZ==z && y>=p->homeY-1 && y<=p->homeY+1)) return false;
        }
        for(int j=0;j<M;j++) {
          const Mob *g=t->crit+j;
          if (!in_cell(g->pos,(Body){.46f,removes_floor ? -.08f : 0,1.85f},x,y,z)) continue;
          bool wild=j<HERD && g->kind==1 && g->hp>0 && g->hp<=3 && !t->herd[j].order;
          bool sleeping=dormant && g->kind==2 && !(j==GUARDIAN && t->hunt.area);
          if (!wild && !sleeping) return false;
          if (removes_floor || solid(cells[y]) || cells[y]==SEA) move[j]=true;
        }
      }
      data[k]=cells[y];
    }
  }
  for(int i=0;i<M;i++) if(move[i] && !wildlife_perch(t,data,i)) return false;
  t->railway.kind=LANTERN_LINE;
  return true;
}
static void new_line(void) {
  lay_line(&s,world,NULL);
}
static const char *restore_line(State *t,U *data) {
  if(has_line(t)) return "LINE ALREADY OPEN";
  if(t->crit[WEST_MOTH].kind!=MOTH) return "START ON A GLOWDEEP ISLAND";
  U *natural=calloc(HOME_SIDE*HOME_SIDE,H);
  if(!natural) return "NOT ENOUGH MEMORY";
  D rng=t->seed;
  geology(natural,NULL,t->seed,terrain_style(t),&rng);
  bool ok=lay_line(t,data,natural);
  free(natural);
  return ok ? NULL : "MINE EDITED OR BUSY   Y COPY WITHOUT LINE";
}
