#pragma once
// The existing per-slot notebook records whether the active pin belongs
// to a recipe or to a build list. Older versions ignore recipe 255.
// A stale sidecar alone can never activate a list on another island.
enum { LIST_VERSION=0x31544c57 };
typedef struct { D version,seed,mode,id,turns,drawing,geometry,sum; } SavedList;
static D list_digest(const SavedList *f) {
  return digest((const U*)f,offsetof(SavedList,sum));
}
static int list_file(char leaf[32],SavedList *f) {
  snprintf(leaf,32,"list-%d.lwb",slot);
  return profile_revision(leaf,f,sizeof *f,LIST_VERSION);
}
static D drawing_key(const Drawing *d) {
  return digest((const U*)&d->form,sizeof d->form);
}
static bool restore_drawing(BuildPin *pin,D index,D key) {
  PlanBook saved;
  if(!index || index>PLAN_SLOTS || !read_plans(&saved)) return false;
  Drawing *d=saved.book.slots+index-1;
  if(!d->form.n || drawing_key(d)!=key) return false;
  pin->drawing=index;
  pin->copy=*d;
  return true;
}
static bool store_kit_pin(void) {
  bool own=personal_kit(kitPin.kit);
  if((!own && !valid_kit(kitPin.kit)) || (unsigned)kitPin.turns>=(own ? 8u : 4u)) return false;
  SavedList old,f={LIST_VERSION,s.seed,s.mode,kit_id(kitPin.kit),kitPin.turns,
                   kitPin.drawing,own ? drawing_key(&kitPin.copy) : 0,0};
  f.sum=list_digest(&f);
  char leaf[32];
  int status=list_file(leaf,&old);
  if(status==UNAVAILABLE) return false;
  if(status==READABLE && !memcmp(&old,&f,sizeof f)) return true;
  return profile_write(leaf,&f,sizeof f);
}
static void load_kit_pin(void) {
  SavedList f;
  char leaf[32];
  if(list_file(leaf,&f)!=READABLE || f.sum!=list_digest(&f) || f.seed!=s.seed ||
     f.mode!=(D)s.mode || f.id>=1u<<20 || f.turns>=8) return;
  Kit k=kit_from(f.id);
  BuildPin pin={.kit=k,.turns=(int)f.turns};
  if(personal_kit(k)) {
    if(restore_drawing(&pin,f.drawing,f.geometry)) kitPin=pin;
  } else if(valid_kit(k) && !f.drawing && !f.geometry && f.turns<4 && unlocked(k.shape))
    kitPin=pin;
}
