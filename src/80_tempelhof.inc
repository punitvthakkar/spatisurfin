namespace thf {

struct Path { const v2* p; int n; };
struct Strip { v2 a, b; const char* west; const char* east; };
struct Station { float s, y, rx, ry; };
struct Tri { v2 a, b, c; };

const v2 kArc{-368.84f, -268.42f};
const float kInner = 594.4f, kOuter = 654.3f, kGate = 607.f, kCourt = 634.f;
const float kArc0 = -183.1f * PI / 180, kArc1 = -74.5f * PI / 180;
const float kHall0 = -140.5f * PI / 180, kHall1 = -123.7f * PI / 180;
const float kOpen0 = -150.f * PI / 180, kOpen1 = -114.f * PI / 180;
const float kMark = 19.f / 64;
const int kBays = 54;
const uint32_t kLime = rgb(238, 230, 212), kLimeDark = rgb(206, 198, 180), kSteel = rgb(150, 156, 152), kWhite = rgb(238, 238, 234);
const uint32_t kPaint = rgb(250, 249, 242), kWood = rgb(196, 160, 118);

const Strip kStrips[2] = {{{-970, 76}, {1096, -71}, "09L", "27R"}, {{-679, 468}, {1187, 395}, "09R", "27L"}};

const v2 kFenceApron[] = {{-296,-587},{-336,-591},{-405,-590},{-433,-586},{-463,-579},{-500,-565},{-534,-547},{-564,-528},{-587,-508},{-608,-487},{-628,-462},{-646,-436},{-660,-409},{-734,-246},{-865,-240},{-864,-212},{-909,-210},{-905,-132},{-1018,-125},{-1077,-128}};
const v2 kFenceEast[] = {{1246,447},{1251,443},{1256,435},{1240,351},{1226,333},{1205,322},{1123,-166},{1101,-194},{1082,-310},{1060,-319},{978,-305},{964,-386},{886,-414},{831,-436},{788,-447}};
const v2 kFenceNorth[] = {{-56,-787},{-73,-793},{-104,-783},{-203,-803},{-219,-800},{-238,-716},{-255,-716},{-274,-656},{-286,-660},{-355,-668},{-401,-667},{-444,-660},{-430,-587}};
const v2 kFenceNorth2[] = {{-296,-587},{-50,-563},{-30,-578},{4,-711}};
const v2 kBirds[] = {{789,-299},{783,-338},{776,-335},{749,-385},{728,-375},{739,-355},{709,-340},{741,-277},{758,-284},{789,-299}};
const v2 kDogs1[] = {{-818,504},{-703,500},{-635,590},{-659,608},{-689,570},{-696,575},{-821,512},{-818,504}};
const v2 kDogs2[] = {{716,-192},{790,-172},{894,-153},{899,-94},{723,-81},{716,-192}};
const v2 kDogs3[] = {{854,449},{1002,443},{1006,445},{1008,484},{1006,498},{860,591},{854,449}};
const v2 kVortac[] = {{314,189},{211,194},{213,229},{316,224},{314,189}};
const v2 kBall1[] = {{179,-750},{107,-789},{106,-794},{145,-866},{157,-860},{166,-854},{180,-837},{186,-826},{191,-809},{193,-792},{191,-778},{184,-758},{179,-750}};
const v2 kBall2[] = {{218,-729},{225,-740},{234,-752},{246,-763},{252,-768},{273,-775},{286,-778},{303,-778},{322,-774},{340,-765},{335,-751},{300,-688},{294,-687},{218,-729}};
const v2 kGarden1[] = {{988,36},{990,48},{997,78},{994,90},{993,108},{999,110},{1058,97},{1043,8},{989,16}};
const v2 kGarden2[] = {{992,104},{990,110},{968,113},{963,72},{983,70},{991,74},{994,82}};
const v2 kGarden3[] = {{963,70},{958,21},{980,17},{984,25},{987,45},{991,63},{983,68}};
const v2 kGarden4[] = {{1078,72},{1131,65},{1122,7},{1071,27}};
const v2 kGarden5[] = {{7,-692},{52,-686},{62,-711},{43,-718},{16,-730}};
const v2 kBeer[] = {{468,-466},{496,-493},{522,-466},{494,-439}};
const v2 kBoards[] = {{318,-654},{244,-203},{-300,-533},{325,-499},{979,-86},{-1031,388},{-813,90},{-135,-7},{-754,440},{252,-202},{7,-274},{22,-409},{-24,-492},{924,126},{944,210},{953,243},{984,371},{247,228},{142,405},{78,558},{-965,-108},{296,-509},{442,-429},{232,-501},{710,708},{-708,-246},{-698,35},{-784,443},{1125,-193}};
const v2 kGrills[] = {{343,-632},{460,-488},{438,-518}, {-540,540}, {-470,560}, {-500,520}};
const v2 kLookouts[] = {{345,-655},{1106,-160},{202,-508}};
const v2 kHoops[] = {{-854,54},{-852,81}};

const v2 kField[] = {{-1085,-100},{-960,-235},{-900,-500},{-700,-760},{-400,-860},{-200,-850},{120,-870},{420,-800},{420,-500},{780,-445},{960,-390},{980,-300},{1080,-310},{1120,-170},{1205,320},{1240,350},{1245,440},{1010,500},{700,640},{100,640},{-620,620},{-830,510},{-1050,400}};

template <int N> constexpr Path path(const v2 (&p)[N]) { return {p, N}; }

const Path kGardens[] = {path(kGarden1), path(kGarden2), path(kGarden3), path(kGarden4), path(kGarden5)};

struct Shared {
  int map = -1, terminal = -1, radar = -1, vortac = -1;
  std::vector<Tri> roof;
  std::vector<int> sheds;
  GpuMesh kite[3] = {-1, -1, -1}, line = -1, sock = -1, bike = -1, figure = -1;
};
Shared gT;

struct Area2 { v2 lo, hi; int lod; bool has(v2 p) const { return p.x >= lo.x && p.x < hi.x && p.y >= lo.y && p.y < hi.y; } };

v2 polar(float r, float a) { return {kArc.x + r * cosf(a), kArc.y + r * sinf(a)}; }
v3 up(v2 p, float y) { return {p.x, y, p.y}; }
v2 perp(v2 d) { return {-d.y, d.x}; }
float yaw2(v2 d) { return yawOf({d.x, 0, d.y}); }

void face(Mesh& m, v3 a, v3 b, v3 c, v3 d, v3 out, uint8_t mat, uint32_t col, v2 uv, uint8_t ao = 255) {
  if (dot(cross(c - a, d - b), out) < 0) { std::swap(a, b); std::swap(c, d); }
  m.quad(a, b, c, d, mat, col, {0, 0}, uv, ao);
}

void wall(Mesh& m, v2 a, v2 b, float y0, float y1, v2 n, float off, uint8_t mat, uint32_t col, uint8_t ao = 255) {
  v2 o = n * off;
  face(m, up(a + o, y0), up(b + o, y0), up(b + o, y1), up(a + o, y1), {n.x, 0, n.y}, mat, col, {len(b - a), y1 - y0}, ao);
}

void flat(Mesh& m, v2 a, v2 b, float half, float y, uint8_t mat, uint32_t col, float uvScale = 1) {
  v2 s = perp(norm(b - a)) * half;
  face(m, up(a - s, y), up(a + s, y), up(b + s, y), up(b - s, y), {0, 1, 0}, mat, col, {2 * half * uvScale, len(b - a) * uvScale});
}

void facade(Mesh& m, v2 a, v2 b, v2 n, float h, int rows, float pitch, int lod) {
  float L = len(b - a);
  if (L < .3f) return;
  v2 d = (b - a) / L;
  wall(m, a, b, 0, h, n, 0, M_SANDSTONE, kLime);
  wall(m, a, b, 0, 1.1f, n, .06f, M_GRANITE, rgb(170, 164, 154));
  v2 e = n * .45f;
  face(m, up(a, h), up(b, h), up(b + e, h), up(a + e, h), {0, 1, 0}, M_SANDSTONE, kLimeDark, {L, .5f});
  wall(m, a, b, h - .7f, h, n, .45f, M_SANDSTONE, kLime);
  face(m, up(a, h - .7f), up(b, h - .7f), up(b + e, h - .7f), up(a + e, h - .7f), {0, -1, 0}, M_SANDSTONE, kLimeDark, {L, .5f}, 150);
  int count = (int)(L / pitch);
  float rowH = (h - 2.2f) / rows;
  for (int i = 0; i < count; i++) {
    v2 c = a + d * ((i + .5f) * L / count);
    for (int r = 0; r < rows; r++) {
      float y = 1.6f + r * rowH, wh = rowH * .66f, hw = .62f;
      if (!lod) {
        wall(m, c - d * (hw + .2f), c + d * (hw + .2f), y - .2f, y + wh + .2f, n, .05f, M_SANDSTONE, rgb(250, 244, 230));
        wall(m, c - d * (hw + .26f), c + d * (hw + .26f), y - .3f, y - .16f, n, .16f, M_SANDSTONE, kLime);
      }
      wall(m, c - d * hw, c + d * hw, y, y + wh, n, .08f, M_WINDOW, rgb(206, 204, 190));
      if (!lod) {
        wall(m, c - d * .03f, c + d * .03f, y, y + wh, n, .11f, M_FLAT, kWhite);
        wall(m, c - d * hw, c + d * hw, y + wh * .62f, y + wh * .62f + .06f, n, .11f, M_FLAT, kWhite);
      }
    }
  }
}

bool nearPath(v2 p, float margin) {
  static thread_local std::vector<int> b, r, a, n;
  mapNear(p, 24, b, r, a, n);
  for (int id : r) {
    const Road& q = gMap.r[id];
    if (q.kind > RD_FOOT || q.tunnel) continue;
    float reach = std::max(1.2f, q.width * .5f) + margin;
    for (int k = 0; k + 1 < q.n; k++) {
      v2 e = q.p[k + 1] - q.p[k], g = p - q.p[k];
      float t = saturate(dot(g, e) / std::max(1e-4f, dot(e, e)));
      if (len(g - e * t) < reach) return true;
    }
  }
  return false;
}

void fence(Mesh& m, const Area2& t, Path q, float h, uint32_t col) {
  if (t.lod) return;
  for (int k = 0; k + 1 < q.n; k++) {
    float L = len(q.p[k + 1] - q.p[k]);
    v2 d = (q.p[k + 1] - q.p[k]) / L, n = perp(d);
    int panels = std::max(1, (int)(L / 2.5f + .5f));
    float w = L / panels;
    for (int i = 0; i < panels; i++) {
      v2 a = q.p[k] + d * (i * w), c = a + d * (w * .5f);
      if (!t.has(c)) continue;
      if (nearPath(c, .6f)) {
        if (!nearPath(c - d * w, .6f) || !nearPath(c + d * w, .6f)) m.box(up(a, 1.3f), {.14f, 1.3f, .14f}, yaw2(d), M_STEEL_PAINT, rgb(196, 60, 44));
        continue;
      }
      m.box(up(a, h * .5f), {.035f, h * .5f, .035f}, yaw2(d), M_METAL, col);
      for (int side = -1; side <= 1; side += 2) {
        for (float y : {.08f, h * .5f, h - .06f}) wall(m, a, a + d * w, y, y + .035f, n * (float)side, .02f, M_METAL, col);
        for (float s = .25f; s < w; s += .25f) wall(m, a + d * s, a + d * (s + .014f), .08f, h, n * (float)side, .012f, M_METAL, col);
      }
      mapSolid(c, {w * .5f, .06f}, yaw2(perp(d)), 0, h, M_METAL);
    }
  }
}

void terminalBay(Mesh& m, int bay, int lod) {
  float step = (kArc1 - kArc0) / kBays, a0 = kArc0 + bay * step, a1 = a0 + step, am = a0 + step * .5f;
  v2 radial{cosf(am), sinf(am)}, tangent = perp(radial);
  bool open = am > kOpen0 && am < kOpen1, hall = am > kHall0 && am < kHall1;
  float back = open ? kCourt : kGate;
  auto P = [&](float r, float a, float y) { return up(polar(r, a), y); };
  if (!hall) facade(m, polar(kOuter, a0), polar(kOuter, a1), radial, 19.5f, 4, 2.55f, lod);
  face(m, P(kCourt, a0, 19.5f), P(kCourt, a1, 19.5f), P(kOuter, a1, 19.5f), P(kOuter, a0, 19.5f), {0, 1, 0}, M_ROOF_BITUMEN, rgb(210, 208, 202), {22, 20});
  face(m, P(kInner, a0, 16.2f), P(kInner, a1, 16.2f), P(kCourt, a1, 19.5f), P(kCourt, a0, 19.5f), {0, 1, 0}, M_ROOF_BITUMEN, rgb(222, 220, 214), {22, 40});
  face(m, P(kInner, a0, 14.2f), P(kInner, a1, 14.2f), P(kInner, a1, 16.2f), P(kInner, a0, 16.2f), {-radial.x, 0, -radial.y}, M_CONCRETE, rgb(226, 222, 210), {21, 2});
  face(m, P(kInner, a0, 14.2f), P(kInner, a1, 14.2f), P(back, a1, 15.4f), P(back, a0, 15.4f), {0, -1, 0}, M_PANEL, rgb(196, 194, 184), {21, back - kInner}, 170);
  v3 in{-radial.x, 0, -radial.y};
  v2 b0 = polar(back, a0), b1 = polar(back, a1), d = norm(b1 - b0);
  float L = len(b1 - b0);
  face(m, up(b0, 0), up(b1, 0), up(b1, 15.4f), up(b0, 15.4f), in, open ? M_SANDSTONE : M_STEEL_PAINT, open ? kLime : rgb(168, 174, 166), {L, 15.4f}, 215);
  int leaves = open ? 8 : 6;
  for (int i = 0; i < leaves; i++) {
    v2 g0 = b0 + d * ((i + .08f) * L / leaves), g1 = b0 + d * ((i + .92f) * L / leaves);
    if (open) {
      wall(m, g0, g1, .3f, 4.4f, -radial, .08f, M_WINDOW, rgb(206, 208, 200));
      wall(m, g0, g1, 6.2f, 12.8f, -radial, .08f, M_WINDOW, rgb(206, 208, 200));
    } else {
      wall(m, g0, g1, 5.2f, 7.6f, -radial, .07f, M_WINDOW, rgb(180, 188, 182));
      wall(m, g0, g1, 8.2f, 10.6f, -radial, .07f, M_WINDOW, rgb(180, 188, 182));
      wall(m, g0, g1, 11.2f, 13.6f, -radial, .07f, M_WINDOW, rgb(180, 188, 182));
    }
    if (lod) continue;
    wall(m, g1 + d * .1f, g1 + d * .32f, 0, 15, -radial, .22f, M_STEEL_PAINT, rgb(112, 120, 114));
    for (int k = 1; k < 4 && !open; k++) {
      v2 g = lerp(g0, g1, k * .25f);
      wall(m, g - d * .04f, g + d * .04f, 5.2f, 13.6f, -radial, .1f, M_STEEL_PAINT, rgb(120, 128, 122));
    }
  }
  if (open) wall(m, b0, b1, 4.9f, 5.5f, -radial, 1.6f, M_CONCRETE, rgb(214, 210, 198));
  for (float edge : {kOpen0, kOpen1}) {
    if (!open || fabsf(am - edge) > step * .75f) continue;
    float a = edge < -2.3f ? a0 : a1;
    face(m, P(kGate - 1, a, 0), P(kCourt, a, 0), P(kCourt, a, 15.4f), P(kGate - 1, a, 14.6f), up(tangent * (edge < -2.3f ? 1.f : -1.f), 0), M_SANDSTONE, kLime, {27, 15}, 220);
  }
  if (bay == 0 || bay == kBays - 1) {
    float a = bay ? a1 : a0;
    face(m, P(kGate, a, 0), P(kOuter, a, 0), P(kOuter, a, 19.5f), P(kGate, a, 15.4f), up(tangent * (bay ? 1.f : -1.f), 0), M_SANDSTONE, kLime, {47, 19});
    face(m, P(kInner, a, 14.2f), P(kGate, a, 14.2f), P(kGate, a, 17.2f), P(kInner, a, 16.2f), up(tangent * (bay ? 1.f : -1.f), 0), M_CONCRETE, rgb(226, 222, 210), {13, 3});
    face(m, P(kGate, a, 15.4f), P(kOuter, a, 19.4f), P(kCourt, a, 19.5f), P(kGate, a, 17.2f), up(tangent * (bay ? 1.f : -1.f), 0), M_SANDSTONE, kLime, {47, 3});
  }
  if (lod) return;
  for (int k = 0; k < 2; k++) {
    float a = a0 + step * k * .5f;
    v2 side = perp({cosf(a), sinf(a)}) * .22f;
    for (float s : {-1.f, 1.f}) {
      v2 o = side * s, f = polar(kInner + .4f, a) + o, e = polar(back, a) + o;
      face(m, up(f, 13.5f), up(e, 11.8f), up(e, 15.4f), up(f, 14.2f), {o.x, 0, o.y}, M_STEEL_PAINT, rgb(158, 162, 156), {30, 3}, 200);
    }
    v2 f = polar(kInner + .4f, a), e = polar(back, a);
    face(m, up(f - side, 13.5f), up(f + side, 13.5f), up(e + side, 11.8f), up(e - side, 11.8f), {0, -1, 0}, M_STEEL_PAINT, rgb(140, 144, 138), {1, 30}, 170);
  }
  v2 mast = polar(kInner + .2f, am);
  m.box(up(mast, 14.f), {1.1f, .16f, .24f}, yaw2(-radial), M_METAL, kSteel);
  m.box(up(mast - radial * .27f, 13.98f), {.95f, .1f, .04f}, yaw2(-radial), M_EMISSIVE, rgb(255, 240, 214));
  if (bay % 2) rdLightStatic(up(mast - radial * 4.f, 11.f), {2.6f, 2.3f, 1.8f}, 34, LK_LAMP);
  mapSolid(polar((back + kOuter) * .5f, am), {L * .5f + .6f, (kOuter - back) * .5f}, yaw2(radial), 0, 19.5f, M_STONE);
}

void stairTower(Mesh& m, float a, int lod) {
  v2 r{cosf(a), sinf(a)}, s = perp(r), c = polar(kOuter + 4.2f, a);
  float h = 25.5f;
  m.box(up(c, h * .5f), {6.6f, h * .5f, 4.4f}, yaw2(r), M_SANDSTONE, kLime);
  m.box(up(c, h + .25f), {6.9f, .25f, 4.7f}, yaw2(r), M_SANDSTONE, kLimeDark);
  v2 f = c + r * 4.4f;
  for (int i = -2; i <= 2; i++) wall(m, f + s * (i * 2.1f - .5f), f + s * (i * 2.1f + .5f), 5.f, 23.f, r, .06f, M_WINDOW, rgb(206, 204, 190));
  if (lod) return;
  wall(m, f - s * 1.1f, f + s * 1.1f, 0, 3.4f, r, .1f, M_WOOD, rgb(120, 84, 56));
  mapSolid(c, {6.6f, 4.4f}, yaw2(r), 0, h, M_STONE);
}

void mainBuilding(Mesh& m, const Area2& t) {
  const Bld& b = gMap.b[gT.terminal];
  for (int k = 0; k < b.n; k++) {
    v2 p = b.p[k], q = b.p[(k + 1) % b.n], c = (p + q) * .5f;
    float r = len(c - kArc), a = atan2f(c.y - kArc.y, c.x - kArc.x);
    if (r < 664.5f && (a < kHall0 || a > kHall1 || r < 610) && len(q - p) > .2f) continue;
    if (!t.has(c)) continue;
    v2 d = norm(q - p), n = perp(d);
    float L = len(q - p);
    if (L > 60 && L < 80 && c.x > -900 && c.y < -830) {
      facade(m, p, q, n, 24, 1, 3.2f, t.lod);
      if (!t.lod) textMesh(m, up(c + n * .3f, 22.4f), {n.x, 0, n.y}, 1.1f, rgb(92, 84, 66), "ZENTRALFLUGHAFEN", M_METAL);
    } else {
      facade(m, p, q, n, 22, 5, 2.7f, t.lod);
    }
    if (!t.lod) mapSolid(c - n * .5f, {L * .5f, .5f}, yaw2(n), 0, 22, M_STONE);
  }
  for (const Tri& q : gT.roof) {
    if (!t.has((q.a + q.b + q.c) / 3)) continue;
    uint32_t i = m.vert(up(q.a, 22), {0, 1, 0}, M_ROOF_BITUMEN, rgb(214, 210, 202), {fmodf(q.a.x + 2000, 128), fmodf(q.a.y + 2000, 128)});
    m.vert(up(q.b, 22), {0, 1, 0}, M_ROOF_BITUMEN, rgb(214, 210, 202), {fmodf(q.a.x + 2000, 128) + q.b.x - q.a.x, 40});
    m.vert(up(q.c, 22), {0, 1, 0}, M_ROOF_BITUMEN, rgb(214, 210, 202), {40, fmodf(q.a.y + 2000, 128) + q.c.y - q.a.y});
    if (cross(q.b - q.a, q.c - q.a) > 0) m.tri(i, i + 2, i + 1); else m.tri(i, i + 1, i + 2);
  }
  float axis = -132.2f * PI / 180;
  v2 r{cosf(axis), sinf(axis)}, s = perp(r), c = polar(712, axis), edge = polar(kInner + 1, axis);
  if (t.has(edge)) textMesh(m, up(edge, 18.4f), {-r.x, 0, -r.y}, 3.6f, rgb(236, 236, 230), "BERLIN TEMPELHOF", M_FLAT);
  if (!t.has(c)) return;
  m.box(up(c, 25), {25, 5, 52}, yaw2(r), M_SANDSTONE, kLime);
  m.box(up(c, 30.4f), {25.6f, .4f, 52.6f}, yaw2(r), M_COPPER, rgb(196, 206, 196));
  for (int e = -1; e <= 1; e += 2)
    for (int i = -9; i <= 9; i++) {
      v2 w = c + r * (i * 5.2f) + s * (25.f * e);
      wall(m, w - r * 1.1f, w + r * 1.1f, 23, 29, s * (float)e, .08f, M_WINDOW, rgb(214, 208, 190));
    }
}

void controlTower(Mesh& m, int lod) {
  v2 c{-965.5f, -241.5f};
  m.box(up(c, 18), {4.8f, 18, 4.8f}, .04f, M_SANDSTONE, kLime);
  m.box(up(c, 36.5f), {5.8f, .5f, 5.8f}, .04f, M_CONCRETE, kWhite);
  m.box(up(c, 39), {4.6f, 2.2f, 4.6f}, .04f, M_WINDOW, rgb(150, 176, 178));
  m.box(up(c, 41.6f), {5.6f, .4f, 5.6f}, .04f, M_METAL, rgb(208, 210, 208));
  m.cyl(up(c, 42), .09f, .05f, 7, 6, M_METAL, kSteel);
  if (lod) return;
  for (int i = 0; i < 4; i++) {
    v3 f = yawFwd(.04f + i * PI * .5f), r = yawRight(.04f + i * PI * .5f);
    v2 o = c + v2{f.x, f.z} * 4.8f, s{r.x, r.z}, n{f.x, f.z};
    for (int k = 0; k < 8; k++) wall(m, o - s * .8f, o + s * .8f, 3 + k * 4.f, 5.4f + k * 4.f, n, .06f, M_WINDOW, rgb(206, 204, 190));
    for (float y : {37.5f, 38.f}) m.tube(up(c + n * 5.7f - s * 5.7f, y), up(c + n * 5.7f + s * 5.7f, y), .035f, 4, M_METAL, kSteel);
  }
}

void radarTower(Mesh& m, int lod) {
  v2 c{-185, -844.5f};
  m.cyl(up(c, 0), 2.5f, 2.3f, 57, lod ? 8 : 16, M_CONCRETE, rgb(226, 222, 212));
  auto leg = [&](int i, float y) { float a = i * PI * .5f + .4f, w = lerp(8.2f, 4.2f, y / 56); return up(c + v2{cosf(a), sinf(a)} * w, y); };
  for (int i = 0; i < 4; i++)
    for (int k = 0; k < 8; k++) {
      float y0 = k * 7.f, y1 = y0 + 7;
      m.tube(leg(i, y0), leg(i, y1), .26f, lod ? 3 : 6, M_METAL, rgb(236, 238, 234));
      m.tube(leg(i, y1), leg(i + 1, y1), .13f, 3, M_METAL, rgb(226, 228, 224));
      if (lod) continue;
      m.tube(leg(i, y0), leg(i + 1, y1), .1f, 4, M_METAL, rgb(226, 228, 224));
      m.tube(leg(i + 1, y0), leg(i, y1), .1f, 4, M_METAL, rgb(226, 228, 224));
    }
  m.cyl(up(c, 56), 6.4f, 6.8f, 1.2f, lod ? 10 : 24, M_CONCRETE, kWhite);
  v2 dome[13];
  for (int i = 0; i < 13; i++) { float a = -1.05f + (PI * .5f + 1.05f) * i / 12; dome[i] = {std::max(0.f, 7.1f * cosf(a)), 7.f + 7.1f * sinf(a)}; }
  m.lathe(up(c, 57.2f), dome, 13, lod ? 10 : 20, M_PANEL, rgb(250, 250, 246));
  if (lod) return;
  for (int i = 0; i < 20; i++) {
    float a = i * PI / 10, b = a + PI / 10;
    v3 p = up(c + v2{cosf(a), sinf(a)} * 6.7f, 57.2f), q = up(c + v2{cosf(b), sinf(b)} * 6.7f, 57.2f);
    m.tube(p, p + v3{0, 1.1f, 0}, .03f, 4, M_METAL, kSteel);
    m.tube(p + v3{0, 1.1f, 0}, q + v3{0, 1.1f, 0}, .03f, 4, M_METAL, kSteel);
  }
  mapSolid(c, {6, 6}, .4f, 0, 57, M_CONCRETE);
}

void vortac(Mesh& m, int lod) {
  v2 c{263, 209};
  m.cyl(up(c, 0), 7.5f, 7.5f, 4.2f, lod ? 10 : 24, M_PLASTER, kWhite);
  m.cyl(up(c, 4.2f), 9.5f, 9.5f, .35f, lod ? 10 : 24, M_CONCRETE, kWhite);
  v2 cone[4] = {{1.9f, 0}, {1.9f, 2.6f}, {1.f, 4.6f}, {0, 5.2f}};
  m.lathe(up(c, 4.55f), cone, 4, lod ? 8 : 16, M_PANEL, rgb(246, 246, 240));
  if (lod) return;
  for (int i = 0; i < 24; i++) { float a = i * PI / 12; m.cyl(up(c + v2{cosf(a), sinf(a)} * 8.9f, 4.55f), .05f, .05f, 1.4f, 5, M_METAL, kSteel); }
  mapSolid(c, {7, 7}, 0, 0, 4.5f, M_CONCRETE);
}

void minarets(Mesh& m, int lod) {
  for (v2 c : {v2{527, -723.5f}, v2{510.4f, -707.6f}}) {
    v2 s[9] = {{1.5f, 0}, {1.5f, 9}, {1.15f, 10.5f}, {1.1f, 24}, {1.9f, 25}, {1.9f, 26.1f}, {.95f, 26.2f}, {.95f, 30}, {0, 37.1f}};
    m.lathe(up(c, 0), s, 9, lod ? 8 : 16, M_PLASTER, rgb(246, 242, 232));
    m.cyl(up(c, 30), 1.05f, 0, 7.4f, lod ? 8 : 16, M_METAL, rgb(120, 134, 138));
    if (!lod) mapSolid(c, {1.4f, 1.4f}, 0, 0, 30, M_STONE);
  }
}

void airliftMemorial(Mesh& m, int lod) {
  v2 c{-989.6f, -1010.1f};
  const uint32_t stone = rgb(232, 228, 218);
  m.box(up(c, .35f), {5.5f, .35f, 4.5f}, 0, M_CONCRETE, stone);
  auto at = [](float t) { float a = t * 1.25f; return v2{-15.5f * (1 - cosf(a)), .7f + 20.5f * sinf(a)}; };
  const int steps = lod ? 6 : 14;
  for (int i = 0; i < steps; i++) {
    float t0 = (float)i / steps, t1 = (i + 1.f) / steps;
    v2 p = at(t0), q = at(t1), n = norm(perp(q - p)) * lerp(.75f, .28f, t0);
    bool split = t0 > .32f;
    float half = lerp(3.1f, 3.9f, t0);
    for (int k = split ? -1 : 0; k <= (split ? 1 : 0); k++) {
      float z = k * half * .72f, w = split ? half * .2f : half;
      auto P = [&](v2 g, float side, float dz) { return v3{c.x + g.x + n.x * side, g.y + n.y * side, c.y + z + dz * w}; };
      for (float side : {-1.f, 1.f}) face(m, P(p, side, -1), P(p, side, 1), P(q, side, 1), P(q, side, -1), v3{n.x, n.y, 0} * side, M_CONCRETE, stone, {2 * w, len(q - p)});
      for (float dz : {-1.f, 1.f}) face(m, P(p, -1, dz), P(p, 1, dz), P(q, 1, dz), P(q, -1, dz), {0, 0, dz}, M_CONCRETE, stone, {1, len(q - p)}, 220);
    }
  }
  if (!lod) mapSolid(c - v2{.6f, 0}, {1.6f, 3.4f}, 0, 0, 12, M_CONCRETE);
}

void loft(Mesh& m, const m4& M, const Station* q, int n, int seg, uint8_t mat, uint32_t col, uint32_t belly) {
  uint32_t base = (uint32_t)m.v.size();
  for (int k = 0; k < n; k++)
    for (int i = 0; i <= seg; i++) {
      float a = 2 * PI * i / seg, c = cosf(a), s = sinf(a);
      m.vert(mulP(M, {q[k].rx * c, q[k].y + q[k].ry * s, q[k].s}), norm(mulD(M, {c, s, 0})), mat, s < -.2f ? belly : col, {(float)i / seg * 8, q[k].s + 20});
    }
  for (int k = 0; k + 1 < n; k++)
    for (int i = 0; i < seg; i++) {
      uint32_t a = base + k * (seg + 1) + i, b = a + seg + 1;
      m.tri(a, a + 1, b + 1);
      m.tri(a, b + 1, b);
    }
}

void wing(Mesh& m, const m4& M, v3 root, v3 tip, float c0, float c1, float th, uint8_t mat, uint32_t col) {
  v3 e = tip - root, t = fabsf(e.y) > fabsf(e.x) ? v3{1, 0, 0} : v3{0, 1, 0};
  v3 f{0, 0, 1};
  auto P = [&](v3 o, float c, float z, float y) { return mulP(M, o + f * (c * z) + t * (y * th * c)); };
  for (float s : {-1.f, 1.f}) {
    v3 out = mulD(M, t * s);
    face(m, P(root, c0, -.5f, 0), P(tip, c1, -.5f, 0), P(tip, c1, -.2f, s), P(root, c0, -.2f, s), out, mat, col, {c0 * .3f, len(e)});
    face(m, P(root, c0, -.2f, s), P(tip, c1, -.2f, s), P(tip, c1, .5f, 0), P(root, c0, .5f, 0), out, mat, col, {c0 * .7f, len(e)});
  }
}

void prop(Mesh& m, const m4& M, v3 hub, float r, int blades) {
  v3 h = mulP(M, hub);
  float yaw = yawOf(mulD(M, {0, 0, -1}));
  m.box(h, {.2f, .2f, .3f}, yaw, M_METAL, rgb(170, 172, 172));
  for (int i = 0; i < blades; i++) {
    float a = 2 * PI * i / blades + .5f;
    v3 tip = mulP(M, hub + v3{cosf(a) * r, sinf(a) * r, 0}), side = norm(mulD(M, {-sinf(a), cosf(a), 0})) * .13f, out = mulD(M, {0, 0, -1});
    for (float s : {-1.f, 1.f}) face(m, h - side, h + side, tip + side * .7f, tip - side * .7f, out * s, M_METAL, rgb(60, 62, 64), {.3f, r});
  }
}

void cap(Mesh& m, v3 c, v3 n, float r, int seg, uint8_t mat, uint32_t col) {
  v3 x = norm(cross(fabsf(n.y) > .9f ? v3{1, 0, 0} : v3{0, 1, 0}, n)), y = cross(n, x);
  uint32_t base = m.vert(c, n, mat, col, {.5f, .5f});
  for (int i = 0; i <= seg; i++) { float a = 2 * PI * i / seg; m.vert(c + (x * cosf(a) + y * sinf(a)) * r, n, mat, col, {.5f + .5f * cosf(a), .5f + .5f * sinf(a)}); }
  for (int i = 0; i < seg; i++) m.tri(base, base + 1 + i, base + 2 + i);
}

void wheelPair(Mesh& m, const m4& M, v3 hub, float r, float strutTop) {
  v3 axle = norm(mulD(M, {1, 0, 0}));
  for (float s : {-.3f, .3f}) {
    v3 a = mulP(M, hub + v3{s - .13f, 0, 0}), b = mulP(M, hub + v3{s + .13f, 0, 0});
    m.tube(a, b, r, 16, M_RUBBER, rgb(46, 46, 46));
    cap(m, a, -axle, r, 16, M_RUBBER, rgb(40, 40, 40));
    cap(m, b, axle, r, 16, M_RUBBER, rgb(40, 40, 40));
    cap(m, a - axle * .01f, -axle, r * .45f, 10, M_METAL, kSteel);
    cap(m, b + axle * .01f, axle, r * .45f, 10, M_METAL, kSteel);
  }
  m.tube(mulP(M, hub), mulP(M, {hub.x, strutTop, hub.z}), .1f, 6, M_METAL, kSteel);
}

void airlifter(Mesh& m, int lod) {
  v2 at = polar(535, -160 * PI / 180);
  float yaw = .9f;
  m4 M = trs(up(at, .14f), yaw, 0, 0, {1, 1, 1});
  const Station body[] = {{-14.2f, 3.0f, .05f, .05f}, {-13.8f, 3.05f, .62f, .66f}, {-12.8f, 3.2f, 1.1f, 1.2f}, {-11, 3.4f, 1.48f, 1.62f}, {-8.5f, 3.45f, 1.6f, 1.72f}, {4, 3.45f, 1.6f, 1.72f}, {8, 3.7f, 1.3f, 1.4f}, {11.5f, 4.1f, .75f, .85f}, {14.2f, 4.4f, .12f, .2f}};
  uint32_t silver = rgb(214, 218, 220);
  loft(m, M, body, 9, lod ? 10 : 20, M_METAL, silver, rgb(178, 182, 184));
  for (float s : {-1.f, 1.f}) {
    wing(m, M, {1.2f * s, 2.5f, -1.5f}, {17.9f * s, 4.1f, -.6f}, 5.4f, 1.7f, .075f, M_METAL, silver);
    wing(m, M, {.4f * s, 4.6f, 11.6f}, {6.f * s, 4.9f, 12.1f}, 3.1f, 1.4f, .06f, M_METAL, silver);
    for (float x : {4.4f, 9.2f}) {
      float y = 2.6f + (x - 1.2f) * .095f;
      const Station pod[] = {{-7.2f, y, .5f, .5f}, {-6.9f, y, .78f, .78f}, {-5.2f, y, .8f, .8f}, {-2.5f, y, .5f, .6f}, {.2f, y, .1f, .2f}};
      m4 N = M * translate({x * s, 0, x == 9.2f ? .6f : 0});
      loft(m, N, pod, 5, lod ? 8 : 14, M_METAL, silver, rgb(120, 116, 110));
      prop(m, N, {0, y, -7.35f}, 1.95f, 3);
    }
    wheelPair(m, M, {4.4f * s, .55f, -.4f}, .55f, 2.6f);
  }
  wing(m, M, {0, 4.7f, 11.9f}, {0, 8.5f, 13.1f}, 4.2f, 1.6f, .05f, M_METAL, silver);
  wheelPair(m, M, {0, .45f, -10.8f}, .45f, 2.6f);
  if (lod) return;
  for (float s : {-1.f, 1.f}) {
    for (int i = 0; i < 8; i++) {
      v3 p = mulP(M, {1.61f * s, 3.75f, -7.5f + i * 1.5f});
      m.box(p, {.03f, .2f, .17f}, yaw, M_CARGLASS, rgb(40, 48, 54));
    }
    m.box(mulP(M, {.62f * s, 4.42f, -11.75f}), {.42f, .24f, .5f}, yaw, M_CARGLASS, rgb(36, 44, 50));
  }
  mapSolid({at.x, at.y}, {1.7f, 14}, yaw, 1.7f, 5.2f, M_METAL);
  mapSolid({at.x + yawFwd(yaw).x * 1.5f, at.y + yawFwd(yaw).z * 1.5f}, {17.5f, 2.6f}, yaw, 2.4f, 3.2f, M_METAL);
}

void burntTrainer(Mesh& m, int lod) {
  v2 at{14.5f, -286};
  float yaw = -PI * .5f + .06f;
  m4 M = trs(up(at, .14f), yaw, 0, 0, {1, 1, 1});
  uint32_t top = rgb(196, 192, 182), rust = rgb(150, 96, 62);
  const Station body[] = {{-9.6f, 1.9f, .05f, .05f}, {-9.2f, 1.95f, .5f, .5f}, {-8, 2.15f, .95f, 1}, {-6.4f, 2.35f, 1.2f, 1.25f}, {3.5f, 2.35f, 1.2f, 1.25f}, {6.6f, 2.6f, .75f, .85f}, {9.4f, 2.9f, .15f, .25f}};
  loft(m, M, body, 7, lod ? 10 : 18, M_METAL, top, rust);
  for (float s : {-1.f, 1.f}) {
    wing(m, M, {.8f * s, 3.5f, -1.2f}, {11.2f * s, 3.7f, -1.f}, 3.f, 1.6f, .07f, M_METAL, rgb(186, 176, 160));
    wing(m, M, {.2f * s, 3.2f, 8}, {4.3f * s, 3.3f, 8.3f}, 2.f, 1.2f, .06f, M_METAL, top);
    const Station pod[] = {{-4.6f, 3.1f, .3f, .3f}, {-4.2f, 3.1f, .5f, .5f}, {-1.6f, 3.1f, .55f, .55f}, {1, 3.2f, .2f, .3f}};
    m4 N = M * translate({3.6f * s, 0, 0});
    loft(m, N, pod, 4, lod ? 8 : 12, M_METAL, rust, rgb(90, 70, 58));
    prop(m, N, {0, 3.1f, -4.7f}, 1.5f, 4);
    wheelPair(m, M, {1.7f * s, .42f, -.4f}, .42f, 1.6f);
    if (!lod) for (int i = 0; i < 8; i++) m.box(mulP(M, {1.19f * s, 2.62f, -5 + i * 1.1f}), {.04f, .2f, .16f}, yaw, M_FLAT, rgb(22, 20, 18));
  }
  wing(m, M, {0, 3.1f, 8}, {0, 6.2f, 9}, 3.f, 1.5f, .05f, M_METAL, rgb(204, 120, 62));
  wheelPair(m, M, {0, .35f, -7.2f}, .35f, 1.6f);
  if (!lod) mapSolid(at, {1.4f, 9.5f}, yaw, 0, 3.6f, M_METAL);
}

void stencil(Mesh& m, v2 c, v2 ahead, const char* s, float h, float y) {
  v2 right = perp(ahead);
  int n = fontLen(s);
  float py = h / 7, px = py * .5f, x0 = -(n * 6 - 1) * px * .5f;
  for (int k = 0; k < n; k++) {
    int g = fontNext(s);
    for (int col = 0; col < 5; col++)
      for (int row = 0; row < 7; row++) {
        if (!(gFont[g][col] >> row & 1)) continue;
        v2 a = c + right * (x0 + (k * 6 + col + .5f) * px) + ahead * ((6 - row) * py - h * .5f);
        flat(m, a, a + ahead * py, px * .5f, y, M_FLAT, kPaint);
      }
  }
}

void paint(Mesh& m, const Area2& t, v2 a, v2 b, float half, uint32_t seed) {
  float L = len(b - a);
  v2 d = (b - a) / L;
  int parts = t.lod ? std::max(1, (int)(L / 60)) : std::max(1, (int)(L / 4));
  for (int i = 0; i < parts; i++) {
    v2 p = a + d * (i * L / parts), q = a + d * ((i + 1) * L / parts);
    if (!t.has((p + q) * .5f)) continue;
    uint32_t h = hash2((int)seed + i, (int)(p.x * 3));
    float wear = .88f + (h & 63) / 63.f * .12f;
    if (!t.lod && (h >> 8) % 11 == 0) q = p + (q - p) * .55f;
    flat(m, p, q, half, kMark, M_FLAT, shade(kPaint, wear));
  }
}

void runway(Mesh& m, const Area2& t, const Strip& s, uint32_t seed) {
  float L = len(s.b - s.a);
  v2 d = (s.b - s.a) / L, n = perp(d);
  auto P = [&](float x, float z) { return s.a + d * x + n * z; };
  for (float side : {-1.f, 1.f}) paint(m, t, P(20, 18.6f * side), P(L - 20, 18.6f * side), .45f, seed + 11);
  for (int i = 0; 110 + i * 60 < L - 120; i++) paint(m, t, P(110 + i * 60.f, 0), P(146 + i * 60.f, 0), .45f, seed + i * 31);
  for (int e = 0; e < 2; e++) {
    auto E = [&](float x, float z) { return e ? P(L - x, -z) : P(x, z); };
    for (int i = 0; i < 6; i++)
      for (float side : {-1.f, 1.f}) paint(m, t, E(24, side * (3.2f + i * 2.6f)), E(54, side * (3.2f + i * 2.6f)), .9f, seed + 400 + i);
    v2 c = E(74, 0);
    if (t.has(c)) stencil(m, c, e ? -d : d, e ? s.east : s.west, 20, kMark);
    for (float side : {-1.f, 1.f}) {
      paint(m, t, E(300, side * 9), E(345, side * 9), 3, seed + 500);
      for (int i = 0; i < 3; i++) paint(m, t, E(150, side * (7.5f + i * 3)), E(172, side * (7.5f + i * 3)), .9f, seed + 600 + i);
      for (int i = 0; i < 2; i++) paint(m, t, E(450, side * (7.5f + i * 3)), E(472, side * (7.5f + i * 3)), .9f, seed + 700 + i);
    }
    if (t.lod) continue;
    for (int i = 0; i < 46; i++) {
      Rng r{hash2((int)seed + i, e + 5)};
      float x = r.r(160, 520), z = r.r(-1, 1) * r.r(2, 9), l = r.r(18, 60);
      v2 a = E(x, z), b = E(x + l, z + r.r(-.6f, .6f));
      if (t.has(a)) flat(m, a, b, r.r(.07f, .17f), kMark - .008f, M_ASPHALT, shade(rgb(255, 255, 255), r.r(.42f, .62f)));
    }
  }
  if (t.lod) return;
  for (int k = 0; k * 7.5f < L; k++) {
    if (!t.has(P(k * 7.5f, 0)) && !t.has(P(k * 7.5f, 18)) && !t.has(P(k * 7.5f, -18))) continue;
    for (int j = 0; j < 5; j++) {
      v2 a = P(k * 7.5f, -20 + j * 8.f), b = P(k * 7.5f, -12 + j * 8.f);
      if (!t.has((a + b) * .5f)) continue;
      float y = kMark - .015f;
      flat(m, a, b, .02f, y, M_FLAT, rgb(98, 95, 88));
      flat(m, a, a + d * 7.5f, .02f, y, M_FLAT, rgb(98, 95, 88));
      Rng r{hash2(k + (int)seed, j)};
      for (int w = 0; w < 3; w++) {
        v2 q = lerp(a, b, r.f());
        for (int g = 0; g < 4; g++) {
          float yaw = r.r(0, 6.28f), h = r.r(.05f, .17f);
          v3 side = yawRight(yaw) * .012f, lean = yawFwd(yaw) * (h * .5f), o = up(q, y - .01f);
          uint32_t col = rgb(120 + r.i(50), 136 + r.i(40), 70), i = m.vert(o - side, {0, 1, 0}, M_BLADE, col, {0, 0});
          m.vert(o + side, {0, 1, 0}, M_BLADE, col, {1, 0});
          m.vert(o + lean + v3{0, h, 0}, {0, 1, 0}, M_BLADE, col, {.5f, 1}, 255, 1);
          m.tri(i, i + 1, i + 2);
        }
      }
    }
  }
}

void apron(Mesh& m, const Area2& t) {
  const int slices = 108, rings = 13;
  float a0 = kArc0 + .02f, step = (kArc1 - kArc0 - .02f) / slices;
  for (int i = 0; i < slices; i++)
    for (int k = 0; k < rings; k++) {
      float r0 = lerp(327, kCourt, (float)k / rings), r1 = lerp(327, kCourt, (k + 1.f) / rings), a = a0 + i * step, b = a + step;
      v2 c = polar((r0 + r1) * .5f, a + step * .5f), r{cosf(a), sinf(a)};
      if (!t.has(c)) continue;
      uint32_t col = shade(rgb(214, 210, 200), .9f + (hash2(i, k) & 31) / 310.f);
      face(m, up(polar(r0, a), .16f), up(polar(r0, b), .16f), up(polar(r1, b), .16f), up(polar(r1, a), .16f), {0, 1, 0}, M_CONCRETE, col, {11, r1 - r0});
      if (k == 10) flat(m, polar(r0, a), polar(r0, b), .16f, .185f, M_FLAT, rgb(206, 170, 52));
      if (t.lod) continue;
      flat(m, polar(r0, a), polar(r1, a), .025f, .175f, M_FLAT, rgb(112, 108, 100));
      flat(m, polar(r0, a), polar(r0, b), .025f, .175f, M_FLAT, rgb(112, 108, 100));
      flat(m, polar((r0 + r1) * .5f, a), polar((r0 + r1) * .5f, b), .025f, .175f, M_FLAT, rgb(112, 108, 100));
      if (k == 11 && i % 6 == 0) flat(m, polar(r0 - 20, a), polar(r1, a), .12f, .185f, M_FLAT, rgb(206, 170, 52));
    }
}

void clump(Mesh& m, v3 p, float w, float h, int cell, uint32_t col, Rng& r) {
  v2 a, b;
  leafUV(cell, a, b);
  float yaw = r.r(0, PI);
  for (int k = 0; k < 2; k++) {
    v3 s = yawRight(yaw + k * PI * .5f) * (w * .5f);
    m.quad(p - s, p + s, p + s + v3{0, h, 0}, p - s + v3{0, h, 0}, M_LEAF, col, a, b);
  }
}

void sunflower(Mesh& m, v3 p, float h, Rng& r) {
  v3 top = p + v3{r.r(-.08f, .08f), h, r.r(-.08f, .08f)};
  m.tube(p, top, .014f, 4, M_FLAT, rgb(92, 122, 52));
  v3 n = norm(v3{r.r(-1, 1), .25f, 1.f});
  cap(m, top + n * .02f, n, .14f, 9, M_FLAT, rgb(236, 178, 34));
  cap(m, top + n * .01f, -n, .14f, 9, M_FLAT, rgb(214, 160, 40));
  cap(m, top - n * .01f, -n, .07f, 7, M_FLAT, rgb(104, 128, 58));
  cap(m, top + n * .03f, n, .065f, 7, M_FLAT, rgb(78, 48, 26));
  clump(m, p + v3{0, h * .25f, 0}, .45f, h * .5f, r.i(4), rgb(150, 184, 96), r);
}

void chair(Mesh& m, v3 p, float yaw, uint32_t col) {
  v3 f = yawFwd(yaw), r = yawRight(yaw);
  m.box(p + v3{0, .44f, 0}, {.22f, .02f, .22f}, yaw, M_WOOD, col);
  m.box(p - f * .21f + v3{0, .7f, 0}, {.22f, .14f, .015f}, yaw, M_WOOD, col);
  for (float x : {-.2f, .2f})
    for (float z : {-.2f, .2f}) m.box(p + r * x + f * z + v3{0, z < 0 ? .42f : .22f, 0}, {.015f, z < 0 ? .42f : .22f, .015f}, yaw, M_WOOD, col);
}

void scarecrow(Mesh& m, v3 p, float yaw, Rng& r) {
  v3 s = yawRight(yaw);
  uint32_t shirt = rgb(150 + r.i(90), 70 + r.i(110), 60 + r.i(120));
  m.tube(p, p + v3{0, 1.75f, 0}, .025f, 5, M_WOOD, kWood);
  m.tube(p - s * .7f + v3{0, 1.35f, 0}, p + s * .7f + v3{0, 1.35f, 0}, .02f, 5, M_WOOD, kWood);
  m.box(p + v3{0, 1.08f, 0}, {.24f, .32f, .1f}, yaw, M_FABRIC, shirt);
  for (float k : {-.46f, .46f}) m.box(p + s * k + v3{0, 1.33f, 0}, {.24f, .09f, .07f}, yaw, M_FABRIC, shirt);
  m.cyl(p + v3{0, 1.46f, 0}, .11f, .12f, .24f, 9, M_FABRIC, rgb(222, 200, 156));
  m.cyl(p + v3{0, 1.7f, 0}, .24f, .23f, .02f, 10, M_FABRIC, rgb(196, 160, 90));
  m.cyl(p + v3{0, 1.72f, 0}, .13f, .1f, .13f, 9, M_FABRIC, rgb(196, 160, 90));
}

void raisedBed(Mesh& m, v3 p, float yaw, Rng& r) {
  v3 f = yawFwd(yaw), s = yawRight(yaw);
  float hx = r.r(.5f, 1.05f), hz = r.r(.38f, .62f), h = r.r(.22f, .42f);
  static const uint32_t paints[6] = {rgb(255, 236, 206), rgb(250, 214, 170), rgb(226, 222, 214), rgb(150, 206, 220), rgb(250, 160, 120), rgb(255, 232, 150)};
  m.box(p + v3{0, h, 0}, {hx, h, hz}, yaw, M_PLANKS, paints[r.i(6)]);
  m.box(p + v3{0, h * 2 - .01f, 0}, {hx - .05f, .02f, hz - .05f}, yaw, M_GRAVEL, rgb(96, 70, 50));
  int plants = 3 + r.i(4);
  for (int k = 0; k < plants; k++) {
    v3 q = p + s * r.r(-hx + .15f, hx - .15f) + f * r.r(-hz + .12f, hz - .12f) + v3{0, h * 2, 0};
    if (r.f() < .18f) sunflower(m, q, r.r(.9f, 1.7f), r);
    else clump(m, q, r.r(.35f, .75f), r.r(.3f, .8f), r.i(4), rgb(150 + r.i(80), 180 + r.i(60), 90 + r.i(50)), r);
    if (r.f() < .35f) m.cyl(q + v3{r.r(-.1f, .1f), .3f, r.r(-.1f, .1f)}, .05f, .02f, .06f, 6, M_FLAT, r.i(2) ? rgb(214, 62, 48) : rgb(232, 150, 200));
  }
  mapSolid({p.x, p.z}, {hx, hz}, yaw, 0, h * 2, M_WOOD);
}

void garden(Mesh& m, const Area2& t, Path q, uint32_t seed) {
  v2 lo = q.p[0], hi = lo;
  for (int i = 1; i < q.n; i++) { lo = {std::min(lo.x, q.p[i].x), std::min(lo.y, q.p[i].y)}; hi = {std::max(hi.x, q.p[i].x), std::max(hi.y, q.p[i].y)}; }
  int row = 0;
  for (float z = lo.y + 1.4f; z < hi.y; z += 2.7f, row++)
    for (float x = lo.x + 1.4f; x < hi.x; x += 3.1f) {
      Rng r{hash2((int)(x * 10) + (int)seed, (int)(z * 10))};
      v2 c{x + r.r(-.45f, .45f), z + r.r(-.35f, .35f)};
      if (!t.has(c) || !mpIn(q.p, q.n, c.x, c.y) || (row % 6 == 5 && r.f() < .8f) || nearPath(c, 1.2f)) continue;
      float kind = r.f(), yaw = r.r(-.35f, .35f) + (r.i(3) == 0 ? PI * .5f : 0);
      v3 p = up(c, .12f);
      if (t.lod) {
        if (kind < .5f) m.box(p + v3{0, .5f, 0}, {.9f, .5f, .6f}, yaw, M_LEAFLITTER, rgb(140, 160, 90));
        continue;
      }
      if (kind < .74f) raisedBed(m, p, yaw, r);
      else if (kind < .82f) chair(m, p, r.r(0, 6), r.i(2) ? rgb(206, 96, 66) : rgb(120, 160, 170));
      else if (kind < .87f) scarecrow(m, p, r.r(0, 6), r);
      else if (kind < .93f) for (int k = 0; k < 4; k++) m.box(p + v3{0, .07f + k * .15f, 0}, {.6f, .055f, .4f}, yaw + k * .04f, M_PLANKS, kWood);
      else {
        for (float a : {-1.f, 1.f})
          for (float b : {-1.f, 1.f}) m.box(p + v3{a, 1.1f, b * .8f}, {.05f, 1.1f, .05f}, 0, M_WOOD, kWood);
        for (int k = 0; k < 5; k++) m.box(p + v3{-1 + k * .5f, 2.22f, 0}, {.04f, .05f, 1.f}, 0, M_WOOD, kWood);
        for (int k = 0; k < 4; k++) clump(m, p + v3{r.r(-1, 1), 1.5f, r.r(-.8f, .8f)}, 1.1f, .9f, r.i(4), rgb(170, 200, 110), r);
      }
    }
}

void infoBoard(Mesh& m, v2 c, float yaw) {
  v3 r = yawRight(yaw), f = yawFwd(yaw), o = up(c, .12f);
  for (float s : {-.75f, .75f}) m.box(o + r * s + v3{0, 1.05f, 0}, {.05f, 1.05f, .05f}, yaw, M_METAL, rgb(90, 94, 96));
  m.box(o + v3{0, 1.45f, 0}, {.72f, .55f, .03f}, yaw, M_FLAT, rgb(214, 212, 200));
  for (float s : {-1.f, 1.f}) {
    v3 q = o + f * (.034f * s);
    v3 a = q + v3{0, 1.45f, 0};
    face(m, a - r * .66f - v3{0, .3f, 0}, a + r * .1f - v3{0, .3f, 0}, a + r * .1f + v3{0, .25f, 0}, a - r * .66f + v3{0, .25f, 0}, f * s, M_FLAT, rgb(108, 142, 116), {1, 1});
    textMesh(m, q + v3{0, 1.86f, 0} + f * (.004f * s), f * s, .1f, rgb(40, 60, 52), "TEMPELHOFER FELD", M_FLAT);
    for (int k = 0; k < 6; k++) m.quad(a + f * (.003f * s) + r * (s > 0 ? .18f : .62f) + v3{0, .18f - k * .08f, 0}, a + f * (.003f * s) + r * (s > 0 ? .62f : .18f) + v3{0, .18f - k * .08f, 0}, a + f * (.003f * s) + r * (s > 0 ? .62f : .18f) + v3{0, .21f - k * .08f, 0}, a + f * (.003f * s) + r * (s > 0 ? .18f : .62f) + v3{0, .21f - k * .08f, 0}, M_FLAT, rgb(90, 90, 90), {0, 0}, {0, 0});
  }
  mapSolid(c, {.8f, .1f}, yaw, 0, 2.1f, M_METAL);
}

void lookout(Mesh& m, v2 c) {
  for (float x : {-2.2f, 2.2f})
    for (float z : {-1.6f, 1.6f}) m.box(up(c + v2{x, z}, 1.5f), {.09f, 1.5f, .09f}, 0, M_WOOD, kWood);
  m.box(up(c, 3), {2.4f, .08f, 1.8f}, 0, M_PLANKS, kWood);
  for (float z : {-1.75f, 1.75f})
    for (float y : {3.5f, 4.05f}) m.box(up(c + v2{0, z}, y), {2.4f, .04f, .04f}, 0, M_WOOD, kWood);
  for (int i = 0; i < 12; i++) m.box(up(c + v2{2.4f + (11 - i) * .3f + .15f, 0}, .12f + (i + .5f) * .245f), {.17f, .03f, .8f}, 0, M_PLANKS, kWood);
  for (float z : {-.8f, .8f}) m.tube(up(c + v2{2.4f, z}, 3), up(c + v2{6, z}, .1f), .06f, 6, M_WOOD, kWood);
  mapSlope(c + v2{4.2f, 0}, {.8f, 1.8f}, -PI * .5f, .12f, 3.08f);
  mapSolid(c, {2.4f, 1.8f}, 0, 2.7f, 3.08f, M_WOOD);
}

void grill(Mesh& m, v2 c) {
  m.cyl(up(c, .12f), .5f, .55f, .55f, 12, M_CONCRETE, rgb(190, 184, 174));
  m.cyl(up(c, .67f), .46f, .46f, .03f, 12, M_METAL, rgb(60, 58, 56));
  m.cyl(up(c, .69f), .3f, .2f, .02f, 10, M_EMISSIVE, rgb(190, 60, 18));
  for (int i = 0; i < 3; i++) {
    float a = i * 2.1f + .4f;
    m.box(up(c + v2{cosf(a), sinf(a)} * 1.9f, .34f), {.22f, .22f, .9f}, -a, M_BARK, rgb(200, 180, 150));
  }
  rdLightStatic(up(c, 1), {1.6f, .6f, .2f}, 7, LK_LAMP);
}

void hoops(Mesh& m, v2 c) {
  for (float s : {-1.f, 1.f}) {
    v2 p = c + v2{0, 7.8f * s};
    m.box(up(p, 1.8f), {.08f, 1.8f, .08f}, 0, M_METAL, kSteel);
    m.box(up(p - v2{0, .5f * s}, 3.45f), {.9f, .52f, .03f}, 0, M_FLAT, kWhite);
    m.box(up(p - v2{0, .53f * s}, 3.3f), {.3f, .22f, .025f}, 0, M_FLAT, rgb(200, 52, 40));
    for (int i = 0; i < 12; i++) {
      float a = i * PI / 6, b = a + PI / 6;
      v2 o = p - v2{0, .8f * s};
      m.tube(up(o + v2{cosf(a), sinf(a)} * .23f, 3.05f), up(o + v2{cosf(b), sinf(b)} * .23f, 3.05f), .012f, 4, M_FLAT, rgb(226, 88, 34));
    }
    flat(m, c + v2{-7.5f, 7.6f * s}, c + v2{7.5f, 7.6f * s}, .04f, .15f, M_FLAT, kPaint);
    flat(m, c + v2{7.5f * s, -7.6f}, c + v2{7.5f * s, 7.6f}, .04f, .15f, M_FLAT, kPaint);
    mapSolid(p, {.12f, .12f}, 0, 0, 3.6f, M_METAL);
  }
}

void skateSpot(Mesh& m) {
  v2 c{262, -566};
  m.box(up(c, .06f), {15, .07f, 11}, .8f, M_GRANITE, rgb(222, 214, 204));
  Rng r{77};
  v3 f = yawFwd(.8f), s = yawRight(.8f);
  for (int i = 0; i < 9; i++) {
    float x = -11.f + (i % 3) * 11, z = -7.f + (i / 3) * 7, h = .16f + (i * 7 % 4) * .11f, L = 1.8f + (i % 4) * .7f, yaw = .8f + (i % 2) * PI * .5f;
    v3 o = up(c, 0) + s * x + f * z, d = yawRight(yaw) * L;
    m.box(o + v3{0, .13f + h, 0}, {L, h, .42f}, yaw, M_GRANITE, rgb(196 + r.i(40), 180 + r.i(30), 170));
    m.box(o + v3{0, .13f + h * 2, 0}, {L + .01f, .02f, .43f}, yaw, M_METAL, rgb(120, 116, 112));
    mapSolid({o.x, o.z}, {L, .42f}, yaw, 0, .15f + h * 2, M_GRANITE);
    for (float e : {-.42f, .42f}) mapRail(o + yawFwd(yaw) * e - d + v3{0, .15f + h * 2, 0}, o + yawFwd(yaw) * e + d + v3{0, .15f + h * 2, 0});
  }
}

void beerGarden(Mesh& m) {
  v2 c{495, -466};
  m.box(up(c + v2{0, -14}, 1.35f), {5, 1.3f, 1.6f}, -PI * .25f, M_PLANKS, rgb(120, 150, 128));
  m.box(up(c + v2{0, -14}, 2.8f), {5.6f, .1f, 2.4f}, -PI * .25f, M_PANEL, rgb(200, 72, 54));
  for (int i = 0; i < 20; i++) {
    v2 p = c + v2{(i % 5 - 2) * 5.f, (i / 5 - 1) * 5.f - 2};
    if (!mpIn(kBeer, 4, p.x, p.y)) continue;
    m.box(up(p, .88f), {1.1f, .025f, .3f}, 0, M_PLANKS, rgb(226, 160, 70));
    for (float z : {-.6f, .6f}) m.box(up(p + v2{0, z}, .56f), {1.1f, .02f, .13f}, 0, M_PLANKS, rgb(226, 160, 70));
    for (float x : {-.8f, .8f}) m.box(up(p + v2{x, 0}, .48f), {.03f, .38f, .62f}, 0, M_METAL, rgb(70, 74, 72));
    mapSolid(p, {1.1f, .7f}, 0, 0, .9f, M_WOOD);
    if (i % 2) continue;
    m.cyl(up(p, .1f), .03f, .03f, 2.5f, 6, M_METAL, kSteel);
    v2 roof[2] = {{1.6f, 0}, {0, .6f}};
    m.lathe(up(p, 2.25f), roof, 2, 8, M_SAIL, i % 4 ? rgb(226, 214, 180) : rgb(70, 120, 88));
  }
  for (int i = 0; i < 12; i++) {
    float x = -20 + i * 3.4f;
    v3 b = up(c + v2{x, -6 + 2 * sinf(i * 1.3f)}, 3.4f - .3f * (i & 1));
    m.cyl(b, .05f, .05f, .08f, 6, M_EMISSIVE, rgb(255, 214, 140));
  }
  rdLightStatic(up(c, 3.2f), {2.2f, 1.5f, .8f}, 22, LK_LAMP);
}

v2 picnicSpot(int i) {
  Rng r{hash2(i, 4711)};
  const Strip& s = kStrips[i & 1];
  v2 d = norm(s.b - s.a);
  return s.a + d * r.r(300, 1700) + perp(d) * ((r.i(2) ? 1.f : -1.f) * r.r(27, 60));
}

void blanket(Mesh& m, int i) {
  Rng r{hash2(i, 99)};
  v2 c = picnicSpot(i);
  static const uint32_t cols[5] = {rgb(196, 58, 52), rgb(64, 104, 158), rgb(226, 178, 70), rgb(92, 140, 104), rgb(186, 110, 150)};
  uint32_t col = cols[r.i(5)];
  float yaw = r.r(0, 3);
  m.box(up(c, .17f), {1.1f, .015f, .9f}, yaw, M_FABRIC, col);
  for (int k = -2; k <= 2; k++) m.box(up(c, .187f) + yawRight(yaw) * (k * .42f), {.06f, .002f, .9f}, yaw, M_FABRIC, rgb(240, 236, 226));
  m.box(up(c, .3f) + yawFwd(yaw) * .3f, {.2f, .12f, .14f}, yaw, M_PLANKS, rgb(190, 140, 80));
  for (int k = 0; k < 3; k++) m.cyl(up(c, .185f) + yawRight(yaw) * (k * .2f - .4f), .035f, .03f, .2f, 7, M_CARGLASS, rgb(90, 130, 70));
}

struct Flyer { v2 p; v3 kite; int kind; uint32_t col; };

Flyer flyer(int i) {
  Rng r{hash2(i, 1234)};
  static const uint32_t cols[6] = {rgb(232, 64, 48), rgb(250, 190, 40), rgb(44, 140, 214), rgb(70, 176, 96), rgb(230, 90, 160), rgb(250, 120, 40)};
  const Strip& s = kStrips[i % 3 == 0];
  v2 d = norm(s.b - s.a), p = s.a + d * r.r(250, 1800) + perp(d) * r.r(-16, 16);
  float L = r.r(24, 70), el = r.r(.65f, 1.05f), ph = r.r(0, 6.28f), wy = yaw2(gWorld.windDir);
  float yaw = wy + .28f * sinf(gTime * .33f + ph) + .06f * sinf(gTime * 1.7f + ph * 2);
  el += .07f * sinf(gTime * .47f + ph * 3);
  v3 k = up(p, 1.3f) + yawFwd(yaw) * (L * cosf(el)) + v3{0, L * sinf(el), 0};
  return {p, k, r.i(3), cols[r.i(6)]};
}

struct Crowd {
  m4 at[200];
  uint32_t tint[200];
  int n = 0;
  void add(v3 p, float yaw, int look, float phase, float speed, int pose) {
    float d = len(p - gCam.eye);
    if (d < 88) { personDraw(trs(p, yaw, 0, 0, {1, 1, 1}), look, phase, speed, pose); return; }
    if (d > 700 || n == 200 || !rdVisible(p + v3{0, 1, 0}, 1.4f)) return;
    static const uint32_t cloth[6] = {rgb(74, 84, 108), rgb(176, 74, 62), rgb(212, 206, 196), rgb(92, 118, 86), rgb(206, 166, 82), rgb(58, 58, 62)};
    float s = .94f + (look & 7) * .015f;
    at[n] = trs(p, yaw, 0, 0, {s, pose == 6 ? s * .72f : s, s});
    tint[n++] = cloth[hash2(look, 3) % 6];
  }
};

void buildFigure() {
  Mesh m;
  const uint32_t w = rgb(255, 255, 255), legs = rgb(120, 124, 140);
  m.box({-.1f, .42f, -.1f}, {.075f, .42f, .08f}, 0, M_CLOTH, legs);
  m.box({.1f, .42f, .1f}, {.075f, .42f, .08f}, 0, M_CLOTH, legs);
  m.box({0, 1.13f, 0}, {.2f, .31f, .12f}, 0, M_CLOTH, w);
  m.box({-.26f, 1.1f, .06f}, {.05f, .3f, .06f}, 0, M_CLOTH, w);
  m.box({.26f, 1.1f, -.06f}, {.05f, .3f, .06f}, 0, M_CLOTH, w);
  const v2 head[4] = {{.05f, 0}, {.1f, .08f}, {.09f, .2f}, {0, .27f}};
  m.lathe({0, 1.45f, 0}, head, 4, 7, M_FLAT, rgb(236, 190, 160));
  gT.figure = rdUpload(m);
}

void buildKites() {
  const uint32_t w = rgb(255, 255, 255), g = rgb(210, 214, 224);
  auto T = [](Mesh& m, v3 a, v3 b, v3 c, uint32_t col) {
    v3 n = norm(cross(b - a, c - a));
    uint32_t i = m.vert(a, n, M_SAIL, col, {0, 0});
    m.vert(b, n, M_SAIL, col, {1, 0});
    m.vert(c, n, M_SAIL, col, {.5f, 1});
    m.tri(i, i + 1, i + 2);
  };
  Mesh diamond;
  T(diamond, {0, .9f, 0}, {-.7f, .25f, .1f}, {0, .25f, -.1f}, w);
  T(diamond, {0, .9f, 0}, {0, .25f, -.1f}, {.7f, .25f, .1f}, g);
  T(diamond, {-.7f, .25f, .1f}, {0, -.9f, 0}, {0, .25f, -.1f}, g);
  T(diamond, {.7f, .25f, .1f}, {0, .25f, -.1f}, {0, -.9f, 0}, w);
  for (int i = 0; i < 9; i++) T(diamond, {-.11f, -1.1f - i * .34f, .06f * i}, {.11f, -1.1f - i * .34f, .06f * i}, {.05f * (i % 2 ? 1.f : -1.f), -1.4f - i * .34f, .06f * i + .05f}, i & 1 ? g : w);
  Mesh delta;
  T(delta, {0, .8f, 0}, {-1.5f, -.45f, .25f}, {0, -.35f, -.05f}, w);
  T(delta, {0, .8f, 0}, {0, -.35f, -.05f}, {1.5f, -.45f, .25f}, w);
  T(delta, {0, .45f, 0}, {0, -.3f, 0}, {0, -.1f, -.5f}, g);
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < 6; i++) T(delta, {s * .7f - .06f, -.45f - i * .4f, .1f + .05f * i}, {s * .7f + .06f, -.45f - i * .4f, .1f + .05f * i}, {s * .7f, -.85f - i * .4f, .13f + .05f * i}, i & 1 ? g : w);
  Mesh foil;
  for (int i = 0; i < 8; i++) {
    float a = -.95f + i * .2375f, b = a + .2375f;
    v3 p{sinf(a) * 1.6f, cosf(a) * 1.6f - 1.5f, -.35f}, q{sinf(b) * 1.6f, cosf(b) * 1.6f - 1.5f, -.35f}, z{0, -.1f, .8f};
    T(foil, p, q, q + z, i & 1 ? g : w);
    T(foil, p, q + z, p + z, i & 1 ? g : w);
  }
  gT.kite[0] = rdUpload(diamond);
  gT.kite[1] = rdUpload(delta);
  gT.kite[2] = rdUpload(foil);
  Mesh line;
  line.tube({0, 0, 0}, {0, 0, -1}, 1, 3, M_FLAT, rgb(226, 226, 220));
  gT.line = rdUpload(line);
  Mesh sock;
  for (int i = 0; i < 5; i++) sock.tube({0, 0, -i * .7f}, {0, 0, -(i + 1) * .7f}, .36f - i * .035f, 12, M_SAIL, i & 1 ? rgb(244, 240, 232) : rgb(238, 96, 34));
  gT.sock = rdUpload(sock);
  Mesh bike;
  streetRideMesh(bike, 0);
  gT.bike = rdUpload(bike);
}

