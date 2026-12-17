#pragma once
#include "album.h"
// Solo only. The island stays paused while the photographer composes,
// develops and reviews. Neither stick moves the explorer in this mode.
enum { COMPOSE, CONTACT_SHEET, REVIEW, FIELD_NOTES, PICK_PRINT, CONFIRM_PRINT };
typedef struct {
  int screen,cell,note,zoom,tone,ev;
  bool portrait,plain,valid,blocked,showPrint,preview;
  float yaw,pitch;
  Sighting sight;
  char message[52];
  D until,snap,time,moved;
} CameraRoll;
static CameraRoll film;
static bool moving_finder(void) {
  return page==FIELD_LENS && film.screen==COMPOSE &&
         (!film.valid || film.preview || (film.snap && millis()-film.snap<160));
}
static D developed[SH][SW];
static Silhouette stencil;
typedef struct { const char *name,*where,*habit; D color; } Study;
static const Study wildlife[STUDIES]={
  {"GRAZER","MEADOWS NORTH OF CAMP","L2 WITH BERRIES FOR FLEECE",0xffa064},
  {"FERN","CEDAR GROVE   X54 Z40","BRING BERRIES FOR THE TRAIL",0x8cfa9f},
  {"PIP","AT CAMP   NEAR THE ALTAR","ASK ABOUT THE TWO GLOWMOTHS",0xffa8cf},
  {"FARMER","WEST OR EAST VILLAGE","LOOK BY THE GARDEN IN DAYLIGHT",0xffce77},
  {"BAKER","WEST OR EAST VILLAGE","VISIT THE MARKET AFTER DARK",0xf99869},
  {"GLOWMOTH","GLOWDEEP   X68 Z58","DESCEND AND CHECK BOTH ROOSTS",0xba99ff},
  {"SUNFIN","DIVE AT THE PIER   X64 Z89","LOOK UNDERWATER OR WAIT FOR A BITE",GOLD},
  {"WISP","EXPEDITION BEFORE DAWN IS RESTORED","LEAVE CAMP AFTER DARK",PINK},
  {"GUARDIAN","CLAIM A SKY SEAL   START ITS TRIAL","PAUSE DURING THE CHALLENGE",TEAL},
  {"DAWNJAY","DAY   TREES OR LEAVES ON PLANKS","HOLD SEEDS TO GET THEIR ATTENTION",0x88ceff},
  {"BELLBEE","DAY   OPEN BLOOMS AND FRUIT","TRY AN APIARY FOR EXTRA FRUIT",0xffbf58},
  {"GLINT","NIGHT   LIGHT AN OUTDOOR LANTERN","LEAVE OPEN SKY ABOVE IT",0xa9fc92}
};
static void film_notice(const char *line) {
  snprintf(film.message,sizeof film.message,"%s",line);
  film.until=millis()+2400;
}
static void reset_angle(bool portrait) {
  film.portrait=portrait;
  film.preview=false;
  film.yaw=self()->yaw+(portrait ? PI : 0);
  film.pitch=portrait ? -.13f : self()->pitch;
  film.valid=false;
}
static void open_lens(void) {
  if (client || listenfd>=0 || !savefile[0] || s.loss || down(me) || training || sky.active) {
    warn("FIELD LENS   OPEN A LOCAL ISLAND");
    return;
  }
  openpage(FIELD_LENS);
  film=(CameraRoll){.time=millis(),.showPrint=true};
  read_album();
  reset_angle(false);
  freeze=1;
}
// Sweep a small volume from the chest to the orbit position. A caption
// reports a blocked orbit instead of moving through a wall or glass.
static Player photo_pose(void) {
  Player cam=*self();
  cam.yaw=film.yaw; cam.pitch=film.pitch;
  film.blocked=false;
  if (film.portrait) {
    V target=add(cam.pos,v(0,1.02f,0)),d=mul(dir(&cam),-.08f);
    V eye=target;
    for(int i=0;i<36;i++) {
      V next=add(eye,d);
      Body b={.11f,-.11f,.11f};
      if (terrain_overlap(next,b) || actor_collision(next,b,self(),NULL)) break;
      eye=next;
    }
    // Very close orbit positions crop through the explorer.
    if (dist(eye,target)<1.08f) film.blocked=true;
    else cam.pos=add(eye,v(0,-1.57f,0));
  }
  return cam;
}
static void tint_print(void) {
  if (!film.ev && !film.tone) { memcpy(developed,pixels,sizeof developed); return; }
  const int lift[]={144,194,256,314,384};
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
    D c=pixels[y][x];
    if (film.ev) c=lit(c,lift[film.ev+2]);
    if (film.tone) {
      int grey=((c>>16)*77+((c>>8)&255)*150+(c&255)*29)>>8;
      D high=((D[]){WHITE,0xffe1a3,0xb1fffb,0xffaf8a,0xedf3ff})[film.tone];
      D low=((D[]){INK,0x361637,0x0a1e4b,0x291260,0x101627})[film.tone];
      D graded=mix(low,high,grey);
      c=film.tone==4 ? graded : mix(c,graded,film.tone==3 ? 165 : 106);
    }
    developed[y][x]=c;
  }
}
static void develop_photo(void) {
  if (film.valid) return;
  Player cam=photo_pose();
  int detail=hd;
  float oldPose=poseFraction;
  // While turning, respect the gameplay detail setting. A settled
  // view and the shutter always use one independent ray per pixel.
  hd=film.preview ? detail : 1; poseFraction=1;
  memset(&stencil,0,sizeof stencil);
  set_projection(focalLength[film.zoom]);
  finder=&stencil;
  view(&cam);
  if (film.portrait && !film.blocked) explorer(&cam,self(),me);
  rain(&cam);
  beacon_light(&cam);
  rail_scene(&cam);
  light_scene(lens(&cam),1);
  if (s.far.layout) voyage_scene(&cam);
  gate_scene(&cam,1);
  if (s.hunt.entered) hunt_scene(&cam,1);
  focus_scene(&cam,film.portrait,1);
  draw_motes(&cam);
  finder=NULL;
  set_projection(195);
  hd=detail; poseFraction=oldPose;
  film.sight=exposure(&stencil);
  tint_print();
  film.valid=true;
}
static void rotate_lens(float dx,float dy) {
  if (!dx && !dy) return;
  film.moved=millis();
  film.preview=true;
  float scale=195.f/focalLength[film.zoom];
  film.yaw=remainderf(film.yaw+dx*scale,2*PI);
  film.pitch=limit(film.pitch+(invertLook ? dy : -dy)*scale,-1.43f,1.43f);
  film.valid=false;
  film.message[0]=0;
}
static void handle_lens(D now,const U *keys) {
  D dt=min(66,(int)(now-film.time));
  if (film.preview && now-film.moved>=42) {
    film.valid=false;
    film.preview=false;
  }
  film.time=now;
  if (freeze || film.screen!=COMPOSE || !dt) return;
  Stick slow=read_stick(0),fast=read_stick(2);
  float x=fast.x+slow.x*.27f+keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A];
  float y=fast.y+slow.y*.27f+keys[SDL_SCANCODE_S]-keys[SDL_SCANCODE_W];
  float rate=dt*(.00091f+sense*.00016f);
  rotate_lens(limit(x,-1,1)*rate,limit(y,-1,1)*rate);
}
static void develop_print(int id,bool replace) {
  int old=studied(&s.book);
  int subject=film.sight.id;
  bool fresh=subject>=0 && !s.book.best[subject];
  film.screen=COMPOSE;
  if (!write_print(id,developed,film.sight,film.tone,film.zoom,film.portrait,replace)) {
    film_notice(picture_space() ? "PICTURE NOT SAVED   CHECK ALBUM" : "LOW SPACE   RESERVED FOR WORLD SAVES");
    cue(FXBack,.42f,.68f,0);
    return;
  }
  lesson_pass(PHOTO_LESSON);
  film.cell=id;
  bool improved=record_subject(album[id].data);
  int n=studied(&s.book);
  chime(CHIME_SHUTTER,.82f,1,0);
  if (improved) chime(CHIME_ENTRY,.57f,fresh ? 1.17f : .94f,135);
  char line[52];
  if (n>old && !(n%2) && n<=8) {
    snprintf(line,sizeof line,"SAVED %02d   %s PLAN UNLOCKED",id+1,shapes[JAY_ROOST+n/2-1]);
    chime(CHIME_ENTRY,.48f,1.47f,292);
  } else if (n>old && n==STUDIES) snprintf(line,sizeof line,"SAVED %02d   FIELD JOURNAL COMPLETE",id+1);
  else if (subject>=0) snprintf(line,sizeof line,"SAVED %02d   %s%s   %d/%d",id+1,
          fresh ? "NEW " : improved ? "BEST " : "",wildlife[subject].name,n,STUDIES);
  else snprintf(line,sizeof line,"SAVED %02d   X TO OPEN ALBUM",id+1);
  film_notice(line);
  film.snap=millis();
}
static void snap_lens(void) {
  if (film.preview) film.valid=film.preview=false;
  develop_photo();
  if (film.blocked) { film_notice("NEED ROOM   SEL+L1 FOR FIRST PERSON"); return; }
  int empty=first_empty_print();
  if (empty<0) {
    film.screen=PICK_PRINT;
    film.message[0]=0;
    return;
  }
  develop_print(empty,false);
}
static void review_frame(void) {
  if (read_print(film.cell)!=1) {
    film_notice(album[film.cell].status<0 ? "FILE CHANGED   PROTECTED" : "EMPTY FRAME");
    return;
  }
  film.showPrint=true;
  film.screen=REVIEW;
}
static void lens_button(int b) {
  int dx=(b==14)-(b==13),dy=(b==12)-(b==11),shoulder=(b==10)-(b==9);
  film.message[0]=0;
  if (b==6 || (b==1 && film.screen==COMPOSE)) {
    openpage(b==6 ? PLAY : PAUSED);
    freeze=1;
    return;
  }
  switch(film.screen) {
    case COMPOSE:
      if (b==0) { snap_lens(); return; }
      if (b==2) film.screen=CONTACT_SHEET;
      else if (b==3) {
        film.screen=FIELD_NOTES;
        if (film.sight.id>=0) film.note=film.sight.id;
      } else if (b==4) film.plain=!film.plain;
      else if (b==7) reset_angle(!film.portrait);
      else if (b==8) {
        reset_angle(false);
        film.ev=film.tone=film.zoom=0; film.plain=false;
      } else if (shoulder || dx || dy) {
        film.zoom=limit(film.zoom+shoulder,0,ZOOMS-1);
        film.tone=(film.tone+TONES+dx)%TONES;
        film.ev=limit(film.ev-dy,-2,2);
        film.valid=false;
      } else return;
      break;
    case CONTACT_SHEET: case PICK_PRINT:
      if (b==1 || b==2) film.screen=COMPOSE;
      else if (b==0) {
        if (film.screen==CONTACT_SHEET) review_frame();
        else if (album[film.cell].status==1) film.screen=CONFIRM_PRINT;
        else film_notice("THIS FILE IS PROTECTED");
      } else if (dx || dy || shoulder)
        film.cell=(film.cell+PRINTS+dx+dy*PRINT_COLS+shoulder)%PRINTS;
      else return;
      break;
    case CONFIRM_PRINT:
      // Choosing a frame and tapping A twice must never erase a photo.
      if (b==3) { develop_print(film.cell,true); return; }
      if (b==1) film.screen=PICK_PRINT;
      else return;
      break;
    case REVIEW:
      if (b==1 || b==2) film.screen=CONTACT_SHEET;
      else if (b==0 || b==4) film.showPrint=!film.showPrint;
      else if (dx || shoulder) {
        for(int i=0;i<PRINTS;i++) {
          film.cell=(film.cell+PRINTS+dx+shoulder)%PRINTS;
          if (album[film.cell].status==1) break;
        }
        film.screen=CONTACT_SHEET;
        review_frame();
      } else return;
      break;
    case FIELD_NOTES:
      if (b==3 || b==1 || b==0) film.screen=COMPOSE;
      else if (dx || dy || shoulder)
        film.note=(film.note+STUDIES+(dy ? dy*4 : dx ? dx : shoulder))%STUDIES;
      else return;
      break;
  }
  cue(b==1 ? FXBack : FXTurn,.4f,b==1 ? .9f : 1.12f,0);
}
