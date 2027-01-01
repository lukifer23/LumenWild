#pragma once
// New world drafts stay off disk until Play. Existing islands can be
// renamed by the owner while open. Neither operation changes a file path.
typedef struct {
  char name[ISLE_NAME];
  D key;
  int origin,row,letter,digit;
  bool number;
} Inscription;
static Inscription entry;
static void finish_pet_name(const char *name);
static void finish_post_name(const char *title);
static const int decimal[]={100000,10000,1000,100,10,1};
static void start_inscription(void) {
  bool live=page==CREW && !client && !copyTo && savefile[0];
  if (!live && (page!=CREATE || occupied)) return;
  entry=(Inscription){.origin=page,.row=cur,.key=live ? s.seed : seed};
  memcpy(entry.name,live ? s.name : newName,ISLE_NAME);
  openpage(NAME_ENTRY);
}
static void title_record(void) {
  entry=(Inscription){.origin=STUDIO,.row=cur};
  openpage(NAME_ENTRY);
}
static void write_glyph(char c) {
  int n=strlen(entry.name);
  if (n>=ISLE_NAME-1 || (c==' ' && (!n || entry.name[n-1]==' '))) return;
  if (c==' ' || strchr(nameKeys,c)) entry.name[n]=c;
}
static void seed_figure(int figure) {
  int scale=decimal[entry.digit];
  entry.key=entry.key-entry.key/scale%10*scale+figure*scale;
}
static void finish_inscription(bool accept) {
  // Keep World Select's original snapshot token. Launch revalidates under lock.
  page=entry.origin;
  cur=entry.row;
  notice[0]=0;
  if (!accept) return;
  int n=strlen(entry.name);
  if (n && entry.name[n-1]==' ') entry.name[n-1]=0;
  if (!name_ok(entry.name)) return;
  if (page==POST_DESK) { finish_post_name(entry.name); return; }
  if (page==COMPANIONS) { finish_pet_name(entry.name); return; }
  if (page==STUDIO) { store_record(entry.name);return; }
  if (page==BELTS) { name_belt(entry.name);return; }
  if (page==MY_PLANS) { rename_drawing(entry.name); return; }
  if (page==CREATE) {
    memcpy(newName,entry.name,sizeof newName);
    seed=entry.key;
  } else if (!client && savefile[0] && strcmp(s.name,entry.name)) {
    memcpy(s.name,entry.name,sizeof s.name);
    dirty=milestone=true;
    warn("NAME CHANGED   CHECK SAVE STATUS");
  }
}
static void inscription_button(int b) {
  if (b==1 || b==6) { finish_inscription(b==6); return; }
  if (b==9 || b==10) {
    if (entry.origin==CREATE) entry.number=!entry.number;
    return;
  }
  if (entry.number) {
    if (b==0 || b==13 || b==14)
      entry.digit=(entry.digit+(b==13 ? 5 : 1))%6;
    else if (b==11 || b==12)
      seed_figure((entry.key/decimal[entry.digit]+(b==11 ? 1 : 9))%10);
    else if (b==3) { entry.key=hash(millis()+entry.key)%1000000; entry.digit=0; }
    else if (b==2) { entry.key=0; entry.digit=0; }
    return;
  }
  if (b==0) write_glyph(nameKeys[entry.letter]);
  else if (b==3) write_glyph(' ');
  else if (b==2 && *entry.name) entry.name[strlen(entry.name)-1]=0;
  else if (b==11 || b==12) entry.letter=(entry.letter+(b==11 ? 30 : 10))%40;
  else if (b==13 || b==14) entry.letter=entry.letter/10*10+(entry.letter+(b==13 ? 9 : 1))%10;
}
static void inscription_key(SDL_Scancode k) {
  if (k==SDL_SCANCODE_RETURN || k==SDL_SCANCODE_KP_ENTER) inscription_button(6);
  else if (k==SDL_SCANCODE_ESCAPE) inscription_button(1);
  else if (k==SDL_SCANCODE_TAB || k==SDL_SCANCODE_LEFTBRACKET || k==SDL_SCANCODE_RIGHTBRACKET)
    inscription_button(10);
  else if (k==SDL_SCANCODE_BACKSPACE) inscription_button(2);
  else if (k==SDL_SCANCODE_SPACE) inscription_button(3);
  else if (k>=SDL_SCANCODE_RIGHT && k<=SDL_SCANCODE_UP)
    inscription_button((int[]){14,13,12,11}[k-SDL_SCANCODE_RIGHT]);
  else if (k>=SDL_SCANCODE_1 && k<=SDL_SCANCODE_0) {
    int d=k==SDL_SCANCODE_0 ? 0 : k-SDL_SCANCODE_1+1;
    if (entry.number) {
      seed_figure(d);
      entry.digit=(entry.digit+1)%6;
    } else write_glyph('0'+d);
  } else if (!entry.number) {
    if (k>=SDL_SCANCODE_A && k<=SDL_SCANCODE_Z) write_glyph('A'+k-SDL_SCANCODE_A);
    if (k==SDL_SCANCODE_MINUS) write_glyph('-');
    if (k==SDL_SCANCODE_PERIOD) write_glyph('.');
    if (k==SDL_SCANCODE_EQUALS) write_glyph('+');
  }
}
static void inscription_panel(void) {
  box(0,0,SW,SH,0x0b1426);
  bool post=entry.origin==POST_DESK;
  bool record=entry.origin==STUDIO,belt=entry.origin==BELTS,plan=entry.origin==MY_PLANS,pet=entry.origin==COMPANIONS;
  text(12,11,GOLD,2,"%s",post ? "POST NAME" : record ? "RECORD NAME" : belt ? "BELT NAME" : pet ? "GRAZER NAME" : plan ? "PLAN NAME" : entry.number ? "WORLD SEED" : "ISLAND NAME");
  if (!pet && !post) text(238,14,TEAL,1,"SLOT   %02d",record ? collection.row+1 : belt ? rack.dest+1 : plan ? personalSlot+1 : slot);
  box(10,34,300,1,0x3d6175);
  if (entry.number) {
    shoreline_preview(16,57,entry.key,newLayout);
    for (int i=0;i<6;i++) {
      int x=138+i*28,d=entry.key/decimal[i]%10;
      bool lit=entry.digit==i;
      box(x,67,25,36,lit ? TEAL : 0x1f3048);
      text(x+7,78,lit ? INK : WHITE,2,"%d",d);
      if (lit) {
        for (int j=0;j<5;j++) {
          box(x+12-j,56+j,j*2+1,1,GOLD);
          box(x+12-j,112-j,j*2+1,1,GOLD);
        }
      }
    }
    text(141,128,WHITE,1,"%s",island_name(entry.key));
    text(141,144,DIM,1,"%s",newLayout ? isles[newLayout-1] : "COMPACT ISLAND");
    text(-1,177,GOLD,1,"LEFT RIGHT DIGIT   UP DOWN CHANGE   A NEXT");
    text(-1,192,DIM,1,"Y RANDOM SEED   X ZERO   L1 R1 NAME");
  } else {
    int n=strlen(entry.name);
    box(14,45,291,31,0x192e48);
    text(25,54,n ? WHITE : DIM,2,"%s",n ? entry.name : record ? "UNTITLED" : pet ? "ENTER A NAME" : belt ? "CUSTOM BELT" : plan ? "CUSTOM PLAN" : island_name(entry.key));
    if (n && n<15) box(25+12*n,53,2,15,TEAL);
    text(264,58,n==15 ? GOLD : DIM,1,"%2d/15",n);
    for(int j=0;j<40;j++) {
      int x=16+j%10*29,y=84+j/10*21;
      bool chosen=entry.letter==j;
      box(x,y,26,19,chosen ? TEAL : 0x1d304c);
      text(x+8,y+3,chosen ? INK : WHITE,2,"%c",nameKeys[j]);
    }
    text(-1,177,GOLD,1,"%s",pet || post ? "A ADD   X DELETE   Y SPACE" : "A ADD   X DELETE   Y SPACE   BLANK FOR DEFAULT");
    text(-1,192,DIM,1,"%s",post ? "USE UP TO 15 LETTERS   START TO APPLY" : pet ? "THIS GRAZER IS SHARED BY YOUR CREW" : plan || belt || record ? "LOCAL TO THIS DEVICE   ALL WORLDS" : entry.origin==CREATE ? "L1 R1 EDIT THE SIX DIGIT SEED" :
                                             "NAME FOLLOWS THE WORLD AND NEW COPIES");
  }
  box(0,207,SW,33,0x172b41);
  harbor_button(59,218,"START","APPLY",TEAL);
  harbor_button(186,218,"B","CANCEL",PINK);
}

