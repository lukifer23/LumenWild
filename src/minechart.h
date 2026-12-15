#pragma once
// Six screen pixels per block. Atlas waypoints still refer to the surface.
static int plot_x(int c) { return 17+(c%MINE_W)*6; }
static int plot_z(int c) { return 43+(c/MINE_W)*6; }
static void mine_chart(void) {
  Player *p=self();
  int here=mine_here(p);
  bool exit=tracking==TRACK_PLACE+CAVES && here>=0 && !at_mine_exit(p);
  int outing=outing_mine(p);
  int wants=tracking==LINE_ROUTE ? WANT_DEPOT : exit ? WANT_EXIT : outing ? outing : mine_needs(p);
  MinePlan *m=mine_plan(here,wants);
  bool guide=exit || outing || tracking==3 || tracking==LINE_ROUTE;
  box(0,0,SW,SH,0x091423);
  text(12,10,GOLD,2,"GLOWDEEP");
  if(has_halls(&s)) text(147,14,GOLD,1,"R2 PRISM VAULTS");
  else text(147,14,DIM,1,"WEST AND EAST ROOSTS");
  text(278,14,TEAL,1,"Y 7");
  panel(10,34,198,150);
  for (int i=0;i<MINE_N;i++) {
    int x=plot_x(i),z=plot_z(i);
    if (m->open[i]) {
      int under=at(mine_x(i),mine_y(i)-1,mine_z(i));
      D c=under==JADE ? 0x397877 : under==TILES ? 0x536487 : 0x314261;
      box(x,z,6,6,c);
      if (mine_z(i)>FORK_Z+3 && abs(mine_x(i)-MOUTH)<=1)
        box(x,z,6,1,0x1a2945);
    } else if (m->deposit[i]) {
      box(x,z,5,5,m->deposit[i]==STAR ? 0x68c3ff : 0xfb9154);
      box(x+1,z+1,2,1,WHITE);
    }
  }
  if (guide) for (int i=1;i<m->count;i++) {
    int u=plot_x(m->path[i])+2,v=plot_z(m->path[i])+2;
    int prev=plot_x(m->path[i-1])+2,last=plot_z(m->path[i-1])+2;
    box(min(u,prev),min(v,last),2+abs(u-prev),2+abs(v-last),TEAL);
  }
  if (guide && m->ore>=0) {
    int i=mine_cell(m->ore%W,m->ore/W%W);
    int x=plot_x(i)+2,z=plot_z(i)+2;
    for (int d=-4;d<=4;d+=8) {
      box(x-2,z+d,5,1,GOLD); box(x+d,z-2,1,5,GOLD);
    }
  }
  for (int i=WEST_MOTH;i<=EAST_MOTH;i++) {
    Mob *g=s.crit+i;
    int cell=mine_cell(fl(g->pos.x),fl(g->pos.z));
    if (g->kind!=MOTH || !g->hp || cell<0) continue;
    int x=plot_x(cell),y=plot_z(cell);
    D c=bonded(g) ? GOLD : 0xe7a4ff;
    for (int j=-1;j<=1;j+=2) box(x+1+3*j,y,3,4,c);
    box(x+2,y+1,1,5,WHITE);
  }
  int out=mine_cell(MOUTH,59);
  box(plot_x(out)+1,plot_z(out)+1,4,4,PINK);
  text(128,plot_z(out),PINK,1,"EXIT 68 58");
  text(24,144,DIM,1,"NORTH UP");
  text(24,159,WHITE,1,"WHITE YOU");
  for (int i=N-1;i>=0;i--) {
    int id=(i+me)%N;
    if (!present_player(id)) continue;
    int c=mine_here(s.p+id);
    if (c<0) continue;
    int x=plot_x(c)+2,z=plot_z(c)+2;
    box(x-3,z-3,7,7,INK);
    box(x-2,z-2,5,5,i ? TEAL : WHITE);
    if (!i) for (int d=2;d<9;d++)
      box(x+(int)(d*sinf(p->yaw)),z-(int)(d*cosf(p->yaw)),2,2,WHITE);
  }
  text(217,39,TEAL,1,"PACK");
  icon(216,52,COPPER,1);
  text(228,53,0xffad70,1,"COPPER %3d",p->inv[COPPER]);
  icon(216,66,STAR,1);
  text(228,67,0x89ceff,1,"SUNSTONE %3d",p->inv[STAR]);
  text(217,82,p->inv[PICK] ? TEAL : DIM,1,"DRILL  %s",p->inv[PICK] ? "READY" : "NEEDED");
  text(217,96,GOLD,1,"MOTHS  %d/2",glow_rank());
  box(217,110,88,1,0x35506c);
  text(217,121,DIM,1,"%s",here<0 ? "ENTRANCE" : "YOUR POSITION");
  if (here<0) text(217,135,WHITE,1,"X68 Z58");
  else text(217,135,WHITE,1,"X%d Y%d Z%d",fl(p->pos.x),fl(p->pos.y),fl(p->pos.z));
  text(217,154,DIM,1,"TRAIL");
  text(217,168,guide ? TEAL : GOLD,1,"%s",exit ? "EXIT STAIRS" :
    wants&WANT_MOTHS ? here<0 ? "CAVE MOUTH" : !m->roost ? "CHECK PATH" :
      m->roost==WEST_MOTH ? "WEST ROOST" : "EAST ROOST" :
    !guide ? "OFF" : here<0 ? "CAVE MOUTH" : !wants ? "DOWN TO CRAFT" :
    !m->count ? "CHECK PATH" : m->ore>=0 ? names[world[m->ore]] : "EXIT STAIRS");
  box(10,191,300,15,0x1c354e);
  text(-1,195,WHITE,1,"X %s   A %s   Y SURFACE",tracking==3 ? "HIDE GUIDE" : "BEACON GUIDE",
       here>=0 ? "TRACK EXIT" : "TRACK ENTRANCE");
  text(-1,217,DIM,1,"LEFT BEACON   RIGHT JOURNAL   B BACK");
}
