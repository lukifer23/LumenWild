#pragma once
static void belt_over_wire(void) {
  generate_world(814,1,true);
  Player *p=s.p+1;
  p->active=1;
  Peer peer={.id=1};
  in[1]=(Cmd){.slot=-1};
  Cmd c={.op=WEAR_BELT,.item=2,.slot=-1};
  memcpy(c.layout,readyBelts[2].items,8);
  Cmd release={.slot=-1};
  for(int i=0;i<8;i++) for(int item=0;item<=255;item++) {
    Cmd check=c;check.layout[i]=item;
    assert(valid_layout(check.layout,check.item)==can_pin(item));
    if(!can_pin(item)) assert(!handle(&peer,2,(U*)&check,BELT_CMD));
  }
  assert(!handle(&peer,2,(U*)&c,BASIC_CMD));
  assert(!handle(&peer,2,(U*)&c,sizeof c));
  assert(!handle(&peer,2,(U*)&release,BELT_CMD));
  assert(!handle(&peer,2,(U*)&c,QUOTED_CMD));
  Cmd old=c;
  old.bits=USE|PERSONAL_PLAN;
  assert(!handle(&peer,2,(U*)&old,BELT_CMD));
  old=c;old.item=8;
  assert(!handle(&peer,2,(U*)&old,BELT_CMD));
  old=c;old.slot=1;
  assert(!handle(&peer,2,(U*)&old,BELT_CMD));
  int pack[ITEMS];memcpy(pack,p->inv,sizeof pack);
  Player owner=*self();
  Cmd tap={.bits=USE|PERSONAL_PLAN,.slot=0,.design={.width=1,.height=1,.length=1,.n=1,.blocks={GLASS<<9}}};
  for(int first=0;first<2;first++) {
    in[1]=release;
    if(first) merge(&in[1],tap);
    assert(handle(&peer,2,(U*)&c,BELT_CMD));
    if(!first) merge(&in[1],tap);
    assert(handle(&peer,2,(U*)&release,BASIC_CMD));
    assert(in[1].op==WEAR_BELT && !in[1].bits && !memcmp(in[1].layout,c.layout,8));
    D old=terrainRevision;
    player(p,in[1]);
    assert(!memcmp(p->belt,c.layout,8) && p->slot==2 && !memcmp(pack,p->inv,sizeof pack));
    assert(terrainRevision==old && !memcmp(&owner,self(),sizeof owner));
  }
  s.anglers[1].timer=1;
  assert(!wear_belt(p,readyBelts[0].items,0) && !memcmp(p->belt,c.layout,8));
  s.anglers[1].timer=0;
  puts("PASS 44-byte belt packet, all material IDs, short/long forms, both merge orders, no accidental build, cast interruption or stock change");
}
static void belt_files(void) {
  int seen[ITEMS]={0};
  for(int j=0;j<LEN(pinList);j++) { assert(!seen[pinList[j]]);seen[pinList[j]]=1; }
  for(int i=0;i<ITEMS;i++) assert(can_pin(i)==seen[i]);
  for(int i=0;i<READY_BELTS;i++) assert(valid_belt(readyBelts+i));
  BeltLibrary a,b;
  assert(load_belts(&a) && a.source==-1 && load_belts(&b));
  for(int i=0;i<CUSTOM_BELTS;i++) assert(!save_belt(&a,i,&readyBelts[i%READY_BELTS]));
  assert(save_belt(&b,2,readyBelts));
  assert(load_belts(&b) && !memcmp(&a.file,&b.file,sizeof a.file));
  ToolBelt bad=readyBelts[0];
  bad.items[2]=ROOT;assert(save_belt(&a,0,&bad));
  bad=readyBelts[0];memset(bad.name,'X',ISLE_NAME);assert(save_belt(&a,2,&bad));
  char path[680];snprintf(path,sizeof path,"%s/belts.lock",basepath);
  int fd=open(path,O_RDWR);assert(fd>=0 && !flock(fd,LOCK_EX|LOCK_NB));
  assert(save_belt(&b,0,readyBelts));close(fd);
  snprintf(path,sizeof path,"%s/%s",basepath,beltFiles[a.source]);
  assert(!truncate(path,27));
  assert(load_belts(&b) && b.recovered && b.file.revision==CUSTOM_BELTS-1);
  assert(!save_belt(&b,CUSTOM_BELTS-1,&readyBelts[0]));
  assert(load_belts(&a) && !a.recovered && !memcmp(&a.file,&b.file,sizeof a.file));
  BeltFile future=b.file;
  future.version+=1<<24;
  assert(profile_write(beltFiles[b.source],&future,sizeof future));
  assert(!load_belts(&a) && save_belt(&b,0,&readyBelts[0]));
  assert(!unlink(path) && !symlink("belts.lock",path));
  assert(!load_belts(&a));assert(!unlink(path));
  snprintf(path,sizeof path,"%s/%s",basepath,beltFiles[1-b.source]);assert(!unlink(path));
  puts("PASS all 27 pinnable items, 6 local belts, stale selection, failed lock, interrupted write, repair, newer data and symlink protection");
}
