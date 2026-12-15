#pragma once
// Turn the lit gold plinth first. Its partner advances with it. Turning
// the partner alone leaves the gold one exactly as the player set it.
static bool gold_turn(int j,int i) { return j==2 && i>=0 && !(i&1); }
static int next_crystal(VaultMap m) {
  for(int i=0;i<m.count;i++) {
    Crystal c=m.mirror[i];
    if(world[crystal_cell(c,W)]!=BEND_N+c.aim) return i;
  }
  return m.count;
}
static void turn_crystal(Player *p,int k,int j) {
  if(room_clear(&s,j)) { msg(p,room_taken(&s,j) ? "VAULT COMPLETE" : "GATE OPEN   L2 AT THE CACHE");return; }
  VaultMap m=vault_map(s.seed,j);
  int i=vault_mirror(m,k);
  if(i<0) {
    msg(p,projector(world[k]) ? "FIXED LAMP   FOLLOW THE BEAM" :
          j==1 ? "LIGHT BOTH RECEIVERS AT ONCE" : "TURN PRISMS TO LIGHT THE RECEIVER");
    return;
  }
  bool linked=gold_turn(j,i);
  if(nc+1+linked>LEN(changes)) { msg(p,"BUSY   TRY AGAIN");return; }
  if(!change(k,face_light(world[k],1))) return;
  if(linked) {
    int b=crystal_cell(m.mirror[i+1],W);
    change(b,face_light(world[b],1));
  }
  // The direction prompt follows the reticle. Only a change that
  // can't be seen on this face needs a second, short confirmation.
  if(linked || !lit_part(k)) {
    msg(p,linked ? "GOLD   BOTH PRISMS TURNED" : "DARK   FOLLOW THE BEAM FROM THE LAMP");
    p->ttl=30;
  }
}
static const char *prize_name(int j) {
  return j==0 ? "LIGHT KIT" : j==1 ? "SUN ARCH KIT" : "PRISM WORKSHOP";
}
static Blueprint vault_stock(int j) {
  if(j==1) return blueprint(SUN_ARCH);
  Blueprint b={0};
  b.cost[BOARD]=j ? 8 : 3;
  b.cost[STAR]=b.cost[LAMP]=j ? 2 : 1;
  b.cost[GLASS]=j ? 4 : 1;
  return b;
}
static void use_vault(Player *p,int k,int j) {
  if(!room_clear(&s,j)) {
    msg(p,j==1 ? "GATE   LIGHT BOTH RECEIVERS" : "GATE   L2 TURN THE PRISMS");
    return;
  }
  if(room_taken(&s,j)) { msg(p,"THIS CACHE HAS BEEN CLAIMED");return; }
  if(k!=vault_prize(j,W)) { msg(p,"WALK IN   L2 AT THE LIGHT CACHE");return; }
  Blueprint b=vault_stock(j);
  if(s.mode!=2) for(int a=1;a<ITEMS;a++) if(p->inv[a]+b.cost[a]>999) {
    char note[44];
    snprintf(note,sizeof note,"MAKE ROOM FOR %d %s",b.cost[a],names[a]);
    msg(p,note);
    return;
  }
  if(!change(k,EMPTY_CACHE)) { msg(p,"BUSY   TRY AGAIN");return; }
  if(s.mode!=2) for(int a=1;a<ITEMS;a++) if(b.cost[a]) give(p,a,b.cost[a]);
  p->score+=75+25*j;
  s.lightworks|=HALL_TAKEN<<j;
  milestone=true;
  int n=claimed_rooms(&s);
  char note[44];
  if(n==HALLS) snprintf(note,sizeof note,"LAMPLIGHTER UNLOCKED   X X Y");
  else snprintf(note,sizeof note,"%s   %d/3 CACHES",s.mode==2 ? vaultName[j] : prize_name(j),n);
  allmsg(note);
}
// A clear is latched. A player who has just walked into the reward
// alcove can never be shut in by a guest turning the same crystal.
static bool drive_halls(void) {
  if(!has_halls(&s)) return true;
  bool settled=true;
  for(int j=0;j<HALLS;j++) {
    if(room_clear(&s,j)) continue;
    VaultMap m=vault_map(s.seed,j);
    int goals[2],want[2],edits=0;
    bool ready=next_crystal(m)==m.count;
    for(int i=0;i<m.lanes;i++) {
      int k=goals[i]=crystal_cell(m.goal[i],W);
      want[i]=lit_part(k) ? SENSOR_ON : SENSOR;
      if(want[i]==SENSOR) ready=false;
      edits+=world[k]!=want[i];
    }
    if(nc+edits+2*ready>LEN(changes)) { settled=false;continue; }
    for(int i=0;i<m.lanes;i++) if(world[goals[i]]!=want[i]) change(goals[i],want[i]);
    if(!ready) continue;
    int k=vault_door(j,W);
    change(k,OPEN_DOOR);
    change(k+W*W,OPEN_TOP);
    s.lightworks|=HALL_SOLVED<<j;
    milestone=true;
    char note[44];
    snprintf(note,sizeof note,"%s   GATE OPEN",vaultName[j]);
    allmsg(note);
  }
  return settled;
}
