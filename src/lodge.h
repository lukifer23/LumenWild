#pragma once
// The player sees one offer with a concrete bill. Only the host changes
// inventories or the registry. Reading the panel never reserves either.
enum { INVITE_IN, GRANT_WISH, SEE_OFF, VISIT_ACTIONS, EXCHANGES=3 };
typedef struct {
  const char *title,*line,*thanks;
  U a,na,b,nb,out,count;
} Wish;
static const Wish wishes[LODGERS][HOME_ORDERS+EXCHANGES]={
  {
    {"RIVER GLASS","THE RIVER LEFT SAND IN MY POCKETS.","JUST ENOUGH TO BLOW A WINDOW.",SAND,2,0,0,GLASS,4},
    {"A RAIN WINDOW","I MISS WATCHING RAINDROPS RACE.","THE LEFT DROP ALWAYS WINS.",GLASS,3,BLOCK,2,TILES,6},
    {"DEEP ENOUGH","WILL YOU HELP ME FLOAT A FISH LAMP?","CAST IN MY WELL.  KEEP TWO FISH.",COPPER,2,GLASS,2,LAMP,3},
    {"SALT GLAZE","I CAN TURN SPARE GLASS INTO CORAL.","LIKE THE REEF AT LOW TIDE.",GLASS,4,ROCK,2,ROSE,3},
    {"WAVE TILES","I FOUND A NEW BLUE FOR MOSAIC.","SAVE ONE FOR A FOUNTAIN.",ROSE,2,BLOCK,2,TILES,5},
    {"POCKET BEACH","HAVE YOU GOT ANY PALE SAND?","THOSE BUBBLES ARE ON PURPOSE.",SAND,4,BOARD,1,GLASS,7}
  },{
    {"BAT OUT OF TUNE","MY OLD FIDDLE LOST A PEG.","TRY A MUSIC BOX WITH THESE.",LOG,2,0,0,BOARD,6},
    {"AFTER DARK","BUILD MY STAGE WITH A BOX AND LIGHT.","MY EARS CAN SEE EVERY NOTE.",MUSIC_BOX,1,LAMP,3,GLASS,5},
    {"A SUNRISE SONG","I WANT TO HEAR A SUNBEAM SING.","TURN THE LAMP TO STOP THE SONG.",COPPER,2,GLASS,2,STAR,1},
    {"BELL METAL","I TRADE COPPER FOR STAGE TILES.","I CAN HEAR THE DIFFERENCE.",TILES,3,BOARD,2,COPPER,2},
    {"CAVE CHOIR","MAY I BORROW A LITTLE LIGHT?","THIS STONE HUMS AT DAWN.",COPPER,3,LAMP,2,STAR,1},
    {"FOOTLIGHTS","MY NEXT SHOW NEEDS A BRICK STAGE.","PUT THESE BY THE STEPS.",BRICK,5,GLASS,1,LAMP,4}
  },{
    {"A RED THREAD","BERRIES MAKE THE BEST RED DYE.","ENOUGH YARN FOR A SOFT PERCH.",BUSH,2,0,0,WOOL,2},
    {"THE READING NEST","A SOFT NOOK FOR MY TRAVEL JOURNAL.","I FOUND A MAP IN THE BACK.",WOOL,2,SHELF,1,TILES,4},
    {"TAILOR OF THE SKY","A LITTLE FLEECE TO LINE A NEW NEST?","ONE NEST.  ROOM FOR A FRIEND.",WOOL,2,TILES,2,BED,1},
    {"BLUE RIBBON","BRING BLUE TILES FOR MY SEWING BOX.","WARM AS A JUNE MORNING.",TILES,3,LOG,2,WOOL,3},
    {"SPARE PILLOW","CAN YOU SPARE A SKEIN AND PLANKS?","PUT THIS BY A BOOKSHELF.",WOOL,1,BOARD,4,BED,1},
    {"PATCHWORK","I AM PATCHING A TORN MAP.","FOLLOW THE GREEN THREAD.",BUSH,4,WOOL,1,JADE,4}
  },{
    {"RAIN BOOTS","I NEED MUD FOR MY TIRED TOES.","SEEDS FOR A LITTLE KITCHEN GARDEN.",DIRT,3,0,0,BEAN,4},
    {"KITCHEN GARDEN","WATER FOUR SUNFRUIT PLANTS NEAR ME.","THEY SMELL BEST RIGHT AFTER RAIN.",SPROUT,4,SEA,4,BRICK,5},
    {"ONE MORE PLACE","A PIE FOR MY LITTLE BROTHER?","USE MY TWO OVENS TO FEED A CROWD.",FOOD,1,FRUIT,1,BEAN,6},
    {"RAINY DAY","I WANT TO PRESERVE THE SUNSHINE.","GOOD FOR A LONG CLIMB.",FRUIT,3,BUSH,1,FOOD,3},
    {"POTTER AT WORK","I CAN FIRE THAT CLAY FOR YOU.","FRESH FROM THE KILN.",DIRT,5,BOARD,1,BRICK,7},
    {"SEED SWAP","I BROUGHT A MEADOW IN A TIN.","THAT PATCH IS ALL YOURS.",BEAN,4,DIRT,2,GRASS,6}
  }
};
static const Wish *guest_wish(int j) {
  D n=s.guests[j].orders;
  return &wishes[j][n<HOME_ORDERS ? n :
    HOME_ORDERS+((n-HOME_ORDERS)%EXCHANGES+hash(s.seed+j)%EXCHANGES)%EXCHANGES];
}

