#pragma once
static bool shell_bearing(Player *p) {
  const Escort *e=s.reef.lead+me;
  bool guiding=e->child && (shell_route(tracking) ? family_route(tracking)==family_of(e->child) :
                             in_cove(family_of(e->child),p->pos,6));
  if(!guiding && !shell_route(tracking)) return false;
  int c=guiding ? family_of(e->child) : family_route(tracking);
  int j=guiding ? (e->wait ? child_no(e->child) : 0) : tracked_shell(tracking);
  V q;
  if(!turtle_at(c,j,1,&q)) { tracking=0;return false; }
  V veye=eyes(p),d=add(q,mul(veye,-1));
  float turn=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
  int drop=max(0,(int)roundf(-d.y)),m=(int)roundf(dist(q,veye));
  D color=scutes(kin_style(c),j);
  if(d.x*d.x+d.z*d.z>.28f) route_mark(turn);
  const char *how=!needle.active ? "HERE" : fabsf(turn)>2.58f ? "BEHIND" :
                  fabsf(turn)<.38f ? "AHEAD" : turn<0 ? "LEFT" : "RIGHT";
  if(guiding && e->wait==WAIT_AT_CELL)
    route_line(GOLD,"%s WILL WAIT HERE",kin(c,j));
  else if(guiding && e->wait==PATH_CLOSED)
    route_line(GOLD,"%s   MAKE ROOM IN THE WATER",kin(c,j));
  else if(guiding && e->wait==LOST_SWIMMER)
    route_line(GOLD,"RETURN TO %s   %s %dM",kin(c,j),how,m);
  else if(guiding) {
    int gap=(int)roundf(dist(swimming_at(e,1),p->pos));
    if(gap>=6) route_line(GOLD,"SLOW DOWN   %s IS %dM BACK",kin(c,child_no(e->child)),gap);
    else if(m<=4) route_line(TEAL,"NEAR %s   LET %s SWIM IN",kin(c,0),kin(c,child_no(e->child)));
    else route_line(color,"TO %s   %s %dM",kin(c,0),how,m);
  } else if(drop>=2 && m<12) route_line(color,"%s   %s %dM   DOWN %dM",kin(c,j),how,m,drop);
  else route_line(color,"%s   %s %dM   %d/3 HOME",kin(c,j),how,m,home_count(&s,c));
  return true;
}
static void shell_prompt(Player *p,int j,int y) {
  int c=cove_number(p->pos);
  int owner=j ? leading(escort_id(c,j)) : -1;
  const char *task=!j || reunited(c,j) ? "Y FAMILY" : owner==me ? "Y WAIT HERE" :
    owner>=0 && s.p[owner].active ? "Y FAMILY" : s.reef.lead[me].child ? "Y FAMILY" : "Y CALL";
  char line[44];
  snprintf(line,sizeof line,"%s   %s",kin(c,j),task);
  caption(y,scutes(kin_style(c),j),line);
}
