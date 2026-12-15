#define main lumenwild_entry
#include "main.c"
#undef main
static void capture_panel(const char *name) {
  film.message[0]=0; film.snap=0;
  paint(); grab(basepath,name); assert(!done);
}
static void face(V pt) {
  Player *p=self();
  V d=add(pt,mul(eyes(p),-1));
  p->yaw=atan2f(d.x,-d.z);
  p->pitch=atan2f(d.y,hypotf(d.x,d.z));
}
static void enter_lens(void) {
  if (page==FIELD_LENS) button(6);
  assert(page==PLAY);
  button(6);
  assert(page==PAUSED);
  button(7);
  assert(page==FIELD_LENS);
  freeze=0;
}
static void take(int expected,int zoom) {
  enter_lens();
  for(int i=0;i<zoom;i++) button(10);
  State before=s;
  int frame=first_empty_print();
  assert(frame>=0);
  char name[32]; snprintf(name,sizeof name,"finder%02d",expected);
  capture_panel(name);
  printf("%02d %-10s found %d score %d area %d\n",frame,wildlife[expected].name,
         film.sight.id,film.sight.score,film.sight.area);
  assert(film.sight.id==expected && film.sight.score>0 && film.sight.score<=100);
  assert(!memcmp(&before,&s,sizeof s) && focal==195 && !hd && !finder);
  button(0);
  assert(film.cell==frame && album[frame].status==1 && album[frame].data.subject==expected+1);
  assert(s.book.best[expected] && valid(&s));
  assert(!memcmp(&before,&s,offsetof(State,book)));
  assert(milestone && dirty);
  button(2); button(0);
  assert(film.screen==REVIEW);
  button(0); paint();
  assert(!memcmp(pixels,developed,sizeof pixels));
  button(1); button(1);
  assert(film.screen==COMPOSE);
  button(6); assert(page==PLAY);
}
static void change_stage(int x,int z,int block,int height) {
  for(int y=30;y<H;y++) put(x,y,z,y<height ? BOARD : y==height ? block : AIR);
  refresh_sky();
}
static void setup_stage(void) {
  for(int x=45;x<65;x++) for(int z=66;z<=80;z++) for(int y=29;y<H;y++)
    put(x,y,z,y==29 ? GRASS : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(54.5f,30,74.5f);
  p->yaw=p->pitch=0; p->ttl=p->hurt=0;
}
static void through_wall(void) {
  Player *p=self();
  p->pos=v(64.5f,18,63.9f);
  face(add(s.crit[10].pos,v(0,.95f,0)));
  int k=idx(64,19,62);
  assert(!world[k] && !world[k-W*W]);
  change(k,BOARD); change(k-W*W,BOARD);
  enter_lens();
  for(int i=0;i<ZOOMS;i++) {
    paint(); assert(film.sight.id!=STUDY_MERCHANT);
    button(10);
  }
  capture_panel("wall");
  button(6); change(k,AIR); change(k-W*W,AIR);
  enter_lens(); paint();
  assert(film.sight.id==STUDY_MERCHANT);
  int area=film.sight.area;
  button(10); paint();
  assert(film.sight.id==STUDY_MERCHANT && film.sight.area>area*18/10);
  change(k,BOARD); change(k-W*W,BOARD);
  button(8); button(7); paint();
  assert(film.blocked);
  button(0); assert(first_empty_print()==0);
  button(6); change(k,AIR); change(k-W*W,AIR);
  take(STUDY_MERCHANT,0);
  puts("PASS solid wall hides Pip at 4 focal lengths, clear view enlarges, orbit cannot cross a wall");
}
static void garden(void) {
  setup_stage();
  Player *p=self();
  change_stage(54,70,LEAF,31);
  p->slot=6;
  face(v(54.5f,32.25f,70.5f));
  take(STUDY_JAY,3);
  assert(studied(&s.book)==2 && unlocked(JAY_ROOST) && !unlocked(APIARY));
  change_stage(54,70,AIR,30);
  enter_lens(); paint(); assert(film.sight.id!=STUDY_JAY); button(6);
  p->slot=0; s.tick=2100; nc=0;
  face(v(54.5f,30,70.5f)); Hit hit=aim(p);
  assert(hit.prev==idx(54,30,70));
  Plan site=facing_plan(p,hit,JAY_ROOST,0);
  assert(site.missing && site.error);
  p->inv[LEAF]=2;
  site=facing_plan(p,hit,JAY_ROOST,0);
  assert(!site.error && site.n>0);
  build_or_use(p,hit,JAY_ROOST,0);
  assert(nc==site.n && p->inv[LEAF]==0);
  face(v(53.5f,33.28f,69.5f));
  enter_lens(); capture_panel("roost"); button(6);
  setup_stage(); nc=0;
  int crop=idx(54,31,70);
  change(crop-W*W,DIRT); change(crop-W*W+1,SEA); change(crop,FRUIT);
  assert(!bee_garden(crop));
  change_stage(52,70,LEAF,32);
  assert(bee_garden(crop));
  face(v(54.5f,32.38f,70.5f));
  take(STUDY_BEE,3);
  change(crop+2*W*W,BLOCK); assert(!bee_garden(crop));
  change(crop+2*W*W,AIR); assert(bee_garden(crop));
  int old=p->inv[FRUIT],seeds=p->inv[BEAN];
  face(v(54.5f,31.7f,70.5f)); assert(aim(p).k==crop);
  p->inv[FRUIT]=996; use(p,aim(p)); assert(world[crop]==FRUIT && p->inv[BEAN]==seeds);
  p->inv[FRUIT]=old; use(p,aim(p));
  assert(world[crop]==AIR && p->inv[FRUIT]==old+4 && p->inv[BEAN]==seeds+1);
  s.tick=7550;
  change_stage(54,70,LAMP,30);
  face(v(54.5f,31.53f,70.5f));
  take(STUDY_GLINT,3);
  assert(unlocked(APIARY) && !unlocked(TIDE_HUT));
  puts("PASS build an earned roost, pollinated open crop, roof and stack limits, extra fruit, night glint");
}
static void actors(void) {
  setup_stage();
  const int actors[]={0,FERN,6,7,WEST_MOTH,FIRST_WISP};
  const int study[]={STUDY_GRAZER,STUDY_FERN,STUDY_FARMER,STUDY_BAKER,STUDY_MOTH,STUDY_WISP};
  for(int i=0;i<LEN(actors);i++) {
    Mob *m=s.crit+actors[i],old=*m;
    s.tick=m->kind==2 ? 7700 : 1610;
    self()->pos=v(54.5f,30,74.5f);
    if (actors[i]==FERN) self()->pos=add(m->pos,v(0,0,4));
    else m->pos=v(54.5f,30,70.5f);
    m->a=PI;
    face(add(m->pos,v(0,m->kind<3 ? .59f : 1,0)));
    take(study[i],i<2 ? 2 : 1);
    *m=old;
  }
  assert(unlocked(TIDE_HUT) && unlocked(STAR_LOFT));
}
static void gallery(void) {
  s.tick=2370;
  enter_lens(); button(7); paint();
  assert(!film.blocked && film.portrait);
  capture_panel("portrait");
  D seen[TONES];
  for(int n=0;n<TONES;n++) {
    paint(); seen[n]=digest((U*)developed,sizeof developed);
    for(int i=0;i<n;i++) assert(seen[n]!=seen[i]);
    button(14);
  }
  button(11); button(14); button(0);
  assert(album[10].data.portrait && album[10].data.tone==1);
  button(8); assert(!film.portrait && !film.tone && !film.ev);
  button(0);
  assert(first_empty_print()<0);
  button(3); assert(film.screen==FIELD_NOTES);
  capture_panel("notes"); button(1); button(2);
  capture_panel("album");
  button(0); capture_panel("review");
  button(14); assert(film.cell==0 && film.screen==REVIEW);
  button(1); button(1);
  D old=album[0].data.check;
  button(0); assert(film.screen==PICK_PRINT);
  button(0); button(0);
  assert(film.screen==CONFIRM_PRINT && read_print(0)==1 && album[0].data.check==old);
  capture_panel("replace");
  button(1); button(0); button(3);
  assert(film.screen==COMPOSE && read_print(0)==1 && album[0].data.check!=old);
  assert(s.book.best[STUDY_MERCHANT]);
  button(6);
  puts("PASS all 5 filters, selfie, pixel-perfect full view, grid navigation, wrap, full album, replacement requires Y");
}
static void damage_file(int i) {
  char leaf[64],path[700];
  frame_leaf(leaf,i);
  snprintf(path,sizeof path,"%s/%s",basepath,leaf);
  FILE *f=fopen(path,"r+b");
  assert(f && !fseek(f,209,SEEK_SET));
  int prev=fgetc(f);
  assert(prev>=0 && !fseek(f,209,SEEK_SET) && fputc(prev^1,f)!=EOF && !fclose(f));
  assert(read_print(i)<0 && first_empty_print()<0);
  assert(!write_print(i,developed,film.sight,0,0,false,true));
  f=fopen(path,"rb");
  assert(f && !fseek(f,209,SEEK_SET) && fgetc(f)==(prev^1) && !fclose(f));
}
static void continuity(void) {
  FieldBook earned=s.book;
  assert(studied(&earned)==10);
  assert(begin_autosave() && finish_write(true)==1);
  assert(committedHeader.magic==FIELD_MAGIC);
  D sum=committedHeader.sum;
  closeworld();
  assert(!copy_slot(basepath,slot,slot+1,PRIMARY,sum));
  assert(openworld(basepath,slot+1,0,0)==1 && !memcmp(&s.book,&earned,sizeof earned));
  slot++; read_album(); assert(first_empty_print()==0);
  slot--;
  assert(openworld(basepath,slot,0,0)==1 && !memcmp(&s.book,&earned,sizeof earned));
  s.book.best[STUDY_JAY]=0;
  read_album();
  assert(!memcmp(&s.book,&earned,sizeof earned));
  damage_file(3);
  enter_lens();
  button(2); capture_panel("damaged"); button(6);
  s.book.best[0]=101; assert(!valid(&s)); s.book=earned;
  client=1; openpage(PAUSED); button(7); assert(page==PAUSED); client=0;
  closeworld();
  puts("PASS v11 main, journal carried across island copy, private pictures, repair from verified frame, protected corruption, solo only");
}
static void remaining_subjects(void) {
  slot=3;
  assert(openworld(basepath,slot,1,1701)==0);
  openpage(PLAY); visit_shrine(FROST);
  command(self(),CHALLENGE,FROST);
  assert(challenging(me) && savegame() && committedHeader.magic==HUNT_MAGIC);
  char oldpath[704];
  snprintf(oldpath,sizeof oldpath,"%s.pre34-%08x",savefile,committedHeader.sum);
  face(add(s.crit[GUARDIAN].pos,v(0,1,0)));
  take(STUDY_KEEPER,0);
  assert(savegame() && committedHeader.magic==FIELD_MAGIC);
  State prior;
  assert(loadfile(oldpath,&prior)==1 && prior.hunt.area==1 && !studied(&prior.book));
  assert(openworld(basepath,slot,1,0)==1 && s.book.best[STUDY_KEEPER] && challenging(me));
  command(self(),CHALLENGE,FROST+4);
  assert(!challenging(me));
  self()->pos=v(64.5f,13,85.5f);
  assert(get(eyes(self()))==SEA);
  face(v(64.5f,14.5f,89.5f));
  take(STUDY_SUNFIN,1);
  assert(savegame()); closeworld();
  puts("PASS actual Frost Spire trial, held challenge saved through v10 to v11, lagoon school underwater");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  // This path verifies a pre-Field Lens v7 file and its untouched
  // archive. A newly created menu island now has a v16 railway.
  slot=1;
  assert(!openworld(basepath,slot,0,1701) && savegame());
  closeworld();
  resume_island();
  assert(!has_line(&s));
  assert(savegame() && committedHeader.magic==SKY_MAGIC);
  char archive[700];
  snprintf(archive,sizeof archive,"%s.pre34-%08x",savefile,committedHeader.sum);
  assert(!unlocked(JAY_ROOST) && !unlocked(STAR_LOFT));
  assert(!album_room(2*CAP+PRINT_BYTES) && album_room(15u*1024*1024) && picture_space());
  through_wall();
  garden();
  actors();
  gallery();
  continuity();
  State legacy;
  assert(loadfile(archive,&legacy)==1 && !studied(&legacy.book));
  puts("PASS original world archived at first field checkpoint");
  remaining_subjects();
}
