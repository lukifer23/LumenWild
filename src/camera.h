#pragma once
// The player always aims from eye level. Only the rendering camera moves.
static bool shoulder_view(Player *camera, const Player *player) {
  *camera = *player;
  Player p = *player;
  V origin = eyes(&p), forward = dir(&p);
  V right = v(cosf(p.yaw), 0, sinf(p.yaw));
  V offset = add(mul(forward, -3.3f), add(mul(right, 1.42f), v(0,.69f,0)));
  float length = sqrtf(dot(offset, offset));
  V ray = mul(offset, 1 / length);
  float reach = length;
  // Sweep the center and four edges so corners and glass stop the camera.
  V edges[] = {v(0,0,0), mul(right,.16f), mul(right,-.16f),
               v(0,.16f,0), v(0,-.16f,0)};
  for (int i = 0; i < LEN(edges); i++) {
    V from = add(origin, edges[i]);
    Hit obstacle = trace(from, ray, length, true);
    if (obstacle.k >= 0)
      reach = fminf(reach, obstacle.t - .22f);
  }
  Hit aimAt = aim(&p);
  V target = add(origin, mul(forward, aimAt.t));
  for (; reach > 1.55f; reach -= .25f) {
    V eye = add(origin, mul(ray, reach));
    if (!finiteV(eye) || solid(get(eye)))
      continue;
    V to = add(target, mul(eye,-1));
    float distance = sqrtf(dot(to,to));
    Hit sight = trace(eye, mul(to,1/distance), distance, true);
    if (sight.k >= 0 && sight.t < distance - .04f)
      continue;
    camera->pos = add(eye, v(0,-1.57f,0));
    camera->yaw = atan2f(to.x,-to.z);
    camera->pitch = atan2f(to.y,hypotf(to.x,to.z));
    return true;
  }
  return false;
}

// Camera-local geometry for the sleeve, cuff, glove and selected material.
static void draw_hand(Player *p) {
  Lens l = {v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,1)};
  Motion m=motion[me];
  float walking=m.speed,gait=m.phase,lift=m.landing;
  float breath = .0035f*sinf(s.tick*.082f);
  float bob = .012f*walking*cosf(gait*2) + breath;
  float recoil=mining && p->inv[PICK] ? .009f*swing*cosf(s.tick*2.45f) : 0;
  bob-=m.wing*.041f;
  float push=swing*(mining ? .105f : .072f)-.03f*windup;
  // Alternate the striking arc. Let the wrist drop and roll back after contact.
  float arc=mining ? strokeSide : .55f;
  push+=arc*(.026f*followThrough-.018f*windup);
  bob+=.032f*windup-.027f*followThrough-.17f*equipDip;
  bool dive=get(eyes(p))==SEA;
  float stroke=s.tick*.21f;
  if (dive && !mining) {
    bob+=.038f*cosf(stroke);
    push+=.042f*sinf(stroke);
    recoil+=.052f*sinf(stroke+.6f);
  } else if (get(p->pos)==SEA) bob+=.022f*sinf(stroke);
  Joint arm = {v(.235f + .015f*walking*sinf(gait) - push,
                 -.221f+bob+.073f*swing-.04f*lift,.275f+.068f*swing-.052f*windup+recoil),
               v(.936f,0,.352f),v(0,1,0),v(-.352f,0,.936f)};
  arm = pivot(arm,0,0,0,.23f+(mining ? .06f : .28f)*swing+.22f*windup);
  if (!dive && !mining && p->belt[p->slot]==BUSH) {
    // Bring the berry bunch forward in the palm as the grazer approaches.
    float extend=offering*(1-swing);
    arm.pos=add(arm.pos,v(-.089f*extend,.047f*extend,.096f*extend));
  }
  float roll=arc*(.31f*windup-.28f*swing-.39f*followThrough);
  if (dive && !mining) roll+=.40f*cosf(stroke);
  V right=arm.right;
  arm.right=add(mul(right,cosf(roll)),mul(arm.up,sinf(roll)));
  arm.up=add(mul(arm.up,cosf(roll)),mul(right,-sinf(roll)));
  cube(l,arm,0,0,0,.13f,.135f,.16f,0x26b4ad);
  cube(l,arm,0,0,.086f,.14f,.146f,.04f,0x19364a);
  cube(l,arm,0,0,.113f,.144f,.15f,.018f,GOLD);
  cube(l,arm,0,0,.17f,.118f,.116f,.11f,0x985132);
  cube(l,arm,-.055f,.04f,.175f,.043f,.068f,.065f,0xe39850);
  if (dive && !mining) {
    float sweep=sinf(stroke);
    Joint left={v(-.198f-.046f*sweep,-.18f-.035f*cosf(stroke),.36f-.09f*sweep),
                v(.96f,0,-.28f),v(0,1,0),v(.28f,0,.96f)};
    left=pivot(left,0,0,0,.18f-.15f*cosf(stroke));
    cube(l,left,0,0,-.075f,.12f,.12f,.24f,0x26b4ad);
    cube(l,left,0,0,.054f,.126f,.125f,.028f,GOLD);
    cube(l,left,0,0,.125f,.119f,.082f,.124f,0x985132);
    cube(l,left,.059f,.015f,.125f,.034f,.046f,.068f,0xe39850);
  }
  int item = p->belt[p->slot];
  if (mining && p->inv[PICK]) {
    cube(l,arm,0,.04f,.25f,.105f,.107f,.22f,0x39445c);
    cube(l,arm,0,.04f,.34f,.12f,.124f,.045f,0xd97441);
    cube(l,arm,0,.04f,.39f,.081f,.081f,.086f,TEAL);
    float turn = s.tick*1.1f;
    for (int i=-1;i<=1;i+=2)
      cube(l,arm,i*.021f*cosf(turn),.04f+i*.021f*sinf(turn),.45f,.027f,.027f,.065f,WHITE);
  } else if (!mining && (!dive || swing>.01f) && p->inv[item]) {
    Joint prop = pivot(arm,0,.064f,.235f,-.32f);
    prop.up=mul(prop.up,.76f);
    prop.right=mul(prop.right,.76f);
    prop.forward=mul(prop.forward,.76f);
    D col = tint[item];
    if (item==BUSH || item==FRUIT) {
      for (int j=-1;j<=1;j++)
        cube(l,prop,.051f*j,j==0 ? .024f : -.026f,.01f*j,.072f,.074f,.068f,
             j==0 ? 0xf66245 : col);
      cube(l,prop,.026f,.069f,0,.092f,.026f,.043f,0x609a4b);
      return;
    }
    cube(l,prop,0,0,0,.15f,.15f,.15f,col);
    if (item == BOARD || item == BLOCK || item == BRICK) {
      for(int i=-1;i<=1;i++) {
        cube(l,prop,0,i*.05f,0,.151f,.006f,.152f,lit(col,137));
        cube(l,prop,i*.05f,0,0,.005f,.152f,.149f,lit(col,167));
      }
    } else if (item == LAMP) {
      cube(l,prop,0,0,-.077f,.105f,.11f,.006f,WHITE);
      cube(l,prop,0,.073f,0,.168f,.026f,.168f,0x7e3832);
    }
  }
}
