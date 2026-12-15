#pragma once
// This page reads the same sources, arrows and beam lengths as the
// renderer. Hints stay on this machine. Nothing here advances the puzzle.
static bool vaultPage,vaultHint;
static int vaultRoom;
static bool below_roost(Player *p) {
  return p->pos.y<9 && in_halls(fl(p->pos.x),fl(p->pos.y),fl(p->pos.z));
}
static int nearest_hall(Player *p) {
  return below_roost(p) ? hall_room(fl(p->pos.x),fl(p->pos.z)) : -1;
}
static int next_vault(int start) {
  for(int i=0;i<HALLS;i++) {
    int j=(start+i)%HALLS;
    if(!room_taken(&s,j)) return j;
  }
  return -1;
}
static void vault_page(void) {
  mineMap=vaultPage=true;
  selectedPlace=CAVES;
  vaultHint=false;
  int current=nearest_hall(self());
  vaultRoom=current>=0 ? current : vault_route(tracking) ? tracking-VAULT_ROUTE : max(0,next_vault(0));
}
static void vault_button(int b) {
  if(b==1 || b==4) { openpage(returnto); return; }
  if(b==9 || b==10 || (b>=11 && b<=14)) {
    int delta=b==9 || b==11 || b==13 ? -1 : 1;
    vaultRoom=(vaultRoom+HALLS+delta)%HALLS;
    vaultHint=false;
  } else if(b==3 && room_taken(&s,vaultRoom)) {
    vaultReturn=vaultRoom;
    openpage(PLANS);
    cur=vaultRoom==1 ? SUN_ARCH : BEAM_LAMP;
  } else if(b==3 && !room_clear(&s,vaultRoom)) {
    vaultHint=!vaultHint;
  } else if(b==2 || b==0) {
    int route=VAULT_ROUTE+vaultRoom;
    if(b==2) {
      if(!vault_route(tracking) && tracking!=TRACK_PLACE+CAVES) return;
      tracking=0;
    } else tracking=room_taken(&s,vaultRoom) ? TRACK_PLACE+CAVES : route;
    openpage(PLAY);
    freeze=1;
  }
}
enum { VGRID=11 };
static int vx_grid(int x) { return 18+VGRID*(x-35); }
static int vz_grid(int z) { return 43+VGRID*(z-room_z(vaultRoom)+6); }
static void vault_arrow(int x,int y,int d,D ink) {
  int u=glowX[d],v=glowZ[d];
  for(int t=-2;t<=3;t++) box(x+t*u,y+t*v,1,1,ink);
  for(int r=1;r<=2;r++) for(int s=-1;s<=1;s+=2)
    box(x+u*(3-r)+s*v*r,y+v*(3-r)-s*u*r,1,1,ink);
}
static void vault_beam(Crystal c) {
  int k=crystal_cell(c,W),n=light_slot(k);
  if(n>=lightGrid.count || lightGrid.cells[n]!=k || !lightGrid.lit[n]) return;
  int d=optic_face(world[k]),dx=glowX[d],dz=glowZ[d];
  int x=vx_grid(c.x),y=vz_grid(c.z),length=(lightGrid.distance[n]*VGRID+1)/2;
  bool amber=projector(world[k]);
  for(int r=0;r<=length;r++) {
    int u=x+dx*r,h=y+dz*r;
    if(u<12 || u>155 || h<37 || h>181) break;
    box(u-1,h-1,3,3,amber ? 0xa65425 : 0x247984);
  }
  for(int r=0;r<=length;r++) {
    int u=x+dx*r,h=y+dz*r;
    if(u<12 || u>155 || h<37 || h>181) break;
    box(u,h,1,1,r%VGRID<2 ? WHITE : amber ? GOLD : TEAL);
  }
}
static void vault_icon(int x,int y,int part,bool on,bool pair,bool point) {
  D rim=projector(part) ? GOLD : receiver(part) ? on ? TEAL : PINK : pair ? GOLD : 0x7cdaff;
  box(x-5,y-5,11,11,point ? WHITE : INK);
  box(x-4,y-4,9,9,rim);
  if(receiver(part)) {
    box(x-3,y-3,7,7,INK);
    for(int j=-2;j<=2;j++) box(x-2+abs(j),y+j,5-2*abs(j),1,on ? WHITE : PINK);
    if(!on) box(x,y,1,1,INK);
  } else {
    box(x-3,y-3,7,7,on ? projector(part) ? 0xffffaf : TEAL : INK);
    vault_arrow(x,y,optic_face(part),on ? INK : WHITE);
    if(pair) {
      box(x-4,y-5,3,2,GOLD);box(x+2,y-5,3,2,GOLD);
    }
  }
  if(point) for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2)
    box(x+a*6-1,y+b*6-1,3,3,WHITE);
}
static void vault_chart(void) {
  int j=vaultRoom,z0=room_z(j);
  bool open=room_clear(&s,j),taken=room_taken(&s,j);
  VaultMap m=vault_map(s.seed,j);
  int next=next_crystal(m);
  bool hint=vaultHint && next<m.count;
  D ink=lit(tint[vaultWall[j]],168);
  trace_lights();
  box(0,0,SW,SH,0x091423);
  text(11,10,GOLD,2,"PRISM VAULTS");
  text(202,14,TEAL,1,"CACHES   %d / 3",claimed_rooms(&s));
  box(10,29,300,1,0x365476);
  panel(10,35,150,150);
  // Plan view at the level of the beam. The gate and cache are one
  // floor lower. The turquoise opening at the right leads to the gallery.
  for(int z=z0-6;z<=z0+6;z++) for(int x=35;x<=47;x++) {
    int a=at(x,HALL_Y,z),floor=at(x,HALL_Y-1,z);
    int u=vx_grid(x),v=vz_grid(z);
    D c=solid(a) ? ink : floor==SEA ? 0x195877 : floor==TILES ? 0x2a4460 : 0x192e46;
    if(x==47 && !solid(a)) c=0x157574;
    box(u-5,v-5,11,11,c);
    if(!solid(a)) box(u-5,v-5,1,1,0x496486);
    if(door(a)) {
      box(u-5,v-5,11,11,open ? TEAL : 0x8b4b45);
      if(open) box(u-5,v-3,11,7,0x2a4460);
    }
  }
  int x=vx_grid(36),z=vz_grid(z0);
  box(x-4,z-4,9,9,taken ? DIM : GOLD);
  box(x-3,z-2,7,6,INK);
  box(x-1,z-2,3,3,taken ? INK : TEAL);
  for(int i=0;i<m.lanes;i++) vault_beam(m.lamp[i]);
  for(int i=0;i<m.count;i++) vault_beam(m.mirror[i]);
  int lit=0;
  for(int i=0;i<m.lanes;i++) {
    Crystal c=m.lamp[i],b=m.goal[i];
    vault_icon(vx_grid(c.x),vz_grid(c.z),world[crystal_cell(c,W)],true,false,false);
    bool on=lit_part(crystal_cell(b,W));
    lit+=on;
    vault_icon(vx_grid(b.x),vz_grid(b.z),SENSOR,on,false,false);
  }
  for(int i=0;i<m.count;i++) {
    Crystal c=m.mirror[i];
    int k=crystal_cell(c,W);
    vault_icon(vx_grid(c.x),vz_grid(c.z),world[k],lit_part(k),gold_turn(j,i),hint && next==i);
  }
  for(int i=N-1;i>=0;i--) {
    Player *p=s.p+i;
    if(!p->active || nearest_hall(p)!=j) continue;
    int u=vx_grid(fl(p->pos.x)),v=vz_grid(fl(p->pos.z));
    box(u-3,v-3,7,7,INK);
    box(u-2,v-2,5,5,i==me ? WHITE : 0xc79cff);
    if(i==me) for(int t=3;t<=6;t++)
      box(u+(int)roundf(t*sinf(p->yaw)),v-(int)roundf(t*cosf(p->yaw)),1,1,WHITE);
  }
  text(172,39,DIM,1,"L1    ROOM %d / 3    R1",j+1);
  text(172,56,GOLD,2,"%s",vaultName[j]);
  text(172,78,open ? TEAL : WHITE,1,"LIGHTS %d/%d   %s",lit,m.lanes,taken ? "CLAIMED" : open ? "OPEN" : "LOCKED");
  box(172,92,136,1,0x38516a);
  vault_icon(177,105,SUN_E,true,false,false);
  text(190,102,WHITE,1,"FIXED LAMP");
  vault_icon(177,122,BEND_N,false,false,false);
  text(190,119,WHITE,1,"L2 TURN PRISM");
  vault_icon(177,139,SENSOR,false,false,false);
  text(190,136,WHITE,1,"RECEIVER");
  if(j==2) {
    vault_icon(177,156,BEND_E,true,true,false);
    text(190,153,GOLD,1,"GOLD TURNS TWO");
  } else {
    box(175,154,5,5,WHITE);
    text(190,153,WHITE,1,"YOU AND HEADING");
  }
  text(172,173,TEAL,1,"%s",taken ? "CACHE CLAIMED" : prize_name(j));
  box(9,191,302,18,0x203c54);
  if(hint) {
    Crystal c=m.mirror[next];
    int left=(c.aim-optic_face(world[crystal_cell(c,W)])+4)&3;
    text(-1,196,GOLD,1,"WHITE CORNERS   TAP L2 %d %s   %s",left,left==1 ? "TIME" : "TIMES",bearing_name[c.aim]);
  } else text(-1,196,WHITE,1,"%s",taken ? claimed_rooms(&s)==HALLS ? "X X Y IN PLAY   WEAR THE LAMPLIGHTER" : "CLAIM ALL THREE FOR THE LAMPLIGHTER" :
        open ? "WALK THROUGH THE GATE   L2 OPEN THE CACHE" :
        j==0 ? "FOLLOW THE BEAM FROM LAMP TO RECEIVER" :
        j==1 ? "LIGHT BOTH RECEIVERS AT THE SAME TIME" : "TURN GOLD FIRST   THEN ADJUST ITS PARTNER");
  bool route=vault_route(tracking) || tracking==TRACK_PLACE+CAVES;
  text(-1,219,DIM,1,"A %s  %s%sR2 MINE  B CLOSE",taken ? "WAY OUT" : "TRACK",
       taken ? "Y PLANS  " : !open ? hint ? "Y HIDE  " : "Y HINT  " : "",
       route ? "X STOP  " : "");
}
