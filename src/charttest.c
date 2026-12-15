// Check connectivity and room for real bodies on generated decks. The
// extended run can exercise a larger seed space with LW_HARBOR_CHARTS.
#define main lumenwild_entry
#include "main.c"
#undef main
static void routes(Tile c) {
  Tile queue[27*27]={{0,9}};
  int seen[27][27]={{0}};
  int n=1;
  seen[13][22]=1;
  for(int j=0;j<n;j++) {
    Tile a=queue[j];
    V p=v(c.x+.5f+a.x,36,c.z+.5f+a.z);
    assert(!blocked(p) && solid(get(add(p,v(0,-.05f,0)))));
    for(int k=0;k<4;k++) {
      int x=a.x+cardinal[k].x,z=a.z+cardinal[k].z;
      if(abs(x)>13 || abs(z)>13 || seen[x+13][z+13]) continue;
      if(blocked(v(c.x+.5f+x,36,c.z+.5f+z))) continue;
      queue[n++]=(Tile){x,z};
      seen[x+13][z+13]=1;
    }
  }
  assert(seen[13][21] && seen[13][20]);
  for(int x=4;x<23;x+=3) for(int z=4;z<23;z+=3)
    assert(seen[x][z]);
}
// Every traversable board stop must still admit a solution. Explore the
// 25 locations x 8 pickup states without knowing a specific route.
static void ice_solutions(void) {
  for(int m=0;m<LEN(ice_layouts);m++) for(int start=0;start<25;start++) {
    if(rink_stop(m,start%5*4-8,start/5*4-8)) continue;
    U seen[200]={0};
    int queue[200]={start},n=1;
    bool solved=false;
    seen[start]=1;
    for(int j=0;j<n && !solved;j++) for(int k=0;k<4;k++) {
      int a=queue[j]%25,x=a%5*4-8,z=a/5*4-8,mask=queue[j]/25;
      Tile d=cardinal[k];
      while(!rink_stop(m,x+4*d.x,z+4*d.z)) {
        x+=4*d.x; z+=4*d.z;
        for(int m=0;m<3;m++) {
          Tile q=ports[GLACIER].mark[m];
          if(x==q.x && z==q.z) mask|=1<<m;
        }
      }
      if(mask==7) solved=true;
      int b=(x+8)/4+(z+8)/4*5+25*mask;
      if(!seen[b]) { queue[n++]=b; seen[b]=1; }
    }
    assert(solved);
  }
}
static void inspect(int i) {
  Tile c=cloud_center(i);
  int kind=port_kind(i);
  V q;
  assert(berth_at(self(),i,&q));
  assert(!blocked(q) && port_of(&s,fl(q.x),fl(q.y),fl(q.z))==i);
  assert(!blocked(s.cloud.guide[i].pos));
  assert(port_of(&s,c.x,KEEL-1,c.z)<0);
  assert(port_of(&s,c.x-14,KEEL,c.z)<0);
  for(int j=0;j<3;j++) {
    Tile b=ports[kind].mark[j];
    int x=b.x+c.x,z=b.z+c.z,y=kind==REEF ? 32 : kind==SAFFRON ? 37 : 35;
    assert(at(x,y,z)==(kind==SAFFRON ? MIRROR : SKY_PAD));
    if(kind!=SAFFRON) assert(!blocked(v(x+.5f,y+1,z+.5f)));
    assert(dig_limit(self(),idx(x,y,z)) && occupied_by(x,y+1,z));
  }
  for(int d=-9;d<=9;d++) for(int k=0;k<4;k++) {
    int x=c.x+d*cardinal[k].x+13*cardinal[(k+1)%4].x;
    int z=c.z+d*cardinal[k].z+13*cardinal[(k+1)%4].z;
    for(int y=32;y<=39;y++) assert(solid(at(x,y,z)));
  }
  if(kind==JADE_HILLS) routes(c);
}
int main(void) {
  ice_solutions();
  char *extra=getenv("LW_HARBOR_CHARTS");
  int charts=extra ? max(12,atoi(extra)) : 12;
  int count[THEMES]={0};
  for(int n=0;n<charts;n++) {
    D key=n==0 ? 0 : n==1 ? 1 : n==2 ? 999999 : hash(n*31u+755);
    int layout=1+n%GEOLOGIES;
    generate(key,n%4);
    if(!expand_world(layout,n%16) || !valid(&s)) {
      fprintf(stderr,"generation failed for %u map %d\n",key,layout);
      return 1;
    }
    for(int i=0;i<SHORES;i++) { inspect(i); count[port_kind(i)]++; }
  }
  for(int j=0;j<THEMES;j++) assert(count[j]);
  printf("PASS all rink starts solvable, %d generated 256 worlds, %d courses and docks, %d complete maze searches\n",
         charts,charts*3,count[JADE_HILLS]);
}
