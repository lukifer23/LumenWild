// Continue the fresh Haven barter run into the Lodge story. No edits to
// the player's stock, town rank, terrain or clock at any stage.
#define main lumenwild_entry
#include "main.c"
#undef main
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  slot=5;homestead(basepath);
  openpage(PLAY);
  Player *p=self();
  assert(s.mode==1 && unlocked(INN) && !p->inv[BED] && !p->inv[CHEST]);
  // Gather a copper vein and the stone under three more tiles. Cover
  // the cut with a plank walk, keeping enough Earth for four plants.
  walk_to(61.31f,65.5f);
  for(int y=17;y>=14;y--) harvest(60,y,65,.13f);
  assert(p->inv[COPPER]>=1);
  for(int z=66;z<=68;z++) {
    walk_to(61.31f,z+.5f);
    for(int y=17;y>=14;y--) harvest(60,y,z,.13f);
  }
  walk_to(61.31f,69.5f);
  walk_to(59.5f,69.5f);
  harvest(58,21,69,.5f);
  for(int y=18;y<=21;y++)harvest(57,y,69,.5f);
  act_tick((Cmd){.slot=-1,.op=CRAFT_FIVE,.item=MAKE_BOARD});
  assert(p->inv[BOARD]==36 && p->inv[ROCK]==3);
  walk_to(61.31f,69.5f);
  for(int z=68;z>=65;z--) {
    walk_to(61.31f,z+.5f);
    for(int y=15;y<=17;y++) furnish(60,y,z,y==17 ? BOARD : DIRT,v(59.99f,y+.35f,z+.5f));
  }
  // Cut Stone, Vault and Cot from the east village Fleece.
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=1});
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=8});
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=9});
  assert(p->inv[BOARD]>=19 && p->inv[CHEST] && p->inv[BED] && p->inv[LAMP]>=2);
  walk_to(68.5f,65.5f);
  act_tick((Cmd){.slot=0,.op=EQUIP,.item=BOARD});
  look_at(v(68.5f,17.98f,68.5f));
  use_shape(INN,blueprint(INN).n);
  int cot=idx(69,18,69);
  assert(world[cot]==BED && ready_room(cot,&(D){0})==ROOM_OK);
  walk_to(68.5f,69.37f);
  assert(look_at(v(69.5f,18.49f,69.5f)).k==cot);
  use_shape(SINGLE,0);
  assert(own_cot(p,cot));
  button(3);
  assert(page==GUESTBOOK && stay.mode==ROOM_OFFER);
  button(13);assert(stay.j==CRESS);
  button(0);assert(stay.mode==ROOM_VISIT);
  button(0);assert(stay.mode==ROOM_PAID && p->inv[DIRT]==4 && p->inv[BEAN]==6);
  button(1);assert(page==PLAY);
  assert(savegame() && openworld(basepath,5,1,0)==1 && !movedOnLoad);
  assert(s.guests[CRESS].orders==1 && cot_owner(cot)==CRESS && own_cot(p,cot));
  walk_to(68.5f,71.5f);
  // The western corner would shear a raised meadow. A rejected
  // attempt must leave the seeds, supplies and hill intact.
  walk_to(64.5f,71.5f);
  act_tick((Cmd){.slot=0,.op=EQUIP,.item=DIRT});
  look_at(v(64.5f,17.97f,72.5f));
  D hill=digest(world,SZ);
  use_shape(NURSERY,0);
  assert(strstr(p->note,"OCCUPIED") && digest(world,SZ)==hill);
  assert(p->inv[BEAN]==6 && p->inv[BLOCK]==4 && p->inv[DIRT]==4 && !wish_check(p,CRESS).done);
  walk_to(65.5f,71.5f);
  look_at(v(65.5f,17.97f,72.5f));
  use_shape(NURSERY,blueprint(NURSERY).n);
  assert(!p->inv[DIRT] && p->inv[BEAN]==2 && !p->inv[BLOCK]);
  assert(wish_check(p,CRESS).done && valid(&s));
  walk_to(68.5f,71.5f);
  walk_to(68.5f,69.37f);
  look_at(v(67.5f,19.52f,69.5f));
  assert(guest_in_view(p,aim(p))==CRESS);
  openpage(PLAY);
  button(3);
  assert(page==GUESTBOOK && stay.mode==ROOM_VISIT);
  button(0);assert(stay.mode==ROOM_PAID && p->inv[BRICK]==5);
  button(0);assert(stay.count==2);
  button(0);assert(stay.mode==ROOM_PAID && unlocked(HERB_RANGE) && !p->inv[FOOD]);
  button(1);assert(page==PLAY);
  assert(savegame() && openworld(basepath,5,1,0)==1 && !movedOnLoad);
  assert(s.guests[CRESS].orders==3 && unlocked(HERB_RANGE) && own_cot(p,cot));
  assert(p->inv[BEAN]==8 && p->inv[BRICK]==5 && p->inv[FRUIT]==6 && !p->inv[FOOD]);
  printf("PASS fresh Haven, three town jobs, hand-cut cedar, vaulted Lodge, Cress, Nursery and supper in %u ticks with two Lodge reloads\n",s.tick);
  closeworld();
}
