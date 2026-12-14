#pragma once
// Pip's four lost parcels sit at seed-specific side trails. Their cells
// are fixed at generation, so a future trail revision cannot move a find
// into someone's home. Zero is an island from before the parcel hunt.
typedef struct { int item,amount,extra,quantity; } Parcel;
static const Parcel supplies[4]={
  {WOOL,2,BUSH,2}, {GLASS,3,LAMP,2}, {ROSE,2,FRUIT,3}, {LOG,2,FOOD,2}
};
static int parcel_count(void) {
  int n=0;
  for (int i=0;i<4;i++) n+=s.parcel[i] && world[s.parcel[i]]!=PARCEL;
  return n;
}
static void waystation(int i) {
  D r=hash(s.seed+4159u+i*7919u);
  int side=px[i]<64 ? -1 : 1, length=9+(r/11)%6;
  int x=px[i]+side*length,z=pz[i]-outward(i)*(16+(int)(r%7));
  if ((abs(z-64)-2)%7==0) z-=outward(i);
  int h=top(px[i],z);
  int end=max(16,min(h+5,max(h-5,ground[x+z*W])));
  // The trail cannot demand jumps. Two or more flat tiles remain
  // between the last slope and the package on its mosaic plinth.
  for(int d=2;d<length-2;d++) {
    h+=(end>h)-(end<h);
    pave(px[i]+side*d,z,h,0,1);
  }
  int stone=(int[]){ICE,BRICK,ROSE,LOG}[i];
  int roof=(int[]){SNOW,TILES,JADE,LEAF}[i];
  for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) {
    int u=x+side*a,v=z+b;
    for(int y=1;y<H;y++) {
      if (y<end-1 && at(u,y,v)!=AIR && at(u,y,v)!=SEA) continue;
      put(u,y,v,y>=end ? AIR : y<end-1 ? ROCK :
          abs(b)==2 || a==2 ? stone : b==0 ? TILES : BOARD);
    }
    bool post=abs(b)==2 && (a==-1 || a==2);
    if (post) for(int y=0;y<3;y++) put(u,end+y,v,y==2 ? LAMP : stone);
    if (a==2 && !b) for(int y=0;y<3;y++) put(u,end+y,v,stone);
    if (a>=-1) put(u,end+3+(i==FROST && !b),v,roof);
  }
  put(x,end,z,PARCEL);
  s.parcel[i]=idx(x,end,z);
}
