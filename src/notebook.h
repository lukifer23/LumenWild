#pragma once
// Presentation preferences are independent of the authoritative island
// format. A stale, damaged or missing notebook never disqualifies a save.
static bool profile_read(const char *leaf,void *out,size_t size) {
  if (!basepath[0]) return false;
  char name[680];
  snprintf(name,sizeof name,"%s/%s",basepath,leaf);
  FILE *f=fopen(name,"rb");
  if (!f) return false;
  bool ok=fread(out,1,size,f)==size && fgetc(f)==EOF && !ferror(f);
  fclose(f);
  return ok;
}
static bool profile_write(const char *leaf,const void *data,size_t size) {
  if (!basepath[0] || (mkdir(basepath,0700) && errno!=EEXIST)) return false;
  char name[680],temp[700];
  snprintf(name,sizeof name,"%s/%s",basepath,leaf);
  snprintf(temp,sizeof temp,"%s.XXXXXX",name);
  int fd=mkstemp(temp);
  if (fd<0) return false;
  size_t done=0;
  while (done<size) {
    ssize_t n=write(fd,(const U *)data+done,size-done);
    if (n<0 && errno==EINTR) continue;
    if (n<=0) break;
    done+=(size_t)n;
  }
  bool ok=done==size && !fsync(fd);
  if (close(fd) || !ok || rename(temp,name)) {
    unlink(temp);
    return false;
  }
  return sync_folder(basepath);
}
#include "lessonbook.h"
enum { NOTEBOOK_VERSION=0x314b424e };
typedef struct { D seed; U mode,route,recipe,used; } Bookmark;
typedef struct { D version,last; Bookmark island[SLOTS]; D hash; } Notebook;
static bool read_notebook(Notebook *book) {
  if (profile_read("journeys",book,sizeof *book) && book->version==NOTEBOOK_VERSION &&
      book->last>0 && book->last<=SLOTS &&
      book->hash==digest((const U *)book,offsetof(Notebook,hash))) return true;
  *book=(Notebook){.version=NOTEBOOK_VERSION};
  return false;
}
static void find_recent(void) {
  Notebook book;
  lastIsland=0;
  if (!basepath[0]) return;
  if (read_notebook(&book) && !empty_slot(basepath,book.last)) {
    lastIsland=book.last;
    return;
  }
  // First run after upgrading. Look at timestamps only. Opening the
  // preview revalidates the actual bytes and still requires confirmation.
  time_t recent=0;
  for (int i=1;i<=SLOTS;i++) {
    char path[650];
    snprintf(path,sizeof path,"%s/isle%d.lw",basepath,i);
    struct stat st;
    if (!lstat(path,&st) && S_ISREG(st.st_mode) && (!lastIsland || st.st_mtime>recent)) {
      recent=st.st_mtime;
      lastIsland=i;
    }
  }
}
static void restore_route(bool fresh) {
  lesson_restore(fresh);
  Player *p=self();
  memset(&journal,0,sizeof journal);
  pinnedRecipe=-1;
  kitPin=(BuildPin){0};
  tracking=!s.won && !s.loss && (s.mode==0 || s.mode==3) ? 3 : 0;
  // A new land opens with a lit trail to its keeper.
  if (fresh && new_land()) tracking=TRACK_PLACE+KEEPER_PLACE;
  if (fresh || slot<1 || slot>SLOTS) return;
  Notebook book;
  if (!read_notebook(&book)) return;
  Bookmark b=book.island[slot-1];
  if (!b.used || b.seed!=s.seed || b.mode!=s.mode || !p->active) return;
  if (b.recipe<=LEN(recipes)) pinnedRecipe=(int)b.recipe-1;
  else if(b.recipe==255 && s.mode!=2) load_kit_pin();
  if (b.route>0 && b.route<3 && s.crit[6].kind!=FARMER) return;
  if (visit_route(b.route)) {
    tracking=visit_open(b.route-VISIT_ROUTE) ? b.route : 0;
    return;
  }
  if (tracks_hollow(b.route)) { tracking=s.hollow.built ? b.route : 0; return; }
  if (shell_route(b.route) && cove_exists(&s,family_route(b.route))) { tracking=b.route; return; }
  if (vault_route(b.route) && has_halls(&s)) { tracking=b.route; return; }
  if (b.route==LINE_ROUTE && has_line(&s)) { tracking=b.route; return; }
  if (outing_route(b.route)) {
    tracking=trip_done(b.route-TRIP_ROUTE) ? 0 : b.route;
    return;
  }
  // Don't point at a different post after a crew member erases and
  // reuses a slot. The original notebook already stored a nonzero flag.
  int post=b.route-TRACK_PLACE-POST_ROUTE;
  if ((unsigned)post<POSTS && b.used!=s.posts[post].edition) return;
  if (b.route>=TRACK_PLACE && (b.route>=TRACK_PLACE+PLACES || !place(b.route-TRACK_PLACE).name)) return;
  tracking=b.route;
}
static bool remember_route(void) {
  if (client || !savefile[0] || slot<1 || slot>SLOTS || diskFault) return true;
  char active[650];
  snprintf(active,sizeof active,"%s/isle%d.lw",basepath,slot);
  if (strcmp(active,savefile)) return true;
  if (!lesson_store()) return false;
  Notebook book;
  bool valid=read_notebook(&book);
  lastIsland=slot;
  if(kitPin.kit.count && !store_kit_pin()) return false;
  Bookmark b={s.seed,s.mode,tracking,kitPin.kit.count ? 255 : pinnedRecipe+1,1};
  int post=tracking-TRACK_PLACE-POST_ROUTE;
  if ((unsigned)post<POSTS) {
    if (s.posts[post].base) b.used=s.posts[post].edition;
    else b.route=0;
  }
  if (valid && (int)book.last==slot && !memcmp(book.island+slot-1,&b,sizeof b)) return true;
  book.last=slot;
  book.island[slot-1]=b;
  book.hash=digest((const U *)&book,offsetof(Notebook,hash));
  return profile_write("journeys",&book,sizeof book);
}
static void quick_world(bool recent) {
  int id=recent ? lastIsland : empty_slot(basepath,slot) ? slot : next_empty(slot);
  if (!id) { warn(recent ? "NO RECENT ISLAND   R1 NEW" : "NO EMPTY SLOTS"); return; }
  slot=id;
  hosting=0;
  if (!recent) { mode=0; newLayout=1+seed%GEOLOGIES; newRules=0; }
  openpage(CREATE);
  if ((recent && occupied<=0) || (!recent && occupied)) {
    warn("SLOT CHANGED   CHECK BEFORE PLAY");
    return;
  }
  cur=recent ? 3 : 1;
}
