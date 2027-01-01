#pragma once
enum { ADD_HOLLOWS=2*ADD_HALLS, ADD_DARK=4*ADD_HALLS };
// Use the original generator and compare only the proposed work site.
// Copying a mine is explicit and only runs against the scratch image of
// the selected slot. Never regenerate the coast in the player's world.
static const char *survey_hollows(const State *t,const U *data) {
  State ref=*t;
  U *natural=calloc(MAX_CELLS,1);
  if(!natural) return "NOT ENOUGH MEMORY TO CHECK THE MINES";
  const char *error=NULL;
  for(int i=0;i<SHORES && !error;i++) {
    draw_shore(&ref,natural,i);
    for(int d=105;d<=119 && !error;d++) for(int u=50;u<=78 && !error;u++)
      for(int y=5;y<=13;y++) if(moon_span(u,y,d)) {
        int k=moon_index(i,u,y,d);
        if(data[k]!=natural[k]) { error="BUILD OR DIG IN THE HOLLOW SITE   COPY CANCELED";break; }
        int x=shore_x(i,u,d),z=shore_z(i,u,d);
        for(int j=0;j<N;j++) if(in_cell(t->p[j].pos,person,x,y,z))
          error="MOVE THE CREW AWAY FROM THE MINE";
        for(int j=0;j<M;j++) if(t->crit[j].hp>0 && in_cell(t->crit[j].pos,body(t->crit+j),x,y,z))
          error="ANIMAL IN THE WAY   TRY AGAIN LATER";
        if(error) break;
      }
  }
  free(natural);
  return error;
}
static const char *restore_hollows(State *t,U *data) {
  if (!t->far.layout || t->hollow.built) return "CHOOSE AN OLDER WIDE ISLAND";
  const char *blocked=survey_hollows(t,data);
  if(blocked) return blocked;
  carve_hollows(t,data);
  return NULL;
}