static void select_line(int i,const char *label,const char *value,bool editable) {
  int y=49+i*22;
  bool marked=i==cur;
  D accent=editable ? TEAL : DIM;
  box(149,y,161,20,marked ? 0x25455a : 0x12253c);
  if (marked) box(149,y,3,20,accent);
  text(158,y+6,marked ? GOLD : editable ? WHITE : DIM,1,"%s",label);
  text(303-6*strlen(value),y+6,accent,1,"%s",value);
}
static void world_select(void) {
  bool fresh=occupied==0,saved=occupied>0;
  D key=saved ? info.seed : seed;
  int group=saved ? info.far.layout : newLayout;
  char line[42];
  const char *name=saved ? info.name : newName;
  box(0,0,SW,SH,0x0b1526);
  text(11,10,GOLD,2,"%s",hosting ? "HOST WORLD" : "WORLD SELECT");
  text(198,13,hosting ? PINK : TEAL,1,"%s",hosting ? "TRUSTED LINKS ONLY" :
        fresh ? "CREATE YOUR ISLAND" : saved ? "CONTINUE A JOURNEY" : "UNREADABLE SAVE");
  box(10,31,300,1,0x3b5771);
  text(12,37,saved || fresh ? WHITE : PINK,1,"%s",!fresh && !saved ? "SLOT PROTECTED" :
       *name ? name : saved ? home_name(&info) : land_title(key));
  if (fresh || saved) text(157,37,DIM,1,"%s   %s",group ? "256 X 256" : "128 X 128",
                           group ? isles[group-1] : "ONE ISLAND");
  if (saved) {
    panel(9,49,134,134);
    for(int y=0;y<128;y++) memcpy(&pixels[y+52][12],slotMap[y],sizeof slotMap[y]);
    V q=info.p[0].pos;
    int scale=side_of(&info)/128,x=12+fl(q.x)/scale,y=52+fl(q.z)/scale;
    box(x-3,y-3,7,7,INK); box(x-2,y-2,5,5,WHITE); box(x-1,y-1,3,3,PINK);
    text(12,189,DIM,1,"X%d  Y%d  Z%d",fl(q.x),fl(q.y),fl(q.z));
  } else if (fresh) {
    shoreline_preview(21,53,key,group);
    text(14,169,TEAL,1,"%s",*name ? land_title(key) : newLand ? "THREE COLD BEACONS" : "4 STAR COURTS");
    text(14,182,DIM,1,"%s",group ? "9 TRIALS   3 SKY PORTS" : "2 VILLAGES");
  } else {
    panel(9,49,134,134);
    icon(55,84,CHEST,5);
    text(26,143,PINK,1,"SAVE KEPT IN PLACE");
  }
  snprintf(line,sizeof line,"< %02d >",slot);
  select_line(0,"SLOT  L1 R1 +9",line,true);
  select_line(1,"MODE",fresh || saved ? modes[saved ? info.mode : mode] : "-",fresh);
  snprintf(line,sizeof line,"%06u",key);
  select_line(2,fresh ? "SEED   A ROLL" : "SEED",fresh || saved ? line : "-",fresh);
  if (fresh) {
    snprintf(line,sizeof line,"< %s >",land_title(key));
    select_line(3,"LAND",line,true);
  }
  select_line(fresh ? 4 : 3,hosting ? "HOST WORLD" : saved ? "RESUME WORLD" : "PLAY WORLD",saved || fresh ? "A" : "LOCKED",saved || fresh);
  if (saved) {
    text(152,144,occupied==PRIMARY ? GOLD : PINK,1,"%s   DAY %d",occupied==PRIMARY ?
         info.loss ? "ENDED" : info.won ? "RESTORED" : slot_state() : slot_state(),min(info.days,99999)+1);
    text(152,158,WHITE,1,"%s   HP %d",saved_area(&info),info.p[0].hp);
    text(152,172,TEAL,1,"SEALS %d/4  SCORE %d",info.seals,info.p[0].score);
    if(info.cloud.run[0].isle) {
      int kind=coast_kind(info.far.layout,info.cloud.run[0].isle-1);
      text(152,186,GOLD,1,"%s   %d/3 LIGHTS",ports[kind].name,three_count(info.cloud.run[0].marks));
    } else if(info.cloud.site[0]) text(152,186,DIM,1,"TOWERS %d/3    PORTS %d/3",three_count(info.far.lights),three_count(info.cloud.won));
    else text(152,186,DIM,1,"FISH %d   PLANKS %d",info.anglers[0].fish,info.p[0].inv[BOARD]);
  } else if (fresh) {
    const char *aim[]={"RESTORE THE DAWN","EXPLORE AT YOUR PACE","BUILD WITHOUT LIMITS","RESTORE THE DAWN"};
    const char *rule[]={"HUNGER AND NIGHT WISPS","NO HUNGER OR WISPS","FLIGHT AND FULL PACK","TIME LIMIT   3 DAYS"};
    text(152,163,GOLD,1,"%s",aim[mode]);
    text(152,175,WHITE,1,"%s",rule[mode]);
    text(152,190,TEAL,1,"X WORLD SIZE AND RULES");
  } else text(155,152,PINK,1,"CHOOSE A DIFFERENT SLOT");
  box(0,204,SW,36,0x112941);
  if (notice[0]) text(-1,210,!strcmp(notice,"COPIED - ORIGINAL UNCHANGED") ? TEAL : PINK,1,"%s",notice);
  else if (fresh && coach.pending && mode==1) text(-1,210,GOLD,1,"LEARN TO PLAY   A ON PLAY STARTS THE LESSONS");
  else if (fresh) text(-1,210,GOLD,1,"SELECT NAME / SEED   Y ISLANDS");
  else text(-1,210,GOLD,1,"%s",saved ? available_trails(&info) ? "Y ISLANDS   X COPY AND ADD TRAILS" :
       !has_halls(&info) && info.crit[WEST_MOTH].kind==MOTH ? "Y ISLANDS   X COPY   R2 ADD VAULTS" : "Y ISLANDS   X COPY   RENAME IN CREW" : "Y BROWSE ISLANDS");
  text(-1,225,WHITE,1,"%s",fresh ? "LEFT RIGHT CHANGE    A SELECT    B BACK" :
                                  "LEFT RIGHT SLOT    A SELECT    B BACK");
}
