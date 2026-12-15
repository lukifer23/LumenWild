#pragma once
// Solo, session-local placement history. Keep cells and costs together.
// Undo never restores a player, timer, loot, achievement or earlier world.
enum { BUILD_HISTORY=32 };
typedef struct {
  Hit hit;
  float yaw;
  U face,item,shape,turns,n;
  Design design;
  int cells[PLAN_CELLS];
  U before[PLAN_CELLS],after[PLAN_CELLS],cost[ITEMS];
} Stamp;
typedef struct {
  Stamp stack[BUILD_HISTORY];
  int used,at,request;
  bool on,restoring,held;
  struct {
    bool live;
    int item,axis,plane,last;
    D next;
  } drag;
  unsigned strokes;
} Builder;
static Builder builder;
static void end_stroke(void) {
  builder.held=false;
  builder.drag.live=false;
  builder.request=0;
}
static void close_builder(void) {
  if (builder.on || builder.used) builder=(Builder){0};
}
// Crop growth, cooking and manual changes invalidate a recorded plan.
// A power pulse changes only a switch state, never the underlying part.
static void build_changed(int k) {
  if (builder.restoring) return;
  for(int i=builder.used-1;i>=0;i--) {
    Stamp *r=builder.stack+i;
    for (int n=0;n<r->n;n++) if (r->cells[n]==k) {
      builder.used--;
      if (builder.at>i) builder.at--;
      memmove(r,r+1,(builder.used-i)*sizeof *r);
      break;
    }
  }
}
static int axis_column(int k,int axis) {
  return axis==0 ? k%W : axis==1 ? k/(W*W) : k/W%W;
}
static Stamp before_build(Player *p,Hit h,const Plan *b,int turns) {
  Stamp r={.hit=h,.yaw=p->yaw,.face=world[h.k],.item=p->belt[p->slot],
           .shape=b->shape,.turns=turns,.n=b->n};
  for (int i=0;i<r.n;i++) {
    r.cells[i]=b->cells[i];
    r.before[i]=world[b->cells[i]];
    r.after[i]=b->blocks[i];
  }
  if (s.mode!=2) {
    if (r.shape<GARDEN) r.cost[r.item]=r.n;
    else if (r.shape<PLAN_COUNT) {
      Blueprint recipe=blueprint(r.shape);
      memcpy(r.cost,recipe.cost,sizeof r.cost);
    }
  }
  return r;
}
static void placed_build(Stamp r) {
  if (builder.at==BUILD_HISTORY) {
    memmove(builder.stack,builder.stack+1,(BUILD_HISTORY-1)*sizeof r);
    builder.at--;
  }
  builder.stack[builder.at++]=r;
  builder.used=builder.at;
  builder.strokes++;
  if (!r.shape && construction(r.item)) {
    bool fresh=!builder.drag.live;
    builder.drag.live=true;
    builder.drag.axis=r.hit.side;
    builder.drag.item=r.item;
    builder.drag.plane=axis_column(r.cells[0],r.hit.side);
    builder.drag.last=r.cells[0];
    builder.drag.next=s.tick+(fresh ? 7 : 4);
  } else builder.drag.live=false;
}
static const char *check_history(Player *p,Stamp *r,bool redo) {
  if (nc+r->n>LEN(changes)) return "BUSY   TRY AGAIN";
  for (int i=1;i<ITEMS;i++) {
    int n=p->inv[i]+(redo ? -r->cost[i] : r->cost[i]);
    if (n>999) return "MAKE ROOM IN YOUR PACK FIRST";
    if (n<0) return "NEED THE ORIGINAL MATERIALS";
  }
  for (int i=0;i<r->n;i++) {
    int k=r->cells[i],x=k%W,y=k/(W*W),z=k/W%W;
    if (redo ? world[k]!=r->before[i] :
        resting_material(world[k])!=resting_material(r->after[i])) return "SITE CHANGED";
    if(!redo && r->before[i]!=world[k] && world[k]==SEA) {
      const char *shell=shell_site(x,y,z,x,y,z);
      if(shell) return shell;
    }
    if (!redo && post_guard(k)) return "Y AT POST   CLEAR THE SIGN FIRST";
    if (!redo && desk_owner(k)>=0) return "Y AT COT   SEE GUEST OFF FIRST";
    if (!redo && solid(r->after[i])) {
      // Removing a plank under someone's feet can open a deep drop.
      for (int j=0;j<M;j++) {
        Mob *m=s.crit+j;
        if (visible_mob(m) && in_cell(add(m->pos,v(0,-.12f,0)),body(m),x,y,z))
          return "SOMEONE IS STANDING ON THE BUILD";
      }
      if (in_cell(add(p->pos,v(0,-.12f,0)),traveler(0),x,y,z)) return "STEP OFF THE BUILD FIRST";
      if (r->after[i]==WOOL && bed_owner(paw_tile(x,y+1,z))>=0)
        return "FREE THE GRAZER MAT FIRST";
      if (r->after[i]==BED && p->homeX==x && p->homeY==y+1 && p->homeZ==z)
        return "THIS COT IS YOUR RESPAWN POINT";
    }
  }
  if (redo) {
    if (resting_material(world[r->hit.k])!=resting_material(r->face)) return "RESTORE THE ORIGINAL SURFACE";
    Player view=*p;
    view.yaw=r->yaw;
    view.belt[view.slot]=r->item;
    Blueprint materials;
    Plan b=r->shape==PLAN_COUNT ? design_site(&view,r->hit,&r->design,r->turns,&materials) :
           facing_plan(&view,r->hit,r->shape,r->turns);
    if (b.error) return b.error;
    if (b.n!=r->n || memcmp(b.cells,r->cells,b.n*sizeof(int)) || memcmp(b.blocks,r->after,b.n))
      return "SITE CHANGED";
  }
  return NULL;
}
static void rewind_build(Player *p,bool redo) {
  end_stroke();
  if (!builder.on) return;
  if ((redo && builder.at==builder.used) || (!redo && !builder.at)) {
    msg(p,redo ? "NOTHING TO REDO" : "NO UNCHANGED BUILDS TO UNDO");
    return;
  }
  Stamp *r=&builder.stack[builder.at-!redo];
  const char *problem=check_history(p,r,redo);
  if (problem) { msg(p,problem); return; }
  builder.restoring=true;
  apply_blocks(r->cells,redo ? r->after : r->before,r->n);
  builder.restoring=false;
  for(int i=1;i<ITEMS;i++) p->inv[i]+=redo ? -r->cost[i] : r->cost[i];
  builder.at+=redo ? 1 : -1;
  char line[44];
  snprintf(line,sizeof line,"%s   %d BLOCK%s   %s",redo ? "REDONE" : "UNDONE",
           r->n,r->n==1 ? "" : "S",s.mode==2 ? "CREATIVE" : redo ? "MATERIALS USED" : "MATERIALS RETURNED");
  msg(p,line);
  p->ttl=40;
}
// Holding place only paints a contiguous run on the original face plane.
// Recheck the *current* camera and the new player position before each
// placement. Never turn a held trigger into a trade or an interaction.
static bool repeat_build(Player *p,Hit h) {
  if (!builder.drag.live || !builder.held || p->belt[p->slot]!=builder.drag.item ||
      (int32_t)(s.tick-builder.drag.next)<0 || h.prev<0 || h.k<0 ||
      h.side!=builder.drag.axis || axis_column(h.prev,h.side)!=builder.drag.plane ||
      !construction(world[h.k]) || in_sight(p,h,6)>=0 || s.anglers[0].timer) return false;
  int distance=0;
  for(int i=0;i<3;i++)
    distance+=abs(axis_column(h.prev,i)-axis_column(builder.drag.last,i));
  if (!distance || distance>2) return false;
  Plan b=facing_plan(p,h,SINGLE,0);
  return b.n==1 && !b.error;
}
