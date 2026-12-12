// Read individual snapshots without opening a world, acquiring its lock,
// promoting a pending save or silently falling back to another generation.
#define main lumenwild_entry
#include "main.c"
#undef main
int main(int argc,char **argv) {
  if(argc<2) {
    fprintf(stderr,"Usage: %s SNAPSHOT [SNAPSHOT ...]\n",argv[0]);
    return 2;
  }
  int failed=0;
  for(int i=1;i<argc;i++) {
    int result=loadfile(argv[i],NULL);
    if(result!=1) {
      fprintf(stderr,"%s: %s\n",argv[i],result<0 ? "unreadable or invalid" : "missing");
      failed=1;
      continue;
    }
    Player *p=s.p;
    printf("%s %s seed %u day %d tick %u %s seals %d terrain %08x\n",
           argv[i],modes[s.mode],s.seed,s.days+1,s.tick,
           s.loss ? "lost" : s.won ? "won" : "playing",s.seals,digest(world,SZ));
    printf("Host %.2f %.2f %.2f yaw %.3f pitch %.3f HP %d food %d deaths %d planks %d copper %d drill %d placed %d\n",
           p->pos.x,p->pos.y,p->pos.z,p->yaw,p->pitch,p->hp,p->food,p->deaths,
           p->inv[BOARD],p->inv[COPPER],p->inv[PICK],s.deeds[0]);
  }
  return failed;
}
