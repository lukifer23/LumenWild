// Test live controls, aim occlusion and save conversion against isolated files.
#define main lumenwild_entry
#include "main.c"
#undef main
static void take(const char *name) {
  paint(); grab(basepath,name);
}
static Head file_head(const char *file) {
  Head h;
  FILE *f=fopen(file,"rb");
  assert(f && fread(&h,1,sizeof h,f)==sizeof h && !fclose(f));
  return h;
}
static void through_menu(void) {
  assert(openworld(basepath,1,0,1701)==0);
  self()->inv[COPPER]=1;
  self()->inv[GLASS]=2;
  assert(savegame());
  assert(file_head(savefile).magic==SKY_MAGIC);
  assert(openworld(basepath,1,0,0)==1);
  step();
  assert(begin_autosave() && finish_write(true)==1);
  Head h=file_head(savefile);
  assert(h.magic==SKY_MAGIC);
  openpage(PLAY);
  button(2); button(2); assert(page==GEAR);
  button(10); assert(page==CHARMS && cur==0);
  take("glove");
  button(12); button(0); assert(!s.journey.charm[0].known);
  take("short");
  button(12); take("rod");
  button(0);
  assert(s.journey.charm[0].equipped==STAR_ROD && !self()->inv[COPPER] && !self()->inv[GLASS]);
  take("made");
  button(12); take("ward");
  button(1); button(1);
  assert(page==PLAY);
  char name[700];
  snprintf(name,sizeof name,"%s.pre31-%08x",savefile,h.sum);
  assert(access(name,F_OK));
  assert(begin_autosave() && finish_write(true)==1);
  State old;
  assert(file_head(savefile).magic==CHARM_MAGIC && loadfile(name,&old)==1);
  assert(!old.journey.charm[0].equipped && old.p[0].inv[GLASS]==2 && file_head(name).sum==h.sum);
  assert(openworld(basepath,1,0,0)==1 && s.journey.charm[0].equipped==STAR_ROD);
  closeworld();
  assert(openworld(basepath,2,0,8001)==0 && expand_world_kind(5,0,false,false) && savegame());
  h=file_head(savefile);
  assert(h.magic==COAST_MAGIC);
  assert(openworld(basepath,2,0,0)==1 && s.far.layout==5);
  self()->inv[WOOL]=1;
  command(self(),TUNE,GALE_BELL);
  assert(s.journey.charm[0].known==1 && self()->inv[BOARD]==13 && !self()->inv[WOOL]);
  command(self(),TUNE,PLAIN); command(self(),TUNE,GALE_BELL);
  assert(self()->inv[BOARD]==13);
  snprintf(name,sizeof name,"%s.pre31-%08x",savefile,h.sum);
  FILE *f=fopen(name,"wb");
  assert(f && fputc(1,f)==1 && !fclose(f));
  assert(!savegame() && file_head(savefile).sum==h.sum && !unlink(name));
  assert(savegame() && loadfile(name,&old)==1 && !old.journey.charm[0].known && W==256);
  assert(openworld(basepath,2,0,0)==1 && s.journey.charm[0].known==1);
  Charm owned=s.journey.charm[0];
  switch_owner(&s,1);
  assert(!memcmp(&s.journey.charm[1],&owned,sizeof owned) && !s.journey.charm[0].known);
  closeworld();
  puts("PASS Pack to gear to charms, no missing stock or double charge, compact and wide archive on first upgrade, protected collision, swap owner");
}
static Mob *test_wisp(int j,float x,float z) {
  Mob *m=&s.crit[j];
  *m=(Mob){.pos=v(x,18.01f,z),.hp=3,.kind=2};
  return m;
}
static void flat(void) {
  generate(1701,0); s.tick=7333;
  for (int j=0;j<M;j++) s.crit[j]=(Mob){.kind=2,.wait=1200};
  for(int x=88;x<105;x++) for(int z=20;z<=42;z++) for(int y=17;y<26;y++)
    put(x,y,z,y==17 ? BLOCK : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(96.5f,18.01f,40.5f); p->pitch=-.093f; p->yaw=0; p->hurt=0;
  s.fitted[0]=HEADLAMP;
  p->inv[COPPER]=p->inv[GLASS]=p->inv[ROSE]=p->inv[WOOL]=4;
  openpage(PLAY);
}
static void screen_at(int material) {
  put(96,19,33,material);
  put(96,18,33,material==DOOR_TOP ? DOOR : material==OPEN_TOP ? OPEN_DOOR : material);
}
static void spark(void) {
  flat(); Player *p=self(); Charm *f=s.journey.charm;
  Mob *m=test_wisp(11,96.5f,30.5f);
  assert(aimed_mob(p,aim(p))<0 && attack_target(p,aim(p))<0);
  command(p,TUNE,STAR_ROD);
  assert(attack_target(p,aim(p))==11);
  take("rod-aim");
  for(int i=0;i<4;i++) {
    if(i==0) screen_at(GLASS);
    if(i==1) screen_at(DOOR_TOP);
    if(i==2) s.p[1]=(Player){.active=1,.pos={96.5f,18.01f,34.5f},.hp=10};
    if(i==3) s.crit[6]=(Mob){.pos={96.5f,18.01f,33.5f},.kind=FARMER,.hp=3};
    assert(attack_target(p,aim(p))<0);
    dig_action(p,aim(p),WISP_ONLY);
    assert(!p->cool && !f->flight && !p->mine);
    screen_at(AIR); s.p[1].active=0; s.crit[6].hp=0;
  }
  screen_at(OPEN_TOP);
  for(int pass=0;pass<4;pass++) {
    p->cool=0;
    dig_action(p,aim(p),WISP_ONLY);
    assert(f->flight && valid(&s));
    if (!pass) screen_at(GLASS);
    if (pass==1) s.p[1].active=1;
    for(int i=1;i<=SPARK_TICKS && f->flight;i++) {
      s.tick++;
      charm_tick(p);
      if(i==6 && pass==2) {
        assert(f->flight && m->hp==3);
        take("rod-flight");
        U *buf=packet+16;
        int n=snapshot(1)-16;
        Charm c=*f;
        generate(324,1);
        assert(decode(buf,n,NULL,MAGIC) && !memcmp(f,&c,sizeof c));
      }
    }
    assert(!f->flight && f->burst);
    if (!pass) screen_at(OPEN_TOP);
    if (pass==1) s.p[1].active=0;
    if (pass<2) assert(m->hp==3 && !s.impact[0].target);
    else if(pass==2) { assert(m->hp==1); take("rod-impact"); }
  }
  assert(!m->hp && p->inv[STAR]==2 && p->score==30);
  f->target=M+1;
  assert(!valid(&s));
  puts("PASS 10-block spark, solid glass, open and closed door, friend and villager, late barriers, snapshot in flight, two hits one reward");
}
static void sweep(void) {
  flat(); Player *p=self(); p->pitch=-.26f;
  Mob *first=test_wisp(11,96.5f,37.6f),*second=test_wisp(12,94.7f,38.1f);
  Mob *screened=test_wisp(13,98.3f,38.1f),*rear=test_wisp(14,96.5f,42.1f);
  put(97,19,39,GLASS); put(97,18,39,GLASS); put(96,18,36,BRICK);
  command(p,TUNE,GALE_BELL);
  take("gale-aim");
  mine(p,aim(p));
  assert(first->hp==1 && second->hp==1 && screened->hp==3 && rear->hp==3);
  assert(!mob_blocked(first,first->pos) && !terrain_overlap(second->pos,body(second)));
  assert(first->pos.z<37.6f && first->pos.z>=37.32f);
  s.tick+=3; for(int j=0;j<3;j++) charm_tick(p);
  take("gale");
  mine(p,aim(p)); assert(first->hp==1);
  puts("PASS line of sight fan, missed rear wisp, glass cover, push stopped at wall, cooldown");
}
static void ward(void) {
  flat(); Player *p=self(); Charm *f=s.journey.charm;
  command(p,TUNE,TIDE_WARD);
  damage(p,2,WISP);
  assert(f->guard==WARD_TICKS && p->hp==10 && !s.impact[0].cause);
  for(int i=0;i<5;i++) charm_tick(p);
  take("shield");
  p->hurt=0; damage(p,2,WISP); assert(p->hp==8);
  command(p,TUNE,PLAIN); command(p,TUNE,TIDE_WARD); assert(f->guard);
  for(int i=5;i<WARD_TICKS;i++) charm_tick(p);
  p->hurt=0; damage(p,2,FALL); assert(p->hp==6);
  p->hurt=0; damage(p,2,WISP); assert(p->hp==6 && f->guard==WARD_TICKS);
  puts("PASS ward absorbs one wisp strike, recharges over time, changing gear cannot bypass timer, no fall protection");
}
#include "wispchecks.h"
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures(); front();
  through_menu(); spark(); sweep(); ward();
  push_corners(); afterglow(); glide_check(); rhythm_check();
  front(); button(2); assert(training);
  for(int i=1;i<=3;i++) {
    button(10); assert(s.journey.charm[0].equipped==i && !arena.ticks);
    take(i==1 ? "try-bell" : i==2 ? "try-rod" : "try-ward");
  }
  button(9); assert(s.journey.charm[0].equipped==2);
  button(6); button(1); assert(page==TITLE && !savefile[0] && !s.journey.charm[0].known);
  puts("PASS free trials of all charms without touching island data");
}
