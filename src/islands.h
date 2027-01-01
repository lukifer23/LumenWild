#pragma once
// Read previews without opening worlds, promoting pending writes or
// replacing the active terrain. Decode one snapshot per painted frame.
typedef struct {
  bool loaded;
  int version;
  State state;
  D map[HOME_SIDE][HOME_SIDE];
} IslandCard;
static IslandCard cards[ISLAND_ROWS];
static const char *saved_area(const State *state);
static void library_move(int delta) {
  int previous=cur/ISLAND_ROWS;
  cur=(cur+SLOTS+delta)%SLOTS;
  if (cur/ISLAND_ROWS!=previous)
    for (int i=0;i<ISLAND_ROWS;i++) cards[i].loaded=false;
  notice[0]=0;
}
static void browse_islands(void) {
  openpage(ISLANDS);
  cur=slot-1;
  for (int i=0;i<ISLAND_ROWS;i++) cards[i].loaded=false;
}
static int next_empty(int from) {
  for (int i=1;i<SLOTS;i++) {
    int id=(from-1+i)%SLOTS+1;
    if (empty_slot(basepath,id)) return id;
  }
  return 0;
}
static void choose_island(int dy,int dx,int ok,int back,int tab) {
  if (back) { openpage(CREATE); return; }
  if (tab) {
    int id=empty_slot(basepath,cur+1) ? cur+1 : next_empty(cur+1);
    if (!id) { warn("NO EMPTY SLOTS"); return; }
    library_move(id-1-cur);
    return;
  }
  if (ok) {
    slot=cur+1;
    openpage(CREATE); // Always re-read the selection before offering play.
    if (occupied>0) cur=3;
    else if (!occupied) cur=1;
    return;
  }
  library_move(dy+dx*ISLAND_ROWS);
}
static void read_card(int row) {
  IslandCard *c=cards+row;
  char path[640];
  snprintf(path,sizeof path,"%s/isle%d.lw",basepath,cur/ISLAND_ROWS*ISLAND_ROWS+row+1);
  c->version=read_slot(path,&c->state);
  c->loaded=true;
  if (c->version<=0) return;
  survey_slot(&c->state,c->map);
}
static void survey_map(const State *saved,D map[HOME_SIDE][HOME_SIDE],int scale) {
  // read_slot leaves the validated, unpacked terrain in work.
  // Browsing a different size must not switch the live world's stride.
  int side=side_of(saved);
  int north[HOME_SIDE]={0};
  for (int z=0;z<HOME_SIDE;z++) {
    int west=0;
    for (int x=0;x<HOME_SIDE;x++) {
      int y=H-1,base=(x+z*side)*scale;
      while (y>0 && !work[base+y*side*side]) y--;
      int block=work[base+y*side*side];
      int slope=(z ? y-north[x] : 0)+(x ? y-west : 0);
      int shade=block==SEA ? 210 : 212+min(42,max(-64,slope*18))+min(y,24);
      map[z][x]=lit(map_tint(terrain_style(saved),block,y ? work[base+(y-1)*side*side] : ROCK),shade);
      north[x]=west=y;
    }
  }
}
static void survey_slot(const State *saved,D map[HOME_SIDE][HOME_SIDE]) {
  survey_map(saved,map,side_of(saved)/HOME_SIDE);
}
static void island_library(void) {
  int selected=cur%ISLAND_ROWS, first=cur-selected;
  for (int i=0;i<ISLAND_ROWS;i++) {
    int row=(selected+i)%ISLAND_ROWS;
    if (!cards[row].loaded) { read_card(row); break; }
  }
  box(0,0,SW,SH,0x091326);
  text(12,10,GOLD,2,"ISLANDS");
  text(195,14,TEAL,1,"<  PAGE %02d / %02d  >",cur/ISLAND_ROWS+1,SLOTS/ISLAND_ROWS);
  panel(7,32,159,182);
  for (int i=0;i<ISLAND_ROWS;i++) {
    IslandCard *c=cards+i;
    int y=38+i*19;
    bool focus=i==selected;
    if (focus) {
      box(11,y,151,18,0x28435b);
      box(11,y,3,18,TEAL);
    }
    text(19,y+6,focus ? GOLD : DIM,1,"%02d",first+i+1);
    if (!c->loaded || c->version<=0) {
      bool bad=c->loaded && c->version<0;
      text(39,y+6,bad ? PINK : DIM,1,"%s",!c->loaded ? "..." : bad ? "PROTECTED" : "EMPTY");
      continue;
    }
    State *t=&c->state;
    bool named=*t->name && c->version==PRIMARY;
    text(39,y+6,focus ? GOLD : WHITE,1,"%s",named ? t->name : modes[t->mode]);
    if (named) {
      if(t->won || t->loss) text(136,y+6,t->loss ? PINK : TEAL,1,"%s",t->loss ? "END" : "WON");
      else box(148,y+8,4,4,TEAL);
      continue;
    }
    text(110,y+6,c->version!=PRIMARY || t->loss ? PINK : t->won ? TEAL : DIM,1,"%s",
         c->version==BACKUP ? "BACKUP" : c->version==PENDING ? "PENDING" :
         t->loss ? "ENDED" : t->won ? "WON" : "SAVED");
  }
  IslandCard *c=cards+selected;
  panel(173,32,138,138);
  if (c->version>0) {
    State *t=&c->state;
    for (int z=0;z<HOME_SIDE;z++) memcpy(&pixels[z+37][178],c->map[z],sizeof c->map[z]);
    V q=t->p[0].pos;
    int scale=side_of(t)/HOME_SIDE;
    int x=178+fl(q.x)/scale,y=37+fl(q.z)/scale;
    box(x-3,y-3,7,7,INK);
    box(x-2,y-2,5,5,WHITE);
    box(x-1,y-1,3,3,PINK);
    text(175,176,GOLD,1,"DAY %d   SEALS %d/4",min(99999,t->days)+1,t->seals);
    text(175,189,WHITE,1,"%s %06u",modes[t->mode],t->seed);
    text(175,202,TEAL,1,"%s   X%d Z%d",saved_area(t),fl(q.x),fl(q.z));
  } else {
    bool bad=c->version<0;
    if (bad) icon(226,72,CHEST,4);
    else {
      // A small floating cedar island, made of the inventory tiles.
      for (int i=-2;i<=2;i++) {
        icon(234+i*16,91,GRASS,2);
        if (abs(i)<2) icon(234+i*16,107,DIRT,2);
      }
      icon(234,75,LOG,2);
      for (int i=-1;i<=1;i++) icon(234+i*16,59,LEAF,2);
      icon(234,43,LEAF,2);
    }
    text(bad ? 194 : 212,139,bad ? PINK : TEAL,1,"%s",bad ? "UNREADABLE WORLD" : "NEW ISLAND");
    text(176,181,DIM,1,"%s",bad ? "SAVE KEPT IN PLACE" : "A TO CHOOSE A MODE");
  }
  text(-1,224,notice[0] ? PINK : TEAL,1,"%s",notice[0] ? notice :
       "A SELECT   X FIND EMPTY   L1 R1 PAGE   B BACK");
}