float inside(v2 a, v2 b, v2 c, v2 p) { return std::min(cross(b - a, p - a), std::min(cross(c - b, p - b), cross(a - c, p - c))); }

void buildRoof() {
  gT.roof.clear();
  const Bld& b = gMap.b[gT.terminal];
  std::vector<v2> q;
  for (int i = 0; i < b.n; i++) {
    v2 g = b.p[i] - kArc;
    float a = atan2f(g.y, g.x);
    if (len(g) > 653.9f && a > kHall0 && a < kHall1) q.push_back(b.p[i]);
    else if (len(g) > 670) q.push_back(b.p[i]);
  }
  float area = 0;
  for (size_t i = 0; i < q.size(); i++) area += cross(q[i], q[(i + 1) % q.size()]);
  if (area < 0) std::reverse(q.begin(), q.end());
  for (int guard = 0; q.size() > 2 && guard < 400; guard++) {
    size_t n = q.size(), cut = n;
    for (size_t i = 0; i < n && cut == n; i++) {
      v2 a = q[(i + n - 1) % n], c = q[i], d = q[(i + 1) % n];
      if (cross(c - a, d - c) <= 0) continue;
      bool clear = true;
      for (size_t k = 0; k < n && clear; k++) if (k != i && k != (i + 1) % n && k != (i + n - 1) % n) clear = inside(a, c, d, q[k]) <= 1e-3f;
      if (clear) cut = i;
    }
    if (cut == n) return;
    gT.roof.push_back({q[(cut + n - 1) % n], q[cut], q[(cut + 1) % n]});
    q.erase(q.begin() + (long)cut);
  }
}


