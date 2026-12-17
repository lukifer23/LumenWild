#pragma once
// Opening the lens keeps both the eye and the ray fixed. The effect is
// local to this frame and cannot move a corner or change reach.
static bool wide_draft(void) {
  if (!draftMode || page!=PLAY || down(me) || s.loss) return false;
  D now=millis();
  float amount=desk.lensAt ? limit((now-desk.lensAt)/155.f,0,1) : 1;
  desk.widen=limit(desk.widen+(desk.wide ? amount : -amount),0,1);
  desk.lensAt=now;
  if (!desk.widen) return false;
  set_projection(195.f-98.f*desk.widen*desk.widen*(3-2*desk.widen));
  return true;
}
static char draftHint[72];
static D draftColor;
// For a selection only, dashes describe the hidden edges of the
// volume. Never reveal a block, creature or other object behind a wall.
static void draft_edge(Corner a,Corner b,D color) {
  if(a.z<.25f || b.z<.25f || fmaxf(a.x,b.x)<0 || fminf(a.x,b.x)>=SW ||
     fmaxf(a.y,b.y)<0 || fminf(a.y,b.y)>=SH) return;
  int n=1+(int)fmaxf(fabsf(a.x-b.x),fabsf(a.y-b.y));
  for(int i=0;i<=n;i++) {
    float t=(float)i/n;
    int x=a.x+t*(b.x-a.x),y=a.y+t*(b.y-a.y);
    if ((unsigned)x>=SW || (unsigned)y>=SH) continue;
    bool hidden=((1-t)/a.z+t/b.z)*(depth[y][x]+.062f)<1;
    if (hidden && (i/4)%2) continue;
    pixels[y][x]=mix(pixels[y][x],color,hidden ? 145 : 244);
    if(!hidden) {
      int xx=x+(abs((int)(a.y-b.y))>abs((int)(a.x-b.x)));
      int yy=y+(xx==x);
      if(xx<SW && yy<SH) pixels[yy][xx]=mix(pixels[yy][xx],color,152);
    }
  }
}
static void outline_box(Lens l,V a,V b,D color) {
  Corner points[8];
  for(int i=0;i<8;i++) {
    V pt=v(i&1 ? fmaxf(a.x,b.x)+1 : fminf(a.x,b.x),
           i&2 ? fmaxf(a.y,b.y)+1 : fminf(a.y,b.y),
           i&4 ? fmaxf(a.z,b.z)+1 : fminf(a.z,b.z));
    V d=add(pt,mul(l.eye,-1));
    float z=dot(l.forward,d);
    points[i]=z<.25f ? (Corner){0} :
      (Corner){160+focal*dot(l.right,d)/z,120-focal*dot(l.up,d)/z,z};
    for(int bit=1;bit<=4;bit*=2) if(i&bit) draft_edge(points[i^bit],points[i],color);
  }
}
// Composite the closest ghost surface only once. The model pass uses
// the existing terrain and actor depth, before drawing the player's hand.
static void ghost_rows(Lens l,const Plan *r,int pivot,int first,int end,bool *edge) {
  Slice slice={.first=first,.end=end,.stamp=true};
  l.slice=&slice;
  memset(stampZ+first/8,0,(end-first)/8*sizeof stampZ[0]);
  for(int j=0;j<r->n;j++) {
    int k=r->cells[j];
    V center=v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f);
    D m=terrain_tint(textureStyle,r->blocks[j]);
    D color=r->error ? mix(m,PINK,181) : mix(m,k==pivot ? GOLD : TEAL,k==pivot ? 166 : 84);
    cube(l,upright(center,0),0,0,0,.958f,.958f,.958f,color);
  }
  D outline=r->error ? PINK : TEAL;
  // All ghost samples cover exactly 2x2 pixels. Outline the silhouette
  // even when terrain and the proposed part are the same material.
  bool row[SW/2]={0};
  for(int y=first;y<end;y+=2) {
    bool left=false;
    for(int x=0;x<SW;x+=2) {
      float iz=stampZ[y/8][x/2][(y/2)&3];
      bool cover=iz*depth[y][x]>1;
      if(cover) {
        D ink=stampInk[y/8][x/2][(y/2)&3];
        float t=1/iz;
        for(int i=y;i<=y+1;i++) for(int j=x;j<=x+1;j++) {
          pixels[i][j]=mix(pixels[i][j],ink,y&2 ? 139 : 175);
          depth[i][j]=t;
        }
      }
      if(x && cover!=left) pixels[y][x-!cover]=pixels[y+1][x-!cover]=outline;
      if(y!=first && cover!=row[x/2]) pixels[y-!cover][x]=pixels[y-!cover][x+1]=outline;
      left=row[x/2]=cover;
    }
    if (edge && y==(first ? first : end-2)) memcpy(edge,row,sizeof row);
  }
}
// The block under the crosshair sits at the base of a tall build.
// Balance the bands using the projected areas of visible cells plus
// a constant for compositing each row. No cells are culled here.
static int ghost_split(Lens l,const Plan *r) {
  float area=SW*SH*.5f,mid=area*(SH/2);
  for(int j=0;j<r->n;j++) {
    int k=r->cells[j];
    V v0=v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f);
    V d=add(v0,mul(l.eye,-1));
    float z=dot(l.forward,d);
    if (z<.5f) continue;
    float w=focal/z,x=160+w*dot(l.right,d),y=120-w*dot(l.up,d),a=.65f*w;
    float lo=limit(y-a,0,SH),hi=limit(y+a,0,SH);
    float amount=(hi-lo)*(limit(x+a,0,SW)-limit(x-a,0,SW));
    area+=amount;mid+=amount*.5f*(hi+lo);
  }
  return (int)limit(mid/area+4,8,SH-8)&~7;
}
// Each pass owns complete groups of four 2x2 samples. Only the outline
// at the split needs coverage from both bands after the worker joins.
static struct { Lens l; const Plan *plan; int pivot,split; bool edge[SW/2]; } stampJob;
static void ghost_bottom(void) {
  ghost_rows(stampJob.l,stampJob.plan,stampJob.pivot,stampJob.split,SH,stampJob.edge);
}
static void ghost_build(Lens l,const Plan *r,int pivot) {
  if (!r->n) return;
  if (worker && r->n>=8) {
    bool above[SW/2];
    int split=ghost_split(l,r);
    stampJob.split=split;
    stampJob.l=l; stampJob.plan=r; stampJob.pivot=pivot;
    rowJob=ghost_bottom;
    SDL_SemPost(begin_rows);
    ghost_rows(l,r,pivot,0,split,above);
    SDL_SemWait(rows_done);
    rowJob=NULL;
    for(int i=0;i<SW/2;i++) if (above[i]!=stampJob.edge[i]) {
      int y=split-!stampJob.edge[i];
      pixels[y][2*i]=pixels[y][2*i+1]=r->error ? PINK : TEAL;
    }
  } else ghost_rows(l,r,pivot,0,SH,NULL);
  V q=v(pivot%W,pivot/(W*W),pivot/W%W);
  outline_box(l,q,q,r->error ? PINK : GOLD);
}
static void draft_scene(Player *cam) {
  Player *p=self();
  Hit h=aim(p);
  Lens l=lens(cam);
  draftColor=TEAL;
  if (draftMode==STAMP_PLAN) {
    Blueprint b;
    Plan r=design_site(p,h,&desk.copy.form,desk.face,&b);
    if (design_obscured(p,h)) { r.error="SOMEONE IS IN THE WAY"; r.missing=r.obstacle=0; }
    if (r.error) draftColor=PINK;
    ghost_build(l,&r,h.prev);
    if(r.error) plan_problem(&r,draftHint,sizeof draftHint);
    else snprintf(draftHint,sizeof draftHint,"L2 PLACE   %d BLOCK%s   %d DEG%s",r.n,r.n==1 ? "" : "S",(desk.face&3)*90,desk.face&4 ? "   MIRROR" : "");
    return;
  }
  if (draftMode==BOX_MARK) {
    Design form;
    const char *reason=copy_design(desk.a,desk.b,&form);
    if (reason) draftColor=PINK;
    outline_box(l,desk.a,desk.b,draftColor);
    outline_box(l,desk.a,desk.a,GOLD);
    outline_box(l,desk.b,desk.b,WHITE);
    if(reason) snprintf(draftHint,sizeof draftHint,"%s",reason);
    else snprintf(draftHint,sizeof draftHint,"%d X %d X %d    %d / 60 BLOCKS    Y REVIEW",
       1+abs((int)(desk.b.x-desk.a.x)),1+abs((int)(desk.b.y-desk.a.y)),
       1+abs((int)(desk.b.z-desk.a.z)),form.n);
  } else {
    bool ok=h.k>=0 && !design_obscured(p,h);
    if(ok) {
      V q=v(h.k%W,h.k/(W*W),h.k/W%W);
      outline_box(l,q,q,GOLD);
    }
    snprintf(draftHint,sizeof draftHint,"%s",ok ? "L2 FIRST CORNER" : "AIM AT A BLOCK ON YOUR BUILD");
  }
}
static void drafting_hud(Player *p) {
  bool wide=desk.widen>.6f;
  if (!wide || p->hurt || p->hp<6 || p->food<=2) vitals(p);
  if (!wide) { compass(p); sundial(p); side_readout(); }
  reticle(p,aim(p),-1,false,centerPixel);
  if (diskFault || writer.thread) {
    plate(5,32,68,13,0x678bab);
    text(9,35,diskFault ? PINK : GOLD,1,"%s",diskFault ? "SAVE ERROR" : "SAVING...");
  }
  if(s.anglers[me].airUsed) {
    char line[24];
    snprintf(line,sizeof line,"AIR %d",(AIR_TICKS-s.anglers[me].airUsed+29)/30);
    caption(32,WHITE,line);
  }
  if (!p->ttl || draftColor!=PINK) caption(wide ? 174 : 49,draftColor,draftHint);
  if (p->ttl) caption(wide ? 158 : 174,WHITE,p->note);
  plate(7,193,306,43,0x577991);
  if(draftMode==STAMP_PLAN) {
    text(15,199,GOLD,1,"%02d  %s",personalSlot+1,drawing_title(&desk.copy));
    text(173,199,TEAL,1,"Y TURN   SEL+R1 MIRROR");
    text(-1,211,WHITE,1,"%s",builder.on ? "LEFT UNDO   RIGHT REDO   X MY PLANS" : "X MY PLANS   SPENDS YOUR OWN MATERIALS");
    text(-1,224,DIM,1,"L2 PLACE   HOLD R2 WIDE   SELECT EXIT");
  } else if (draftMode==BOX_MARK) {
    text(-1,199,GOLD,1,"L2 OTHER CORNER   SEL+R1 RESET   Y REVIEW");
    text(-1,211,WHITE,1,"D-PAD ADJUST   L1 LOWER   R1 RAISE");
    text(-1,224,DIM,1,"X MY PLANS   HOLD R2 WIDE   SELECT EXIT");
  } else {
    text(-1,199,GOLD,1,"CAPTURE   L2 MARK A CORNER");
    text(-1,211,WHITE,1,"8 PER SIDE   UP TO 60 BLOCKS");
    text(-1,224,DIM,1,"X MY PLANS   HOLD R2 WIDE   SELECT EXIT");
  }
}