static const char *const wishPlace[LODGERS]={"GLASS","MUSIC BOX","FLEECE","SUNFRUIT PLANT"};
static bool free_cot_level(int k) {
  return valid_cell(k) && world[k]==BED && k>=W*W && k<(H-ROOF_LOW)*W*W;
}
static int ready_room(int k,D *offer) {
  *offer=0;
  if(!valid_cell(k) || world[k]!=BED) return ROOM_COT;
  if(!free_cot_level(k)) return ROOM_ROOF;
  if(cot_owner(k)>=0) return ROOM_CLAIMED;
  int x=k%W,y=k/(W*W),z=k/W%W;
  D cot=paw_id(x,y+1,z);
  int best=ROOM_DESK;
  for(int r=1;r<=ROOM_RANGE;r++)
    for(int oz=-r;oz<=r;oz++) for(int ox=-r;ox<=r;ox++) {
      if(abs(ox)+abs(oz)!=r || !room_furniture(at(x+ox,y,z+oz))) continue;
      D desk=paw_id(x+ox,y+1,z+oz);
      if(desk_owner(tie_index(desk,W))>=0) { best=min(best,ROOM_CLAIMED);continue; }
      int status=room_check((BlockRead){.blocks=world},W,cot,desk);
      if(!status && actor_collision(perch(desk),perchBody,NULL,NULL)) status=ROOM_BUSY;
      if(status<best) { best=status;*offer=desk; }
      if(!status) return ROOM_OK;
    }
  return best;
}
// Include passable doors in UI interactions without letting anyone
// reach a guest, mining face or cot through a wall or another actor.
static int perch_view(Player *p,Hit h,int owner) {
  V o=eyes(p),d=dir(p);
  int j=-1;
  float reach=h.k>=0 && solid(world[h.k]) ? h.t : 6;
  float t=clip_perch(o,d,reach,&j);
  if(j<0 || (h.t<t && trace(o,d,t,BODY_RAY).k>=0) ||
     clip_dock(o,d,t,NULL)<t || clip_players(owner,o,d,t)<t || victim(p,t)>=0) return -1;
  return j;
}
static int guest_in_view(Player *p,Hit h) { return perch_view(p,h,p-s.p); }
// The same physical anchor is quoted when aiming at the cot, at the
// perched guest or at the vault or bookshelf the guest is sitting on.
static int lodge_target(Player *p,Hit h) {
  int seat=p-s.p;
  if(training || p->hp<=0 || s.loss || s.anglers[seat].timer || challenging(seat) ||
     riding(seat) || aloft(seat) || s.far.sailing[seat] || s.far.time[seat]) return -1;
  int j=guest_in_view(p,h);
  if(j>=0) return tie_index(s.guests[j].cot,W);
  if(!valid_cell(h.k)) return -1;
  j=desk_owner(h.k);
  if((j<0 && world[h.k]!=BED) || design_obscured(p,h)) return -1;
  return j<0 ? h.k : tie_index(s.guests[j].cot,W);
}
enum { GARDEN_RANGE=5 };
typedef struct { int first,second; bool done,space; } WishCheck;
// Count furnished blocks in the room and its immediate garden. Crops
// keep counting when they bloom. A box still counts while it plays.
static WishCheck wish_check(Player *p,int j) {
  const Wish *w=guest_wish(j);
  const Lodger *g=s.guests+j;
  WishCheck c={0};
  if(g->orders==1 && g->desk) {
    int x=g->desk&255,y=(int)(g->desk>>16)-1,z=(g->desk>>8)&255;
    for(int h=max(0,y-2);h<=min(H-1,y+4);h++) {
      for(int b=max(0,z-GARDEN_RANGE);b<=min(W-1,z+GARDEN_RANGE);b++) {
        for(int a=max(0,x-GARDEN_RANGE);a<=min(W-1,x+GARDEN_RANGE);a++) {
          int k=idx(a,h,b),m=world[k];
          if(m==BLOOM || m==FRUIT) m=SPROUT;
          if(m==MUSIC_ON) m=MUSIC_BOX;
          if(j==CRESS) {
            if(m==SPROUT && h>0) {
              int soil=world[k-W*W];
              if(soil==DIRT || soil==GRASS) {
                c.first++;
                c.second+=watered(k);
              }
            }
            continue;
          }
          c.first+=m==w->a;
          c.second+=m==w->b;
        }
      }
    }
    c.first=min(c.first,w->na);
    c.second=min(c.second,w->nb);
  } else {
    c.first=s.mode==2 ? w->na : p->inv[w->a];
    c.second=s.mode==2 ? w->nb : p->inv[w->b];
  }
  c.done=c.first>=w->na && c.second>=w->nb;
  c.space=s.mode==2 || p->inv[w->out]<=999-w->count;
  return c;
}
static bool valid_visit(Cmd c) {
  return (unsigned)c.item<LODGERS*VISIT_ACTIONS && c.surface<(D)SZ &&
         c.meeting.revision<0x7ffffffeu && paw_inside(c.meeting.desk,W);
}
static Cmd visit_card(int k,int j,int op,D desk) {
  return (Cmd){.op=HOST_VISIT,.slot=-1,.item=j+op*LODGERS,.surface=(D)k,
               .meeting={s.guests[j].revision,desk}};
}
static void host_visit(Player *p,Cmd c) {
  if(!valid_visit(c)) { msg(p,"CHECK THE ROOM");return; }
  int j=c.item%LODGERS,op=c.item/LODGERS,k=c.surface;
  Lodger *g=s.guests+j;
  if(g->revision!=c.meeting.revision || !free_cot_level(k) ||
     lodge_target(p,aim(p))!=k) { msg(p,"ROOM CHANGED   LOOK AGAIN");return; }
  char line[44];
  if(op==INVITE_IN) {
    D desk=0;
    if(g->cot || ready_room(k,&desk)!=ROOM_OK || desk!=c.meeting.desk) {
      msg(p,"ROOM UNAVAILABLE   Y TO INSPECT");return;
    }
    g->desk=desk;
    g->cot=paw_id(k%W,k/(W*W)+1,k/W%W);
    g->revision++;
    snprintf(line,sizeof line,"%s MOVED IN   Y AT THE COT",lodgerName[j]);
    allmsg(line);
  } else {
    if(!g->desk || g->desk!=c.meeting.desk || tie_index(g->cot,W)!=k) {
      msg(p,"ROOM CHANGED   LOOK AGAIN");return;
    }
    if(op==SEE_OFF) {
      leave_room(g);
      snprintf(line,sizeof line,"%s LEFT   WISHES SAVED",lodgerName[j]);
      allmsg(line);
    } else {
      const Wish *w=guest_wish(j);
      WishCheck got=wish_check(p,j);
      if(!got.done || !got.space) {
        msg(p,!got.done ? "CHECK THE WISH LIST" : "MAKE ROOM FOR THE REWARD");return;
      }
      if(s.mode!=2) {
        if(g->orders!=1) {
          p->inv[w->a]-=w->na;
          if(w->nb) p->inv[w->b]-=w->nb;
        }
        give(p,w->out,w->count);
      }
      g->orders++;
      g->revision++;
      g->recipient=(D)(p-s.p)+1;
      if(g->orders<=HOME_ORDERS) p->score+=g->orders==HOME_ORDERS ? 100 : 25;
      if(g->orders==HOME_ORDERS && friends_home(&s)==LODGERS)
        allmsg("FOUR FRIENDS   INNKEEPER OUTFIT EARNED");
      else if(g->orders==HOME_ORDERS) {
        snprintf(line,sizeof line,"%s GAVE YOU A PLAN   START THEN L1",lodgerName[j]);
        allmsg(line);
      } else if(s.mode==2) msg(p,w->thanks);
      else {
        snprintf(line,sizeof line,"%s   +%d %s",lodgerName[j],w->count,names[w->out]);
        msg(p,line);
      }
    }
  }
  p->mine=0;
  dirty=milestone=true;
}
