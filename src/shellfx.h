#pragma once
// Compare confirmed host snapshots. Never replay the collection or a
// paused dash when an island, guest session or menu opens.
typedef struct {
  Families before;
  D seed,tick;
  int seat,air;
  bool live;
} ReefEvents;
static void bubbles_from(V q,int count,float size,D hue) {
  for(int i=0;i<count;i++) {
    float a=2*PI*i/count;
    V ray=v(cosf(a),0,sinf(a));
    V pos=add(q,add(mul(ray,size*.6f),v(0,.03f*(i%4),0)));
    V vel=add(mul(ray,size*(.08f+.014f*(i%4))),v(0,.082f+.012f*(i%5),0));
    motes[emitted++%LEN(motes)]=(Mote){pos,vel,s.tick,i%4 ? hue : WHITE,true};
  }
}
static void reef_feedback(ReefEvents *e) {
  bool live=page==PLAY && !sky.active && !training && !s.loss && !down(me);
  bool listen=live && e->live && e->seat==me && e->seed==s.seed && s.tick-e->tick<16;
  if(listen && s.reef.visited) {
    unsigned added=s.reef.home&~e->before.home;
    if(e->air>=60 && !s.anglers[me].airUsed && !added && get(eyes(self()))==SEA && shelter_air(self())) {
      chime(CHIME_PEARL,.49f,1.27f,0);
      chime(CHIME_PEARL,.41f,1.5f,115);
    }
    for(int i=0;i<N;i++) if(present_player(i)) {
      float g=i==me ? 1 : .67f*limit(1-dist(self()->pos,s.p[i].pos)/14,0,1);
      if(g<.04f) continue;
      Escort now=s.reef.lead[i],old=e->before.lead[i];
      if(now.child && now.child!=old.child) {
        int j=child_no(now.child),c=family_of(now.child);
        chime(CHIME_DROP,g*.52f,.79f,0);
        chime(CHIME_HATCH,g*.78f,.84f+.086f*j,47);
        bubbles_from(swimming_at(&now,1),11,.32f,scutes(kin_style(c),j));
      } else if(old.child && !now.child && !(added&(1u<<(old.child-1)))) {
        chime(CHIME_HATCH,g*.48f,.72f,0);
      }
      if(now.wait && now.wait!=WAIT_AT_CELL && !old.wait && i==me) chime(CHIME_FADE,.36f,.81f,0);
      if(s.reef.rest[i]>e->before.rest[i]) {
        chime(CHIME_WAVE,g*.79f,.96f,0);
        cue(FXWater,g*.38f,1.31f,53);
      }
      if(s.reef.glide[i] && s.tick!=e->tick) {
        V q=add(s.p[i].pos,v(0,.95f,0));
        bubbles_from(q,5,.61f,0x8beff4);
      }
      if(i==me && !s.reef.rest[i] && e->before.rest[i] && wave_ready(i))
        chime(CHIME_DROP,.35f,1.33f,0);
    }
    for(int c=0;c<COVES;c++) if(added&(7u<<(YOUNG*c))) {
      V nest=pool_pos(c,s.reef.den[c]);
      float g=limit(1.36f-dist(self()->pos,nest)/12,0,1);
      int n=home_count(&s,c);
      if(g>.04f) {
        bubbles_from(add(nest,v(0,.57f,0)),n==YOUNG ? 32 : 17,.56f,shellColors[kin_style(c)]);
        static const float answer[]={.84f,1,1.26f,1.50f,2};
        int count=n==YOUNG ? LEN(answer) : 2;
        for(int i=0;i<count;i++)
          chime(CHIME_PEARL,g*.61f,answer[count==2 ? i+n-1 : i],84*i);
        chime(CHIME_HATCH,g*.6f,.91f,count*84);
      }
      if(shell_route(tracking) && family_route(tracking)==c && tracked_shell(tracking) &&
         reunited(c,tracked_shell(tracking))) {
        tracking=0;
        for(int j=1;j<=YOUNG;j++) if(!reunited(c,j) && leading(escort_id(c,j))<0) {
          tracking=to_shell(c,j);break;
        }
      }
    }
  }
  *e=(ReefEvents){s.reef,s.seed,s.tick,me,s.anglers[me].airUsed,live};
}

// The local wake is in front of the eye. Keep the crossing clear for
// precise mining and never paint over a nearby wall or the sleeves.
static void wave_wake(void) {
  if(rawCamera || !s.reef.glide[me] || get(eyes(self()))!=SEA) return;
  float pull=wave_stroke(me);
  for(int n=0;n<24;n++) {
    float t=(BURST_TICKS-s.reef.glide[me]+poseFraction-1)*.103f+.236f*n;
    float f=t-floorf(t);
    float angle=n*(2*PI/24)+.057f*f;
    float vx=cosf(angle),vy=.75f*sinf(angle);
    float r=89+88*f;
    int x=160+roundf(vx*r),y=120+roundf(vy*r);
    int alpha=fl(pull*limit(f*6,0,1)*182);
    for(int k=0;k<=12;k++) {
      int a=x-roundf(k*vx),b=y-roundf(k*vy);
      if((unsigned)a>=SW || (unsigned)b>=SH || depth[b][a]<.34f) continue;
      pixels[b][a]=mix(pixels[b][a],k<2 ? WHITE : 0x80dfff,alpha*(13-k)/13);
    }
    if(n%3 && x>2 && y>2 && x<SW-3 && y<SH-3 && depth[y][x]>.34f) {
      for(int a=-1;a<=1;a++) for(int sign=-2;sign<=2;sign+=4) {
        D *u=&pixels[y+a][x+sign],*v=&pixels[y+sign][x+a];
        *u=mix(*u,0xb9ffff,alpha);
        *v=mix(*v,sign<0 ? WHITE : 0x6ccfef,alpha);
      }
    }
  }
}
