#pragma once
static int ticket,carryRoute;
static bool hintPrism,seekMoon;
static int task_route(int i,int task) { return LANDMARK_ROUTE+i*TASKS+task; }
static bool task_complete(int i,int task) {
  return task==TOWER ? (s.far.lights&(1<<i))!=0 : (s.far.trials[i]&(1<<task))!=0;
}
static void sailing_tab(int id) {
  carryRoute=0;
  ticket=(id+SHORES+1)%(SHORES+1);
  cur=ticket ? next_lens(ticket-1) : 0;
  hintPrism=seekMoon=false;
}
static void crossing_open(void) {
  int trip=ferry_for(selectedPlace,place(selectedPlace));
  if(trip>=0 && !marking && !mineMap) {
    openpage(CROSSINGS);
    sailing_tab(trip);
    if(trip && selectedPlace>=LANDMARK_ROUTE && selectedPlace<FISH_ROUTE)
      cur=(selectedPlace-LANDMARK_ROUTE)%TASKS;
    if(trip && cur==SALT && tracking==HOLLOW_ROUTE+trip-1) seekMoon=true;
    if(tracking && tracking!=3 && chart_destination()==selectedPlace)
      carryRoute=tracking;
    return;
  }
  int i=coast_at(self()->pos);
  if (selectedPlace>=POST_ROUTE && selectedPlace<POST_END) i=coast_at(paw_center(s.posts[selectedPlace-POST_ROUTE].base));
  else if (selectedPlace>=GUEST_ROUTE && selectedPlace<POST_ROUTE) i=coast_at(perch(s.guests[selectedPlace-GUEST_ROUTE].cot));
  else if (selectedPlace>=HERD_ROUTE && selectedPlace<GUEST_ROUTE) i=coast_at(s.crit[selectedPlace-HERD_ROUTE].pos);
  else if (selectedPlace>=FISH_ROUTE) i=catch_shore(selectedPlace-FISH_ROUTE);
  else if (selectedPlace>=LANDMARK_ROUTE) i=(selectedPlace-LANDMARK_ROUTE)/TASKS;
  else if (selectedPlace>=OUTLAND) i=selectedPlace-OUTLAND;
  if (i<0) {
    i=0;
    while(i<SHORES-1 && (s.far.lights&(1<<i))) i++;
  }
  openpage(CROSSINGS);
  sailing_tab(i+1);
}
static void crossing_button(int b) {
  if (b==1 || b==4 || b==6 || b==7) {
    openpage(MAP);
    selectedPlace=ticket ? OUTLAND+ticket-1 : CAMP;
    mineMap=false;
    return;
  }
  if (b==9 || b==10 || b==13 || b==14) {
    notice[0]=0;
    sailing_tab(ticket+((b==9 || b==13) ? -1 : 1));
    return;
  }
  if (ticket && (b==11 || b==12)) {
    carryRoute=0;
    cur=(cur+TASKS+(b==11 ? -1 : 1))%TASKS;
    hintPrism=seekMoon=false;
    return;
  }
  if (b==3 && !ticket) {
    if (!near_port(self()->pos)) { warn("START AT CAMP, A DOCK OR A LIGHTHOUSE"); return; }
    openpage(PLAY);
    tracking=0;
    sendop(REGATTA,0);
    freeze=1;
    return;
  }
  if (b==3 && ticket && cur==SALT && s.hollow.built) {
    seekMoon=!seekMoon; carryRoute=0; notice[0]=0;
    return;
  }
  if (b==3 && cur==PRISMS) { hintPrism=!hintPrism; return; }
  if (b==2 && !can_call_ferry(self())) {
    warn(s.cloud.won==7 ? "STAND ON DRY GROUND UNDER OPEN SKY" : "BOARD AT CAMP, A DOCK OR A LIGHTHOUSE");
    return;
  }
  if (b==0 || b==2) {
    int goal=ticket ? task_route(ticket-1,cur) : CAMP;
    tracking=b==2 && carryRoute ? carryRoute : ticket && cur==SALT && seekMoon && s.hollow.built ?
             HOLLOW_ROUTE+ticket-1 : TRACK_PLACE+goal;
    openpage(PLAY);
    if (b==2) sendop(FERRY,ticket);
    freeze=1;
  }
}
static void crossing_panel(void) {
  int i=ticket-1,n=three_count(s.far.lights);
  bool port=can_call_ferry(self());
  box(0,0,SW,SH,0x091423);
  text(12,10,GOLD,2,"FAR SHORES");
  text(187,14,TEAL,1,"CREW LIGHTS  %d/3",n);
  for (int j=0;j<=3;j++) {
    int x=10+j*76;
    bool chosen=j==ticket;
    box(x,32,73,17,chosen ? 0x2d5366 : 0x172b41);
    if (chosen) box(x,47,73,2,GOLD);
    text(x+7,37,chosen ? WHITE : DIM,1,"< %s >",((const char *[]){"HOME","EAST","FAR","SOUTH"})[j]);
  }
  shoreline_preview(16,60,s.seed,s.far.layout);
  int cx=16+(i==0 || i==1 ? 78 : 26),cy=60+(i>0 ? 78 : 26);
  for(int j=-1;j<=1;j+=2) for(int k=-1;k<=1;k+=2) {
    box(cx+9*j-(j>0 ? 4 : 0),cy+9*k,5,1,WHITE);
    box(cx+9*j,cy+9*k-(k>0 ? 4 : 0),1,5,WHITE);
  }
  if (i>=0) {
    Coast c=coasts[coast_kind(s.far.layout,i)];
    text(136,57,c.color,1,"%d  %s",i+1,c.name);
    text(136,71,DIM,1,"LENSES %d/3   %s",three_count(s.far.trials[i]),
         s.far.lights&(1<<i) ? "LIT" : s.far.visits&(1<<i) ? "VISITED" : "NEW");
    for(int j=0;j<TASKS;j++) {
      int y=84+j*21;
      bool moon=j==SALT && seekMoon && s.hollow.built;
      bool complete=moon ? moon_stars(&s,i)==3 : task_complete(i,j);
      if (cur==j) {
        box(132,y,176,18,0x23435c);
        box(132,y,3,18,GOLD);
      }
      icon(140,y+1,complete ? SUNLIT : j==TOWER ? LIGHTHOUSE : j==PRISMS ? PRISM : LENS,2);
      text(163,y+5,complete ? TEAL : cur==j ? GOLD : WHITE,1,"%s",moon ? "MOONWING HOLLOW" : taskName[j]);
      if(moon) text(277,y+5,moonHue[i],1,"%d/3",moon_stars(&s,i));
      else if (complete) text(277,y+5,TEAL,1,"DONE");
    }
    text(-1,176,GOLD,1,"%s",cur==SALT && seekMoon ?
      !task_complete(i,cur) ? "L2 TAKE THE SUN LENS INSIDE THE SALT MINE" :
      moon_stars(&s,i)==3 ? "THREE STARS   MOONWING FREED" : "PAST THE LENS   Y OPENS EACH FLOOR MAP" :
      task_complete(i,cur) ? "COMPLETE FOR THE WHOLE CREW" :
      cur==CLIMB ? "FOLLOW THE BLUE TILES UP   L2 TAKE LENS" :
      cur==SALT ? "DESCEND THE RAMP   R2 THROUGH THE SALT" :
      cur==PRISMS ? "L2 FLIPS NEIGHBORS   LIGHT ALL THREE" :
      next_lens(i)==TOWER ? "L2 ON THE ORANGE LAMP TO LIGHT THE TOWER" :
      "COLLECT THREE LENSES FOR THIS LIGHTHOUSE");
  } else {
    text(136,58,PINK,1,"%s   CAMP",home_name(&s));
    text(136,77,WHITE,1,"SHARED REWARDS");
    text(136,95,n>=1 ? TEAL : DIM,1,"1   FASTER SKIFF");
    text(136,112,n>=2 ? TEAL : DIM,1,"2   HOLD A TO GLIDE");
    text(136,129,n>=3 ? TEAL : DIM,1,"3   UP FOR FLIGHT");
    text(136,151,GOLD,1,"Y RACE   CHANNEL RUN");
    D best=s.far.best[me];
    if (best) text(136,163,WHITE,1,"BEST   %u.%02u SEC",best/30,best%30*100/30);
    else text(136,163,WHITE,1,"14 GATES   A DASH");
    text(-1,176,TEAL,1,"RETURN TO CAMP WITHOUT CHANGING YOUR COT");
  }
  if(i>=0 && cur==SALT && s.hollow.built) {
    text(-1,190,moonHue[i],1,"Y %s   %d/3 STARS   %d/3 WINGS",seekMoon ? "SALT MINE" : "MOONWING HOLLOW",moon_stars(&s,i),wings(&s));
  } else if (i>=0 && cur==PRISMS && !task_complete(i,cur)) {
    int key=prism_hint(s.far.drums[i]);
    if (hintPrism && key>=0) {
      int x=shore_x(i,97+3*key,64),z=shore_z(i,97+3*key,64);
      text(-1,190,TEAL,1,"TRY THE PRISM AT X%d Z%d   Y HIDE",x,z);
    } else text(-1,190,TEAL,1,"Y HINT   EACH SWITCH ALSO FLIPS ITSELF");
  } else {
    static const char *rewards[]={"1 LIGHT   FASTER SKIFF","2 LIGHTS   GLIDE","3 LIGHTS   FLIGHT","ALL THREE LIGHTHOUSES RESTORED"};
    text(-1,190,TEAL,1,"%s",i<0 ? "UP ON WATER TO SAIL    B HOP OFF" : rewards[n]);
  }
  box(0,205,SW,35,0x172b41);
  text(-1,211,port ? WHITE : GOLD,1,"%s",notice[0] ? notice :
    port && carryRoute ? "X FERRY AND KEEP ROUTE   A TRACK NEW   B BACK" :
    port ? "X TAKE FERRY   A TRACK ON FOOT   B ATLAS" : "A TRACK   FERRIES AT CAMP, DOCKS AND TOWERS");
  text(-1,226,DIM,1,"%s",ticket && harbors() ?
       "LEFT RIGHT ISLAND    UP DOWN TRIAL    SEL+R1 PORTS" : "LEFT RIGHT ISLAND   UP DOWN TRIAL");
}
static bool coast_bearing(Player *p) {
  int id=coast_at(p->pos);
  if (tracks_hollow(tracking) && s.hollow.built) {
    int i=tracking-HOLLOW_ROUTE;
    if(id==i && near_moon(p->pos)>=0) {
      int floor=near_moon(p->pos);
      if(!moon_ready(&s,floor)) route_line(GOLD,"BACK UP THE STAIRS   L2 TAKE THE LENS");
      else if(moon_stars(&s,i)==3) route_line(moonHue[i],"MOONWING FREE   THREE STARS");
      else if(!s.hollow.game[floor].best) {
        const MoonMap *a=moonMaps+floor;
        MoonGame b=s.hollow.game[floor];
        const char *goal=b.petals==a->flowers ? "STOP ON STAR" :
                         a->flowers==3 && !b.petals ? "CROSS BOTH FLOWERS" : "CROSS PINK FLOWER";
        route_line(moonHue[i],"%s   %s",a->name,goal);
      }
      else bearing(p,shore_place(i,SALT));
    } else bearing(p,shore_place(i,SALT));
    return true;
  }
  if (tracking>=TRACK_PLACE+LANDMARK_ROUTE && tracking<TRACK_PLACE+FISH_ROUTE) {
    int k=tracking-TRACK_PLACE-LANDMARK_ROUTE,i=k/TASKS,task=k%TASKS;
    if (task_complete(i,task)) {
      if (s.far.lights&(1<<i)) { tracking=0; return true; }
      task=next_lens(i);
      tracking=TRACK_PLACE+task_route(i,task);
    }
    Place t=shore_place(i,task);
    int u=shore_u(i,fl(p->pos.x),fl(p->pos.z)),d=shore_d(i,fl(p->pos.x),fl(p->pos.z));
    if (hideLights && i==id && d<54 && abs(u-64)<=6 && task!=TOWER) {
      // Follow the main road to its junction before turning for a trial.
      t=shore_place(i,TOWER);
      t.name="CROSSROADS";
    } else if (hideLights && i==id && task==SALT && p->pos.y>17 && (d<73 || abs(u-64)>4)) {
      t.x=shore_x(i,64,73); t.z=shore_z(i,64,73); t.name="MINE RAMP";
    } else if (hideLights && i==id && task==CLIMB && p->pos.y<21 && u>36) {
      t.x=shore_x(i,36,60); t.z=shore_z(i,36,60); t.name="BLUE STEPS";
    }
    bearing(p,t);
    return true;
  }
  if (id<0 || tracking!=3) return false;
  Coast c=coasts[coast_kind(s.far.layout,id)];
  route_line(c.color,"%s   ATLAS SEL+L1 TRIALS",c.name);
  return true;
}
static void channel_hud(Player *p) {
  Voyage *f=&s.far;
  int i=f->gate[me],time=f->time[me],ticks=max(0,time-COUNTDOWN);
  Buoy b=channel[i];
  float angle=remainderf(atan2f(b.x+.5f-p->pos.x,p->pos.z-b.z-.5f)-p->yaw,2*PI);
  panel(6,6,94,30);
  text(13,11,GOLD,1,"GATE  %02d / %d",i+1,LEN(channel));
  for(int j=0;j<LEN(channel);j++) box(12+j*6,23,5,6,j<i ? TEAL : j==i ? GOLD : 0x354f68);
  panel(106,6,105,30);
  text(-1,11,WHITE,1,"%d.%02d SEC",ticks/30,ticks%30*100/30);
  if (f->best[me]) text(-1,23,DIM,1,"BEST %u.%02u",f->best[me]/30,f->best[me]%30*100/30);
  else text(-1,23,DIM,1,"CHANNEL RUN");
  panel(217,6,97,30);
  int cooldown=f->boosts[me];
  bool boost=cooldown>DASH_RECHARGE-DASH_LEN;
  text(224,11,boost ? GOLD : TEAL,1,boost ? "DASHING" : cooldown ? "CHARGING" : "A DASH");
  box(224,23,82,6,0x354f68);
  box(224,23,(DASH_RECHARGE-cooldown)*82/DASH_RECHARGE,6,boost ? GOLD : TEAL);
  box(85,42,150,14,INK);
  text(-1,45,GOLD,1,"%s   %d BLOCKS",fabsf(angle)<.14f ? "AHEAD" :
       angle>0 ? "RIGHT" : "LEFT",(int)to_buoy(p->pos,i));
  box(90,53,140,1,0x567391);
  box(158+(int)(angle*68/PI),52,5,3,GOLD);
  if (time<=COUNTDOWN || ticks<18) {
    panel(119,82,82,35);
    if (time<=COUNTDOWN) text(-1,90,GOLD,3,"%d",1+(COUNTDOWN-time)/30);
    else text(-1,90,TEAL,3,"GO");
  }
  box(49,215,222,15,INK);
  text(-1,219,WHITE,1,"A DASH   GATES REFILL   B EXIT");
  if (s.mode==0 || s.mode==3) {
    box(6,42,67,16,INK);
    text(10,46,PINK,1,"HP %d",p->hp);
    text(45,46,GOLD,1,"F %d",p->food);
  }
}
