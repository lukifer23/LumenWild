#pragma once
// A working waygate is a pattern of ordinary blocks. Derive it entirely
// from the map, even on old saves, manual builds and expanded islands.
// k is the sunstone at the threshold. The returned stride runs across it.
static int gate_stride(int k) {
  if ((unsigned)k>=(unsigned)SZ || world[k]!=STAR) return 0;
  int y=k/(W*W);
  if (y<1 || y+3>=H || world[k+3*W*W]!=BLOCK) return 0;
  for (int delta=1;delta<=W;delta*=W) {
    int x=(k/delta)%W;
    if (!x || x==W-1) continue;
    bool ready=true;
    for(int i=-1;i<=1;i+=2) {
      int a=k+i*delta;
      if (world[a]!=BLOCK || world[a+W*W]!=BOARD ||
          world[a+2*W*W]!=BOARD || world[a+3*W*W]!=LAMP) ready=false;
    }
    if (ready) return delta;
  }
  return 0;
}
static int gateList[16],*waystones=gateList,gateSize=16,gateCount;
static D gateRevision;
static void gate_update(int k) {
  bool ready=gate_stride(k)!=0;
  int lo=0,hi=gateCount;
  while (lo<hi) {
    int mid=(lo+hi)/2;
    if (waystones[mid]<k) lo=mid+1;
    else hi=mid;
  }
  bool listed=lo<gateCount && waystones[lo]==k;
  if (ready==listed) return;
  if (ready) {
    if (gateCount==gateSize) {
      int *more=malloc(gateSize*2*sizeof *more);
      if (!more) return;
      memcpy(more,waystones,gateSize*sizeof *more);
      if (waystones!=gateList) free(waystones);
      waystones=more;
      gateSize*=2;
    }
    memmove(waystones+lo+1,waystones+lo,(gateCount-lo)*sizeof *waystones);
    waystones[lo]=k;
    gateCount++;
  } else {
    gateCount--;
    memmove(waystones+lo,waystones+lo+1,(gateCount-lo)*sizeof *waystones);
  }
  gateRevision++;
}
static void gate_edit(int k) {
  if (gateCount || world[k]==STAR) gate_update(k);
  // Only a 3 x 4 frame beside or below the edited cell can change.
  for(int j=0;j<=3;j++) {
    int c=k-j*W*W;
    if (c<0) break;
    int candidates[]={c-1,c+1,c-W,c+W,c};
    for (int i=0;i<(j==3 ? 5 : 4);i++) {
      int a=candidates[i];
      if ((unsigned)a<SZ && world[a]==STAR) gate_update(a);
    }
  }
}
