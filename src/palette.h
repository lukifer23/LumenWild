#pragma once
static const U paletteTiles[]={
  BOARD,LOG,LEAF,GRASS,DIRT,SAND,
  ROCK,BLOCK,BRICK,CHAR,GLASS,ICE,
  SNOW,WOOL,TILES,JADE,STAR,COPPER,
  LAMP,STEPS,BED,CHEST,ROSE,BEAN
};
enum { BLOCK_COLS=6 };
static void open_palette(void) {
  paletteBack=page;
  openpage(PALETTE);
  int selected=self()->belt[self()->slot];
  for (int i=0;i<LEN(paletteTiles);i++) if (paletteTiles[i]==selected) cur=i;
}
static void build_active(void) {
  builder.on=true;
  end_stroke();
  openpage(PLAY);
  freeze=1;
}
static void leave_build(void) {
  builder.on=false;
  end_stroke();
  pattern=buildTurns=0;
  openpage(PLAY);
  freeze=1;
  msg(self(),"NORMAL CONTROLS   PAUSE R2 FOR BUILDER");
}
static const char *block_source(int id) {
  switch (id) {
    case ICE: case SNOW: return "LOOK HIGH ON FROST RIDGE";
    case GRASS: return "FOUR EARTH AND A SEED";
    case LEAF: return "R2 ON A TREE CANOPY";
    case CHAR: return "MINE BASALT UNDERGROUND";
    case ROSE: return "LOOK UNDER WATER FOR PINK CORAL";
    default: return supply_hint(id);
  }
}
static void palette_action(int dy,int dx,int ok,int back,int tab) {
  if (back) {
    openpage(paletteBack);
    if (page==PLAY) freeze=1;
    return;
  }
  int m=paletteTiles[cur];
  if (tab) {
    palettePlans=true;
    openpage(PLANS);
    cur=pattern;
    if (stocked(m) && construction(m)) planItem=m;
    return;
  }
  if (dx || dy) {
    int i=(cur%BLOCK_COLS+dx+BLOCK_COLS)%BLOCK_COLS;
    int h=LEN(paletteTiles)/BLOCK_COLS;
    int y=(cur/BLOCK_COLS+dy+h)%h;
    cur=i+y*BLOCK_COLS;
    notice[0]=0;
  } else if (ok) {
    if ((s.mode==2 || self()->inv[m]) && use_material(m)) {
      if (required_material(pattern) || !construction(m)) pattern=buildTurns=0;
      build_active();
      msg(self(),"BUILD   SELECT TO EXIT");
    } else warn(material_recipe(m)<0 ? block_source(m) : "EMPTY   Y OPEN RECIPE");
  }
}
static void palette_recipe(void) {
  int id=material_recipe(paletteTiles[cur]);
  if (id<0) { warn(block_source(paletteTiles[cur])); return; }
  paletteReturn=cur;
  openpage(BOOK);
  cur=id;
}
// Turn the actual top and side textures into an isometric sample.
static void sample_block(int x,int y,int m) {
  if (m==BEAN) m=SPROUT;
  for(int i=-32;i<32;i++) {
    int height=(i<0 ? 32+i : 31-i)/2;
    for(int j=-height;j<=height;j++) {
      int u=(2*j+i+32)/8,v=(2*j-i+32)/8;
      pixels[y+j][x+i]=tex[m][1][min(7,u)+8*min(7,v)];
    }
    for (int j=0;j<32;j++) {
      int index=((i+32)%32)/4+8*(7-j/4);
      D c=tex[m][i<0 ? 0 : 2][index];
      pixels[y+1+height+j][x+i]=lit(c,i<0 ? 242 : 187);
    }
  }
}
static void palette_panel(void) {
  Player *p=self();
  int mat=paletteTiles[cur],recipe=material_recipe(mat);
  bool freeBuild=s.mode==2;
  box(0,0,320,240,0x0b1525);
  text(12,11,GOLD,2,"BUILDER");
  text(100,15,TEAL,1,"X PLANS  Y SUPPLY  SEL+R1 MY PLANS");
  panel(10,35,180,149);
  for(int i=0;i<LEN(paletteTiles);i++) {
    int x=16+28*(i%BLOCK_COLS),y=42+35*(i/BLOCK_COLS);
    int m=paletteTiles[i],stock=p->inv[m];
    bool chosen=i==cur;
    box(x,y,27,33,chosen ? GOLD : 0x273957);
    box(x+1,y+1,25,31,chosen ? 0x3a556d : INK);
    icon(x+5,y+4,m,2);
    if (!stock) {
      for (int u=0;u<16;u++) for(int v=0;v<16;v++) {
        D *shade=&pixels[y+4+v][x+5+u];
        *shade=mix(*shade,0x182534,134);
      }
    }
    if (freeBuild) text(x+10,y+23,TEAL,1,"+");
    else text(x+4,y+23,stock ? WHITE : DIM,1,"%3d",stock);
  }
  panel(196,35,114,149);
  text(253-3*(int)strlen(names[mat]),46,freeBuild || p->inv[mat] ? GOLD : DIM,1,"%s",names[mat]);
  sample_block(253,81,mat);
  if (freeBuild) text(225,139,TEAL,1,"UNLIMITED");
  else text(222,139,p->inv[mat] ? TEAL : PINK,1,"PACK   %3d",p->inv[mat]);
  const char *info=recipe>=0 ? "Y RECIPE" : "Y FIND";
  text(253-3*(int)strlen(info),160,WHITE,1,"%s",info);
  text(-1,193,notice[0] ? PINK : TEAL,1,"%s",notice[0] ? notice :
       "L2 BUILD   R2 MINE   LEFT UNDO   RIGHT REDO");
  box(0,209,320,31,0x182a41);
  text(-1,213,WHITE,1,"A USE BLOCK    X PLANS    B CANCEL");
  text(-1,225,GOLD,1,"IN BUILD   Y ROTATE    SELECT EXIT");
}
static bool builder_button(int b) {
  if (page==PAUSED && b==8 && !client && listenfd<0) {
    if (builder.on) leave_build();
    else open_palette();
    return true;
  }
  if (page==PALETTE && b==3) { palette_recipe(); return true; }
  if (page==PLANS && !client && listenfd<0 && (b==4 || palettePlans)) {
    if (b==0 || b==4) {
      select_plan();
      if (page==PLAY) {
        palettePlans=false;
        build_active();
        msg(self(),"BUILD   SELECT TO EXIT");
      }
      return true;
    }
    if (b==1 || b==6) {
      palettePlans=false;
      openpage(PALETTE);
      return true;
    }
  }
  if (!builder.on || page!=PLAY) return false;
  if (b==4) {
    leave_build();
  } else if (b==13 || b==14) {
    builder.request=b==14 ? 1 : -1;
    next.bits=0;
  } else if (b==2) open_palette();
  else if (b==3) {
    if (pattern==SINGLE) msg(self(),"X THEN X FOR BUILD PLANS");
    else {
      buildTurns=(buildTurns+1)%4;
      char label[44];
      snprintf(label,sizeof label,"%s   TURN %d",shapes[pattern],buildTurns*90);
      msg(self(),label);
      self()->ttl=32;
    }
  } else return false;
  return true;
}
static void builder_hud(Player *p) {
  int item=p->belt[p->slot];
  int shape=construction(item) ? pattern : SINGLE;
  box(24,49,272,13,INK);
  box(24,49,2,13,TEAL);
  text(31,52,GOLD,1,"BUILD");
  text(68,52,WHITE,1,"X BLOCKS");
  if (shape) text(127,52,TEAL,1,"Y TURN %3d",buildTurns*90);
  else text(126,52,TEAL,1,"%s",names[item]);
  text(199,52,builder.at ? WHITE : DIM,1,"UNDO %d",builder.at);
  text(248,52,builder.at<builder.used ? WHITE : DIM,1,"REDO %d",builder.used-builder.at);
}
