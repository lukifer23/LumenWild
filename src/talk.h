#pragma once
static int speaker;
static int talk_target(void) {
  Hit h=aim(self());
  int j=aimed_mob(self(),h);
  return j>=0 && s.crit[j].kind>=TRADER && s.crit[j].kind!=MOTH ? j : -1;
}
static int deals[ITEMS],dealCount;
static void list_deals(void) {
  Mob *m=s.crit+speaker;
  const Project *job=request(m);
  dealCount=0;
  if (job) deals[dealCount++]=deal_id(speaker,job->deal);
  for(int i=1;i<ITEMS;i++) {
    Trade t=offer(m,i);
    if (t.pay==i && (!job || job->deal.pay!=i)) deals[dealCount++]=deal_id(speaker,t);
  }
  cur=min(cur,max(0,dealCount-1));
}
static void talk_menu(int dy,int ok,int back) {
  if (back) { openpage(PLAY); freeze=1; return; }
  if (dy && dealCount) { cur=(cur+dy+dealCount)%dealCount; self()->ttl=0; }
  if (ok && dealCount) sendop(BARTER,deals[cur]);
}
static void conversation(void) {
  Mob *m=s.crit+speaker;
  bool farmer=m->kind==FARMER,camp=m->kind==TRADER;
  list_deals();
  box(0,0,SW,SH,0x091423);
  panel(10,9,300,61);
  icon(21,21,camp ? LAMP : farmer ? FRUIT : FOOD,3);
  text(56,19,GOLD,2,"%s",resident(speaker));
  text(130,24,TEAL,1,"%s",camp ? "CAMP OUTFITTER" : farmer ?
       speaker<8 ? "WEST GROWER" : "EAST GARDENER" : speaker<8 ? "WEST BAKER" : "EAST GLAZIER");
  const char *line=camp ? parcel_count()==4 ? "CINDER FOUND YOU. SHE LOVES THE TRAILS." :
        s.parcel[0] && glow_rank()==2 ? "FIND MY PARCELS. JOURNAL X WILL GUIDE YOU." :
        glow_rank()==2 ? "YOUR MOTHS SHINE ALL THE WAY TO CAMP." :
        "TWO MOTHS LIVE BELOW. TAKE BERRIES." :
      request(m) ? request(m)->name : night_market(town_id(m)) ? "DANCE WITH US UNTIL THE SUN RISES." :
      farmer ? speaker<8 ? "THE CANAL KEEPS OUR ROOTS COOL." : "I TRADE CEDAR FOR LIVING HEDGES." :
               speaker<8 ? "PIES BAKE FASTER WHEN I TEND THE OVEN." : "BRING SAND. I WILL FIRE IT INTO GLASS.";
  text(-1,52,WHITE,1,"%s",line);
  text(23,81,DIM,1,"GIVE");
  text(136,81,DIM,1,"RECEIVE");
  text(251,81,DIM,1,"YOU HAVE");
  Player *p=self();
  for(int i=0;i<dealCount;i++) {
    int y=98+i*16;
    Trade t=offer(m,(deals[i]>>5)&63);
    if (i==cur) {
      box(12,y-4,296,15,0x28465f);
      box(12,y-4,3,15,GOLD);
    }
    icon(23,y,t.pay,1);
    text(37,y,cur==i ? GOLD : WHITE,1,"%d %s",t.cost,names[t.pay]);
    text(117,y,TEAL,1,">");
    icon(136,y,t.product,1);
    text(150,y,WHITE,1,"%d %s",t.count,names[t.product]);
    text(263,y,p->inv[t.pay]>=t.cost ? TEAL : PINK,1,"%3d",p->inv[t.pay]);
  }
  text(-1,186,p->ttl ? GOLD : TEAL,1,"%s",p->ttl ? p->note :
       request(m) && !cur ? "VILLAGE REQUEST   EARN TRUST" : "TRADE DIRECTLY FROM YOUR PACK");
  text(-1,204,WHITE,1,"UP DOWN CHOOSE   A TRADE   B BACK");
  text(-1,220,DIM,1,"%s",client || listenfd>=0 ? "ONLINE   TIME CONTINUES" : "WORLD PAUSED");
}