void shed(Mesh& m, const Bld& b, v2 c, int lod) {
  uint32_t seed = hash2((int)c.x, (int)c.y);
  float area = 0;
  for (int k = 0; k < b.n; k++) area += cross(b.p[k], b.p[(k + 1) % b.n]) * .5f;
  float h = fabsf(area) < 60 ? 2.7f : fabsf(area) < 500 ? 3.8f : 6.4f;
  static const uint32_t cols[4] = {rgb(226, 220, 204), rgb(206, 196, 176), rgb(188, 194, 186), rgb(236, 232, 222)};
  uint8_t mat = seed & 4 ? M_BRICK_YELLOW : M_PLASTER_WORN;
  for (int k = 0; k < b.n; k++) {
    v2 p = b.p[k], q = b.p[(k + 1) % b.n], n = perp(norm(q - p)), d = norm(q - p);
    float L = len(q - p);
    if (L < .1f) continue;
    wall(m, p, q, 0, h, n, 0, mat, cols[seed & 3]);
    wall(m, p, q, h - .25f, h + .2f, n, .12f, M_METAL, rgb(120, 124, 122));
    face(m, up(p, h), up(q, h), up(c, h + .25f), up(c, h + .25f), {0, 1, 0}, M_ROOF_BITUMEN, rgb(206, 204, 198), {L, 5});
    if (lod) continue;
    for (int i = 0; i < (int)(L / 3.4f); i++) {
      v2 w = p + d * ((i + .5f) * L / (int)(L / 3.4f));
      bool door = (seed >> 6) % 5 == (uint32_t)i % 5 && k % 2 == 0;
      wall(m, w - d * .72f, w + d * .72f, door ? .1f : h * .36f, h * .78f, n, .04f, M_FLAT, rgb(230, 230, 224));
      wall(m, w - d * .62f, w + d * .62f, door ? .1f : h * .36f + .1f, h * .78f - .1f, n, .06f, door ? M_STEEL_PAINT : M_WINDOW, door ? rgb(96, 122, 108) : rgb(200, 204, 200));
    }
  }
}

