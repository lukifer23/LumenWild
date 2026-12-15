#pragma once
// Bell outlines hover above the physical pads. The world depth buffer
// hides them behind walls. A runner sees their own remaining targets.
static void bell_course_view(Player *eye) {
  if(!running_course(me)) return;
  CourseRun r=s.runs.run[me];
  RunCourse c=live_course(r.lap.origin);
  if(!layout_matches(&r.lap,&c)) return;
  Lens l=lens(eye);
  unsigned visited=rung(r.lap.order);
  bool home=rung_count(r.lap.order)==c.count;
  float t=(s.tick%86400)+poseFraction-1;
  for(int i=0;i<=c.count;i++) {
    bool base=i==c.count;
    D tile=base ? c.origin : c.bell[i];
    V q=paw_center(tile);
    V d=add(q,mul(l.eye,-1));
    float z=dot(l.forward,add(d,v(0,.59f,0)));
    if(z<.12f || z>farclip || fabsf(dot(l.right,d))>view_span(z)*.83f+.65f ||
       fabsf(dot(l.up,d)+.59f*l.up.y)>view_span(z)*.62f+.62f) continue;
    if(solid(get(q))) continue;
    float phase=.127f*t+1.694f*i;
    Joint stem=upright(q,atan2f(-d.x,d.z));
    bool dim=base ? r.mode==RUN_LIVE && !home : !!(visited&(1u<<i));
    if(dim) {
      cube(l,stem,0,.062f,0,.55f,.038f,.061f,0x24d4bd);
      continue;
    }
    stem=bank(pivot(stem,0,.57f+.084f*sinf(phase),0,0),.158f*sinf(.119f*t+i));
    if(finder) subject_tag(-1);
    D color=base ? TEAL : GOLD;
    if(z>12.f) {
      cube(l,stem,0,0,0,.355f,.385f,.31f,color);
      continue;
    }
    if(base) {
      Joint dial=bank(stem,PI*.25f);
      cube(l,dial,0,0,0,.46f,.46f,.12f,0x0e7594);
      cube(l,dial,0,0,.063f,.405f,.405f,.045f,TEAL);
      cube(l,dial,0,0,.082f,.333f,.333f,.032f,INK);
      Joint hand=bank(stem,-.046f*t);
      cube(l,hand,0,.076f,.109f,.04f,.163f,.034f,WHITE);
      cube(l,stem,0,0,.126f,.066f,.066f,.033f,0xff685e);
    } else {
      cube(l,stem,0,.2f,0,.133f,.1f,.097f,0xe47527);
      cube(l,stem,0,.097f,0,.283f,.131f,.258f,0xffd85d);
      cube(l,stem,0,-.012f,0,.345f,.145f,.294f,0xffb233);
      cube(l,stem,0,-.109f,0,.46f,.063f,.348f,GOLD);
      cube(l,stem,.084f*sinf(phase),-.179f,0,.1f,.078f,.103f,0xff7643);
      if(z<7) {
        cube(l,stem,-.089f,.016f,.149f,.043f,.1f,.023f,0xfffbb1);
        cube(l,stem,0,-.067f,0,.36f,.023f,.312f,0xd9642a);
      }
    }
    if(z<7) for(int n=-1;n<=1;n+=2) {
      Joint glow=bank(pivot(stem,n*(.32f+.06f*cosf(phase)),n*.064f+.052f*sinf(phase+n),0,0),PI/4);
      cube(l,glow,0,0,0,.055f,.055f,.055f,WHITE);
    }
  }
}
// The approach mat pulses in the world. Its chevrons are made of the
// same depth-tested geometry as the bells, so the cue stays grounded.
static void spring_marker(Player *cam,D tile) {
  V q=paw_center(tile);
  Lens l=lens(cam);
  V d=add(q,mul(l.eye,-1));
  float z=dot(l.forward,d);
  if(z<.2f || z>farclip || fabsf(dot(l.right,d))>view_span(z)*.82f+.5f) return;
  float t=(s.tick%18+poseFraction)/18.f;
  Joint stem=upright(q,atan2f(-d.x,d.z));
  for(int j=0;j<2;j++) {
    float phase=t+.5f*j;
    phase-=floorf(phase);
    for(int i=-1;i<=1;i+=2) {
      Joint up=bank(pivot(stem,i*.087f,.12f+.55f*phase,0,0),-i*.67f);
      cube(l,up,0,0,0,.256f,.074f,.063f,phase<.52f ? PINK : 0xffdd74);
    }
  }
}
static void skyrunner(Lens l,Joint head,Joint root,bool detail,Motion m) {
  cube(l,head,0,.163f,0,.644f,.1f,.648f,0xfc5f3f);
  cube(l,head,0,.22f,0,.622f,.038f,.625f,0xffcf58);
  if(!detail) return;
  for(int i=-1;i<=1;i+=2) {
    cube(l,head,i*.326f,.093f,0,.049f,.198f,.161f,0x2b93bd);
    Joint plume=pivot(head,i*.341f,.095f,-.011f,-.52f-m.speed*.37f);
    cube(l,plume,0,.071f,-.044f,.025f,.173f,.096f,0xffeca5);
    cube(l,plume,0,.121f,-.111f,.025f,.142f,.087f,WHITE);
    Joint seam=bank(pivot(root,.095f*i,.956f,.201f,0),i*-.78f);
    cube(l,seam,0,0,0,.05f,.28f,.041f,TEAL);
    cube(l,seam,-i*.063f,.051f,0,.033f,.2f,.039f,GOLD);
  }
  Joint knot=bank(pivot(root,0,.9f,.229f,0),PI*.25f);
  cube(l,knot,0,0,0,.11f,.11f,.062f,WHITE);
}
