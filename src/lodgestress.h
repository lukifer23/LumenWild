#pragma once
// Four completed rooms open onto a shared veranda. Cross two detail
// distances with the whole cast, music and the earned outfit visible.
static void veranda_setup(bool chase) {
  generate(1701,1);
  openpage(PLAY);
  third=chase;
  for(int x=53;x<76;x++) for(int z=58;z<80;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? BOARD : AIR);
  for(int x=60;x<=68;x++) for(int z=62;z<=65;z++) {
    put(x,33,z,z==65 ? BRICK : BOARD);
    if(z==62 || (x==60 || x==68)) for(int y=30;y<=32;y++) put(x,y,z,y==31 ? GLASS : LOG);
  }
  for(int j=0;j<LODGERS;j++) {
    int x=61+2*j;
    put(x,30,63,BED);
    put(x,30,64,(j&1) ? SHELF : CHEST);
    put(x,33,64,LAMP);
    s.guests[j]=(Lodger){.cot=paw_id(x,31,63),.desk=paw_id(x,31,64),
                         .orders=3,.revision=4,.recipient=1};
  }
  put(64,30,65,MUSIC_ON);
  refresh_sky();nc=0;
  s.outfit[0]=INNKEEPER;
  Player *p=self();
  p->pos=v(64.5f,30,69.5f);
  p->ground=1;p->yaw=0;p->pitch=0;
  p->slot=0;p->belt[0]=BOARD;
  assert(outfit_ready(INNKEEPER) && valid(&s) && valid_rooms(&s,(BlockRead){.blocks=world}));
}
static void veranda_turn(float a) {
  Player *p=self();
  p->pos=v(64.5f+3.1f*sinf(a),30,70.f+3.25f*cosf(a));
  p->yaw=atan2f(64.5f-p->pos.x,p->pos.z-64.5f)+.11f*sinf(2*a);
  p->pitch=.042f+.086f*cosf(a);
  assert(!blocked(p->pos));
}
