#pragma once
// A marker attaches to the same board, board, lamp stack as a Trail
// Post plan. No invisible helper block or alternate collision surface.
enum { LETTER_PACKET=7 };
typedef struct { D slot; TrailPost draft; } Letter;
static bool have_posts(const State *t) {
  for(int i=0;i<POSTS;i++) if(t->posts[i].revision) return true;
  return false;
}
static bool post_base_ok(D base,int width) {
  return paw_inside(base,width) && base>>16<=H-3;
}
static int post_bottom(D base,int width) {
  return (base&255)+((base>>8)&255)*width+(base>>16)*width*width;
}
static bool post_stack(BlockRead map,D base,int w) {
  if(!post_base_ok(base,w)) return false;
  int k=post_bottom(base,w);
  return final_block(map,k)==BOARD && final_block(map,k+w*w)==BOARD && final_block(map,k+2*w*w)==LAMP;
}
static bool valid_ink(const TrailPost *m) {
  return m->color<POST_COLORS && m->sign<POST_SIGNS && m->arrow<POST_WAYS && name_ok(m->name);
}
static bool post_allowed(const State *t,D base) {
  if(!post_base_ok(base,side_of(t))) return false;
  int x=base&255,z=(base>>8)&255,y=base>>16;
  for(int j=0;j<3;j++)
    if((has_halls(t) && hall_site(x,y+j,z)) || (t->under.built && under_cell(x,y+j,z)!=255) || port_of(t,x,y+j,z)>=0) return false;
  return true;
}
static bool valid_posts(const State *t) {
  for(int i=0;i<POSTS;i++) {
    const TrailPost *a=t->posts+i;
    if(!valid_ink(a) || (!!a->edition!=!!a->revision)) return false;
    // Signing or clearing costs one revision. The edition advances
    // only on a new sign, including after its former post was cleared.
    if(a->revision && a->revision<(D)(2*a->edition-(a->base!=0))) return false;
    if(!a->base) {
      if(a->name[0] || a->color || a->sign || a->arrow) return false;
      continue;
    }
    if(!a->name[0] || !a->revision || a->revision==UINT32_MAX || !post_allowed(t,a->base)) return false;
    for(int j=0;j<i;j++) if(t->posts[j].base==a->base) return false;
  }
  return true;
}
static bool valid_post_sites(const State *t,BlockRead map) {
  for(int i=0;i<POSTS;i++) {
    D base=t->posts[i].base;
    if(base && !post_stack(map,base,side_of(t))) return false;
  }
  return true;
}
static bool posts_continue(const State *t) {
  for(int i=0;i<POSTS;i++) {
    const TrailPost *a=t->posts+i,*b=s.posts+i;
    if(a->revision<b->revision) return false;
    D edits=a->revision-b->revision;
    if(!edits) {
      if(memcmp(a,b,sizeof *a)) return false;
      continue;
    }
    // A packet may cover several writes. Moving a name between
    // locations still requires a clear followed by a new edition.
    int starts=a->edition-b->edition;
    if(starts<0 || (!starts && (!b->base || (a->base && a->base!=b->base)))) starts+=255;
    if(starts && edits<(D)(2*starts+(b->base!=0)-(a->base!=0))) return false;
  }
  return true;
}
static int post_index(D base) {
  if(base) for(int i=0;i<POSTS;i++) if(s.posts[i].base==base) return i;
  return -1;
}
static int vacant_post(void) {
  int best=-1;
  for(int i=0;i<POSTS;i++) if(!s.posts[i].base && s.posts[i].revision<UINT32_MAX-1 &&
      (best<0 || s.posts[i].revision<s.posts[best].revision)) best=i;
  return best;
}
static D post_base(int k) {
  if(!valid_cell(k) || (world[k]!=BOARD && world[k]!=LAMP)) return 0;
  int x=k%W,z=k/W%W,y=k/(W*W);
  for(int n=world[k]==LAMP ? 2 : 0;n<3;n++) {
    D base=paw_tile(x,y-n,z);
    if(post_stack((BlockRead){.blocks=world},base,W)) return base;
  }
  return 0;
}
static bool post_guard(int k) {
  return post_index(post_base(k))>=0;
}
