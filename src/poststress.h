#pragma once
enum { SIGN_CLOSE,SIGN_VILLAGE,SIGN_DUSK,SIGN_EDITOR,SIGN_INDEX,SIGN_VIEWS };
#define SIGN_LABELS "sign-close","sign-village","sign-dusk","sign-editor","sign-index"
static void waymark_turn(int view,float a,int frame) {
  Player *p=self();
  if(view==SIGN_EDITOR) {
    assert(page==POST_DESK && signDesk.mode==POST_EDIT);
    TrailPost *m=&signDesk.letter.draft;
    int key=max(0,frame)/4;
    m->color=key%POST_COLORS;m->sign=key%POST_SIGNS;m->arrow=(key/2)%POST_WAYS;
    cur=key%4;
  } else if(view==SIGN_INDEX) {
    cur=(max(0,frame)/5)%POSTS;
    signDesk.zoom=frame%40<20;
  } else {
    float r=view==SIGN_CLOSE ? 1.56f+.42f*cosf(3*a) : 5.9f+.48f*sinf(4*a);
    p->pos=v(64.5f+sinf(a)*r,30.01f,66.5f-cosf(a)*r);
    p->yaw=PI+a+(view==SIGN_CLOSE ? 0 : .31f*sinf(3*a));
    p->pitch=-.15f+.13f*cosf(2*a);
    p->ttl=0;p->vy=0;
    assert(!blocked(p->pos));
  }
}
static void waymark_setup(int view) {
  generate_world(1701,1,true);
  openpage(PLAY);pattern=SINGLE;third=false;
  tracking=view==SIGN_VILLAGE ? TRACK_PLACE+POST_ROUTE : 0;
  kitPin=(BuildPin){0};in[0]=(Cmd){.slot=-1};
  for(int x=51;x<78;x++) for(int z=52;z<81;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ((x^z)&1 ? BOARD : GRASS) : AIR);
  for(int i=0;i<POSTS;i++) {
    float a=2*PI*i/(POSTS-1);
    int x=i ? 64+(int)roundf(9*sinf(a)) : 64,z=i ? 66+(int)roundf(9*cosf(a)) : 66;
    put(x,30,z,BOARD);put(x,31,z,BOARD);put(x,32,z,LAMP);
    s.posts[i]=(TrailPost){paw_tile(x,30,z),1,"",i%POST_COLORS,i%POST_SIGNS,i%POST_WAYS,1};
    if(i) snprintf(s.posts[i].name,ISLE_NAME,"%s %02d",postIcon[i],i+1);
    else strcpy(s.posts[i].name,"SILVER FOUNTAIN");
  }
  refresh_sky();nc=0;
  Player *p=self();p->pos=v(64.5f,30,63.5f);p->ground=1;p->vy=0;p->ttl=0;p->yaw=PI;p->pitch=-.05f;
  s.tick=view==SIGN_DUSK ? 3*DAY/4 : 1800;
  if(view==SIGN_EDITOR) {
    assert(letter_target(p,aim(p))==s.posts->base);
    begin_sign(s.posts->base);
  }
  if(view==SIGN_INDEX) post_directory(0);
  if(view>=SIGN_EDITOR) memset(depth,0,sizeof depth);
  assert(valid(&s) && valid_post_sites(&s,(BlockRead){.blocks=world}));
}
