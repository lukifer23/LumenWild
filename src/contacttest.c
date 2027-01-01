#define main lumenwild_entry
#include "main.c"
#undef main
// The contact solver and the building rules must agree on every side of
// every occupied cell, including exact face contact at the wide-map seam.
static void fixture(int x) {
  for(int i=x-9;i<=x+9;i++) for(int z=56;z<=72;z++)
    for(int y=12;y<=27;y++) put(i,y,z,y<18 ? ROCK : AIR);
  for(int i=1;i<N;i++) s.p[i].active=0;
  for(int i=0;i<M;i++) s.crit[i].hp=0;
  Player *p=self();
  p->pos=v(x+.5f,18,64.5f);
  p->ground=1; p->fly=0; p->inv[BOOTS]=0; p->vy=p->pitch=p->yaw=0;
  s.jump[0]=(JumpWindow){0};
}
static V nudge(V q,int axis,float step) {
  if (axis==0) q.x+=step;
  if (axis==1) q.y+=step;
  if (axis==2) q.z+=step;
  return q;
}
static float coord(V q,int axis) { return axis==0 ? q.x : axis==1 ? q.y : q.z; }
static void faces(int x) {
  fixture(x);
  put(x,21,64,GLASS);
  Body forms[]={person,boardBody,body(&(Mob){.kind=1}),body(&(Mob){.kind=2}),
                body(&(Mob){.kind=MOTH}),body(&(Mob){.kind=FARMER})};
  for(int i=0;i<LEN(forms);i++) for(int sign=-1;sign<=1;sign+=2)
    for(int axis=0;axis<3;axis++) {
      Body b=forms[i];
      V q=v(x+.5f,21.5f-(b.low+b.high)*.5f,64.5f);
      if (axis==0) q.x=sign>0 ? x-b.radius : x+1+b.radius;
      if (axis==1) q.y=sign>0 ? 21-b.high : 22-b.low;
      if (axis==2) q.z=sign>0 ? 64-b.radius : 65+b.radius;
      assert(!in_cell(q,b,x,21,64) && !terrain_overlap(q,b));
      V into=nudge(q,axis,.001f*sign),away=nudge(q,axis,-.001f*sign);
      assert(in_cell(into,b,x,21,64) && terrain_overlap(into,b));
      assert(!in_cell(away,b,x,21,64) && !terrain_overlap(away,b));
    }
}
static void walls(int x) {
  for(int axis=0;axis<=2;axis+=2) for(int sign=-1;sign<=1;sign+=2) {
    fixture(x);
    Player *p=self(); p->inv[BOOTS]=1;
    for(int y=18;y<=19;y++) {
      if (axis==0) for(int j=56;j<73;j++) put(x+3*sign,y,j,BOARD);
      if (axis==2) for(int j=x-8;j<x+9;j++) put(j,y,64+3*sign,BOARD);
    }
    V start=p->pos;
    for(int i=0;i<29;i++) {
      walk_or_swim(p,(Cmd){.dx=axis==0 ? sign : .44f,.dz=axis==2 ? -sign : -.44f,.bits=SPRINT});
      assert(p->pos.y==18 && !blocked(p->pos));
    }
    float stop=coord(start,axis)+sign*(2.5f-person.radius);
    if(fabsf(coord(p->pos,axis)-stop)>.001f)
      fprintf(stderr,"wall gap %.6f at x=%d sign=%d axis=%d\n",fabsf(coord(p->pos,axis)-stop),x,sign,axis);
    assert(fabsf(coord(p->pos,axis)-stop)<.001f);
    assert(coord(p->pos,2-axis)-coord(start,2-axis)>2.75f);
    int along=fl(coord(p->pos,2-axis));
    assert(!occupied_by(axis==0 ? x+3*sign : along,18,axis==0 ? along : 64+3*sign));
  }
}
static void stairs(void) {
  fixture(64);
  Player *p=self();
  p->pos=v(64.69f,18,64.69f);
  put(65,18,64,BOARD);
  put(65,18,65,BOARD);
  put(65,19,65,GLASS);
  walk_or_swim(p,(Cmd){.dx=1,.dz=-1});
  assert(p->pos.y>=19 && p->pos.y<19.01f && p->pos.z<=65-person.radius);
  assert(!blocked(p->pos));
  // A low lintel blocks the step even when there's room beyond it.
  fixture(64); put(64,20,64,GLASS); put(65,18,64,BOARD);
  for(int i=0;i<50;i++) walk_or_swim(p,(Cmd){.dx=1});
  assert(!blocked(p->pos) && p->pos.y==18 && fabsf(p->pos.x-64.72f)<.001f);
  walk_or_swim(p,(Cmd){.bits=JUMP});
  walk_or_swim(p,(Cmd){.bits=JUMP});
  assert(!blocked(p->pos) && fabsf(p->pos.y+person.high-20)<.001f && p->vy==0);
  // Return to exact floor contact even from a very fast fall.
  fixture(64); p->pos.y=18.34f; p->vy=-.62f;
  walk_or_swim(p,(Cmd){0});
  assert(p->ground && p->pos.y==18.f && !p->vy);
}
static void residents(void) {
  fixture(64);
  Player *p=self();
  for(int i=0;i<2;i++) {
    fixture(64);
    Mob *m=s.crit;
    V q=v(66.5f,18,64.5f);
    if (i) { s.p[1]=*p; s.p[1].pos=q; }
    else *m=(Mob){.kind=FARMER,.hp=3,.pos=q};
    Body b=i ? person : body(m);
    for(int n=0;n<50;n++) {
      walk_or_swim(p,(Cmd){.dx=1,.bits=SPRINT});
      assert(!overlaps(p->pos,person,q,b));
    }
    assert(fabsf(p->pos.x+person.radius+b.radius-q.x)<.001f);
    // Overlapping old saves must permit separation without allowing a
    // player to cross through the centre of someone else's body.
    p->pos.x=q.x-.2f;
    for(int n=0;n<5;n++) walk_or_swim(p,(Cmd){.dx=1});
    assert(p->pos.x<=q.x-.199f);
    for(int n=0;n<7;n++) walk_or_swim(p,(Cmd){.dx=-1});
    assert(!overlaps(p->pos,person,q,b));
  }
}
static void lamp_corner(void) {
  fixture(81);
  Player *p=self(); Mob *m=s.crit+8;
  p->pos=v(81.72f,18,69.033f);
  *m=(Mob){.kind=FARMER,.hp=3,.pos=v(81.5f,18,69.6331f)};
  put(82,18,68,LOG); put(82,19,68,LAMP);
  assert(!blocked(p->pos) && !mob_blocked(m,m->pos));
  assert(yield_path(m,8,p,.98f,-.17f));
  assert(m->pos.z>69.7f && !mob_blocked(m,m->pos));
  assert(!yield_path(m,8,p,1,0));
}
static void stair_grazers(void) {
  Player *p=self();
  Mob *m=s.crit;
  for(int t=0;t<4;t++) {
    fixture(64);
    int side=t%2 ? 1 : -1;
    for(int z=63;z<69;z++) {
      for(int x=62;x<67;x++) if (z>=65) put(x,18,z,BOARD);
      for(int y=18;y<20;y++) put(64+side,y,z,ROCK);
    }
    // At the lip of a high bank the animal can cover the player's
    // next stair even though the two bodies are not yet touching.
    p->pos=v(64.5f,18,64.72f);
    *m=(Mob){.kind=1,.hp=3,.pos=v(64.5f+side*.25f,20,64.4f)};
    if (t>=2) s.herd[0]=(Bond){.order=STAYING,.name="ACORN"};
    assert(grazer_over_step(m,p) && on_paws(m));
    assert(!blocked(p->pos) && !overlaps(p->pos,person,m->pos,body(m)));
    for(int n=0;n<18;n++) {
      V prev=m->pos;
      act_tick((Cmd){.slot=5,.dz=-1});
      assert(dist(prev,m->pos)<.11f && !mob_blocked(m,m->pos));
      assert(!blocked(p->pos) && !overlaps(p->pos,person,m->pos,body(m)));
    }
    assert(p->pos.z>65.5f && fabsf(p->pos.y-19)<.002f);
    s.herd[0]=(Bond){0};
  }
  fixture(64);
  // A nearby berry used to stop gravity while descending.
  *m=(Mob){.kind=1,.hp=3,.pos=v(64.5f,18.38f,65.75f)};
  for(int i=0;i<9;i++) act_tick((Cmd){.slot=5});
  assert(p->belt[p->slot]==BUSH && m->pos.y==18 && on_paws(m));
  for(int t=0;t<2;t++) {
    fixture(64);
    // Falling into the raised player's path on a two-level stair.
    put(65,18,64,ROCK);
    p->pos=v(64.5f,18,64.72f);
    *m=(Mob){.kind=1,.hp=3,.pos=v(65.1686f,19.76f,64.5925f)};
    if (t) s.herd[0]=(Bond){.order=STAYING,.name="ACORN"};
    for(int n=0;n<18;n++) {
      act_tick((Cmd){.slot=5});
      assert(!overlaps(p->pos,person,m->pos,body(m)));
    }
    assert(on_paws(m) && !mob_blocked(m,m->pos) && m->pos.y==19);
    assert(s.herd[0].order==(t ? STAYING : WILD) && !s.herd[0].walked);
    s.herd[0]=(Bond){0};
  }
  puts("PASS both stair shoulders, wild and staying grazers, clear landings over a player and beside bait");
}
// A shoulder on a corner slides past it. A wall still stops the walk, B
// still holds the edge, and the body never enters a block.
static void corners(void) {
  for(int face=0;face<4;face++) for(int side=-1;side<=1;side+=2) for(int kind=0;kind<3;kind++) {
    fixture(64);
    Player *p=self();
    int fx=(face==1)-(face==3),fz=(face==2)-(face==0),rx=-fz,rz=fx;
    p->yaw=face*PI/2;p->pos=v(64.5f+rx*side*.3f,18,64.5f+rz*side*.3f);
    for(int y=18;y<21;y++) for(int i=-1;i<=1;i++) if(kind==1 || i==side) put(64+2*fx+rx*i,y,64+2*fz+rz*i,ROCK);
    V from=p->pos;
    for(int n=0;n<40;n++) { walk_or_swim(p,(Cmd){.dz=1,.bits=kind==2 ? DOWN : 0});assert(!blocked(p->pos)); }
    float ahead=(p->pos.x-from.x)*fx+(p->pos.z-from.z)*fz;
    assert(kind==0 ? ahead>3.5f : ahead<1.4f);
  }
  puts("PASS four directions ease round a corner, stop at a wall and hold still on B");
}
static void visual_step(void) {
  fixture(64); Player *p=self();
  cameraTrack=(CameraTrack){0};
  p->pos.z=65.34f;
  put(64,18,64,BOARD);
  rawCamera=false;
  Player display=smooth_view(p,10,1);
  assert(display.pos.y==18);
  s.tick++;
  walk_or_swim(p,(Cmd){.dz=1});
  assert(p->ground && p->pos.y==19);
  Player frozen=*p;
  float y=18;
  for (int i=0;i<=10;i++) {
    D now=27+i*17;
    display=smooth_view(p,now,min(1,i*.51f));
    climb_view(&display,p,now);
    assert(display.pos.y>=y && display.pos.y-y<.2f && display.pos.y<=19);
    assert(!solid(get(eyes(&display))) && !memcmp(p,&frozen,sizeof *p));
    y=display.pos.y;
  }
  assert(y==19);
  cameraTrack.climb=1; cameraTrack.climbed=200;
  rawCamera=true;
  display=smooth_view(p,215,.2f); climb_view(&display,p,215);
  assert(display.pos.y==19 && !cameraTrack.climb);
  rawCamera=false;
  lastMotion[0]=(Motion){.tick=4,.valid=true,.phase=2*PI-.1f};
  motion[0]=(Motion){.tick=5,.valid=true,.phase=.1f,.speed=1,.side=.8f,.landing=.4f};
  poseFraction=.5f;
  Motion view=pose_at(0);
  assert(fabsf(view.phase)<.001f && view.speed==.5f && view.side==.4f && view.landing==.2f);
  assert(motion[0].phase==.1f);
  poseFraction=1;
  puts("PASS eased stair, exact reticle, same player state, direct camera, wrapped limb phase and interpolated impact");
}
// Left stick already over the lip when B is pressed. The body still
// has a foothold even when its center is on the unsupported neighbor.
static void ledge_recovery(int x) {
  fixture(x);
  for(int u=x-2;u<=x+2;u++) for(int v=62;v<=66;v++) put(u,17,v,AIR);
  put(x,17,64,GLASS);
  Player *p=self();
  for(int dx=-1;dx<=1;dx++) for(int dz=-1;dz<=1;dz++) if(dx||dz) {
    for(int n=1;n<=27;n++) for(int boots=0;boots<=1;boots++) {
      float offset=.5f+.01f*n;
      V start=v(x+.5f+dx*offset,18,64.5f+dz*offset);
      p->pos=start;p->ground=1;p->vy=0;p->inv[BOOTS]=boots;
      for(int t=0;t<8;t++) walk_or_swim(p,(Cmd){.dx=dx,.dz=-dz,.bits=DOWN|SPRINT});
      assert(p->pos.x==start.x && p->pos.z==start.z && p->ground);
      for(int t=0;t<12;t++) {
        walk_or_swim(p,(Cmd){.dx=-dx,.dz=dz,.bits=DOWN});
        assert(p->ground && p->pos.y==18 && !blocked(p->pos));
      }
      assert(fl(p->pos.x)==x && fl(p->pos.z)==64);
    }
  }
}
static void spring_contacts(int x) {
  fixture(x);
  Player *p=self();
  s.mode=0;
  s.runs=(RunBook){.built=1};
  for(int i=0;i<4;i++) {
    int m=(int[]){ROCK,WOOL,SPRING_MAT,SPRING_MAT}[i];
    put(x,17,64,m);
    p->pos=v(x+.5f,18.1f,64.5f);
    p->ground=0;p->vy=-.61f;p->hp=10;p->hurt=0;
    s.runs.pad[0]=(PadContact){0};
    walk_or_swim(p,(Cmd){.bits=i==3 ? DOWN : 0});
    assert(!blocked(p->pos) && p->pos.y==18 && p->hp==(i ? 10 : 8));
    assert(s.runs.pad[0].kind==((int[]){0,SOFT_STEP,MAT_BOUNCE,MAT_CATCH})[i]);
    if(i==2) {
      assert(!p->ground && p->vy>.48f);
      int ticks=0;
      float last=p->vy;
      while(!p->ground && ++ticks<310) {
        walk_or_swim(p,(Cmd){0});
        assert(!blocked(p->pos) && p->hp==10);
        if(p->pos.y==18) { assert(p->vy<last);last=p->vy; }
      }
      assert(p->ground && ticks>65 && s.runs.pad[0].kind==MAT_CATCH);
    } else assert(p->ground && !p->vy);
  }
  for(int i=0;i<8;i++) {
    walk_or_swim(p,(Cmd){.bits=JUMP|DOWN});
    assert(p->ground && !p->vy && p->pos.y==18);
  }
  // Center of boot determines the floor. A jump off a neighboring tile
  // should not take the spring speed, even if a heel touches its edge.
  for(int face=0;face<4;face++) for(int k=-2;k<=2;k++) {
    int dx=(face==0)-(face==1),dz=(face==2)-(face==3);
    float r=.5f+.011f*k;
    p->pos=v(x+.5f+dx*r,18,64.5f+dz*r);p->ground=1;p->vy=0;
    s.jump[0]=(JumpWindow){0};
    bool boosted=fl(p->pos.x)==x && fl(p->pos.z)==64;
    walk_or_swim(p,(Cmd){.bits=JUMP});
    assert(!blocked(p->pos) && !p->ground && (p->vy>.42f)==boosted);
  }
  // Run into side walls and low ceilings at the top of the arc, with
  // and without boots. Hold B just before landing so every case settles.
  for(int gap=2;gap<=7;gap++) {
    for(int ix=x-6;ix<=x+6;ix++) for(int z=58;z<=70;z++) {
      int edge=abs(ix-x)==6 || abs(z-64)==6;
      for(int y=18;y<=26;y++) put(ix,y,z,edge || y==18+gap ? GLASS : AIR);
    }
    for(int boots=0;boots<2;boots++) for(int i=0;i<64;i++) {
      p->pos=v(x+.5f,18,64.5f);p->ground=1;p->vy=0;
      p->yaw=i*(2*PI/64);p->inv[BOOTS]=boots;
      s.jump[0]=(JumpWindow){0};
      for(int t=0;t<54;t++) {
        walk_or_swim(p,(Cmd){.bits=SPRINT|(!t ? JUMP : p->vy<0 ? DOWN : 0),.dz=1});
        assert(!blocked(p->pos) && p->pos.y>=18 && p->pos.y+person.high<=18+gap+.0001f);
        assert(fabsf(p->pos.x-x-.5f)<5.5f && fabsf(p->pos.z-64.5f)<5.5f);
      }
      assert(p->ground && p->pos.y==18 && p->hp==10);
    }
  }
  s.mode=1;fixture(x);s.runs=(RunBook){0};
}
#include "viewtest.h"
#include "passagechecks.h"
#include "doorchecks.h"
#include "wildchecks.h"
int main(int argc,char **argv) {
  (void)argc; (void)argv;
  camera_checks();
  generate(7739,1);
  passing_test();changing_passage();shared_passing();
  door_checks(92);
  faces(64); walls(64); stairs(); residents(); lamp_corner(); stair_grazers(); corners();visual_step();
  ledge_recovery(64);spring_contacts(64);
  generate(7302,1);
  assert(expand_world(4,0));
  ledge_recovery(128);ledge_recovery(220);
  spring_contacts(128);spring_contacts(220);
  puts("PASS 2304 spring jumps, walls and ceilings, edge takeoffs, hard falls, soft wool, damped rebound and B catch");
  puts("PASS guarded retreat from 1296 edge and corner overhangs with and without boots");
  door_checks(128);door_checks(220);
  faces(128); walls(128); faces(220); walls(220);
  return_checks();
  puts("PASS all six body types, signed face contact and 0.001 penetration, slide, step, headroom, full-speed landing and co-op separation on 128 and 256");
}
