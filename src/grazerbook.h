#pragma once
// The Atlas can show a live portrait at any distance. Orders, trades
// and names always require the animal still in front of this player.
enum { SHOW_DEN=CARE_ACTIONS };
typedef struct {
  int id,token,collar,count,op[CARE_ACTIONS];
  bool remote,tips,zoom,outing;
  char old[ISLE_NAME];
} Paddock;
static Paddock pasture;
static void grazer_open(int i,bool remote) {
  const Bond *b=s.herd+i;
  bool trip=page==OUTINGS || (page==COMPANIONS && pasture.outing);
  pasture=(Paddock){.outing=trip,.id=i,.token=care_request(i,0,0),.remote=remote,
                     .collar=b->collar,.zoom=chartZoom};
  int *line=pasture.op;
  if (!remote && lead_free(me,i)) {
    if (!b->order) *line++=BEFRIEND;
    else {
      if (b->gifts) *line++=TAKE_WOOL;
      if (b->order==POINTING) *line++=OPEN_CACHE;
      else if (b->order!=SEARCHING && b->walked==TRAIL_FULL) *line++=SEEK_CACHE;
      *line++=b->keeper==me+1 ? WAIT_HERE : LEAD;
      *line++=CHANGE_COLLAR;
      if (b->home && b->order!=AT_HOME) *line++=GO_HOME;
      if (!b->home) *line++=mat_here(self()) ? SET_MAT : SHOW_DEN;
      else if (mat_here(self()) && mat_here(self())!=b->home) *line++=SET_MAT;
      *line++=FEED_BERRY;
      if (b->home) *line++=FORGET_MAT;
    }
  }
  pasture.count=line-pasture.op;
  openpage(COMPANIONS);
  cue(FXTurn,.49f,1.22f,0);
  freeze=1;
}
// Keep L1/R1 order for the courts and ports. A single trigger on
// the Atlas opens the closest follower first, then other friends,
// then the nearest wild grazer. No order is sent from here.
static void atlas_herd(void) {
  if (page!=MAP || cur || marking || mineMap || s.loss || down(me)) return;
  int selected=selectedPlace-HERD_ROUTE;
  if (!grazer_id(selected)) selected=trip_grazer();
  if (grazer_id(selected)) grazer_open(selected,true);
}
static bool herd_outing(int i) {
  return pasture.outing && !trip_done(TRIP_FRIEND) && trip_grazer()==i;
}
static void grazer_close(bool resume) {
  if (!resume && pasture.outing) {
    openpage(OUTINGS);
    cur=TRIP_FRIEND;
    freeze=1;
    return;
  }
  openpage(!resume && pasture.remote ? MAP : PLAY);
  if (page==MAP) {
    selectedPlace=grazer_id(pasture.id) ? HERD_ROUTE+pasture.id : CAMP;
    chartZoom=pasture.zoom; mineMap=false;
  }
  freeze=1;
}
static bool grazer_changed(void) {
  int i=pasture.id;
  return !grazer_id(i) || pasture.token!=care_request(i,0,0) ||
         !lead_free(me,i) || paw_focus(self())!=i;
}
static void finish_pet_name(const char *name) {
  int i=pasture.id;
  if (!*name) { warn("ENTER A NAME   X TO TRY AGAIN"); return; }
  if (!strcmp(name,pasture.old)) return;
  if (!grazer_changed() && !strcmp(pasture.old,s.herd[i].name)) {
    if (client) {
      packet[16]=i;
      memcpy(packet+17,pasture.old,ISLE_NAME);
      memcpy(packet+17+ISLE_NAME,name,ISLE_NAME);
      enqueue(peers,wrap(PET_NAME_PACKET,1+2*ISLE_NAME));
      warn("NAME SENT TO HOST");
      return;
    }
    if (name_grazer(self(),i,pasture.old,name)) {
      cue(FXChink,.48f,1.07f,0);
      return;
    }
  }
  warn("GRAZER CHANGED   B BACK AND AIM AGAIN");
}
static bool grazer_button(int key) {
  if (page!=COMPANIONS) {
    if (key!=3 || training || sky.active || s.loss || down(me)) return false;
    if (page==MAP && !cur && !marking && !mineMap && grazer_id(selectedPlace-HERD_ROUTE)) {
      grazer_open(selectedPlace-HERD_ROUTE,true);
      return true;
    }
    if (page!=PLAY || builder.on || draftMode || s.far.time[me] || talk_target()>=0) return false;
    int i=paw_focus(self());
    if (i<0) return false;
    grazer_open(i,false);
    return true;
  }
  int i=pasture.id;
  if (s.loss || down(me) || key==6 || key==4) { grazer_close(true); return true; }
  notice[0]=0;
  if (key==1 && !pasture.tips) { grazer_close(false); return true; }
  if (key==1 || key==3) {
    pasture.tips=!pasture.tips;
    cue(FXTurn,.42f,.95f,0);
    return true;
  }
  if (pasture.tips) return true;
  if (pasture.remote) {
    if (key==9 || key==10 || (key>=11 && key<=14)) {
      int dir=key==9 || key==11 || key==13 ? -1 : 1;
      for(int n=1;n<=HERD;n++) {
        int j=(i+dir*n+HERD)%HERD;
        if (grazer_id(j)) { grazer_open(j,true); break; }
      }
    } else if ((key==0 || key==2) && grazer_id(i)) {
      int route=TRACK_PLACE+HERD_ROUTE+i;
      if (herd_outing(i)) select_outing(TRIP_FRIEND);
      else tracking=route==tracking ? 0 : route;
      grazer_close(true);
      cue(FXChink,.45f,tracking ? 1.24f : .86f,0);
    }
    return true;
  }
  if (!pasture.count) return true;
  const Bond *b=s.herd+i;
  int op=pasture.op[cur];
  if (key==11 || key==12) {
    cur=(cur+pasture.count+(key==11 ? -1 : 1))%pasture.count;
    cue(FXClick,.43f,1+.04f*cur,0);
  } else if ((key==13 || key==14 || key==9 || key==10) && op==CHANGE_COLLAR) {
    pasture.collar=(pasture.collar+COLLARS+(key==13 || key==9 ? -1 : 1))%COLLARS;
    cue(FXClick,.47f,.99f+.065f*pasture.collar,0);
  } else if (key==0 || (key==2 && b->order)) {
    if (!key && op==SHOW_DEN) {
      openpage(PLANS);
      cur=GRAZER_DEN;
      previewTurns=0;
      cue(FXTurn,.5f,1,0);
      return true;
    }
    if (grazer_changed()) { warn("GRAZER MOVED   B BACK AND AIM AGAIN"); return true; }
    if (key==2) {
      entry=(Inscription){.origin=COMPANIONS,.row=cur};
      memcpy(entry.name,b->name,ISLE_NAME);
      memcpy(pasture.old,b->name,ISLE_NAME);
      openpage(NAME_ENTRY);
    } else {
      if ((op==BEFRIEND || op==FEED_BERRY) && !self()->inv[BUSH] && s.mode!=2)
        warn("BRING ONE BERRY   R2 MINE A BUSH");
      else if (op==SET_MAT && !mat_here(self())) warn("STAND ON FLEECE AND FACE YOUR GRAZER");
      else if (op==FEED_BERRY && s.crit[i].wait) warn("RESTING   WAIT FOR THE TIMER");
      else if (op==CHANGE_COLLAR && pasture.collar==b->collar) warn("LEFT RIGHT TO CHANGE THE COLOUR");
      else {
        int request=care_request(i,op,op==CHANGE_COLLAR ? pasture.collar : 0);
        grazer_close(true);
        sendop(CARE,request);
      }
    }
  }
  return true;
}
