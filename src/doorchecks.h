#pragma once
static V gate_point(int x,int axis,float along,float side) {
  return v(x+.5f+(axis ? side : along),18.12f,64.5f+(axis ? along : side));
}
static void door_checks(int x) {
  int count=0,failedRoutes=0,worst=0;
  for(int id=11;id<=12;id++) for(int axis=0;axis<2;axis++)
  for(int dir=-1;dir<=1;dir+=2) for(int side=-1;side<=1;side+=2)
  for(int gap=1;gap<=3;gap++) for(int phase=0;phase<3;phase++)
  for(int type=0;type<7;type++) {
    fixture(x);
    s.mode=0;
    s.tick=6310+17*phase;
    Player *p=self();
    p->hp=10;p->hurt=0;
    p->pos=gate_point(x,axis,dir*3,0);
    p->pos.y=18;
    Mob *m=s.crit+id;
    *m=(Mob){.kind=2,.hp=3,.pos=gate_point(x,axis,-dir*3,.115f*(phase-1))};
    int span=type==0 ? gap-1 : 7;
    for(int j=-span;j<=span;j++) for(int k=0;k<=(type==6);k++) {
      V w=gate_point(x,axis,dir*k,j);
      for(int y=18;y<=22;y++) {
        int mat=type==1 && y>18 ? AIR : ROCK;
        if(j==side*gap && type>1) {
          if(type==2 || type==6) mat=y==18 ? OPEN_DOOR : y==19 ? OPEN_TOP : ROCK;
          if(type==3) mat=y==18 ? DOOR : y==19 ? DOOR_TOP : ROCK;
          if(type==4) mat=SEA;
          if(type==5 && y==18) mat=AIR;
        }
        put(fl(w.x),y,fl(w.z),mat);
      }
    }
    assert(!mob_blocked(m,m->pos) && !wisp_lane(id,p));
    bool open=type==0 || type==1 || type==2 || type==6;
    int t=0;
    for(;t<330;t++) {
      V start=m->pos;
      float d=dist(m->pos,p->pos);
      if (d<1.27f && wisp_lane(id,p)) break;
      m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
      s.tick++;
      haunt(m,id,p,d);
      assert(p->hp==10 && !mob_blocked(m,m->pos) && get(m->pos)!=SEA);
      assert(hypotf(m->pos.x-start.x,m->pos.z-start.z)<.085f && fabsf(m->pos.y-start.y)<.091f);
    }
    if(open!=(t<330) && failedRoutes++<6)
      printf("Gate %d axis %d id %d dir %d gap %d phase %d type %d seat %.3f %.3f %.3f t=%d\n",x,axis,id,dir,side*gap,phase,type,m->pos.x,m->pos.y,m->pos.z,t);
    if(open) worst=max(worst,t);
    count++;
  }
  if(failedRoutes) printf("Missed %d / %d, worst %d ticks\n",failedRoutes,count,worst);
  assert(!failedRoutes);
  s.mode=1;
  printf("PASS %d wisp approaches at %d, short walls, tall columns, open and closed doors, lintels and water, at most %d ticks\n",count,x,worst);
}
