#pragma once
// Historic terrain and packet fixtures for the copy and live SDL tests.
static void fixture_world(D key,D inhabitants,bool roads,bool ore) {
  generate(key,1);
  memset(s.court,0,sizeof s.court);memset(s.parcel,0,sizeof s.parcel);s.lagoon=0;
  // Retired residents in the first releases were ordinary grazers.
  for(int i=FERN;i<=10;i++) {
    if((i==FERN && (inhabitants&ADD_GROVE)) || ((i==4 || i==5) && (inhabitants&ADD_ROOSTS)) ||
       (i>=6 && (inhabitants&ADD_TOWNS))) continue;
    s.crit[i]=(Mob){.pos={58.5f+2*((i-FERN)%6),18,69.5f-(i-FERN)/6},.kind=1,.hp=3};
  }
  HomeSite site={.blocks=world,.height=ground,.state=&s};
  classic_home(&site);
  home_landmarks(&site,inhabitants,0,roads,ore);
  refresh_sky();
  assert(home_projects(&s)==inhabitants && valid(&s));
}

// Write only the historic prefix, with exactly the packet header and
// run-length terrain representation used by this generation.
static D fixture_file(int id,int version,D magic) {
  char path[680];
  int bytes=state_size(magic);
  int len=bytes+pack(packet+16+bytes,world,SZ);
  memcpy(packet+16,&s,bytes);
  Head h={magic,len,digest(packet+16,len),10};
  memcpy(packet,&h,16);
  snprintf(path,sizeof path,"%s/isle%d.lw%s",basepath,id,save_suffix(version));
  FILE *out=fopen(path,"wb");
  assert(out && fwrite(packet,len+16,1,out)==1 && !fclose(out));
  return h.sum;
}
