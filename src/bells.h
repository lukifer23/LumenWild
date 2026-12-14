#pragma once
static void ring_bell(Player *p,int k) {
  int i=court_at(k%W,k/W%W), m=world[k];
  if (i<0) return;
  if (m==AWAKENED) {
    msg(p,locked_court(i) ? "ALREADY LIT - FIND THE NEXT NOTE" : "BELL LIT - TAKE THE GOLD SEAL");
    return;
  }
  if (i==ECHO && m!=CHORD1+bells_lit(i)) {
    int n=bells_lit(i);
    if (nc+n>LEN(changes)) return;
    for (int j=0;j<n;j++) change(bell(i,j+1),CHORD1+j);
    msg(p,"ECHO RESET - RING 1 THEN 2 THEN 3");
    return;
  }
  if (i==FROST && p->pos.y<s.court[i]+6) { msg(p,"CLIMB TO THE TOP STEP"); return; }
  if (i==PEARL && get(eyes(p))!=SEA) { msg(p,"HOLD B TO DIVE BELOW THE SURFACE"); return; }
  if (i==WEIR && deck_count()!=3) { msg(p,"PLANK ALL 3 BLUE TILES IN THE CANAL"); return; }
  if (!change(k,AWAKENED)) return;
  milestone=true;
  if (locked_court(i)) msg(p,m==CHORD1 ? "ONE - FIND TWO" : "TWO - FIND THREE");
  else allmsg("BELL LIT - TAKE THE GOLD SEAL");
}
// Four seals open the atlas routes. Only land on a dry, intact tile with
// clearance for the player. A built-over arrival never destroys construction.
static void wayfare(Player *p,int i) {
  if (!s.won || s.seals!=4 || (unsigned)i>=4 || !s.court[i]) {
    msg(p,"RESTORE DAWN AND TAKE ALL FOUR SEALS");
    return;
  }
  int y=s.court[i];
  for(int row=1;row<=3;row++) for(int a=0;a<5;a++) {
    int x=px[i]+(a%2 ? (a+1)/2 : -a/2),z=pz[i]-row*outward(i);
    V dest=v(x+.5f,y+.01f,z+.5f);
    if (!solid(at(x,y-1,z)) || at(x,y,z) || at(x,y+1,z) ||
        blocked(dest) || occupied_by(x,y,z)) continue;
    p->pos=dest;
    p->yaw=i<2 ? 0 : PI;
    p->pitch=-.3f;
    p->vy=0;
    p->mine=p->ground=0;
    s.jump[p-s.p]=(JumpWindow){0};
    Angler *ang=&s.anglers[p-s.p];
    ang->timer=ang->airUsed=0;
    msg(p,courts[i]);
    milestone=true;
    return;
  }
  msg(p,"ARRIVAL BLOCKED - CLEAR THE PLATFORM");
}