void jumpTower(Mesh& m, int lod) {
  v2 c{-5.5f, -472.5f};
  auto leg = [&](int i, float y) { v2 s{i & 1 ? 1.f : -1.f, i & 2 ? 1.f : -1.f}; float w = lerp(1, .6f, y / 14); return up(c + v2{s.x * 3 * w, s.y * 2.2f * w}, y); };
  const int ring[5] = {0, 1, 3, 2, 0};
  for (int k = 0; k < 5; k++)
    for (int i = 0; i < 4; i++) {
      float y0 = k * 2.8f, y1 = y0 + 2.8f;
      m.tube(leg(ring[i], y0), leg(ring[i], y1), .1f, 5, M_STEEL_PAINT, rgb(150, 122, 96));
      m.tube(leg(ring[i], y1), leg(ring[i + 1], y1), .06f, 4, M_STEEL_PAINT, rgb(150, 122, 96));
      if (!lod) m.tube(leg(ring[i], y0), leg(ring[i + 1], y1), .045f, 4, M_STEEL_PAINT, rgb(140, 112, 88));
    }
  m.box(up(c, 14.1f), {2.3f, .08f, 1.8f}, 0, M_PLANKS, kWood);
  m.box(up(c + v2{3.6f, 0}, 14.4f), {2.6f, .1f, .1f}, 0, M_STEEL_PAINT, rgb(150, 122, 96));
  if (!lod) mapSolid(c, {2.8f, 2}, 0, 0, 14, M_METAL);
}

