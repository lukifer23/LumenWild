#pragma once
// Change the actual projection of both terrain rays and model vertices.
// Recompute the ray offsets between frames, before either terrain worker
// starts. A narrower field always fits the normal horizon survey.
static float focal=195,rayOffset[SW],viewScale=1;
// Broaden the normal actor bounds along with the preview lens. A subject
// straddling the near plane must retain its old padding behind the eye.
static float view_span(float z) { return z>0 ? z*viewScale : z; }
static void set_projection(float nextFocal) {
  if (focal==nextFocal && rayOffset[0]) return;
  focal=nextFocal;
  viewScale=focal<195 ? 195.f/focal : 1;
  for(int x=0;x<SW;x++) rayOffset[x]=(x-160)/focal;
}

// Record the last visible actor at each pixel in the full-resolution
// finder. Occluding walls fail the normal depth test. Foreground actors
// overwrite the old ID. Two nearby animals are always scored separately.
enum { MAX_SUBJECTS=72 };
typedef struct {
  U image[SH][SW],kind[MAX_SUBJECTS],ink;
  int n;
} Silhouette;
static Silhouette *finder;
static void subject_tag(int kind) {
  if (!finder) return;
  if (kind<0 || finder->n+1>=MAX_SUBJECTS) { finder->ink=0; return; }
  finder->ink=++finder->n;
  finder->kind[finder->ink]=kind;
}
static int study_kind(int i) {
  if (guardian_id(i)) return STUDY_KEEPER;
  if (fern(i)) return STUDY_FERN;
  switch(s.crit[i].kind) {
    case 1: return STUDY_GRAZER;
    case 2: return STUDY_WISP;
    case TRADER: return STUDY_MERCHANT;
    case FARMER: return STUDY_FARMER;
    case BAKER: return STUDY_BAKER;
    case MOTH: return STUDY_MOTH;
    default: return -1;
  }
}
typedef struct {
  int id,score,x0,y0,x1,y1,area;
} Sighting;
static Sighting exposure(const Silhouette *f) {
  Sighting best={.id=-1},body[MAX_SUBJECTS];
  for(int i=1;i<=f->n;i++) body[i]=(Sighting){.id=f->kind[i],.x0=SW,.y0=SH};
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
    int code=f->image[y][x];
    if (!code) continue;
    Sighting *b=body+code;
    b->area++;
    b->x0=min(b->x0,x); b->x1=max(b->x1,x);
    b->y0=min(b->y0,y); b->y1=y;
  }
  for(int i=1;i<=f->n;i++) {
    Sighting a=body[i];
    int w=a.x1-a.x0+1,h=a.y1-a.y0+1;
    if (a.area<78 || w<6 || h<6) continue;
    int dx=abs((a.x0+a.x1)/2-160),dy=abs((a.y0+a.y1)/2-120);
    if (dx>101 || dy>81) continue;
    int size=min(40,(int)sqrtf(a.area)*2/3);
    int centered=max(0,40-(dx+dy)/3);
    int framed=a.x0>=6 && a.x1<SW-6 && a.y0>=6 && a.y1<SH-6 ? 20 : 0;
    a.score=size+centered+framed;
    if (a.score>best.score) best=a;
  }
  return best;
}
