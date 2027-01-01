#pragma once
#include "restore.h"
#include "vaultcopy.h"
#include "mooncopy.h"
#include "undercopy.h"
#include "raidcopy.h"
enum { ISLAND_ROWS=9, SLOT_GROUP=2*ISLAND_ROWS, SLOTS=5*SLOT_GROUP };
// Preserve left/right wrap and the +9 shortcut within each 18-slot group.
static int adjacent_slot(int id,int delta) {
  int start=(id-1)/SLOT_GROUP*SLOT_GROUP;
  return start+1+(id-1-start+delta+SLOT_GROUP)%SLOT_GROUP;
}
// The existing slot lock covers checking both paths and publishing a copy.
// Never open the world for play here. That can spawn players or generate terrain.
static int empty_slot(const char *base, int id) {
  char path[680];
  struct stat st;
  const char *suffix[] = {"", ".bak", ".new"};
  for (int i = 0; i < LEN(suffix); i++) {
    snprintf(path, sizeof path, "%s/isle%d.lw%s", base, id, suffix[i]);
    if (!lstat(path, &st) || errno != ENOENT)
      return 0;
  }
  return 1;
}
static int copy_lock(const char *base, int id) {
  char path[680];
  snprintf(path, sizeof path, "%s/isle%d.lw.lock", base, id);
  int fd = open(path, O_RDWR | O_CREAT | O_NOFOLLOW, 0600);
  if (fd >= 0 && flock(fd, LOCK_EX | LOCK_NB)) {
    close(fd);
    return -1;
  }
  return fd;
}
// The caller holds the destination lock. Publish only a complete,
// checksummed and re-readable world into a completely empty slot.
static const char *publish_copy(const char *base,int to,Head h) {
  char tmp[680],path[680];
  State preview;
  D sum=h.sum;
  snprintf(tmp, sizeof tmp, "%s/isle%d.copy.XXXXXX", base, to);
  const char *error = "COPY FAILED - CHECK DISK";
  int fd = mkstemp(tmp);
  if (fd < 0)
    return error;
  size_t size = sizeof h + h.len;
  int ok = write(fd, packet, size) == (ssize_t)size && !fsync(fd);
  if (close(fd) || !ok || loadfile(tmp, &preview) != 1 ||
      digest(packet + sizeof h, h.len) != sum || !empty_slot(base, to)) {
    unlink(tmp);
    return error;
  }
  snprintf(path, sizeof path, "%s/isle%d.lw", base, to);
  if (rename(tmp, path)) {
    unlink(tmp);
    return error;
  }
  fd = open(base, O_RDONLY);
  error = "COPIED - CHECK DISK SYNC";
  if (fd >= 0) {
    if (!fsync(fd) || errno == EINVAL)
      error = NULL;
    close(fd);
  }
  return error;
}
enum { COPY_PORTS=-1 };
static const char *copy_projects(const char *base,int from,int to,int version,D sum,int layout,bool line,D projects) {
  if (from == to || from < 1 || from > SLOTS || to < 1 || to > SLOTS ||
      (version < PRIMARY || version > PENDING) || !*base || strlen(base) > 590)
    return "INVALID SAVE SLOT";
  int src = copy_lock(base, from);
  if (src < 0)
    return "CANNOT LOCK SOURCE";
  int dst = copy_lock(base, to);
  const char *error = "CANNOT LOCK DESTINATION";
  if (dst < 0)
    goto end;
  error = "DESTINATION IN USE";
  if (!empty_slot(base, to))
    goto end;
  char path[680];
  State preview;
  snprintf(path, sizeof path, "%s/isle%d.lw%s", base, from, save_suffix(version));
  error = "SOURCE CHANGED - SELECT AGAIN";
  if (loadfile(path, &preview) != 1)
    goto end;
  Head h;
  memcpy(&h, packet, sizeof h);
  if (h.sum != sum)
    goto end;
  if((projects || line || layout) && preview.raid.phase) { error="FINISH THE RAID FIRST";goto end; }
  if(projects&ADD_RAIDS) {
    error=restore_raids(&preview);
    if(error) goto end;
  }
  if(projects&~(ADD_HALLS|ADD_HOLLOWS|ADD_DARK|ADD_UNDER|ADD_RAIDS)) {
    error=restore_trails(&preview,work,projects&~(ADD_HALLS|ADD_HOLLOWS|ADD_DARK|ADD_UNDER|ADD_RAIDS),NULL);
    if(error) goto end;
  }
  if(line) {
    error=restore_line(&preview,work);
    if(error) goto end;
  }
  if(projects&ADD_HALLS) {
    error=restore_halls(&preview,work);
    if(error) goto end;
  }
  if(projects&ADD_UNDER) {
    error=restore_underway(&preview,work);
    if(error) goto end;
  }
  if(projects&ADD_HOLLOWS) {
    error=restore_hollows(&preview,work);
    if(error) goto end;
  }
  if(projects&ADD_DARK) {
    error="CHOOSE AN EXPEDITION OR DUSK RUSH ISLAND";
    if(preview.wild.rules || preview.mode==1 || preview.mode==2) goto end;
    preview.wild.rules=DARK_READY|DARK_WILDS;
  }
  if (layout) {
    error="CANNOT EXPAND THIS WORLD";
    if (layout!=COPY_PORTS && !expand_terrain(&preview,work,layout,0)) goto end;
    if(layout!=COPY_PORTS) carve_hollows(&preview,work);
    error="PORT NEEDS OPEN SKY AND A CLEAR PIER";
    if (!raise_ports(&preview,work) || !valid(&preview)) goto end;
  }
  if (line || layout || projects) {
    error="COPY VALIDATION FAILED";
    if (!valid(&preview) || !valid_line_blocks(&preview,work) || !valid_hall_blocks(&preview,work) || !valid_under_blocks(&preview,work) ||
        !valid_tanks(&preview,work) || !valid_rooms(&preview,(BlockRead){.blocks=work}) ||
        !valid_run_tiles(&preview,(BlockRead){.blocks=work}) || !valid_coves(&preview,(BlockRead){.blocks=work}) ||
        !valid_post_sites(&preview,(BlockRead){.blocks=work}) || !valid_hollows(&preview,work) ||
        !checkpoint_bytes(packet,&preview,work)) goto end;
    memcpy(&h,packet,sizeof h);
  }
  error=publish_copy(base,to,h);
end:
  if (dst >= 0)
    close(dst);
  close(src);
  return error;
}

static const char *copy_options(const char *base,int from,int to,int version,D sum,int layout,bool line) {
  return copy_projects(base,from,to,version,sum,layout,line,0);
}
static const char *copy_slot_as(const char *base,int from,int to,int version,D sum,int layout) {
  return copy_options(base,from,to,version,sum,layout,false);
}
static const char *copy_slot(const char *base,int from,int to,int version,D sum) {
  return copy_slot_as(base,from,to,version,sum,0);
}
