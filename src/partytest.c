// Four moving players in one authoritative world. Check every step, including
// dusk, mob respawns, jumps, falls, recall, construction and water.
#define main lumenwild_entry
#include "main.c"
#undef main
static void check_body(bool validBody,int id,V q) {
  if (validBody) return;
  fprintf(stderr,"Seed %u tick %u actor %d at %.3f %.3f %.3f\n",
          s.seed,s.tick,id,q.x,q.y,q.z);
  abort();
}
static void bodies(void) {
  assert(valid(&s));
  for (int i=0;i<N;i++) if (present_player(i)) {
    Player *p=s.p+i;
    check_body(!blocked(p->pos) && !actor_collision(p->pos,person,p,NULL),i,p->pos);
  }
  for(int i=0;i<M;i++) {
    Mob *m=s.crit+i;
    if (!visible_mob(m)) continue;
    check_body(!terrain_overlap(m->pos,body(m)) && !actor_collision(m->pos,body(m),NULL,m)
               && get(m->pos)!=SEA,N+i,m->pos);
  }
}
static void join_crew(void) {
  for(int i=1;i<N;i++) {
    s.p[i].active=1;
    space_arrival(i);
  }
  bodies();
}
static void shared_strike(void) {
  generate(1701,0);
  s.tick=7400;
  for (int x=73;x<=77;x++) for(int z=59;z<=66;z++)
    for(int y=17;y<=22;y++) put(x,y,z,y==17 ? GRASS : AIR);
  Mob *m=s.crit+11;
  m->pos=v(75.5f,18.01f,62.5f);
  m->hp=1;
  for(int j=0;j<2;j++) {
    Player *p=s.p+j;
    p->pos=v(j ? 76.5f : 74.5f,18.01f,64.5f);
    p->pitch=-.34f; p->yaw=atan2f(75.5f-p->pos.x,2.f); p->active=1;
    assert(aimed_mob(p,aim(p))==11);
    in[j]=(Cmd){.slot=-1,.bits=DIG};
  }
  step();
  assert(!m->hp && s.p[0].score+s.p[1].score==20 &&
         s.p[0].inv[STAR]+s.p[1].inv[STAR]==2);
  assert(s.impact[0].target==12 && !s.impact[1].target);
  puts("PASS simultaneous final strike, one impact and one reward");
}
int main(int argc,char **argv) {
  int count=argc>1 ? atoi(argv[1]) : 4;
  int duration=argc>2 ? atoi(argv[2]) : 8800;
  assert(count>0 && count<=1000000 && duration>=0 && duration<=1000000);
  shared_strike();
  int64_t ticks=0;
  for(int j=1;j<=count;j++) {
    D r=hash(j);
    generate(r%1000000,j%4);
    join_crew();
    for(int k=0;k<duration && !s.loss;k++) {
      for(int i=0;i<N;i++) {
        r=r*1664525u+1013904223u;
        Cmd c={.slot=-1,.dz=1,.yaw=.012f+.039f*sinf(k*.032f+i*7),
               .pit=.019f*(sinf(k*.053f+i)-.02f)};
        if (k%280<130) c.bits|=DIG;
        if (k%90<16) c.bits|=JUMP;
        if (k%222<70) c.bits|=SPRINT;
        if (k%280>130 && k%19==0) c.bits|=USE;
        if (k%370==0) c.slot=(r>>16)%8;
        if (k%821==0) c.bits|=ACT;
        if (k%3047==0) c.op=RECALL;
        if (k%1800==0 && s.mode==2) c.bits|=FLY;
        in[i]=down(i) ? (Cmd){.slot=-1,.op=RESPAWN} : c;
      }
      step();
      bodies();
      ticks++;
    }
  }
  printf("PASS four players on %d islands, %lld simulation ticks\n",count,(long long)ticks);
}
