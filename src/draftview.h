#pragma once
// A textured miniature in the same compass orientation as a stamp.
// Back-to-front diagonals, then lower to upper on each diagonal. Even a
// tall, thin plan fits the 140 by 100 window without a second 3D pass.
static void desk_block(int x,int y,int h,int m) {
  int w=2*h;
  for(int j=-w;j<w;j++) {
    int half=(j<0 ? w+j : w-1-j)/2,lip=y+half;
    int u=(j+w)%w*8/w;
    for(int r=0;r<w;r++) {
      D color=tex[m][j<0 ? 2 : 0][(j<0 ? u : 7-u)+8*(r*8/w)];
      int light=j==-w || !j || r==w-1 ? 129 : j<0 ? 213 : 167;
      pixels[lip+r][x+j]=lit(color,light);
    }
    for (int r=-half;r<=half;r++) {
      int a=max(0,min(7,(2*r+j+w)*4/w)),b=max(0,min(7,(2*r-j+w)*4/w));
      D c=tex[m][1][a+b*8];
      pixels[y+r][x+j]=(r==half || r==-half) ? mix(c,GOLD,45) : c;
    }
  }
}
static void desk_model(const Blueprint *b,int face) {
  int xx[PLAN_CELLS],zz[PLAN_CELLS];
  int left=32,right=-32,top=32,bottom=-32;
  for(int i=0;i<b->n;i++) {
    int x=b->parts[i].x,z=b->parts[i].z;
    if(face&4) x=-x;
    turn_plan(&x,&z,face);
    xx[i]=2*(x-z);
    zz[i]=x+z;
    int j=x+z-2*b->parts[i].y;
    left=min(left,xx[i]-2); right=max(right,xx[i]+2);
    top=min(top,j-1); bottom=max(bottom,j+3);
  }
  int h=min(12,min(140/(right-left),100/(bottom-top)));
  int x=84-(left+right)*h/2,y=112-(top+bottom)*h/2;
  for (int i=0;i<b->n;i++) if(!b->parts[i].y) {
    for(int q=-h;q<=h;q++) {
      int w=2*(h-abs(q));
      box(x+xx[i]*h-w,y+(zz[i]+2)*h+q+3,2*w+1,1,0x091728);
    }
  }
  for(int row=-14;row<=14;row++) for(int i=0;i<b->n;i++)
    if (zz[i]==row)
      desk_block(x+xx[i]*h,y+(row-2*b->parts[i].y)*h,h,b->parts[i].block);
}
static void desk_panel(void) {
  bool review=desk.screen==REVIEW_PLAN,erase=desk.screen==ERASE_PLAN;
  bool confirm=erase || desk.screen==REPLACE_PLAN;
  const Drawing *d=shown_drawing();
  bool stored=desk.readable && d->form.n;
  box(0,0,SW,SH,0x0b1526);
  text(11,9,GOLD,2,"%s",confirm ? erase ? "REMOVE PLAN" : "REPLACE PLAN" : review ? "NEW PLAN" : "MY PLANS");
  text(195,13,WHITE,1,"%s",erase ? "SLOT" : review || confirm ? "SAVE TO" : "LEFT RIGHT");
  text(261,13,TEAL,1,"%02d / %02d",personalSlot+1,PLAN_SLOTS);
  for(int i=0;i<PLAN_SLOTS;i++) {
    int x=10+i*19;
    box(x,31,15,3,i==personalSlot ? GOLD : desk.readable && desk.library.book.slots[i].form.n ? TEAL : 0x30485e);
    if (i==personalSlot) box(x+5,34,5,2,GOLD);
  }
  plate(9,41,150,144,0x507990);
  box(11,59,146,106,0x12334a);
  for(int y=64;y<=161;y+=8) for(int x=16;x<=152;x+=16) {
    box(x,y,1,1,0x46809b); box(x+7,y-4,1,1,0x376889);
  }
  if(!desk.readable) {
    icon(68,94,CHEST,4);
    text(21,48,PINK,1,"LIBRARY UNAVAILABLE");
    text(173,88,WHITE,1,"CHECK THE PLAN FILES");
    text(173,104,DIM,1,"BEFORE MAKING CHANGES");
    text(173,124,GOLD,1,"B   BACK");
    return;
  }
  text(17,48,stored ? WHITE : DIM,1,"%s",drawing_title(d));
  if (!stored) {
    Blueprint example=blueprint(PORTICO);
    desk_model(&example,0);
    text(22,171,DIM,1,"EXAMPLE   FRONT PORCH");
    text(172,46,TEAL,1,"CAPTURE A BUILD");
    text(172,67,WHITE,1,"L2 FIRST CORNER");
    text(172,81,WHITE,1,"L2 OTHER CORNER");
    text(172,95,WHITE,1,"Y CHECK YOUR PLAN");
    text(172,116,DIM,1,"UP TO 8 X 8 X 8");
    text(172,130,DIM,1,"60 BLOCKS PER PLAN");
    text(172,151,GOLD,1,"USE IT ON ANY ISLAND");
    text(172,165,WHITE,1,"PACK PAYS FOR BLOCKS");
  } else {
    Blueprint b;
    if (!design_recipe(&d->form,&b)) return;
    desk_model(&b,desk.face);
    text(106,48,TEAL,1,"%3d DEG",(desk.face&3)*90);
    text(17,171,GOLD,1,"%d BLOCK%s",d->form.n,d->form.n==1 ? "" : "S");
    text(87,171,desk.face&4 ? TEAL : DIM,1,"%d X %d X %d",d->form.width,d->form.height,d->form.length);
    text(170,46,TEAL,1,"MATERIALS");
    text(248,46,GOLD,1,"%s",s.mode==2 ? "FREE BUILD" : "PACK / PAY");
    box(169,58,140,1,0x394e66);
    int n=0;
    for(int i=1;i<ITEMS;i++) if (b.cost[i]) {
      int row=n++ - desk.offset;
      if ((unsigned)row>=6) continue;
      int y=66+row*16;
      int stock=self()->inv[i];
      bool ready=s.mode==2 || stock>=b.cost[i];
      icon(170,y,i,1);
      text(183,y,ready ? WHITE : PINK,1,"%s",names[i]);
      if(s.mode!=2) text(254,y,ready ? TEAL : PINK,1,"%3d / %2d",stock,b.cost[i]);
      else text(290,y,TEAL,1,"%2d",b.cost[i]);
    }
    if(n>6) text(171,170,WHITE,1,"UP DOWN    %02d-%02d / %02d",desk.offset+1,desk.offset+6,n);
    else text(171,170,DIM,1,"%s",desk.face&4 ? "MIRRORED" : s.mode==2 ? "UNLIMITED STOCK" : "PAY WHEN PLACED");
  }
  if(confirm && !notice[0]) {
    text(-1,193,PINK,1,"%s   %s ?",erase ? "REMOVE" : "OVERWRITE",drawing_title(saved_drawing()));
  } else if(notice[0]) text(-1,193,strstr(notice,"SAVED") || strstr(notice,"REMOVED") ? TEAL:PINK,1,"%s",notice);
  else text(-1,193,DIM,1,"%s",review ? "L1 R1 VIEW   X DISCARD   B ADJUST" :
      stored ? (desk.face&4 ? "L1 R1 TURN   R3 UNMIRROR   SELECT REMOVE" :
                              "L1 R1 TURN   R3 MIRROR   SELECT REMOVE") :
               "YOUR LIBRARY STAYS ON THIS DEVICE");
  box(0,208,SW,32,0x182d44);
  if (confirm) {
    harbor_button(51,218,"START",erase ? "REMOVE" : "REPLACE",PINK);
    harbor_button(192,218,"B","CANCEL",TEAL);
  } else if (review) {
    harbor_button(28,218,"A","SAVE",TEAL);
    harbor_button(122,218,"Y","NAME",GOLD);
    harbor_button(214,218,"B","ADJUST",PINK);
  } else if (stored) {
    harbor_button(16,218,"A","BUILD",TEAL);
    harbor_button(91,218,"X","CAPTURE",0x81c6ff);
    harbor_button(182,218,"Y","NAME",GOLD);
    harbor_button(252,218,"B","BACK",PINK);
  } else {
    harbor_button(59,218,"A","CAPTURE",TEAL);
    harbor_button(202,218,"B","BACK",PINK);
  }
}