void walkers(Crowd& crowd) {
  for (int i = 0; i < 120; i++) {
    uint32_t h = hash2(i, 808);
    const Strip& s = kStrips[i & 1];
    float L = len(s.b - s.a) - 80, lane = ((h & 255) / 255.f - .5f) * 33;
    bool bike = i % 3 == 0, run = i % 3 == 1;
    float v = bike ? 4.6f + (h >> 8 & 7) * .25f : run ? 2.9f + (h >> 8 & 7) * .1f : 1.25f;
    float x = fmodf((h >> 12 & 4095) + gTime * v, 2 * L), sgn = x < L ? 1.f : -1.f;
    v2 d = norm(s.b - s.a), p = s.a + d * (40 + (x < L ? x : 2 * L - x)) + perp(d) * lane;
    v3 at = up(p, .19f);
    float yaw = yaw2(d * sgn), spin = gTime * v;
    crowd.add(at, yaw, i * 37 + 5, bike ? spin * 1.4f : spin * (run ? 2.4f : 4.2f), v, bike ? 2 : 0);
    if (!bike || len(at - gCam.eye) > 130 || !rdVisible(at + v3{0, 1, 0}, 1.6f)) continue;
    rdDrawAt(gT.bike, trs(at, yaw, 0, 0, {.125f, .125f, .125f}));
  }
}

