#pragma once
static void post_stamp(int x,int y,int sign,D hue) {
  for(int i=0;i<9;i++) for(int j=0;j<9;j++)
    if(postStitch[sign][i]&(1<<j)) box(x+j,y+i,1,1,hue);
}
static void post_sample(const TrailPost *m) {
  enum { X=47,Y=74 };
  static Cloth cloth;
  weave_post(&cloth,m);
  plate(11,32,119,146,postHue[m->color]);
  // Lamplight, a low line of cedars and the actual fabric used in play.
  for(int y=0;y<140;y++)
    box(14,35+y,113,1,mix(0x182b49,0x5377a0,y*3/2));
  for(int j=0;j<23;j++) box(17+(31*j)%104,39+(11*j)%55,1,1,j%3 ? 0x8fb4d7 : WHITE);
  for(int j=0;j<6;j++) {
    int x=26+j*18,foot=103+j%3*9;
    for(int r=0;r<5;r++) {
      int w=4+r*2;
      box(x-1,foot+9*r-6,3,17,0x152a41);
      box(x-w,foot+9*r-6,2*w+1,7,0x163047);
      box(x-w+1,foot+9*r-8,2*w-1,3,0x24506a);
    }
  }
  box(14,162,113,13,0x192c3f);
  box(21,163,24,3,0x346d62);box(98,158,27,6,0x346d62);
  box(X-2,Y-32,52,128,0x281c26);
  box(X+2,Y-29,44,26,0xca773a);
  box(X+5,Y-26,38,21,GOLD);
  for(int i=0;i<3;i++) box(X+6+13*i,Y-24,10,16,0xfff1b2);
  box(X-4,Y-34,56,5,0x382432);box(X,Y-36,48,3,0x995137);
  box(X-3,Y-5,54,5,0x412435);box(X,Y-5,48,2,0xe19042);
  for(int y=0;y<CLOTH_H;y++) for(int x=0;x<CLOTH_W;x++) {
    D d=cloth.texel[y][x];
    pixels[Y+y][X+x]=d ? d : tex[BOARD][0][((y/6)&7)*8+x/6];
  }
}
// One terrain cell is four pixels square here. A pair of posts on
// neighboring blocks can be selected separately even on a small island.
// Keep the Atlas scale and its cached relief independent of the inset.
typedef struct { int left,top; } PostInset;
static PostInset post_inset(int x,int z) {
  PostInset a={min(W-32,max(0,x-16)),min(W-32,max(0,z-16))};
  panel(12,33,138,138);
  for(int j=0;j<32;j++) for(int i=0;i<32;i++)
    box(17+i*4,38+j*4,4,4,atlas_tile(a.left+i,a.top+j));
  return a;
}
static void post_dot(PostInset a,int x,int z,D color,bool player) {
  if(!signDesk.zoom) { map_dot(x,z,color);return; }
  x-=a.left;z-=a.top;
  if((unsigned)x>=32 || (unsigned)z>=32) return;
  int u=17+4*x,v=38+4*z;
  box(u,v,4,4,INK);
  box(u+1,v+1,2,2,color);
  if(player) {
    box(u,v+1,4,2,WHITE);
    box(u+1,v,2,4,WHITE);
  }
}
static void post_crest(const TrailPost *m) {
  // Repeat the actual weave, including the stitch pattern and the dye.
  int x=167,y=112;
  D hue=postHue[m->color];
  int sign=m->sign;
  box(x-2,y-2,29,29,INK);
  box(x,y,25,25,postDye[m->color]);
  box(x+1,y+1,23,1,hue);box(x+1,y+23,23,1,hue);
  for(int i=0;i<9;i++) for(int j=0;j<9;j++)
    if(postStitch[sign][i]&(1<<j)) box(x+4+j*2,y+4+i*2,2,2,WHITE);
  text(201,y+3,WHITE,1,"%s",postIcon[sign]);
  text(201,y+16,hue,1,"%s",postTone[m->color]);
}
static void post_list_panel(void) {
  int total=post_total();
  text(12,10,GOLD,2,"TRAIL POSTS");
  text(213,14,TEAL,1,"%2d / %d SIGNED",total,POSTS);
  if(!total) {
    const TrailPost first={.name="HOME"};
    post_sample(&first);
    text(141,40,WHITE,2,"MAKE A POST");
    text(141,68,TEAL,1,"STACK THESE BLOCKS");
    icon(141,84,LAMP,2);text(165,88,WHITE,1,"1 LANTERN ON TOP");
    icon(141,106,BOARD,2);text(165,110,WHITE,1,"2 PLANKS BELOW");
    text(141,137,DIM,1,"AIM AT THE POST AND TAP Y");
    text(141,150,DIM,1,"TO GIVE IT A NAME.");
    text(141,169,TEAL,1,"FIND IT AGAIN ON THE ATLAS");
    text(-1,195,WHITE,1,"EVERYONE ON THIS ISLAND CAN SEE YOUR SIGNS");
    harbor_button(32,217,"A","TRAIL POST PLAN",GOLD);
    harbor_button(231,217,"B","BACK",PINK);
    return;
  }
  int id=s.posts[cur].base ? cur : next_post(cur,1);
  const TrailPost *m=s.posts+id;
  int x=m->base&255,z=(m->base>>8)&255;
  PostInset area={0};
  if(signDesk.zoom) area=post_inset(x,z);
  else atlas_relief(x,z,false);
  plate(155,32,155,164,0x426480);
  int row=0;
  for(int i=0;i<POSTS;i++) {
    const TrailPost *q=s.posts+i;
    if(!q->base) continue;
    D c=postHue[q->color];
    int y=39+13*row++;
    if(id==i) { box(158,y-2,149,12,0x25415b);box(158,y-2,2,12,c); }
    post_stamp(164,y-1,q->sign,c);
    text(179,y,id==i ? GOLD : WHITE,1,"%s",q->name);
    if(tracking==TRACK_PLACE+POST_ROUTE+i) text(290,y,TEAL,1,">");
    post_dot(area,q->base&255,(q->base>>8)&255,c,false);
  }
  if(total<=5) post_crest(m);
  if(total<=8) {
    box(165,145,135,1,0x38536e);
    text(165,154,DIM,1,"Y AT A POST TO EDIT IT");
    text(165,168,DIM,1,"NAMES ARE SHARED");
    text(165,181,TEAL,1,"WHITE DOT IS YOU");
  }
  Player *p=self();
  post_dot(area,fl(p->pos.x),fl(p->pos.z),WHITE,true);
  int u=17+(signDesk.zoom ? 4*(x-area.left)+2 : chart_x(x));
  int v=38+(signDesk.zoom ? 4*(z-area.top)+2 : chart_z(z));
  for(int i=-1;i<=1;i+=2) for(int j=-1;j<=1;j+=2) {
    int cornerX=u+5*i,cornerY=v+5*j;
    int left=cornerX-(i>0 ? 2 : 0),top=cornerY-(j>0 ? 2 : 0);
    box(left-1,cornerY-1,5,3,INK);
    box(cornerX-1,top-1,3,5,INK);
    box(left,cornerY,3,1,GOLD);
    box(cornerX,top,1,3,GOLD);
  }
  text(15,176,WHITE,1,"X%d  Y%d  Z%d",x,(int)(m->base>>16),z);
  text(15,188,postHue[m->color],1,"%s   %dM AWAY",postWay[m->arrow],(int)hypotf(x+.5f-p->pos.x,z+.5f-p->pos.z));
  if(notice[0]) text(-1,203,PINK,1,"%s",notice);
  else text(-1,203,DIM,1,"%s   %s",total>8 ? "WHITE DOT IS YOU" : "UP DOWN SELECT",
            signDesk.zoom ? "SEL+R1 FULL MAP" : "SEL+R1 ZOOM IN");
  harbor_button(12,219,"A",tracking==TRACK_PLACE+POST_ROUTE+id ? "UNTRACK" : "TRACK",TEAL);
  harbor_button(92,219,"X","ATLAS",GOLD);
  harbor_button(170,219,"Y","PLAN",0x98c5ff);
  harbor_button(246,219,"B","BACK",PINK);
}
static void sign_panel(void) {
  box(0,0,SW,SH,0x091423);
  if(signDesk.mode==POST_LIST) { post_list_panel();return; }
  const TrailPost *m=&signDesk.letter.draft;
  D c=postHue[m->color];
  text(12,10,GOLD,2,"TRAIL SIGN");
  text(172,14,c,1,"X%d  Y%d  Z%d",(int)(m->base&255),(int)(m->base>>16),(int)(m->base>>8&255));
  post_sample(m);
  bool changed=post_changed();
  if(signDesk.mode==POST_ERASE) {
    text(142,46,PINK,2,"CLEAR SIGN?");
    text(142,75,WHITE,1,"%s",s.posts[signDesk.letter.slot].name);
    text(142,96,DIM,1,"REMOVE THIS NAME AND");
    text(142,109,DIM,1,"ITS MAP MARKER FOR ALL");
    text(142,122,DIM,1,"PLAYERS ON THIS ISLAND.");
    text(142,152,TEAL,1,"THE BLOCKS WILL STAY.");
    if(changed) text(-1,193,PINK,1,"SIGN CHANGED   B BACK");
    harbor_button(42,217,"A","CLEAR SIGN",PINK);
    harbor_button(200,217,"B","KEEP SIGN",TEAL);
    return;
  }
  const char *label[]={"NAME","CREST","DYE","POINT"};
  const char *value[]={m->name,postIcon[m->sign],postTone[m->color],postWay[m->arrow]};
  for(int i=0;i<4;i++) {
    int y=34+i*36;
    plate(139,y,170,33,cur==i ? c : 0x344969);
    if(i==cur) box(142,y+3,164,27,0x1e3751);
    text(149,y+6,i==cur ? c : DIM,1,"%s",label[i]);
    text(149,y+18,i==cur ? GOLD : WHITE,1,"%s",value[i]);
    if(i==1) post_stamp(249,y+17,m->sign,c);
    if(i==2) for(int j=0;j<POST_COLORS;j++)
      box(215+j*5,y+(j==m->color ? 13 : 16),4,j==m->color ? 13 : 7,postHue[j]);
    if(i==cur) text(275,y+14,c,1,"< >");
  }
  text(-1,185,changed || notice[0] ? PINK : WHITE,1,"%s",changed ? "POST CHANGED   B BACK AND AIM AGAIN" :
       notice[0] ? notice : !cur ? "LEFT RIGHT PRESETS   X WRITE YOUR OWN NAME" :
       cur==1 ? "LEFT RIGHT CHOOSE A SYMBOL FOR THE MAP" :
       cur==2 ? "LEFT RIGHT CHOOSE A BANNER COLOR" : "LEFT RIGHT ADD A COMPASS DIRECTION");
  text(-1,199,DIM,1,"%s",signDesk.existing ? "SEL+R1 CLEAR SIGN    CHANGES APPLY TO ALL PLAYERS" :
       "SHARED ON THIS ISLAND   START THEN L2 FOR POSTS");
  harbor_button(12,218,"A","SAVE",TEAL);
  harbor_button(111,218,"X","NAME",GOLD);
  harbor_button(226,218,"B","CANCEL",PINK);
}
