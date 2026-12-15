#pragma once
// A stamp is a view of a permanent island achievement. The host uses
// exactly the same test for a building permit as the traveler sees in
// the album. Opening a menu, copying a slot or undoing a build cannot
// pay out a second prize. Older maps have alternative home-island goals.
enum { TRIP_FRIEND, TRIP_FISH, TRIP_HOME, TRIP_VILLAGE, TRIP_WINGS,
       TRIP_POST, TRIP_LENS, TRIP_DAWN, TRIP_COUNT };
static bool original_mail(void) {
  for(int i=0;i<4;i++) if(!s.parcel[i]) return false;
  return true;
}
static int friend_finds(void) {
  int n=0;
  for(int i=0;i<HERD;i++) n=max(n,s.herd[i].finds);
  return n;
}
static bool trip_done(int trip) {
  switch(trip) {
    case TRIP_FRIEND: return friend_finds()>0;
    case TRIP_FISH: return tide_count(&s)>0;
    case TRIP_HOME: return s.deeds[0]>=goals[0] && s.deeds[4];
    case TRIP_VILLAGE: return s.crit[6].kind==FARMER ? s.trust[0]+s.trust[1]>0 : s.seals>=3;
    case TRIP_WINGS: return glowdeep() ? glow_rank()==2 : s.deeds[1]>=goals[1];
    case TRIP_POST: return original_mail() ? parcel_count()==4 : s.deeds[2]!=0;
    case TRIP_LENS: return studied(&s.book)>=3;
    case TRIP_DAWN: return s.won!=0;
    default: return false;
  }
}
static unsigned stamps(void) {
  unsigned mask=0;
  for(int i=0;i<TRIP_COUNT;i++) if(trip_done(i)) mask|=1u<<i;
  return mask;
}
static int stamp_count(void) {
  unsigned mask=stamps();
  int n=0;
  while(mask) { n++; mask&=mask-1; }
  return n;
}