void picnics(Crowd& crowd) {
  for (int i = 0; i < 16; i++) {
    v2 c = picnicSpot(i);
    for (int k = 0; k < 2 + i % 3; k++) {
      float a = k * 1.9f + i;
      crowd.add(up(c + v2{cosf(a), sinf(a)} * .75f, -.28f), yaw2(v2{-cosf(a), -sinf(a)}), i * 61 + k * 17, 0, 0, 6);
    }
  }
}

void kites(Crowd& crowd) {
  for (int i = 0; i < 34; i++) {
    Flyer f = flyer(i);
    v3 hand = up(f.p, 1.25f), to = f.kite - hand;
    float yaw = yawOf(to), L = len(to), dist = len(f.kite - gCam.eye);
    crowd.add(up(f.p, .19f), yaw, i * 23 + 9, 0, 0, 3);
    if (dist > 900) continue;
    float grow = std::max(1.f, dist / 260);
    if (rdVisible(f.kite, 5 * grow)) rdDrawAt(gT.kite[f.kind], trs(f.kite, yaw, -.55f, .18f * sinf(gTime * 1.3f + i), {1.8f * grow, 1.8f * grow, 1.8f * grow}), f.col);
    if (dist < 160) rdDrawAt(gT.line, trs(hand, yaw, asinf(to.y / L), 0, {std::max(.006f, dist * .0005f), std::max(.006f, dist * .0005f), L}));
  }
}

}

