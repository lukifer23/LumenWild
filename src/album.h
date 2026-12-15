#pragma once
#include <sys/statvfs.h>
// A standard uncompressed 24-bit Windows BMP. Desktop viewers can open it
// directly. A small trailer after the last scanline identifies the island,
// records the exposure and checksums both the pixels and the metadata.
enum { PRINTS=12, PRINT_COLS=4, THUMB_W=64, THUMB_H=48, BMP_PREFIX=54,
       BMP_PAYLOAD=SW*SH*3, META_AT=BMP_PREFIX+BMP_PAYLOAD,
       NEGATIVE_VERSION=0x314d574c, TONES=5, ZOOMS=4 };
typedef struct {
  D version,seed,slot,sequence,tick,day,minutes;
  U mode,layout,rules,subject,score,tone,zoom,portrait;
  D check;
} PrintInfo;
_Static_assert(sizeof(PrintInfo)==40 && SW%4==0,"photo file format");
enum { PRINT_BYTES=META_AT+sizeof(PrintInfo) };
typedef struct { int status; PrintInfo data; D thumb[THUMB_H][THUMB_W]; } AlbumCard;
static AlbumCard album[PRINTS];
static U bitmap[PRINT_BYTES];
static const char *tones[TONES]={"CLEAR","HONEY","OCEAN","DUSK","SILVER"};
static const char *magnify[ZOOMS]={"1X","1.5X","2X","3X"};
static const int focalLength[ZOOMS]={195,293,390,585};
static void frame_leaf(char *leaf,int index) {
  snprintf(leaf,64,"field-%02d-%08x-%02d.bmp",slot,s.seed,index+1);
}
static void bmp_header(U *header) {
  memset(header,0,BMP_PREFIX);
  header[0]='B'; header[1]='M';
  memcpy(header+2,&(D){PRINT_BYTES},4);
  header[10]=BMP_PREFIX;
  header[14]=40;
  memcpy(header+18,&(D){SW},4);
  memcpy(header+22,&(D){SH},4);
  header[26]=1;
  header[28]=24;
  memcpy(header+34,&(D){BMP_PAYLOAD},4);
}
static int bmp_offset(int x,int y) {
  return BMP_PREFIX+((SH-1-y)*SW+x)*3;
}
static D frame_pixel(int x,int y) {
  const U *p=bitmap+bmp_offset(x,y);
  return p[0]|p[1]<<8|p[2]<<16;
}
static void cache_thumbnail(int index) {
  for(int y=0;y<THUMB_H;y++) for(int x=0;x<THUMB_W;x++) {
    // Average four interior samples to retain distant wisps in the grid.
    int u=x*5+1,v=y*5+1;
    D a=mix(frame_pixel(u,v),frame_pixel(u+2,v),128);
    D b=mix(frame_pixel(u,v+2),frame_pixel(u+2,v+2),128);
    album[index].thumb[y][x]=mix(a,b,128);
  }
}
static bool valid_print(int index,PrintInfo *meta) {
  U header[BMP_PREFIX]; bmp_header(header);
  if (memcmp(header,bitmap,BMP_PREFIX)) return false;
  memcpy(meta,bitmap+META_AT,sizeof *meta);
  return meta->version==NEGATIVE_VERSION && meta->slot==(D)slot &&
    meta->sequence==index+1u && meta->seed==s.seed && meta->mode==s.mode &&
    meta->layout==s.far.layout && meta->rules==s.far.rules &&
    meta->subject<=STUDIES && meta->score<=100 && !!meta->subject==!!meta->score &&
    meta->tone<TONES && meta->zoom<ZOOMS && meta->portrait<=1 && meta->minutes<1440 &&
    meta->check==digest(bitmap,PRINT_BYTES-4);
}
// Keep unknown, changed or damaged files occupied. Never silently reuse a
// path just because we could not decode its picture.
static int read_print(int index) {
  char leaf[64],path[700]; frame_leaf(leaf,index);
  snprintf(path,sizeof path,"%s/%s",basepath,leaf);
  struct stat st;
  AlbumCard *c=album+index;
  if (lstat(path,&st)) return c->status=errno==ENOENT ? 0 : -1;
  if (!S_ISREG(st.st_mode) || st.st_size!=PRINT_BYTES || !profile_read(leaf,bitmap,PRINT_BYTES) ||
      !valid_print(index,&c->data)) return c->status=-1;
  cache_thumbnail(index);
  return c->status=1;
}
static bool record_subject(PrintInfo p) {
  if (!p.subject || p.subject>STUDIES || p.score<=s.book.best[p.subject-1]) return false;
  s.book.best[p.subject-1]=p.score;
  dirty=milestone=true;
  return true;
}
static int first_empty_print(void) {
  for(int i=0;i<PRINTS;i++) if (!album[i].status) return i;
  return -1;
}
static void read_album(void) {
  // Recover a verified shot from the small window between the photo
  // rename and a game's next checkpoint. Reading never diminishes a best.
  for(int i=0;i<PRINTS;i++) if (read_print(i)>0) record_subject(album[i].data);
}
// A rollback archive and a new checkpoint can coexist until the final
// rename. Leave two worst-case encoded worlds plus directory slack even
// on FAT media with large clusters. This check never blocks saving play.
static bool album_room(uint64_t bytes) {
  return bytes>=2u*CAP+PRINT_BYTES+1024u*1024;
}
static bool picture_space(void) {
  struct statvfs fs;
  if (statvfs(basepath,&fs)) return false;
  return album_room((uint64_t)fs.f_bavail*fs.f_frsize);
}
static bool write_print(int index,const D image[SH][SW],Sighting a,int tone,int zoom,bool portrait,bool replace) {
  if ((unsigned)index>=PRINTS || !savefile[0] || client || listenfd>=0 || !picture_space()) return false;
  char leaf[64]; frame_leaf(leaf,index);
  AlbumCard *c=album+index;
  D expected=c->data.check;
  if ((replace ? c->status!=1 : c->status!=0) || read_print(index)!=(int)replace ||
      (replace && c->data.check!=expected)) return false;
  PrintInfo meta={NEGATIVE_VERSION,s.seed,slot,index+1,s.tick,s.days+1,dial_minutes(),
                  s.mode,s.far.layout,s.far.rules,a.id+1,a.score,tone,zoom,portrait,0};
  bmp_header(bitmap);
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
    U *dst=bitmap+bmp_offset(x,y);
    D pixel=image[y][x];
    dst[0]=pixel; dst[1]=pixel>>8; dst[2]=pixel>>16;
  }
  memcpy(bitmap+META_AT,&meta,sizeof meta);
  meta.check=digest(bitmap,PRINT_BYTES-4);
  memcpy(bitmap+META_AT,&meta,sizeof meta);
  if (!profile_write(leaf,bitmap,PRINT_BYTES)) { read_print(index); return false; }
  return read_print(index)==1 && c->data.check==meta.check;
}
