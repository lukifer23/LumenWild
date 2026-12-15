#pragma once
// Narrow custom gardens. A walker cannot solve this by pushing,
// phasing through the baker or climbing onto the wall.
static V garden_point(int lane,int axis,float along,float side) {
  return v(lane+.5f+(axis ? side : along),18,66.5f+(axis ? along : side));
}
static void garden_cell(V q,int low,int high) {
  put(fl(q.x),18,fl(q.z),low);put(fl(q.x),19,fl(q.z),high);
}
// A shortcut can disappear after the baker has already started to move.
// Moving the second occupant, reopening the door or rebuilding the floor
// must let the same traveler continue without a map reload.
static void changing_passage(void) {
  int cases=0;
  for(int id=6;id<=9;id++) for(int forward=-1;forward<=1;forward+=2)
  for(int side=-1;side<=1;side+=2) for(int option=0;option<3;option++) {
    int lane=lane_x(id);
    fixture(lane);
    for(int u=-4;u<=5;u++) for(int wall=-1;wall<=1;wall+=2)
      garden_cell(garden_point(lane,1,u,wall),BOARD,GLASS);
    V bay=garden_point(lane,1,forward*3,side);
    garden_cell(bay,OPEN_DOOR,OPEN_TOP);
    Player *p=self();
    Mob *m=s.crit+id;
    *m=(Mob){.hp=3,.kind=id%2 ? BAKER : FARMER,.pos=garden_point(lane,1,0,0)};
    p->pos=garden_point(lane,1,-1.05f*forward,0);
    p->yaw=forward>0 ? PI : 0;
    Cmd input={.slot=-1,.dz=1,.bits=SPRINT};
    for(int t=0;t<10;t++) {
      walk_or_swim(p,input);yield_path(m,id,p,0,1);
      assert(!mob_blocked(m,m->pos));
    }
    V before=m->pos;
    assert((before.z-66.5f)*forward>.3f && fabsf(before.z-bay.z)>1);
    if(option==0) garden_cell(bay,DOOR,DOOR_TOP);
    else if(option==1) put(fl(bay.x),17,fl(bay.z),AIR);
    else {
      s.p[1]=*p;
      s.p[1].pos=bay;
      assert(!blocked(bay));
    }
    for(int t=0;t<30;t++) {
      walk_or_swim(p,input);yield_path(m,id,p,0,1);
      assert(!dist(before,m->pos) && !blocked(p->pos) && !mob_blocked(m,m->pos));
      if(option==2) assert(!dist(s.p[1].pos,bay));
    }
    garden_cell(bay,OPEN_DOOR,OPEN_TOP);
    put(fl(bay.x),17,fl(bay.z),ROCK);
    s.p[1].active=0;
    for(int t=0;t<100;t++) {
      walk_or_swim(p,input);yield_path(m,id,p,0,1);
      assert(!blocked(p->pos) && !mob_blocked(m,m->pos));
      if(forward*(p->pos.z-bay.z)>.9f) break;
    }
    assert(forward*(p->pos.z-bay.z)>.9f && dist(m->pos,bay)<.6f);
    cases++;
  }
  printf("PASS %d changing passages, doors, missing support, new traveler and reopened exit\n",cases);
}
static void shared_passing(void) {
  generate(1701,1);openpage(PLAY);
  int total=0;
  for(int id=6;id<=9;id++) for(int j=0;j<2;j++) {
    int lane=lane_x(id);
    fixture(lane);
    Mob *m=s.crit+id;
    *m=(Mob){.kind=id%2 ? BAKER : FARMER,.hp=3,.pos=v(lane+.5f,18,66.5f)};
    for(int k=0;k<M;k++) if(id!=k) s.crit[k].wait=300;
    for(int k=0;k<N;k++) in[k]=(Cmd){.slot=-1};
    // The closest resident can still notice a second traveller on the
    // same road. The idle player should never be moved out of the way.
    s.p[1]=s.p[0];
    V idle=v(lane+1.27f,18,66.5f);
    Player *walker=s.p+j;
    s.p[1-j].pos=idle;
    walker->pos=v(lane+.5f,18,65.39f);walker->yaw=PI;
    in[j].dz=1;
    V origin=m->pos;
    step();
    assert(m->pos.x<origin.x && !dist(idle,s.p[1-j].pos));
    for(int t=0;t<43;t++) {
      step();
      assert(!overlaps(m->pos,body(m),walker->pos,person) && !blocked(walker->pos));
      assert(!mob_blocked(m,m->pos) && !dist(idle,s.p[1-j].pos));
    }
    assert(walker->pos.z>68.5f);
    m->pos=v(lane+.99f,18,66.5f);m->a=0;
    assert(dig_limit(walker,idx(lane,17,66)) && dig_limit(walker,idx(lane+1,17,66)));
    m->pos.x=lane+.67f;
    assert(!dig_limit(walker,idx(lane+1,17,66)));
    total++;
  }
  generate(7739,1);
  for(int k=0;k<N;k++) in[k]=(Cmd){.slot=-1};
  printf("PASS %d two-seat passages, either seat walking, idle partner fixed, floor guard releases behind both feet\n",total);
}
static void passing_test(void) {
  int count=0;
  for(int id=6;id<=9;id++) for(int axis=0;axis<2;axis++) for(int forward=-1;forward<=1;forward+=2)
  for(int side=-1;side<=1;side+=2) for(int bend=1;bend<=(axis ? 3 : 1);bend++)
  for(int offset=-1;offset<=1;offset++) for(int gate=0;gate<5;gate++) {
    int lane=lane_x(id);
    fixture(lane);
    for(int u=-4;u<=5;u++) for(int wall=-1;wall<=1;wall+=2)
      garden_cell(garden_point(lane,axis,u,wall),BOARD,GLASS);
    V bay=garden_point(lane,axis,forward*bend,side);
    if(gate!=1) garden_cell(bay,AIR,AIR);
    if(gate==2) put(fl(bay.x),17,fl(bay.z),SEA);
    if(gate==3) garden_cell(bay,DOOR,DOOR_TOP);
    if(gate==4) garden_cell(bay,OPEN_DOOR,OPEN_TOP);
    Player *p=self();Mob *m=s.crit+id;
    *m=(Mob){.hp=3,.kind=id%2 ? BAKER : FARMER,.pos=garden_point(lane,axis,0,-.145f*offset)};
    p->pos=garden_point(lane,axis,-1.45f*forward,.177f*offset);
    p->yaw=axis ? (forward>0 ? PI : 0) : forward*PI*.5f;
    Cmd input={.slot=-1,.dz=1,.bits=SPRINT};
    bool clear=gate==0 || gate==4;
    for(int i=0;i<95;i++) {
      V start=m->pos;
      walk_or_swim(p,input);
      if(dist(m->pos,p->pos)<1.55f) yield_path(m,id,p,0,1);
      assert(!blocked(p->pos) && !mob_blocked(m,m->pos) && !overlaps(p->pos,person,m->pos,body(m)));
      assert(p->pos.y==18 && m->pos.y==18 && dist(start,m->pos)<.101f);
      assert(solid(get(add(m->pos,v(0,-.1f,0)))));
      if(forward*((axis ? p->pos.z-66.5f : p->pos.x-lane-.5f))>bend+.88f) break;
    }
    float progress=forward*(axis ? p->pos.z-66.5f : p->pos.x-lane-.5f);
    if(clear!=(progress>bend+.88f))
      printf("Lane %d axis %d direction %d side %d distance %d offset %d gate %d player %.3f %.3f resident %.3f %.3f\n",id,axis,forward,side,bend,offset,gate,p->pos.x,p->pos.z,m->pos.x,m->pos.z);
    assert(clear==(progress>bend+.88f));
    if(clear) assert(fabsf(m->pos.x-bay.x)<.44f && fabsf(m->pos.z-bay.z)<.44f);
    else assert(dist(m->pos,garden_point(lane,axis,0,-.145f*offset))<.002f);
    count++;
  }
  printf("PASS %d one-block encounters with four villagers, offsets, both directions, open doors, closed doors, no exits and water\n",count);
}