void thfInit() {
  using namespace thf;
  gT.map = gMapId;
  gT.terminal = gT.radar = gT.vortac = -1;
  gT.sheds.clear();
  if (gMapId != MAP_TEMPELHOF) return;
  for (int i = 0; i < (int)gMap.b.size(); i++) {
    const v2 at = gMap.b[i].p[0];
    if (mpIn(kField, (int)(sizeof kField / sizeof(v2)), at.x, at.y)) gT.sheds.push_back(i);
    if (gMap.b[i].name < 0) continue;
    const char* name = gMap.str + gMap.b[i].name;
    if (!strcmp(name, "Flughafen Tempelhof")) gT.terminal = i;
    if (!strcmp(name, "Radarturm")) gT.radar = i;
    if (!strcmp(name, "VORTAC")) gT.vortac = i;
  }
  std::erase_if(gT.sheds, [](int b) { return b == gT.terminal || b == gT.radar || b == gT.vortac; });
  for (int b : {gT.terminal, gT.radar, gT.vortac}) if (b >= 0) mapNoBlock(b);
  if (gT.terminal >= 0) buildRoof();
  if (gT.line < 0) {
    buildKites();
    buildFigure();
  }
}

bool thfOwns(int b) { return gMapId == MAP_TEMPELHOF && b >= 0 && (b == thf::gT.terminal || b == thf::gT.radar || b == thf::gT.vortac || std::binary_search(thf::gT.sheds.begin(), thf::gT.sheds.end(), b)); }

