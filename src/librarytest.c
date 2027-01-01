#define main lumenwild_entry
#include "main.c"
#undef main

static void paint_shelf(const char *name) {
  for(int i=0;i<ISLAND_ROWS;i++) paint();
  for(int i=0;i<ISLAND_ROWS;i++) assert(cards[i].loaded);
  grab(basepath,name);
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<sizeof basepath && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  for(int id=1;id<=SLOT_GROUP;id++) {
    assert(openworld(basepath,id,(id-1)%4,1700+id)==0 && savegame());
    if(id==4) {
      while(!s.loss) act_tick((Cmd){.slot=-1});
    } else act_tick((Cmd){.slot=-1});
    assert(savegame());
    closeworld();
  }
  char path[680],pending[690];
  snprintf(path,sizeof path,"%s/isle5.lw",basepath);
  snprintf(pending,sizeof pending,"%s.new",path);
  assert(!rename(path,pending));
  snprintf(path,sizeof path,"%s/isle6.lw",basepath);
  FILE *file=fopen(path,"wb");
  assert(file && fputs("damaged",file)>=0 && !fclose(file));
  front();
  D terrain=digest(world,SZ);
  button(0); button(13);
  assert(slot==18);
  button(14); button(10); assert(slot==10);
  button(9); button(3);
  assert(page==ISLANDS && cur==0);
  paint_shelf("library");
  assert(cards[4].version==PENDING && cards[5].version==BACKUP);
  assert(cards[3].state.loss && cards[0].state.seed==1701);
  assert(!access(pending,F_OK) && digest(world,SZ)==terrain);
  button(11); assert(cur==SLOTS-1);
  button(12); button(10); assert(cur==9);
  button(9); button(2); assert(cur==18);
  paint_shelf("empty");
  button(1); assert(page==CREATE && slot==1);
  button(3); button(12); button(12); button(12); button(0);
  assert(page==CREATE && slot==4 && cur==3 && info.loss);
  button(0); assert(page==PLAY && s.loss);
  button(2); assert(page==CREATE && slot==19 && mode==3 && seed==1704);
  button(0); assert(page==PLAY && s.mode==3 && s.seed==1704 && !s.loss);
  leave_island();
  button(0); button(2); assert(page==COPY_SLOT && destination==20);
  button(10); assert(destination==29);
  button(0); assert(slot==29 && occupied==PRIMARY && info.seed==1704);
  for(int id=20;id<=SLOTS;id++) if(id!=29)
    assert(!copy_slot(basepath,29,id,PRIMARY,preview_sum));
  assert(!next_empty(slot));
  button(3); button(2); assert(page==ISLANDS && notice[0]);
  button(1); button(2); assert(page==CREATE && notice[0]);
  // A second game saved after world select was opened.
  slot=90; openpage(CREATE);
  assert(openworld(basepath,90,0,0)==1);
  act_tick((Cmd){.slot=-1});
  assert(savegame());
  D changed=s.tick;
  closeworld();
  choose_row(entries()-1);
  assert(page==CREATE && cur==0 && notice[0] && info.tick==changed && lockfd<0);
  choose_row(entries()-1);
  assert(page==PLAY && s.tick==changed);
  leave_island();
  slot=4; openpage(CREATE); choose_row(entries()-1); button(2);
  assert(page==TITLE && notice[0]);
  assert(openworld(basepath,4,0,0)==1 && s.loss);
  closeworld();
  puts("PASS island previews, pending and backup, slot 19 retry, copy, 90 full slots and intact defeat");
}
