#pragma once
static bool print_notice(void) {
  if (!film.message[0] || (int32_t)(film.until-millis())<=0) return false;
  caption(199,WHITE,film.message);
  return true;
}
static void frame_brackets(int left,int top,int right,int bottom,int size,D color) {
  for(int i=0;i<4;i++) {
    int x=(i&1) ? right : left, y=(i&2) ? bottom : top;
    int l=x-((i&1) ? size-1 : 0),t=y-((i&2) ? size-1 : 0);
    box(l-1,y-1,size+2,3,INK); box(x-1,t-1,3,size+2,INK);
    box(l,y,size,1,color); box(x,t,1,size,color);
  }
}
static void viewfinder_page(void) {
  develop_photo();
  memcpy(pixels,developed,sizeof pixels);
  D elapsed=millis()-film.snap;
  if (film.snap && elapsed<140) {
    for(int y=0;y<SH;y++) for(int x=0;x<SW;x++)
      pixels[y][x]=mix(pixels[y][x],WHITE,(140-elapsed)*3/2);
  }
  if (film.blocked) {
    caption(102,PINK,"PORTRAIT BLOCKED   ROTATE OR MOVE AWAY");
    caption(121,WHITE,"SEL+L1 FIRST PERSON   START RESUME");
  }
  if (film.plain) { print_notice(); return; }
  Sighting a=film.sight;
  int id=a.id;
  D hue=id>=0 ? wildlife[id].color : TEAL;
  frame_brackets(9,32,310,192,13,WHITE);
  if (id>=0 && !film.blocked)
    frame_brackets(max(4,a.x0-5),max(27,a.y0-5),min(315,a.x1+5),min(199,a.y1+5),6,hue);
  plate(6,5,308,19,0x718590);
  box(13,10,12,9,hue); box(16,8,6,2,hue);
  box(16,12,6,5,INK); box(17,13,3,2,WHITE);
  text(31,11,GOLD,1,"%s",film.portrait ? "PORTRAIT" : "FIELD LENS");
  text(104,11,WHITE,1,"L1 %s R1",magnify[film.zoom]);
  text(176,11,hue,1,"< %s >",tones[film.tone]);
  text(259,11,DIM,1,"EV %+d",film.ev);
  if (!film.blocked && id>=0) {
    char title[44];
    snprintf(title,sizeof title,"%s%s  %d/100",s.book.best[id] ? "" : "NEW  ",wildlife[id].name,a.score);
    caption(29,hue,title);
  }
  if (!print_notice()) {
    if (film.blocked) caption(199,DIM,"CHECK WALLS AND HEADROOM");
    else if (first_empty_print()<0) caption(199,GOLD,"ALBUM FULL   A CHOOSE A FRAME TO REPLACE");
    else if (coach.active && coach.stage==PHOTO_LESSON) caption(199,GOLD,"LESSON   A SAVE PHOTO   START RESUME");
    else caption(199,TEAL,"A SAVE   X ALBUM   Y JOURNAL   SEL+L1 TURN");
  }
  caption(217,WHITE,"UP DOWN LIGHT   SELECT CLEAN   B BACK");
}
static void album_page(void) {
  bool picking=film.screen==PICK_PRINT || film.screen==CONFIRM_PRINT;
  box(0,0,SW,SH,0x0b1729);
  for(int i=0;i<SH;i+=4) box(0,i,SW,2,0x0e1c30);
  plate(6,5,308,21,0x97734c);
  text(16,12,GOLD,1,"%s",picking ? "REPLACE WHICH FRAME" : "FIELD ALBUM");
  text(205,12,TEAL,1,"ISLAND %02d   %02d/%d",slot,film.cell+1,PRINTS);
  for(int i=0;i<PRINTS;i++) {
    int x=14+i%PRINT_COLS*76,y=32+i/PRINT_COLS*56;
    AlbumCard *c=album+i;
    bool selected=i==film.cell;
    D rim=selected ? GOLD : c->status<0 ? PINK : 0x486881;
    box(x-2,y-2,68,52,rim); box(x-1,y-1,66,50,INK);
    if (c->status==1) {
      for(int j=0;j<THUMB_H;j++) memcpy(pixels[y+j]+x,c->thumb[j],sizeof c->thumb[j]);
      if (c->data.subject) {
        box(x+54,y+2,8,8,INK);
        for(int j=-2;j<=2;j++) box(x+55+abs(j),y+6+j,5-2*abs(j),1,wildlife[c->data.subject-1].color);
      }
    } else {
      text(x+26,y+14,selected ? WHITE : DIM,1,"%02d",i+1);
      text(x+12,y+27,c->status<0 ? PINK : DIM,1,"%s",c->status<0 ? "OFFLINE" : " EMPTY");
    }
    if (selected) frame_brackets(x-3,y-3,x+66,y+50,11,GOLD);
  }
  AlbumCard *c=album+film.cell;
  if (!print_notice()) {
    if (c->status==1) {
      PrintInfo p=c->data;
      if (p.subject) text(-1,202,wildlife[p.subject-1].color,1,"%s  %d/100   DAY %u  %02u:%02u",wildlife[p.subject-1].name,p.score,p.day,p.minutes/60,p.minutes%60);
      else text(-1,202,TEAL,1,"%s   DAY %u  %02u:%02u",p.portrait ? "PORTRAIT" : "LANDSCAPE",p.day,p.minutes/60,p.minutes%60);
    } else text(-1,202,c->status<0 ? PINK : DIM,1,"%s",c->status<0 ? "PROTECTED   FILE CANNOT BE READ" : "OPEN LENS   A TO SAVE A PHOTO");
  }
  text(-1,221,WHITE,1,"%s",picking ? "A SELECT   B CANCEL" : "A FULL VIEW   B RETURN TO LENS");
  if (film.screen==CONFIRM_PRINT) {
    dim(168);
    panel(27,65,266,106);
    text(-1,81,PINK,1,"REPLACE FRAME %02d ON ISLAND %02d",film.cell+1,slot);
    text(-1,102,WHITE,1,"THE PREVIOUS PHOTO WILL BE LOST");
    text(-1,117,TEAL,1,"YOUR JOURNAL RECORDS STAY");
    text(-1,146,GOLD,1,"Y REPLACE   B CANCEL");
  }
}
static void full_print(void) {
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) pixels[y][x]=frame_pixel(x,y);
  if (!film.showPrint) return;
  PrintInfo p=album[film.cell].data;
  char line[50];
  snprintf(line,sizeof line,"< %02d >   %s   %s   %s",film.cell+1,p.subject ? wildlife[p.subject-1].name :
           p.portrait ? "PORTRAIT" : "LANDSCAPE",tones[p.tone],magnify[p.zoom]);
  caption(7,GOLD,line);
  caption(218,WHITE,"LEFT RIGHT FRAME   A CLEAN   B BACK");
}
static void study_mark(int x,int y,int id,bool filled) {
  static const U badges[STUDIES][7]={
    {0x41,0x7f,0x3e,0x2a,0x3e,0x14,0x1c},{0x22,0x36,0x7f,0x2a,0x3e,0x08,0x1c},
    {0x1c,0x3e,0x7f,0x2a,0x3e,0x14,0x08},{0x02,0x27,0x06,0x68,0x38,0x18,0x08},
    {0x36,0x7f,0x7f,0x3e,0x22,0x3e,0x1c},{0x22,0x49,0x6b,0x3e,0x1c,0x2a,0x49},
    {0x00,0x0c,0x5e,0x7b,0x7e,0x4c,0x00},{0x08,0x14,0x36,0x63,0x36,0x14,0x08},
    {0x22,0x55,0x36,0x1c,0x36,0x55,0x22},{0x10,0x38,0x6c,0x3e,0x3c,0x0e,0x05},
    {0x14,0x36,0x08,0x7e,0x3b,0x1e,0x08},{0x08,0x49,0x2a,0x1c,0x2a,0x49,0x08}
  };
  D hue=wildlife[id].color;
  for(int i=0;i<7;i++) for(int j=0;j<7;j++) if (badges[id][i]&(1<<(6-j)))
    box(x+j*2,y+i*2,2,2,filled ? (i==1 ? WHITE : i>4 ? lit(hue,176) : hue) : 0x526987);
}
static void field_notes(void) {
  int n=studied(&s.book);
  box(0,0,SW,SH,0x09172b);
  plate(5,5,310,21,0x567790);
  text(14,12,GOLD,1,"FIELD JOURNAL");
  text(188,12,TEAL,1,"SUBJECTS  %2d / %d",n,STUDIES);
  for(int i=0;i<STUDIES;i++) {
    int x=10+i%4*77,y=33+i/4*38;
    int score=s.book.best[i];
    D c=wildlife[i].color;
    plate(x,y,71,33,i==film.note ? GOLD : score ? c : 0x314963);
    study_mark(x+6,y+4,i,score || i==film.note);
    if (score) text(x+33,y+8,score>=90 ? GOLD : TEAL,1,"%3d",score);
    else text(x+32,y+8,DIM,1,"....");
    text(x+5,y+22,i==film.note ? GOLD : score ? WHITE : DIM,1,"%s",wildlife[i].name);
    if (i==film.note) frame_brackets(x-1,y-1,x+71,y+33,7,GOLD);
  }
  Study spec=wildlife[film.note];
  plate(10,149,302,40,spec.color);
  text(-1,155,spec.color,1,"%s",spec.where);
  text(-1,170,WHITE,1,"%s",spec.habit);
  if (n<8 && s.mode!=2) text(-1,196,GOLD,1,"NEXT   %s    %d/%d",shapes[JAY_ROOST+n/2],n,2+n/2*2);
  else text(-1,196,GOLD,1,"%s",n==STUDIES ? "JOURNAL COMPLETE" : "FOUR FIELD PLANS   START L1");
  text(-1,210,DIM,1,"CENTER A SUBJECT   SAVE A CLEAR SHOT");
  text(-1,224,TEAL,1,"D PAD HINTS   B RETURN TO LENS");
}
static void field_page(void) {
  if (film.screen==COMPOSE) viewfinder_page();
  else if (film.screen==REVIEW) full_print();
  else if (film.screen==FIELD_NOTES) field_notes();
  else album_page();
}
