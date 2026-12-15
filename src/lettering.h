#pragma once
// Both the prompt and the host require a clear view of the actual
// structure. A guest can edit a shared name only from the post.
static D letter_target(Player *p,Hit h) {
  D base=post_base(h.k);
  if(!base) return 0;
  int id=p-s.p;
  if(!p->active || p->hp<=0 || training || s.loss || riding(id) || aloft(id) || challenging(id) ||
     s.far.sailing[id] || s.far.time[id] || s.anglers[id].timer || design_obscured(p,h) ||
     guide_aim(p)>=0 || turtle_focus(p)>=0 || cast_cell(p,h)>=0) return 0;
  return post_allowed(&s,base) ? base : 0;
}
static bool valid_letter(const Letter *item) {
  const TrailPost *d=&item->draft;
  return item->slot<POSTS && post_base_ok(d->base,W) && valid_ink(d) &&
         (d->name[0] || (!d->color && !d->sign && !d->arrow));
}
static bool sign_post(Player *p,const Letter *item) {
  if(!valid_letter(item)) return false;
  const TrailPost *d=&item->draft;
  TrailPost *b=s.posts+item->slot;
  if(d->revision!=b->revision || d->edition!=b->edition || b->revision==UINT32_MAX ||
     (d->name[0] && b->revision==UINT32_MAX-1) ||
     (b->base ? d->base!=b->base : !d->name[0] || post_index(d->base)>=0) ||
     letter_target(p,aim(p))!=d->base) return false;
  if(!d->name[0]) {
    *b=(TrailPost){.revision=b->revision+1,.edition=b->edition};
    msg(p,"SIGN CLEARED   POST CAN BE MINED");
  } else {
    if(!memcmp(b,d,sizeof *b)) { msg(p,"SIGN UNCHANGED"); return true; }
    U edition=b->base ? b->edition : 1+b->edition%255;
    *b=*d;
    b->edition=edition;
    b->revision++;
    msg(p,"SIGNED   START THEN L2 FOR POSTS");
  }
  dirty=milestone=true;
  return true;
}
