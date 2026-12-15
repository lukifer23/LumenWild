#pragma once
// A local accessibility choice. It never changes a player's destination,
// the terrain or the authoritative clock, even for the visiting player.
static bool hideLights;
typedef struct { float turn; int steps; } WalkCue;
static int route_walk(Player *p,WalkGoal goal,int budget) {
  if(hideLights || p!=self() || p->fly || s.far.sailing[me] || s.loss || down(me) ||
     riding(me) || aloft(me) || goal.reach<0) return WALK_IDLE;
  return walk_query(p->pos,goal,budget);
}
static WalkCue walk_toward(Player *p,V q,int reach) {
  V from=p->pos;
  float dx=q.x-from.x,dz=q.z-from.z;
  int steps=(int)hypotf(dx,dz);
  WalkGoal goal={fl(q.x),fl(q.y+.05f),fl(q.z),reach};
  bool ready=route_walk(p,goal,WALK_PLAY)==WALK_READY;
  needle.arriving=ready && walkRoute.count-walkRoute.at<=3;
  // A doorway or the bank at Cedar Weir can require a precise last
  // half-step to see over the lip. Finish guiding to the tile centre.
  if(ready && (walkRoute.at+1<walkRoute.count || (!reach && dx*dx+dz*dz>.0324f))) {
    V next=walk_aim(from);
    dx=next.x-from.x;dz=next.z-from.z;
    steps=walk_length(from,q);
    needle.guided=true;
  }
  float turn=remainderf(atan2f(dx,-dz)-p->yaw,2*PI);
  if(needle.guided || dx*dx+dz*dz>.16f) route_mark(turn);
  return (WalkCue){turn,steps};
}
// A winged spark hovers above a bend. It catches the eye even when
// the foot of the turn is below the screen. Its two wings are attached
// to the path in world space and fold up and back as the core bobs.
static void clipped_glint(Lens l,V q,float scale,D ink,int power,int left,int right) {
  V delta=add(q,mul(l.eye,-1));
  float z=dot(l.forward,delta);
  if(z<.52f || z>farclip) return;
  int x=(int)(160.5f+focal*dot(l.right,delta)/z),y=(int)(120.5f-focal*dot(l.up,delta)/z);
  int r=(int)limit(scale*focal/z+.5f,1,11);
  if(x<left-r || x>=right+r || y< -r || y>=SH+r) return;
  int height=r*r+1;
  for(int v=max(0,y-r);v<=min(SH-1,y+r);v++) for(int u=max(left,x-r);u<=min(right-1,x+r);u++) {
    int h=height-(v-y)*(v-y)-(u-x)*(u-x);
    if(h<=0 || z>depth[v][u]+.006f) continue;
    int strength=power*h/height;
    pixels[v][u]=mix(pixels[v][u],ink,min(256,strength));
  }
}
static void trail_glint(Lens l,V q,float scale,D ink,int power) {
  clipped_glint(l,q,scale,ink,power,0,SW);
}
static void trail_wings(Lens l,int i,float phase) {
  V pos=paw_center(walkRoute.steps[i]);
  float range=dist(pos,l.eye);
  if(range>9 || range<.8f) return;
  float a=phase*(PI/18),lift=sinf(a),beat=sinf(3*a);
  V to=i+1==walkRoute.count ? pos : paw_center(walkRoute.steps[i+1]);
  V from=paw_center(walkRoute.steps[i-1]);
  float turn=atan2f(to.x-from.x,from.z-to.z);
  V along=v(sinf(turn),0,-cosf(turn)),across=v(-along.z,0,along.x);
  float size=limit(.23f*range,.32f,1);
  V pt=add(pos,mul(across,.07f*lift));
  pt.y+=.69f+.06f*lift+.38f*limit((4-range)*.5f,0,1);
  trail_glint(l,pt,.24f*size,0xff972b,85);
  for(int j=-1;j<=1;j+=2) {
    V wing=add(mul(across,j*(.165f-.05f*beat)),mul(along,-.04f*beat));
    wing.y=.04f+.11f*beat;
    wing=mul(wing,size);
    trail_glint(l,add(pt,mul(wing,.65f)),.069f*size,0xffac2b,380);
    trail_glint(l,add(pt,wing),.052f*size,0xfffbb8,392);
  }
  trail_glint(l,add(pt,v(0,-.13f*size,0)),.023f*size,GOLD,312);
  trail_glint(l,pt,.102f*size,0xb34617,344);
  trail_glint(l,pt,.067f*size,GOLD,400);
  trail_glint(l,pt,.039f*size,WHITE,380);
}
// Draw four lights just outside the visible face. Occlusion is checked
// both by the use ray and per pixel, so another player or a closed door
// between the camera and the prompt still hides it.
static V trail_point(int k) {
  // Aim at the top face of each channel tile. A centre ray from the
  // bank hits the nearer tile first at shallow angles.
  return v(k%W+.5f,k/(W*W)+(world[k]==TILES ? .99f : .5f),k/W%W+.5f);
}
static void trail_focus(Lens l,int k,float fraction) {
  V pt=trail_point(k),delta=add(pt,mul(l.eye,-1));
  if(dot(l.forward,delta)<.35f || dot(delta,delta)>144) return;
  Hit h=trace(l.eye,delta,1.01f,world[k]==LIGHT_CACHE ? VISUAL_RAY : USE_RAY);
  if(h.k!=k) return;
  float a=((s.tick%42)+fraction)*(2*PI/42);
  V face=add(l.eye,mul(delta,h.t));
  float r=.30f+.046f*sinf(a);
  for(int i=-1;i<=1;i+=2) for(int j=-1;j<=1;j+=2) {
    V v0=v(i*r,j*r,0);
    if(h.side==0) v0=v(0,j*r,i*r);
    if(h.side==1) v0=v(i*r,0,j*r);
    V c=add(pt,v0);
    if(h.side==0) c.x=face.x;
    if(h.side==1) c.y=face.y;
    if(h.side==2) c.z=face.z;
    c=add(c,mul(add(l.eye,mul(c,-1)),.014f));
    trail_glint(l,c,.078f,0xffba38,238);
    trail_glint(l,c,.033f,WHITE,406);
  }
}
// The trail is folded into the depth-tested scene before the hand,
// fishing line and HUD. Draw from far to near. Each little light has a
// warm core above a dim cyan pool. A wave travels towards the waypoint.
static void walk_lights(Lens l,float fraction) {
  if(!needle.guided) return;
  float clock=(s.tick%36)+fraction;
  int first=walkRoute.at+1,last=min(walkRoute.count-1,walkRoute.at+15);
  for(int i=last;i>=first;i--) {
    V pos=paw_center(walkRoute.steps[i]);
    int step=walkRoute.count-1-i;
    float phase=clock+4*(step%9);
    if(phase>=36) phase-=36;
    float pulse=limit(1-fminf(phase,36-phase)*.115f,0,1);
    bool bend=!step || walk_bend(walkRoute.steps[i-1],walkRoute.steps[i],walkRoute.steps[i+1]);
    float weight=bend ? .78f+.22f*pulse : .27f+.73f*pulse;
    V diff=add(pos,mul(l.eye,-1));
    float z=dot(l.forward,diff);
    if(z<.5f || z>farclip) continue;
    float x=160+focal*dot(l.right,diff)/z;
    if(x< -32 || x>SW+32) continue;
    if(bend && i-first<8) trail_wings(l,i,phase);
    // Keep both the halo and the little diamond behind foreground faces.
    int size=(int)limit((.042f+.040f*weight)*focal/z+1,2,7);
    float rise=.13f+weight*weight*.22f;
    for(int k=0;k<2;k++) {
      V delta=diff;delta.y+=k ? rise : .026f;
      float d=dot(l.forward,delta);
      if(d<.4f) continue;
      int u=(int)(160.5f+focal*dot(l.right,delta)/d);
      int v=(int)(120.5f-focal*dot(l.up,delta)/d);
      int r=k ? size : size+1;
      if(u< -r || u>=SW+r || v< -r || v>=SH+r) continue;
      D color=mix(TEAL,GOLD,(int)(256*weight));
      for(int j=-r;j<=r;j++) {
        if((unsigned)(v+j)>=SH) continue;
        for(int n=-r;n<=r;n++) {
          int a=abs(n),b=abs(j),rad=a+(k ? b : 3*b);
          if(rad>r || (unsigned)(u+n)>=SW || d>depth[v+j][u+n]+.01f) continue;
          D *out=&pixels[v+j][u+n];
          if(!k) *out=mix(*out,color,(r-rad)*108/r);
          else if(!rad) *out=WHITE;
          else if(rad==r && r>=3) *out=mix(*out,0x422f31,136);
          else if(rad*2<=r) *out=color;
          else {
            int alpha=(r-rad+1)*140/r;
            if(bend && (!n || !j)) alpha+=68;
            *out=mix(*out,color,alpha);
          }
        }
      }
    }
  }
}