bool thfOwnsRoadside(v2 p) { return gMapId == MAP_TEMPELHOF && mpIn(thf::kField, (int)(sizeof thf::kField / sizeof(v2)), p.x, p.y); }

bool thfGarden(v2 p) {
  if (gMapId != MAP_TEMPELHOF) return false;
  for (const thf::Path& bed : thf::kGardens) if (mpIn(bed.p, bed.n, p.x, p.y)) return true;
  return false;
}

void thfTile(Mesh& m, v2 lo, v2 hi, v3, int lod) {
  using namespace thf;
  if (gMapId != MAP_TEMPELHOF) return;
  const Area2 t{lo, hi, lod};
  if (gT.terminal >= 0) {
    for (int i = 0; i < kBays; i++) if (t.has(polar(624, kArc0 + (i + .5f) * (kArc1 - kArc0) / kBays))) terminalBay(m, i, lod);
    for (int i = 0; i < 12; i++) {
      float a = (i < 5 ? -175.8f + i * 6.6f : -81.7f - (i - 5) * 6.7f) * PI / 180;
      if (t.has(polar(658, a))) stairTower(m, a, lod);
    }
    mainBuilding(m, t);
    apron(m, t);
  }
  if (t.has({-965.5f, -241.5f})) controlTower(m, lod);
  if (t.has({-185, -844.5f})) radarTower(m, lod);
  if (t.has({263, 209})) vortac(m, lod);
  if (t.has({520, -715})) minarets(m, lod);
  if (t.has({-989.6f, -1010.1f})) airliftMemorial(m, lod);
  if (t.has(polar(535, -160 * PI / 180))) airlifter(m, lod);
  if (t.has({14.5f, -286})) burntTrainer(m, lod);
  if (t.has({-5.5f, -472.5f})) jumpTower(m, lod);
  for (int id : gT.sheds) {
    const Bld& b = gMap.b[id];
    v2 c{0, 0};
    for (int k = 0; k < b.n; k++) c += b.p[k] / (float)b.n;
    if (t.has(c) && len(c - v2{14.5f, -286}) > 9 && len(c - v2{-5.5f, -472.5f}) > 5) shed(m, b, c, lod);
  }
  for (int i = 0; i < 2; i++) runway(m, t, kStrips[i], 1000 + i * 5000);
  for (int i = 0; i < 5; i++) garden(m, t, kGardens[i], i * 977);
  if (lod) return;
  const uint32_t galv = rgb(150, 158, 154), green = rgb(74, 104, 84);
  for (Path q : {path(kFenceApron), path(kFenceNorth), path(kFenceNorth2), path(kFenceEast)}) fence(m, t, q, 2.2f, galv);
  for (Path q : {path(kBirds), path(kDogs1), path(kDogs2), path(kDogs3), path(kVortac)}) fence(m, t, q, 1.5f, green);
  for (Path q : {path(kBall1), path(kBall2)}) fence(m, t, q, 4, galv);
  for (v2 p : kBoards) if (t.has(p)) infoBoard(m, p, (hash2((int)p.x, (int)p.y) & 255) * .0246f);
  for (v2 p : kGrills) if (t.has(p)) grill(m, p);
  for (v2 p : kLookouts) if (t.has(p)) lookout(m, p);
  for (v2 p : kHoops) if (t.has(p)) hoops(m, p);
  if (t.has({262, -566})) skateSpot(m);
  if (t.has({495, -466})) beerGarden(m);
  for (int i = 0; i < 16; i++) if (t.has(picnicSpot(i))) blanket(m, i);
  for (v2 p : {v2{-620, 100}, v2{980, -20}, v2{-560, 500}, v2{1080, 440}}) if (t.has(p)) m.cyl(up(p, 0), .07f, .05f, 6, 8, M_METAL, kWhite);
}

void thfStep(float dt) {
  if (gMapId != MAP_TEMPELHOF) return;
  for (v2 p : thf::kGrills) {
    v3 at = thf::up(p, .9f);
    if (len(at - gCam.eye) < 140 && fmodf(gTime + fabsf(p.x), .35f) < dt) fxEmit(FX_SMOKE, at, {gWorld.windDir.x * .8f, 1.1f, gWorld.windDir.y * .8f}, .7f);
  }
}

void thfDraw() {
  using namespace thf;
  if (gMapId != MAP_TEMPELHOF || gT.line < 0 || gPass == PS_SHADOW_STATIC) return;
  if (gWorld.night < .8f && gWorld.rain < .3f) {
    Crowd crowd;
    walkers(crowd);
    picnics(crowd);
    kites(crowd);
    if (crowd.n) rdInst(gT.figure, crowd.at, crowd.tint, crowd.n);
  }
  float yaw = yaw2(gWorld.windDir), droop = lerp(-1.2f, -.12f, saturate(gWorld.wind / 9));
  for (v2 p : {v2{-620, 100}, v2{980, -20}, v2{-560, 500}, v2{1080, 440}}) {
    v3 at = up(p, 5.8f);
    if (len(at - gCam.eye) < 500 && rdVisible(at, 5)) rdDrawAt(gT.sock, trs(at, yaw + .12f * sinf(gTime * 1.9f), droop + .06f * sinf(gTime * 3.1f), 0, {1, 1, 1}));
  }
}
