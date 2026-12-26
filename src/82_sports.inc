constexpr float SP_K = 16;
constexpr float SP_G = 9.81f;
constexpr float SP_LINE = 22;
constexpr float SP_STRING = 17;

struct SpState {
  int sport = SP_NONE, shape = 0;
  uint32_t learned = 0;
  float t = 0, steer = 0, lean = 0, leanV = 0, phase = 0, sheet = .6f;
  float clock = 0, clockV = 0, power = 0;
  v3 kite{0, 1, 0}, heading{0, 1, 0};
  v3 tail[24]{};
  float tailT = 0, still = 0;
  float inflate = 0, bank = 0, bankV = 0;
  bool tow = false, landing = false;
  float dist = 0, split = 0;
  v3 disc{}, discV{}, mate{};
  float mateYaw = 0, mateSpeed = 0, matePhase = 0, wait = 0, charge = 0;
  int holder = 0, thrower = 0, catches = 0;
  float camYaw = 0, camDist = 4, camUp = 0, fov = 1, orbitT = 9;
  v2 orbit{0, 0};
  v3 focus{};
};
static SpState spS;

static constexpr v2 spField[] = {{-1000, 100}, {-1000, -80}, {-760, -340}, {-560, -525}, {-290, -592}, {40, -592}, {340, -530}, {1170, -200}, {1250, 380}, {1200, 500}, {-860, 590}, {-1000, 420}};
static constexpr int spFieldN = sizeof spField / sizeof *spField;
static constexpr v2 spLoop[] = {{-607, -469}, {-478, -539}, {-294, -576}, {-54, -552}, {174, -527}, {307, -491}, {455, -403}, {562, -303}, {678, -232}, {803, -195}, {993, -171}, {1037, -92}, {1056, 19}, {1081, 164}, {1101, 269}, {1132, 349}, {1161, 396}, {861, 408}, {543, 420}, {161, 435}, {-250, 451}, {-679, 468}, {-842, 450}, {-878, 300}, {-882, 200}, {-846, 140}, {-821, 13}, {-806, -50}, {-781, -113}, {-717, -256}, {-654, -391}};
static constexpr int spLoopN = sizeof spLoop / sizeof *spLoop;

struct SpSpot { v2 p; float yaw; };
static constexpr SpSpot spSpots[SP_COUNT] = {{{0, 0}, 0}, {{-163, -16}, .1f}, {{250, 386}, -.1f}, {{130, 318}, .3f}, {{700, -80}, .1f}, {{-600, 12}, -.1f}, {{-540, 424}, .1f}, {{-622, -480}, .8f}, {{-330, 150}, .4f}};

const SportInfo& spInfo(int sport) {
  static const SportInfo info[SP_COUNT] = {
    {"", ""},
    {"Kite landboard", "Left and right move the kite. Back edges upwind. Jump sends it"},
    {"Fly a kite", "Left and right turn the kite. Back tugs it off the ground"},
    {"Paraglide", "Run forward to inflate. Left and right brake. Pull back to flare"},
    {"Windskate", "Carve across the wind. Forward sheets in. Hold jump to slide"},
    {"Land yacht", "Steer across the wind. Forward sheets in, back brakes"},
    {"Inline skates", "Push forward and carve"},
    {"Loop run", "Hold forward, the path guides you"},
    {"Frisbee", "Hold jump, release to throw. Lean to curve it. Run to catch"}};
  return info[sport];
}

int spActive() { return spS.sport; }

static float spWindShadow(v3 p, v2 dir) {
  static constexpr v2 arc[] = {{-880, -790}, {-760, -870}, {-620, -905}, {-470, -900}, {-320, -860}};
  float shade = 0;
  for (v2 node : arc) {
    v2 rel = v2{p.x, p.z} - node;
    float along = dot(rel, dir), across = fabsf(cross(rel, dir));
    if (along > 0 && along < 320) shade = std::max(shade, (1 - smoothstep(60, 120, across)) * (1 - along / 320));
  }
  return shade * (1 - smoothstep(14, 40, p.y));
}

v3 windAt(v3 p) {
  v2 dir = len(gWorld.windDir) > .1f ? norm(gWorld.windDir) : v2{1, 0}, at{p.x, p.z};
  float along = dot(at, dir) - gTime * 7, across = cross(at, dir);
  float gust = .5f * sinf(along * .021f + 1.3f * sinf(across * .013f)) + .3f * sinf(along * .057f + across * .031f) + .2f * sinf(along * .13f - across * .07f);
  float veer = .13f * sinf(along * .011f + across * .017f) + .05f * sinf(along * .049f);
  float base = clampf(gWorld.wind, 6.8f, 11.f), lift = std::min(1.5f, powf(std::max(p.y, 2.f) * .5f, .11f));
  float shade = gMapId == MAP_TEMPELHOF ? spWindShadow(p, dir) : 0;
  float speed = base * lift * (1 + .24f * gust) * (1 - .6f * shade);
  return v3{dir.x * cosf(veer) - dir.y * sinf(veer), 0, dir.x * sinf(veer) + dir.y * cosf(veer)} * speed;
}

static m4 spFrame(v3 p, v3 up, v3 fwd) {
  v3 y = norm(up), back = y * dot(fwd, y) - fwd;
  v3 z = len(back) > 1e-3f ? norm(back) : norm(cross(y, fabsf(y.x) < .8f ? v3{1, 0, 0} : v3{0, 0, 1})), x = cross(y, z);
  return {{x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, p.x, p.y, p.z, 1}};
}

struct SpKit {
  Mesh m;
  void tube(v3 a, v3 b, float r, uint8_t mat, uint32_t col, int seg = 8) { m.tube(a * SP_K, b * SP_K, r * SP_K, seg, mat, col); }
  void box(v3 c, v3 half, float yaw, uint8_t mat, uint32_t col) { m.box(c * SP_K, half * SP_K, yaw, mat, col, 1 / SP_K); }
  template <class Point> void surface(int nu, int nv, Point point, uint8_t mat, uint32_t col) {
    uint32_t base = (uint32_t)m.v.size();
    const float e = .004f;
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        float u = (float)i / nu, v = (float)j / nv;
        v3 du = point(std::min(1.f, u + e), v) - point(std::max(0.f, u - e), v), dv = point(u, std::min(1.f, v + e)) - point(u, std::max(0.f, v - e));
        m.vert(point(u, v) * SP_K, norm(cross(du, dv)), mat, col, {u, v});
      }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        uint32_t a = base + j * (nu + 1) + i, b = a + nu + 1;
        m.tri(a, a + 1, b + 1);
        m.tri(a, b + 1, b);
      }
  }
  void wheel(v3 c, float r, float width, uint32_t rim) {
    auto ring = [&](std::initializer_list<v2> profile, uint8_t mat, uint32_t col) {
      std::vector<v2> pr(profile);
      int n = (int)pr.size() - 1;
      surface(20, n * 2, [&](float u, float v) {
        float s = v * n; int k = std::min(n - 1, (int)s);
        v2 q = lerp(pr[k], pr[k + 1], s - k);
        return c + v3{q.x * width * .5f, cosf(u * 2 * PI) * q.y * r, sinf(u * 2 * PI) * q.y * r}; }, mat, col);
    };
    ring({{-.8f, .56f}, {-1, .78f}, {-.6f, .97f}, {0, 1}, {.6f, .97f}, {1, .78f}, {.8f, .56f}}, M_RUBBER, rgb(34, 34, 36));
    ring({{-.5f, .02f}, {-.7f, .22f}, {-.35f, .4f}, {-.8f, .58f}}, M_CARPAINT, rim);
    ring({{.5f, .02f}, {.7f, .22f}, {.35f, .4f}, {.8f, .58f}}, M_CARPAINT, rim);
  }
  GpuMesh upload() { return rdUpload(m); }
};

struct SpFoil { float span, chord, arc, thick, taper; int cells; float bridle, spread; uint32_t body, accent, edge; };

static v3 spFoilPoint(const SpFoil& f, float s, float t, float side, float bulge) {
  float a = s * f.arc, radius = f.span / (2 * f.arc), c = f.chord * sqrtf(std::max(.04f, 1 - f.taper * s * s));
  float prof = 5 * (.2969f * sqrtf(t) - .126f * t - .3516f * t * t + .2843f * t * t * t - .1036f * t * t * t * t);
  float height = f.thick * c * prof * (side > 0 ? 1.25f : .55f) + .02f * c * bulge * (1 - t * t) * std::min(1.f, t * 9);
  float r = radius + side * height + .045f * c * 4 * t * (1 - t);
  return {sinf(a) * r, cosf(a) * r - radius, (t - .42f) * c + .10f * f.chord * s * s};
}

static void spFoilBuild(SpKit& k, const SpFoil& f) {
  for (int c = 0; c < f.cells; c++) {
    float s0 = 2.f * c / f.cells - 1, s1 = 2.f * (c + 1) / f.cells - 1, mid = fabsf(s0 + s1) * .5f;
    uint32_t col = mid > .86f ? f.edge : fabsf(mid - .52f) < .10f || mid < .05f ? f.accent : f.body;
    for (float side : {1.f, -1.f}) {
      auto skin = [&](float t0, float t1) { return [&f, s0, s1, side, t0, t1](float u, float v) { float t = lerp(t0, t1, v * v); return spFoilPoint(f, lerp(s0, s1, u), t, side, side * sinf(PI * u)); }; };
      if (side > 0) k.surface(4, 9, skin(0, 1), M_SAIL, col);
      else {
        k.surface(4, 2, skin(0, .055f), M_CLOTH, rgb(18, 18, 22));
        k.surface(4, 6, skin(.055f, 1), M_SAIL, shade(col, .9f));
      }
    }
  }
  int ribs = std::max(4, f.cells / 3);
  for (int side = -1; side <= 1; side += 2) {
    v3 riser{side * f.spread, -f.bridle, 0};
    for (int i = 0; i < ribs; i++) {
      float s = side * (i + .5f) / ribs;
      v3 knot = lerp(riser, spFoilPoint(f, s, .4f, -1, 0), .62f);
      k.tube(riser, knot, .0035f, M_CLOTH, rgb(196, 190, 176), 3);
      for (float t : {.08f, .32f, .58f, .86f}) k.tube(knot, spFoilPoint(f, s, t, -1, 0), .0025f, M_CLOTH, rgb(206, 200, 188), 3);
    }
  }
}

static void spDeltaBuild(SpKit& k) {
  const v3 nose{0, 0, -.62f}, spineEnd{0, 0, .34f};
  const uint32_t bands[] = {rgb(28, 32, 44), rgb(214, 62, 44), rgb(238, 132, 44), rgb(246, 200, 70), rgb(246, 240, 226)};
  for (float side : {-1.f, 1.f}) {
    v3 tip{side * 1.22f, .10f, .44f};
    for (int b = 0; b < 5; b++)
      k.surface(5, 8, [&](float u, float v) {
        float s = (b + u) / 5;
        v3 q = lerp(lerp(nose, tip, s), lerp(spineEnd, tip, s), v);
        q.y += .17f * sinf(PI * s) * sinf(PI * .5f * v);
        q.z -= .10f * sinf(PI * s) * v * v;
        return q; }, M_SAIL, bands[b]);
    k.tube(nose, tip, .006f, M_RUBBER, rgb(22, 22, 24), 6);
    k.tube({0, -.05f, .02f}, lerp(nose, tip, .62f), .005f, M_RUBBER, rgb(22, 22, 24), 6);
    k.tube(lerp(nose, tip, .62f), {side * .30f, -.42f, -.05f}, .002f, M_CLOTH, rgb(220, 214, 200), 3);
    k.tube({0, -.05f, .02f}, {side * .30f, -.42f, -.05f}, .002f, M_CLOTH, rgb(220, 214, 200), 3);
  }
  k.tube(nose, spineEnd, .006f, M_RUBBER, rgb(22, 22, 24), 6);
}

static void spDiamondBuild(SpKit& k) {
  const v3 top{0, 0, -.72f}, end{0, 0, .92f};
  const uint32_t panel[] = {rgb(38, 104, 148), rgb(244, 236, 214), rgb(226, 92, 52), rgb(240, 186, 60)};
  int n = 0;
  for (float side : {-1.f, 1.f})
    for (v3 pole : {top, end}) {
      v3 tip{side * .68f, .13f, -.18f}, mid{0, -.02f, -.18f};
      k.surface(6, 6, [&](float u, float v) { v3 q = lerp(lerp(mid, pole, v), lerp(tip, pole, v), u); q.y += .07f * sinf(PI * u) * (1 - v); return q; }, M_SAIL, panel[n++]);
      k.tube(pole, tip, .003f, M_CLOTH, rgb(236, 228, 210), 4);
      k.tube(mid, tip, .006f, M_WOOD, rgb(196, 158, 108), 6);
      k.tube(lerp(mid, tip, .8f), {side * .30f, -.42f, -.05f}, .002f, M_CLOTH, rgb(220, 214, 200), 3);
    }
  k.tube(top, end, .006f, M_WOOD, rgb(196, 158, 108), 6);
}

static void spDeck(SpKit& k, float length, float width, float height, float kick, uint32_t under) {
  auto shape = [=](float side) { return [=](float u, float v) {
    float z = lerp(-length * .5f, length * .5f, v), n = fabsf(2 * v - 1), taper = sqrtf(std::max(.02f, 1 - powf(n, 7)));
    float x = (u - .5f) * width * taper, lift = kick * smoothstep(.62f, 1, n) + .012f * (2 * u - 1) * (2 * u - 1);
    return v3{x, height + lift + side * .006f, z}; }; };
  k.surface(6, 26, shape(1), M_ASPHALT_WORN, rgb(58, 58, 62));
  k.surface(6, 26, shape(-1), M_CARPAINT, under);
}

static void spTrucks(SpKit& k, float base, float track, float r, float width, float deck, uint32_t rim) {
  for (float end : {-1.f, 1.f}) {
    float z = end * base * .5f;
    k.tube({-track * .5f, r, z}, {track * .5f, r, z}, .011f, M_METAL, rgb(168, 170, 176));
    k.box({0, (r + deck) * .5f, z}, {.032f, (deck - r) * .5f, .045f}, 0, M_METAL, rgb(120, 122, 128));
    for (float side : {-1.f, 1.f}) k.wheel({side * track * .5f, r, z}, r, width, rim);
  }
}

static void spMountainboard(SpKit& k, uint32_t col) {
  spDeck(k, 1.02f, .23f, .165f, .055f, col);
  spTrucks(k, .98f, .40f, .105f, .06f, .19f, rgb(226, 224, 216));
  for (float z : {-.27f, .27f}) k.surface(8, 3, [=](float u, float v) { float a = PI * u; return v3{cosf(a) * .095f, .175f + sinf(a) * .10f, z + (v - .5f) * .07f}; }, M_FABRIC, rgb(34, 36, 42));
}

static void spLongboard(SpKit& k, uint32_t col) {
  spDeck(k, 1.08f, .24f, .125f, .02f, col);
  spTrucks(k, .80f, .23f, .037f, .05f, .115f, rgb(238, 150, 60));
}

static void spHandWing(SpKit& k) {
  auto lead = [](float s) { return v3{s * 1.72f, -.52f * s * s, -.62f + .62f * s * s}; };
  auto trail = [](float s) { return v3{s * 1.52f, -.46f * s * s, .62f - .32f * s * s}; };
  auto canopy = [&](float s, float v) { v3 q = lerp(lead(s), trail(s), v); q.y += .13f * sinf(PI * powf(v, .7f)) * (1 - s * s); return q; };
  const uint32_t cols[] = {rgb(28, 122, 128), rgb(242, 238, 226), rgb(242, 238, 226), rgb(236, 108, 58)};
  for (int c = 0; c < 8; c++) {
    int band = c < 4 ? 3 - c : c - 4;
    k.surface(4, 10, [&](float u, float v) { return canopy(2 * (c + u) / 8 - 1, v); }, M_SAIL, cols[3 - band]);
  }
  k.surface(28, 9, [&](float u, float v) { float s = 2 * u - 1, r = .085f * (1 - .62f * s * s), a = 2 * PI * v; v3 c = lead(s); return c + v3{0, sinf(a) * r, cosf(a) * r}; }, M_SAIL, rgb(36, 40, 50));
  k.surface(6, 9, [&](float u, float v) { float a = 2 * PI * v, r = .055f; v3 c = lerp(v3{0, -.02f, -.60f}, v3{0, -.02f, .58f}, u); return c + v3{cosf(a) * r, sinf(a) * r, 0}; }, M_SAIL, rgb(36, 40, 50));
  for (float z : {-.28f, .16f}) {
    k.tube({0, -.05f, z}, {0, -.17f, z + .03f}, .012f, M_RUBBER, rgb(24, 24, 26));
    k.tube({0, -.17f, z + .03f}, {0, -.17f, z + .20f}, .015f, M_RUBBER, rgb(24, 24, 26));
    k.tube({0, -.17f, z + .20f}, {0, -.05f, z + .23f}, .012f, M_RUBBER, rgb(24, 24, 26));
  }
}

static void spYachtBuild(SpKit& k) {
  const uint32_t frame = rgb(206, 58, 42), steel = rgb(176, 180, 186), black = rgb(26, 26, 28);
  k.tube({0, .30f, 1.02f}, {0, .27f, -.72f}, .038f, M_CARPAINT, frame, 12);
  k.tube({0, .27f, -.72f}, {0, .46f, -1.42f}, .034f, M_CARPAINT, frame, 12);
  k.tube({0, .46f, -1.42f}, {0, .52f, -1.56f}, .026f, M_CARPAINT, frame, 12);
  for (float x : {-1.f, 1.f}) {
    k.tube({0, .30f, .86f}, {x * .92f, .24f, 1.00f}, .032f, M_CARPAINT, frame, 10);
    k.tube({0, .30f, .20f}, {x * .55f, .27f, .95f}, .018f, M_CARPAINT, frame, 8);
    k.wheel({x * .99f, .24f, 1.00f}, .24f, .10f, rgb(240, 238, 232));
    k.tube({x * .045f, .24f, -1.60f}, {x * .045f, .53f, -1.54f}, .012f, M_METAL, steel);
    k.tube({0, .40f, -1.36f}, {x * .24f, .42f, -1.44f}, .013f, M_METAL, steel);
  }
  k.wheel({0, .24f, -1.60f}, .24f, .075f, rgb(240, 238, 232));
  k.surface(8, 14, [](float u, float v) {
    float x = (u - .5f) * .50f, back = smoothstep(.45f, 1, v);
    return v3{x, .34f + .42f * back + .10f * powf(fabsf(2 * u - 1), 2.5f) - .05f * sinf(PI * v), lerp(-.34f, .92f, v) - .10f * back}; }, M_FABRIC, rgb(38, 42, 52));
  k.tube({0, .28f, -.56f}, {0, 5.1f, -.36f}, .027f, M_METAL, rgb(214, 216, 220), 10);
  k.tube({0, .50f, -1.52f}, {0, 4.2f, -.40f}, .003f, M_METAL, steel, 4);
  k.box({0, .285f, -.56f}, {.06f, .05f, .06f}, 0, M_METAL, black);
}

static v3 spSailPoint(float u, float v) {
  float chord = lerp(2.05f, .42f, powf(v, 1.25f));
  return {.34f * sinf(PI * powf(u, .72f)) * (1 - .55f * v) * chord * .42f, .92f + v * 4.0f + .16f * u * (1 - v), u * chord + .04f};
}

static void spSailBuild(SpKit& k) {
  const uint32_t cols[] = {rgb(236, 232, 222), rgb(236, 232, 222), rgb(224, 74, 48), rgb(236, 232, 222), rgb(36, 74, 116)};
  for (int b = 0; b < 5; b++) {
    k.surface(12, 5, [b](float u, float v) { return spSailPoint(u, (b + v) / 5); }, M_SAIL, cols[b]);
    for (int i = 0; i < 6 && b; i++) k.tube(spSailPoint(i / 6.f, b / 5.f), spSailPoint((i + 1) / 6.f, b / 5.f), .009f, M_RUBBER, rgb(40, 42, 46), 5);
  }
  k.tube({0, .92f, .04f}, {0, .98f, 2.16f}, .022f, M_METAL, rgb(60, 62, 68), 8);
}

static void spSkateBuild(SpKit& k) {
  k.box({0, .076f, .01f}, {.016f, .020f, .145f}, 0, M_METAL, rgb(214, 216, 220));
  for (int i = 0; i < 4; i++) k.wheel({0, .040f, -.125f + i * .086f}, .040f, .030f, rgb(80, 190, 200));
}

static void spDiscBuild(SpKit& k) {
  const v2 profile[] = {{0, .012f}, {.085f, .012f}, {.118f, .008f}, {.134f, -.004f}, {.135f, -.016f}, {.126f, -.014f}, {.115f, .003f}, {0, .007f}};
  for (int i = 0; i < 7; i++)
    k.surface(28, 1, [&](float u, float v) { v2 q = lerp(profile[i], profile[i + 1], v); return v3{cosf(u * 2 * PI) * q.x, q.y, -sinf(u * 2 * PI) * q.x}; }, M_CARPAINT, i == 1 ? rgb(40, 96, 150) : rgb(246, 240, 226));
}

static void spFeatherFlag(SpKit& k, v3 at, uint32_t col) {
  auto pole = [at](float t) { return at + v3{.62f * powf(t, 3.2f), 4.1f * t - .32f * powf(t, 6), 0}; };
  for (int i = 0; i < 12; i++) k.tube(pole(i / 12.f), pole((i + 1) / 12.f), .016f, M_METAL, rgb(220, 220, 222), 6);
  k.surface(6, 18, [&](float u, float v) { v3 q = pole(lerp(.22f, 1, v)); q.x += u * .62f * sinf(PI * clampf(.16f + v * .84f, 0, 1)) + .01f; q.z += .05f * sinf(u * 4 + v * 7) * u; return q; }, M_SAIL, col);
  k.box(at + v3{0, .03f, 0}, {.24f, .03f, .24f}, .4f, M_CONCRETE, rgb(120, 120, 118));
}

static void spRack(SpKit& k, v3 at, int boards, bool wide) {
  const uint32_t timber = rgb(190, 150, 104), paint[] = {rgb(206, 66, 44), rgb(38, 110, 132), rgb(236, 176, 62), rgb(58, 66, 82), rgb(128, 156, 96)};
  for (float x : {-1.1f, 1.1f}) {
    k.box(at + v3{x, .75f, 0}, {.035f, .75f, .035f}, 0, M_WOOD, timber);
    k.box(at + v3{x, .04f, .12f}, {.035f, .04f, .42f}, 0, M_WOOD, timber);
  }
  for (float y : {.35f, 1.12f}) k.box(at + v3{0, y, 0}, {1.16f, .03f, .03f}, 0, M_WOOD, timber);
  for (int i = 0; i < boards; i++) {
    float x = lerp(-.88f, .88f, (i + .5f) / boards), w = wide ? .115f : .10f;
    k.surface(4, 14, [&](float u, float v) { float n = fabsf(2 * v - 1), taper = sqrtf(std::max(.03f, 1 - powf(n, 6))); return at + v3{x + (u - .5f) * 2 * w * taper, .05f + v * 1.12f, .20f - v * .15f + .05f * smoothstep(.7f, 1, n)}; }, M_CARPAINT, paint[i % 5]);
    for (float y : {.22f, .96f}) for (float side : {-1.f, 1.f}) k.wheel(at + v3{x + side * w, y, .27f - y * .13f}, wide ? .085f : .036f, .04f, rgb(228, 226, 218));
  }
}

static void spBags(SpKit& k, v3 at, int n) {
  const uint32_t cols[] = {rgb(42, 52, 66), rgb(196, 84, 48), rgb(68, 108, 92)};
  for (int i = 0; i < n; i++) {
    v3 c = at + v3{i * .52f, .19f, .10f * sinf(i * 2.1f)};
    k.surface(12, 8, [&](float u, float v) { float a = 2 * PI * u, b = PI * v, r = sinf(b); return c + v3{copysignf(powf(fabsf(cosf(a) * r), .6f), cosf(a)) * .20f, copysignf(powf(fabsf(cosf(b)), .6f), cosf(b)) * .19f, copysignf(powf(fabsf(sinf(a) * r), .6f), sinf(a)) * .36f}; }, M_FABRIC, cols[i % 3]);
  }
}

static void spSign(SpKit& k, v3 at, const char* text) {
  const uint32_t timber = rgb(150, 112, 74);
  for (float x : {-.52f, .52f}) k.box(at + v3{x, .62f, 0}, {.03f, .62f, .03f}, 0, M_WOOD, timber);
  k.box(at + v3{0, .94f, 0}, {.62f, .24f, .018f}, 0, M_PLANKS, rgb(214, 202, 180));
  textMesh(k.m, (at + v3{0, .94f, .022f}) * SP_K, {0, 0, 1}, .17f * SP_K, rgb(40, 52, 62), text, M_FLAT, 1.08f * SP_K);
}

static void spVan(SpKit& k, v3 at, float yaw) {
  Mesh body, wheel;
  if (!mdBody(VK_VAN, 1, 0, body, SP_K)) return;
  auto append = [&](const Mesh& part, v3 offset, bool flip) {
    uint32_t base = (uint32_t)k.m.v.size();
    m4 place = translate(at * SP_K) * rotY(yaw) * translate(offset * SP_K) * rotY(flip ? PI : 0);
    for (const VtxC& q : part.v) {
      VtxC out = q;
      v3 p = mulP(place, v3{(float)q.a.x, (float)q.a.y, (float)q.a.z} * (1 / 64.f)), n = mulD(place, v3{(float)q.a.nx, (float)q.a.ny, (float)q.a.nz});
      out.a.x = (int16_t)lrintf(clampf(p.x * 64, -32767, 32767)); out.a.y = (int16_t)lrintf(clampf(p.y * 64, -32767, 32767)); out.a.z = (int16_t)lrintf(clampf(p.z * 64, -32767, 32767));
      out.a.nx = (int8_t)n.x; out.a.ny = (int8_t)n.y; out.a.nz = (int8_t)n.z; out.a.flags = 0;
      if (q.a.mat == M_CARPAINT && q.rgba == 0xffffffffu) out.rgba = rgb(222, 216, 200);
      k.m.v.push_back(out);
    }
    for (uint32_t i : part.i) k.m.i.push_back(base + i);
  };
  append(body, {0, 0, 0}, false);
  v3 hubs[8]; float r;
  int n = mdWheelPos(VK_VAN, hubs, r);
  if (mdWheel(VK_VAN, 0, wheel, SP_K)) for (int i = 0; i < n; i++) append(wheel, hubs[i], hubs[i].x < 0);
}

static void spSetupBuild(SpKit& k, int sport) {
  const uint32_t flags[] = {0, rgb(226, 78, 48), rgb(242, 184, 62), rgb(46, 118, 162), rgb(38, 132, 128), rgb(214, 62, 52), rgb(92, 138, 88), rgb(238, 140, 52), rgb(60, 88, 140)};
  const char* titles[] = {"", "KITE-BOARDS", "DRACHEN", "GLEITSCHIRM", "WINDSKATE", "SEGELWAGEN", "INLINE-VERLEIH", "LAUFRUNDE", "FRISBEE"};
  spSign(k, {-2.2f, 0, 0}, titles[sport]);
  spFeatherFlag(k, {-3.6f, 0, -.5f}, flags[sport]);
  if (sport == SP_KITESURF || sport == SP_WINDSKATE || sport == SP_ROLLER) spRack(k, {.4f, 0, -.8f}, sport == SP_KITESURF ? 5 : 7, sport == SP_KITESURF);
  if (sport == SP_KITESURF || sport == SP_LANDSAIL || sport == SP_PARAGLIDE) spVan(k, {1.4f, 0, -4.2f}, 1.45f);
  if (sport != SP_RUN) spBags(k, {2.1f, 0, -.4f}, sport == SP_FRISBEE ? 1 : 3);
  if (sport != SP_RUN && sport != SP_FRISBEE) spFeatherFlag(k, {4.4f, 0, -.8f}, shade(flags[sport], .75f));
}

struct SpModels {
  GpuMesh tube, kite, shapes[3], para, wing, mountain, longboard, yacht, sail, skate, disc, sock, setups[SP_COUNT];
};

template <class Build> static GpuMesh spMake(Build build) { SpKit k; build(k); return k.upload(); }

static const SpModels& spModels() {
  static const SpModels models = [] {
    SpModels m{};
    m.tube = spMake([](SpKit& k) { k.tube({0, 0, 0}, {0, 1, 0}, 1, M_FLAT, 0xffffffffu, 5); });
    m.kite = spMake([](SpKit& k) { spFoilBuild(k, {6.6f, 1.75f, 1.02f, .15f, .72f, 26, 2.6f, .42f, rgb(230, 70, 44), rgb(246, 240, 226), rgb(30, 42, 60)}); });
    m.shapes[0] = spMake(spDeltaBuild);
    m.shapes[1] = spMake([](SpKit& k) { spFoilBuild(k, {2.5f, .82f, .62f, .15f, .35f, 14, 1.05f, .30f, rgb(40, 124, 150), rgb(248, 206, 84), rgb(226, 74, 48)}); });
    m.shapes[2] = spMake(spDiamondBuild);
    m.para = spMake([](SpKit& k) { spFoilBuild(k, {10.8f, 2.7f, .74f, .16f, .78f, 40, 7.0f, .23f, rgb(240, 236, 224), rgb(232, 104, 46), rgb(36, 82, 128)}); });
    m.wing = spMake(spHandWing);
    m.mountain = spMake([](SpKit& k) { spMountainboard(k, rgb(196, 60, 42)); });
    m.longboard = spMake([](SpKit& k) { spLongboard(k, rgb(188, 132, 74)); });
    m.yacht = spMake(spYachtBuild);
    m.sail = spMake(spSailBuild);
    m.skate = spMake(spSkateBuild);
    m.disc = spMake(spDiscBuild);
    m.sock = spMake([](SpKit& k) { for (int i = 0; i < 5; i++) k.surface(14, 2, [i](float u, float v) { float s = (i + v) / 5, r = lerp(.24f, .11f, s), a = 2 * PI * u; return v3{cosf(a) * r, sinf(a) * r - .22f * s * s, -s * 1.7f}; }, M_SAIL, i & 1 ? rgb(244, 240, 230) : rgb(222, 66, 40)); });
    for (int s = 1; s < SP_COUNT; s++) m.setups[s] = spMake([s](SpKit& k) { spSetupBuild(k, s); });
    return m;
  }();
  return models;
}

static m4 spUnit() { return scaleM({1 / SP_K, 1 / SP_K, 1 / SP_K}); }
static void spPut(GpuMesh g, const m4& at) { rdDrawAt(g, at * spUnit()); }

struct SpCords {
  m4 at[160];
  uint32_t tint[160];
  int n = 0;
  void add(v3 a, v3 b, float r, uint32_t col) {
    float l = len(b - a);
    if (n >= 160 || l < 1e-3f) return;
    v3 y = (b - a) / l;
    float w = std::max(r, len((a + b) * .5f - gCam.eye) * .00055f) / SP_K;
    m4 f = spFrame(a, y, fabsf(y.y) > .9f ? v3{1, 0, 0} : v3{0, 1, 0});
    for (int i = 0; i < 3; i++) { f.m[i] *= w; f.m[4 + i] *= l / SP_K; f.m[8 + i] *= w; }
    at[n] = f;
    tint[n++] = col;
  }
  void sagging(v3 a, v3 b, float r, float sag, uint32_t col) {
    v3 last = a;
    for (int i = 1; i <= 8; i++) {
      float t = i / 8.f;
      v3 q = lerp(a, b, t) - v3{0, 4 * sag * t * (1 - t), 0};
      add(last, q, r, col);
      last = q;
    }
  }
};

static float spGround(v3 p) { return mapGround(p.x, p.z, p.y + .4f); }
static v3 spFlat(v3 v) { return {v.x, 0, v.z}; }
static float spEase(float dt, float rate) { return 1 - expf(-dt * rate); }

static void spSpring(float& x, float& v, float target, float stiffness, float damping, float dt) {
  v = (v + (target - x) * stiffness * dt) / (1 + damping * dt + stiffness * dt * dt);
  x += v * dt;
}

static void spContain(float dt) {
  float margin = 2 + gPl.speed * 1.6f;
  for (int i = 0; i < spFieldN; i++) {
    v2 a = spField[i], b = spField[(i + 1) % spFieldN], e = norm(b - a), in{-e.y, e.x};
    float d = dot(v2{gPl.p.x, gPl.p.z} - a, in);
    if (d >= margin) continue;
    v3 push{in.x, 0, in.y};
    float inward = dot(gPl.v, push);
    if (inward < 2) gPl.v += push * std::min(2 - inward, (margin - d) * .35f * dt);
    if (d < 0) gPl.p += push * -d;
  }
}

static void spMove(float dt) {
  spContain(dt);
  gPl.p += gPl.v * dt;
  float g = spGround(gPl.p);
  if (gPl.p.y < g + 2.5f) mapPush(gPl.p, .4f, 1.7f);
  gPl.p.y = std::max(gPl.p.y, g);
  gPl.speed = len(spFlat(gPl.v));
}

static bool spGrounded() { return gPl.p.y <= spGround(gPl.p) + .02f; }

static void spLearn(int sport) { spS.learned |= 1u << sport; }

static void spDust(float amount) {
  bool wet = gWorld.wet > .4f;
  v3 f = yawFwd(gPl.yaw), r = yawRight(gPl.yaw);
  float side = sinf(spS.t * 41) > 0 ? .2f : -.2f;
  fxEmit(wet ? FX_SPRAY : FX_DUST, gPl.p - f * .5f + r * side + v3{0, .05f, 0}, gPl.v * .25f + v3{0, .5f, 0}, amount);
}

static void spRoll(float forward, float side, float rolling, float drag, float grip, float dt) {
  v3 f = yawFwd(gPl.yaw), r = yawRight(gPl.yaw);
  float along = dot(gPl.v, f), across = dot(gPl.v, r);
  along += forward * dt;
  float resist = (rolling + drag * along * along) * dt;
  along = along > 0 ? std::max(0.f, along - resist) : std::min(0.f, along + resist * 4);
  across = (across + side * dt) * expf(-grip * dt);
  gPl.v = f * along + r * across + v3{0, gPl.v.y, 0};
}

struct SpWindForce { float drive, side; };

static SpWindForce spSail(v3 wind, float yaw, float area, float mass) {
  v3 apparent = spFlat(wind - gPl.v), f = yawFwd(yaw), r = yawRight(yaw);
  float speed = std::min(len(apparent), 22.f);
  if (speed < .1f) return {0, 0};
  v3 from = apparent / -len(apparent);
  float bow = acosf(clampf(dot(from, f), -1, 1)), q = .6f * area * speed * speed / mass;
  float drive = smoothstep(.38f, 1.25f, bow) * lerp(1.25f, .85f, smoothstep(1.7f, PI, bow));
  float push = -copysignf(1, dot(from, r)) * 1.1f * sinf(bow) * smoothstep(.2f, .8f, bow);
  return {q * drive, q * push};
}

static v3 spKiteDir(v3 wind) {
  v3 down = norm(spFlat(wind)), right = cross(down, v3{0, 1, 0});
  float depth = clampf(.34f + .38f * fabsf(spS.clockV), .3f, .95f);
  v3 edge = v3{0, cosf(spS.clock), 0} + right * sinf(spS.clock);
  return norm(edge * cosf(depth) + down * sinf(depth));
}

static void spKitesurf(float dt) {
  SpState& s = spS;
  const float mass = 82;
  v3 wind = windAt(gPl.p + v3{0, 14, 0}), apparent = spFlat(wind - gPl.v), down = norm(spFlat(wind)), right = cross(down, v3{0, 1, 0});
  bool ground = spGrounded();
  float side = s.clock < 0 ? -1.f : 1.f;
  float wanted = !ground ? 0 : fabsf(gIn.move.x) > .1f ? copysignf(lerp(.55f, 1.12f, fabsf(gIn.move.x)), gIn.move.x) : side * .68f;
  spSpring(s.clock, s.clockV, wanted, ground ? 5.5f : 9, 3.4f, dt);
  s.kite = spKiteDir(wind);
  float air = std::min(len(apparent), 14.f) * (1 + .42f * std::min(fabsf(s.clockV), 1.6f));
  s.power = std::min(.6f * 8.5f * .82f * air * air / mass * (1 + .5f * std::max(0.f, gIn.move.y)), 11.f);
  v3 pull = s.kite * s.power;
  float push = std::max(0.f, gIn.move.y), edging = .16f - .34f * push + .55f * std::max(0.f, -gIn.move.y);
  v3 course = norm(right * side - down * edging);
  if (ground) {
    float turn = wrapPi(yawOf(course) - gPl.yaw);
    s.steer += (clampf(turn * 2.4f, -1.9f, 1.9f) - s.steer) * spEase(dt, 6);
    gPl.yaw = wrapPi(gPl.yaw + s.steer * dt);
    spRoll(dot(pull, yawFwd(gPl.yaw)), dot(pull, yawRight(gPl.yaw)), .35f, .012f, 7.5f, dt);
    gPl.v.y = 0;
    if (gIn.actUp || (gIn.actDown && !gIn.act)) {
      gPl.v.y = 3.4f + std::min(gPl.speed, 14.f) * .34f;
      auPlay(SN_OLLIE, .6f);
      spLearn(SP_KITESURF);
    }
    float slip = fabsf(dot(gPl.v, yawRight(gPl.yaw)));
    if (gPl.speed > 3) spDust(dt * (gPl.speed * .5f + slip * 6));
  } else {
    float lift = std::min(pull.y * (gIn.act ? 1.15f : .85f), SP_G * .72f);
    gPl.v += (spFlat(pull) * .18f + v3{0, lift - SP_G, 0}) * dt;
    gPl.yaw = wrapPi(gPl.yaw + gIn.move.x * 2.2f * dt);
  }
  float fall = -gPl.v.y;
  spMove(dt);
  if (!ground && spGrounded()) {
    auPlay(SN_LAND, clampf(fall * .12f, .2f, 1));
    spDust(1);
    s.leanV -= fall * .12f;
    snprintf(gTrick, 64, "%s", fall > 4.2f ? "Big air" : "Kite jump");
    gTrickT = 1.4f;
    gScore += (int)(fall * 40);
  }
  spSpring(s.lean, s.leanV, clampf(s.power * .075f, .1f, .62f), 40, 9, dt);
}

static void spKiteFly(float dt) {
  SpState& s = spS;
  v3 hands = gPl.p + v3{0, 1.25f, 0}, wind = windAt(hands + s.kite * SP_STRING), down = norm(wind);
  float window = std::max(0.f, dot(s.kite, down)), speed = std::min(len(wind) * 2.5f * window, 24.f);
  s.steer += (gIn.move.x - s.steer) * spEase(dt, 9);
  s.still = fabsf(gIn.move.x) > .1f ? 0 : s.still + dt;
  v3 up = norm(v3{0, 1, 0} - s.kite * s.kite.y), across = cross(s.heading, s.kite);
  float home = atan2f(dot(up, across), dot(up, s.heading)) * smoothstep(.5f, 1.6f, s.still) * 1.6f;
  bool lying = s.kite.y < .035f && s.heading.y < .2f;
  if (lying) {
    speed = 0;
    if (gIn.move.y < -.2f || gIn.actDown) { s.heading = up; s.kite = norm(s.kite + v3{0, .05f, 0}); }
  } else {
    float turn = (s.steer * (.5f + speed * .26f) + home) * dt;
    s.heading = s.heading * cosf(turn) + across * sinf(turn);
    float sink = (1 - smoothstep(.04f, .3f, window)) * 3.2f;
    s.kite += (s.heading * speed + up * -sink) * (dt / SP_STRING);
  }
  s.kite = norm(s.kite);
  if (s.kite.y < .02f) {
    if (speed > 6) { auPlay(SN_BAIL, .3f); fxEmit(FX_DUST, hands + s.kite * SP_STRING, {0, 1, 0}, 1); }
    s.kite = norm(v3{s.kite.x, .02f, s.kite.z});
  }
  s.heading = norm(s.heading - s.kite * dot(s.heading, s.kite));
  s.power = speed * .04f + window * .4f;
  s.dist += fabsf(s.steer) * dt;
  if (s.dist > 5) spLearn(SP_KITE);
  gPl.yaw = wrapPi(gPl.yaw + wrapPi(yawOf(spFlat(s.kite)) - gPl.yaw) * spEase(dt, 2.5f));
  gPl.v = lerp(gPl.v, down * (gIn.move.y * 1.3f), spEase(dt, 6));
  s.phase += gPl.speed * dt * 4.2f;
  spMove(dt);
  spSpring(s.lean, s.leanV, .05f + s.power * .22f, 30, 9, dt);
  s.tailT += dt;
  if (s.tailT > 1 / 40.f) {
    s.tailT = 0;
    for (int i = 23; i > 0; i--) s.tail[i] = s.tail[i - 1] + (wind * .35f - v3{0, .7f, 0}) * (1 / 40.f);
    s.tail[0] = hands + s.kite * SP_STRING - s.heading * .5f;
  }
}

static float spThermal(v3 p) {
  static constexpr v2 cores[] = {{-420, 40}, {60, 2}, {560, -32}, {900, -58}, {-380, 456}, {120, 437}, {640, 416}, {980, 402}};
  v3 drift = norm(windAt({0, 40, 0})) * (p.y * .45f);
  float lift = 0;
  for (v2 c : cores) {
    float d = len(v2{p.x - drift.x, p.z - drift.z} - c);
    lift = std::max(lift, 3.4f * expf(-d * d / (62 * 62)) * (.8f + .2f * sinf(gTime * .13f + c.x)));
  }
  return lift * smoothstep(12, 50, p.y) * (1 - smoothstep(230, 300, p.y)) * (1 - .8f * gWorld.night);
}

static void spParaglide(float dt) {
  SpState& s = spS;
  float g = spGround(gPl.p), height = gPl.p.y - g, brake = std::max(0.f, -gIn.move.y), push = std::max(0.f, gIn.move.y);
  s.steer += (gIn.move.x - s.steer) * spEase(dt, 4);
  if (height < .03f) {
    s.bank *= expf(-dt * 5);
    s.bankV = 0;
    float along = std::max(0.f, dot(gPl.v, yawFwd(gPl.yaw)));
    along += (push * 7.2f - along) * spEase(dt, push > 0 ? 1.1f : 2.2f);
    s.inflate = clampf(s.inflate + dt * (along > 1.2f ? .75f : -.45f), 0, 1);
    s.tow |= along < .5f;
    gPl.yaw = wrapPi(gPl.yaw + s.steer * .9f * dt);
    gPl.v = yawFwd(gPl.yaw) * along;
    s.phase += along * dt * 2.5f;
    if (s.inflate >= 1 && along > 4.6f) { gPl.v.y = 2.6f; gPl.p.y += .05f; auPlay(SN_OLLIE, .4f); }
    s.camUp = 0;
  } else {
    spSpring(s.bank, s.bankV, s.steer * .66f, 7, 3.2f, dt);
    v3 drift = spFlat(windAt(gPl.p));
    drift = norm(drift) * (std::min(len(drift) * .4f, 3.6f) * smoothstep(0, 6, height));
    float flare = brake * (1 - smoothstep(4, 9, height)), airspeed = std::max(4.f, dot(gPl.v - drift, yawFwd(gPl.yaw)));
    airspeed += (10.2f + 3 * push - 3.4f * brake - 2.6f * flare - airspeed) * spEase(dt, 1.2f);
    gPl.yaw = wrapPi(gPl.yaw + SP_G * tanf(s.bank) / airspeed * dt);
    float sink = (1.15f + .9f * push * push - .15f * brake) / powf(cosf(s.bank), 1.5f);
    if (gIn.actDown || height > 195) s.tow = false;
    float climb = s.landing ? -.8f - 9 * smoothstep(1, 40, height) : s.tow ? 6.5f : spThermal(gPl.p) - sink * (1 - .8f * flare);
    float vy = gPl.v.y + (climb - gPl.v.y) * spEase(dt, s.tow ? 1.4f : 1.9f);
    gPl.v = yawFwd(gPl.yaw) * airspeed + drift;
    gPl.v.y = vy;
    if (!s.tow) spLearn(SP_PARAGLIDE);
  }
  float fall = -gPl.v.y;
  spMove(dt);
  if (height >= .03f && gPl.p.y - spGround(gPl.p) < .03f) {
    snprintf(gTrick, 64, "%s", fall < .9f ? "Perfect flare" : "Landed");
    gTrickT = 1.8f;
    gScore += fall < .9f ? 500 : 150;
    auPlay(SN_LAND, .5f);
    spDust(1);
    gPl.v.y = 0;
    if (s.landing) spExit();
  }
}

static void spWindskate(float dt) {
  SpState& s = spS;
  bool ground = spGrounded(), slide = gIn.act && gPl.speed > 3.5f;
  s.sheet += ((gIn.move.y < -.15f ? 0 : .72f + .28f * std::max(0.f, gIn.move.y)) - s.sheet) * spEase(dt, 5);
  s.steer += (gIn.move.x - s.steer) * spEase(dt, 6);
  float rate = s.steer * lerp(2.3f, 1.15f, saturate(gPl.speed / 11)) * (slide ? 1.9f : 1);
  gPl.yaw = wrapPi(gPl.yaw + rate * dt);
  SpWindForce w = spSail(windAt(gPl.p + v3{0, 2, 0}), gPl.yaw, 6.8f, 84);
  float kick = gPl.speed < 2.6f && gIn.move.y > .1f ? 1.7f : 0, brake = std::max(0.f, -gIn.move.y) * 3.2f;
  spRoll(w.drive * s.sheet + kick, w.side * s.sheet * .5f, .22f + brake + (slide ? 1.6f : 0), .0085f, slide ? 1.5f : 9, dt);
  gPl.v.y = 0;
  spMove(dt);
  float slip = fabsf(dot(gPl.v, yawRight(gPl.yaw)));
  for (int e = 0; e < 2; e++) fxSkid(62 + e, gPl.p + yawFwd(gPl.yaw) * (e ? .4f : -.4f), .05f, ground && slip > 1.2f ? saturate(slip * .3f) : 0);
  if (slide && slip > 1.5f) { fxEmit(FX_SMOKE, gPl.p, gPl.v * .3f, dt * slip * 2); spLearn(SP_WINDSKATE); }
  s.power = w.drive * s.sheet;
  spSpring(s.lean, s.leanV, clampf(atanf(gPl.speed * rate / SP_G) - w.side * s.sheet * .06f, -.55f, .55f), 38, 9, dt);
}

static void spLandsail(float dt) {
  SpState& s = spS;
  s.sheet += ((gIn.move.y < -.15f ? .05f : .66f + .34f * std::max(0.f, gIn.move.y)) - s.sheet) * spEase(dt, 3.5f);
  s.steer += (gIn.move.x - s.steer) * spEase(dt, 5);
  float grip = saturate(1 - fabsf(s.lean) * .4f), rate = s.steer * std::min(gPl.speed * .42f, 11.f / std::max(gPl.speed, 4.f)) * grip;
  gPl.yaw = wrapPi(gPl.yaw + rate * dt);
  SpWindForce w = spSail(windAt(gPl.p + v3{0, 3.5f, 0}), gPl.yaw, 6.4f, 165);
  float brake = std::max(0.f, -gIn.move.y) * 5, nudge = gPl.speed < 2 && gIn.move.y > .1f ? 1.4f : 0;
  spRoll(w.drive * s.sheet * 2.3f + nudge, 0, .14f + brake, .0034f, 12, dt);
  gPl.v.y = 0;
  float tip = w.side * s.sheet * 3.4f + gPl.speed * -rate * .32f, hold = SP_G * .30f;
  float torque = fabsf(tip) > hold ? tip - copysignf(hold, tip) : 0;
  spSpring(s.lean, s.leanV, clampf(torque * .22f, -.62f, .62f), 9, 2.6f, dt);
  s.power = w.side;
  spMove(dt);
  if (gPl.speed > 9) spDust(dt * gPl.speed * .16f);
  if (gPl.speed > 13) spLearn(SP_LANDSAIL);
}

static void spRoller(float dt) {
  SpState& s = spS;
  s.steer += (gIn.move.x - s.steer) * spEase(dt, 6);
  float push = std::max(0.f, gIn.move.y), brake = std::max(0.f, -gIn.move.y), rate = s.steer * lerp(2.6f, 1.2f, saturate(gPl.speed / 10));
  float cadence = push > 0 ? lerp(4.2f, 5.4f, push) : 0;
  s.phase += cadence * dt;
  s.power += (push - s.power) * spEase(dt, 4);
  gPl.yaw = wrapPi(gPl.yaw + rate * dt);
  float tail = dot(windAt(gPl.p), yawFwd(gPl.yaw)) * .02f;
  spRoll(push * 3.4f * powf(fabsf(sinf(s.phase)), 1.4f) + tail, 0, .10f + brake * 3.6f, .021f, 9, dt);
  gPl.v.y = spGrounded() ? (gIn.actUp ? 3.6f : 0) : gPl.v.y - SP_G * dt;
  spMove(dt);
  if (gPl.speed > 7) spLearn(SP_ROLLER);
  spSpring(s.lean, s.leanV, clampf(atanf(gPl.speed * rate / SP_G) * .75f, -.36f, .36f) + .08f * s.power * sinf(s.phase), 60, 13, dt);
}

static v3 spLoopPoint(float s, v3& dir) {
  for (int i = 0;; i = (i + 1) % spLoopN) {
    v2 a = spLoop[i], b = spLoop[(i + 1) % spLoopN];
    float l = len(b - a);
    if (s <= l) { v2 q = lerp(a, b, s / l), d = (b - a) / l; dir = {d.x, 0, d.y}; return {q.x, 0, q.y}; }
    s -= l;
  }
}

static float spLoopLength() {
  static const float length = [] { float l = 0; for (int i = 0; i < spLoopN; i++) l += len(spLoop[(i + 1) % spLoopN] - spLoop[i]); return l; }();
  return length;
}

static void spStride(v3 want, float top, float dt) {
  float target = len(want) > .12f ? std::min(1.f, len(want)) * top : 0;
  if (target > .1f) gPl.yaw = wrapPi(gPl.yaw + clampf(wrapPi(yawOf(want) - gPl.yaw) * 7, -7, 7) * dt);
  gPl.v = lerp(gPl.v, yawFwd(gPl.yaw) * target, spEase(dt, target > gPl.speed ? 2.6f : 5));
  spMove(dt);
  spS.phase += gPl.speed * dt * 2.35f;
}

static void spRun(float dt) {
  SpState& s = spS;
  v3 dir, way = spFlat(spLoopPoint(fmodf(s.dist + 9, spLoopLength()), dir) - gPl.p), to = norm(way);
  float before = s.dist;
  s.dist += (len(way) < 8.5f ? 9 : .8f * std::max(0.f, gIn.move.y)) * dt;
  v3 want = to * std::max(0.f, gIn.move.y) + yawRight(yawOf(to)) * (gIn.move.x * .6f);
  spStride(want, 5.2f + .8f * (gIn.act ? 1.f : 0.f), dt);
  int km = (int)(s.dist / 1000);
  if (km > (int)(before / 1000)) {
    static const char* cheer[] = {"steady", "nice rhythm", "over halfway", "strong", "almost home", "still going"};
    int sec = (int)(s.t - s.split);
    snprintf(gTrick, 64, "%d km  %d:%02d  %s", km, sec / 60, sec % 60, cheer[std::min(km, 6) - 1]);
    gTrickT = 4;
    s.split = s.t;
    gScore += 300;
    auPlay(SN_CHIME, .4f);
  }
  if (before < spLoopLength() && s.dist >= spLoopLength()) {
    snprintf(gTrick, 64, "Full loop in %d:%02d", (int)s.t / 60, (int)s.t % 60);
    gTrickT = 6;
    gScore += 1500;
    auPlay(SN_BELL, .6f);
  }
  if (s.dist > 60) spLearn(SP_RUN);
}

static void spThrow(v3 from, v3 dir, float speed, float loft, float curve, int thrower) {
  SpState& s = spS;
  s.disc = from;
  s.discV = dir * speed + v3{0, loft, 0};
  s.clock = curve;
  s.holder = -1;
  s.thrower = thrower;
  s.wait = 0;
  auPlay(SN_PUSH, .4f);
}

static void spDiscFly(float dt) {
  SpState& s = spS;
  float g = spGround(s.disc) + .03f;
  if (s.disc.y <= g) { s.disc.y = g; s.discV *= expf(-dt * 6); return; }
  v3 air = s.discV - windAt(s.disc) * .55f;
  float v = len(air);
  v3 side = norm(cross(spFlat(air) + v3{1e-3f, 0, 0}, v3{0, 1, 0}));
  float lift = std::min(v * v * .072f, 9.3f);
  s.discV += (v3{0, lift - SP_G, 0} + side * (s.clock * v * .42f) - air * (v * .011f)) * dt;
  s.disc += s.discV * dt;
}

static void spFrisbee(float dt) {
  SpState& s = spS;
  v3 view = yawFwd(s.camYaw + s.orbit.x), toMate = spFlat(s.mate - gPl.p), hand = gPl.p + yawFwd(gPl.yaw) * .35f + v3{0, 1.15f, 0};
  spStride(view * gIn.move.y + yawRight(yawOf(view)) * gIn.move.x, s.holder == 0 && gIn.act ? 1.5f : 6.2f, dt);
  auto reach = [&](v3 who) { return s.wait > .45f && len(spFlat(s.disc - who)) < 1.35f && s.disc.y - who.y < 2.35f; };
  s.wait += dt;
  if (s.holder == 0) {
    s.disc = hand;
    s.charge = gIn.act ? std::min(1.f, s.charge + dt * 1.2f) : s.charge;
    if (gPl.speed < .4f) gPl.yaw = wrapPi(gPl.yaw + wrapPi(yawOf(toMate) - gPl.yaw) * spEase(dt, 4));
    if (gIn.actUp) {
      float power = std::max(.45f, s.charge);
      spThrow(hand, norm(norm(toMate) * .8f + view * .35f), 10 + 8 * power, 1.9f, gIn.move.x, 0);
      s.charge = 0;
      spLearn(SP_FRISBEE);
    }
  } else if (s.holder == 1) {
    s.disc = s.mate + yawFwd(s.mateYaw) * .35f + v3{0, 1.15f, 0};
    if (s.wait > 1.5f) {
      Rng r{hash2(s.catches * 31 + 7, (int)(s.t * 10))};
      v3 aim = gPl.p + v3{r.r(-5, 5), 0, r.r(-5, 5)} - s.mate;
      spThrow(s.disc, norm(spFlat(aim)), clampf(len(aim) * .52f, 9, 17), 2.1f, r.r(-.5f, .5f), 1);
    }
  } else {
    spDiscFly(dt);
    if (reach(gPl.p) && (s.thrower == 1 || s.wait > 2)) {
      s.holder = 0;
      s.catches += s.thrower == 1;
      if (s.thrower == 1 && s.disc.y > .3f) { snprintf(gTrick, 64, s.catches > 1 ? "%d catches" : "Caught!", s.catches); gTrickT = 1.4f; gScore += 50 * s.catches; }
      auPlay(SN_LAND, .3f);
    } else if (reach(s.mate) && (s.thrower == 0 || s.wait > 2)) {
      s.holder = 1;
      s.wait = 0;
    }
  }
  bool chase = s.holder == -1 && (s.thrower == 0 || (s.disc.y < .1f && len(s.disc - s.mate) < len(s.disc - gPl.p)));
  v3 goal = chase ? s.disc + s.discV * .55f : s.mate;
  float apart = len(toMate);
  if (!chase && (apart > 34 || apart < 18)) goal = gPl.p + norm(toMate) * 26;
  v3 way = spFlat(goal - s.mate);
  float target = len(way) > .5f ? std::min(6.f, len(way) * 2.4f) : 0;
  s.mateSpeed += (target - s.mateSpeed) * spEase(dt, 5);
  if (target > 0) s.mate += norm(way) * (s.mateSpeed * dt);
  v3 gap = spFlat(s.mate - gPl.p);
  if (len(gap) < 10) s.mate = gPl.p + (len(gap) > .1f ? norm(gap) : view) * 10;
  s.mate.y = spGround(s.mate);
  s.mateYaw = wrapPi(s.mateYaw + wrapPi(yawOf(target > .6f ? way : -toMate) - s.mateYaw) * spEase(dt, 7));
  s.matePhase += s.mateSpeed * dt * 2.35f;
}

struct SpView { v3 focus, at; float yaw, dist, height, fov; };

static float spAimUp(float dist, float height, float yaw, float reach) {
  float ahead = dist + dot(spS.kite, yawFwd(yaw)) * reach, elevation = atan2f(spS.kite.y * reach - height, std::max(2.f, ahead));
  return height + tanf(clampf(elevation * .5f - .03f, -.1f, .31f)) * (dist + 2);
}

static SpView spFraming() {
  const SpState& s = spS;
  v3 p = gPl.p, f = yawFwd(gPl.yaw);
  float v = gPl.speed, down = yawOf(spFlat(s.kite)), course = wrapPi(gPl.yaw + wrapPi(down - gPl.yaw) * .45f), back = 7.4f + v * .10f + std::min(p.y, 8.f) * .3f;
  v3 aside = spFlat(s.kite) * 1.6f;
  switch (s.sport) {
    case SP_KITESURF: return {p + v3{0, 1.2f, 0}, aside + v3{0, spAimUp(back, .2f, course, SP_LINE + 3), 0}, course, back, .2f, 1.2f + v * .006f};
    case SP_KITE: return {p + v3{0, 1.4f, 0}, {0, spAimUp(4.8f, .1f, down, SP_STRING), 0}, down, 4.8f, .1f, 1.12f};
    case SP_PARAGLIDE: return {p + v3{0, 2.2f + 1.6f * s.inflate, 0}, f * 3 + v3{0, -.4f - .012f * p.y, 0}, gPl.yaw, lerp(8, 13.5f, saturate(p.y / 30)), 1.6f, 1.12f};
    case SP_WINDSKATE: return {p + v3{0, 1.35f, 0}, f * 2 + v3{0, .25f, 0}, gPl.yaw, 4.3f + v * .10f, .45f, 1.02f + v * .018f};
    case SP_LANDSAIL: return {p + v3{0, 1.35f, 0}, f * 3 + v3{0, .55f, 0}, gPl.yaw, 6.2f + v * .07f, .35f, 1.0f + v * .016f};
    case SP_ROLLER: return {p + v3{0, 1.3f, 0}, f * 2, gPl.yaw, 3.4f + v * .09f, .5f, 1.0f + v * .02f};
    case SP_RUN: return {p + v3{0, 1.45f, 0}, f * 2, gPl.yaw, 3.6f, .45f, 1.02f};
    default: return {p + v3{0, 1.45f, 0}, spFlat(s.mate - p) * .2f, yawOf(s.mate - p), 4.4f, .7f, 1.05f};
  }
}

static void spCamera(float dt) {
  SpState& s = spS;
  SpView v = spFraming();
  bool look = fabsf(gIn.look.x) + fabsf(gIn.look.y) > 1e-5f;
  s.orbitT = look ? 0 : s.orbitT + dt;
  s.orbit += v2{gIn.look.x, -gIn.look.y};
  s.orbit = {wrapPi(s.orbit.x), clampf(s.orbit.y, -.35f, 1.1f)};
  s.orbit *= expf(-dt * 2.2f * smoothstep(1.2f, 2.2f, s.orbitT));
  s.camYaw = wrapPi(s.camYaw + wrapPi(v.yaw - s.camYaw) * spEase(dt, 2.6f));
  s.camDist += (v.dist - s.camDist) * spEase(dt, 2);
  s.fov += (v.fov - s.fov) * spEase(dt, 2.4f);
  s.focus.x = v.focus.x;
  s.focus.z = v.focus.z;
  s.focus.y += (v.focus.y - s.focus.y) * spEase(dt, 14);
  float yaw = s.camYaw + s.orbit.x, pitch = s.orbit.y;
  v3 eye = s.focus - yawFwd(yaw) * (s.camDist * cosf(pitch)) + v3{0, v.height + s.camDist * sinf(pitch), 0};
  v3 dir = eye - s.focus;
  Hit h = mapRay(s.focus, norm(dir), len(dir) + .3f);
  if (h.on) eye = s.focus + norm(dir) * std::max(.6f, h.t - .3f);
  eye.y = std::max(eye.y, mapGround(eye.x, eye.z, eye.y + .5f) + .3f);
  float shake = saturate((gPl.speed - 8) / 14) * (spGrounded() ? .012f : 0);
  gCam = {eye, s.focus + yawFwd(yaw) * 2 + v.at * (1 - .7f * saturate(len(s.orbit))) + v3{sinf(gTime * 47), sinf(gTime * 61), 0} * shake, s.fov};
}

void spInit() { spS.sport = SP_NONE; }

int spNear(v3 p, v3& at) {
  if (gMapId != MAP_TEMPELHOF) return SP_NONE;
  for (int i = 1; i < SP_COUNT; i++) {
    v2 q = spSpots[i].p;
    if (len(v2{p.x, p.z} - q) < 4.5f) { at = {q.x, 1.3f, q.y}; return i; }
  }
  return SP_NONE;
}

void spEnter(int sport) {
  SpState next;
  next.learned = spS.learned;
  next.shape = sport == SP_KITE ? (spS.shape + 1) % 3 : spS.shape;
  next.sport = sport;
  spS = next;
  SpState& s = spS;
  gPl.p = {spSpots[sport].p.x, 0, spSpots[sport].p.y};
  v3 wind = windAt(gPl.p), down = norm(spFlat(wind)), across = cross(down, v3{0, 1, 0});
  v3 centre = norm(v3{200, 0, 200} - gPl.p);
  if (dot(across, centre) < 0) across = -across;
  const v3 runway{.9974f, 0, -.0716f};
  bool rolling = sport == SP_WINDSKATE || sport == SP_LANDSAIL || sport == SP_ROLLER;
  float yaw = rolling ? yawOf(dot(runway, down) < 0 ? -runway : runway) : sport == SP_PARAGLIDE ? yawOf(-down) : sport == SP_KITE ? yawOf(down) : yawOf(across);
  gPl.v = {0, 0, 0};
  gPl.speed = 0;
  gPl.mode = MD_FOOT;
  gPl.veh = -1;
  if (sport == SP_RUN) {
    v3 dir;
    gPl.p = spLoopPoint(0, dir);
    yaw = yawOf(dir);
  } else gPl.p -= yawFwd(spSpots[sport].yaw) * 17;
  gPl.p.y = spGround(gPl.p);
  gPl.yaw = s.camYaw = yaw;
  s.clock = sport == SP_KITESURF ? (dot(across, cross(down, v3{0, 1, 0})) > 0 ? .6f : -.6f) : 0;
  s.kite = norm(down + v3{0, .45f, 0});
  s.heading = norm(v3{0, 1, 0} - s.kite * s.kite.y);
  for (v3& q : s.tail) q = gPl.p + s.kite * SP_STRING;
  s.tow = true;
  s.mate = gPl.p + yawFwd(yaw) * 24;
  s.mateYaw = yaw + PI;
  s.focus = gPl.p + v3{0, 1.3f, 0};
  auPlay(SN_CHIME, .4f);
}

void spExit() {
  if (gPl.p.y > spGround(gPl.p) + 1) {
    spS.tow = false;
    spS.landing = spS.sport == SP_PARAGLIDE;
    return;
  }
  spS.sport = SP_NONE;
  playerInit(gPl.p, gPl.yaw);
}

void spStep(float dt) {
  if (!spS.sport) return;
  if (gMapId != MAP_TEMPELHOF) { spS.sport = SP_NONE; return; }
  static constexpr void (*steps[SP_COUNT])(float) = {nullptr, spKitesurf, spKiteFly, spParaglide, spWindskate, spLandsail, spRoller, spRun, spFrisbee};
  spS.t += dt;
  bool rolling = spS.sport == SP_KITESURF || (spS.sport >= SP_WINDSKATE && spS.sport <= SP_ROLLER);
  gFeel = Feel{};
  gFeel.kind = -1;
  gFeel.ground = rolling && spGrounded();
  gFeel.speed = rolling ? gPl.speed : 0;
  gFeel.rpm = saturate(gFeel.speed / 12);
  gTrickT = std::max(0.f, gTrickT - dt);
  steps[spS.sport](dt);
  spCamera(dt);
}

static void spOnFoot(const m4& root) { playerPose(root, gPl.speed > .15f ? PERSON_WALK : PERSON_IDLE, spS.phase, gPl.speed); }

static void spDrawKitesurf(const SpModels& g, SpCords& cords) {
  const SpState& s = spS;
  v3 f = yawFwd(gPl.yaw), pull = norm(spFlat(s.kite));
  float side = dot(pull, yawRight(gPl.yaw)) < 0 ? -1.f : 1.f, effort = saturate(s.lean / .62f), back = .22f + .42f * effort;
  v3 deck = norm(v3{0, 1, 0} - pull * (spGrounded() ? .08f : .32f));
  spPut(g.mountain, spFrame(gPl.p, deck, f));
  m4 root = spFrame(gPl.p + deck * .055f, deck, f) * scaleM({side, 1, 1});
  playerPose(root, PERSON_KITE_LANDBOARD, 0, effort);
  m4 torso = root * translate({-.10f - .34f * effort, .80f - .10f * effort, 0}) * rotZ(-back) * rotY(.80f) * rotX(.05f);
  v3 bar = mulP(torso, {.04f, .42f, -.46f}), harness = mulP(torso, {0, .12f, -.14f}), grip = norm(mulD(torso, {1, 0, 0})) * .26f;
  v3 right = cross(norm(spFlat(windAt(gPl.p))), v3{0, 1, 0}), edge = v3{0, cosf(s.clock), 0} + right * sinf(s.clock), along = v3{0, -sinf(s.clock), 0} + right * cosf(s.clock);
  m4 kite = spFrame(bar + s.kite * (SP_LINE + 2.6f), s.kite, norm(edge + along * (s.clockV * .7f)));
  spPut(g.kite, kite);
  if (dot(grip, along) < 0) grip = -grip;
  cords.add(bar - grip, bar + grip, .015f, rgb(30, 30, 34));
  cords.add(harness, bar, .005f, rgb(40, 40, 44));
  for (float end : {-1.f, 1.f}) {
    cords.add(bar + grip * end, mulP(kite, {end * .42f, -2.6f, 0}), .0018f, rgb(232, 226, 210));
    cords.add(bar, mulP(kite, {end * .10f, -2.6f, -.1f}), .0018f, rgb(214, 90, 60));
  }
}

static void spDrawKite(const SpModels& g, SpCords& cords) {
  const SpState& s = spS;
  m4 root = trs(gPl.p, gPl.yaw, 0, 0, {1, 1, 1});
  v3 tip = gPl.p + v3{0, 1.25f, 0} + s.kite * SP_STRING;
  playerPose(root, PERSON_KITE_FLYING, s.steer * 1.4f, s.power);
  m4 kite = spFrame(tip, s.kite, s.heading) * scaleM({1.3f, 1.3f, 1.3f});
  spPut(g.shapes[s.shape], kite);
  float sag = .9f * (1 - saturate(s.power * 1.6f)), drop = s.shape == 1 ? 1.05f : .42f;
  for (float side : {-1.f, 1.f}) cords.sagging(mulP(root, {side * .20f, 1.42f - side * .08f * s.steer, -.40f}), mulP(kite, {side * .30f, -drop, -.05f}), .0015f, sag, rgb(236, 230, 214));
  const uint32_t cols[] = {rgb(226, 74, 48), rgb(246, 196, 70), rgb(40, 124, 150)};
  for (int r = 0; r < 3; r++) {
    v3 last = mulP(kite, {(r - 1) * .32f, 0, .4f});
    for (int i = 1; i < 24; i++) {
      float w = .035f * i;
      v3 q = s.tail[i] + v3{sinf(i * .7f - gTime * 9 + r * 2) * w * .35f, sinf(i * .55f - gTime * 7 + r) * w * .3f, cosf(i * .6f - gTime * 8 + r) * w * .3f} + mulD(kite, {(r - 1) * .3f, 0, 0});
      cords.add(last, q, .026f * (1 - i / 30.f), cols[r]);
      last = q;
    }
  }
}

static void spDrawParaglide(const SpModels& g) {
  const SpState& s = spS;
  float height = gPl.p.y - spGround(gPl.p), up = smoothstep(0, 1, s.inflate);
  v3 f = yawFwd(gPl.yaw), r = yawRight(gPl.yaw), top = norm(v3{0, cosf(s.bank), 0} + r * sinf(s.bank) + f * clampf((10 - gPl.speed) * -.01f, -.1f, .1f));
  m4 body = spFrame(gPl.p, top, f);
  bool flying = height > .6f;
  if (flying) playerPose(body, PERSON_PARAGLIDE_SEAT, asinf(clampf(s.steer, -1, 1)), std::max(fabsf(s.steer), -gIn.move.y));
  else spOnFoot(body);
  v3 mast = norm(top * sinf(up * PI * .5f) - f * cosf(up * PI * .5f)), riser = gPl.p + top * 1.35f;
  m4 wing = spFrame(riser + mast * 7, mast, norm(f * sinf(up * PI * .5f + .08f) + top * cosf(up * PI * .5f)));
  float open = lerp(.35f, 1, up);
  spPut(g.para, wing * translate({0, up < .3f ? .15f : 0, 0}) * scaleM({open, lerp(.12f, 1, smoothstep(0, .25f, up)), 1}));
}

static void spDrawWindskate(const SpModels& g) {
  const SpState& s = spS;
  v3 f = yawFwd(gPl.yaw), r = yawRight(gPl.yaw), wind = norm(spFlat(windAt(gPl.p) - gPl.v));
  float lee = dot(wind, r) < 0 ? -1.f : 1.f, effort = saturate(s.power * .5f), back = .10f + .22f * effort;
  v3 deck = norm(v3{0, 1, 0} + r * (s.lean * .35f));
  spPut(g.longboard, spFrame(gPl.p, deck, f));
  m4 root = spFrame(gPl.p + deck * .02f, norm(v3{0, 1, 0} + r * (s.lean * .7f)), f) * scaleM({lee, 1, 1});
  playerPose(root, PERSON_WINDSKATE, 0, effort);
  v3 boom = mulP(root * translate({-.08f - .12f * effort, .86f, 0}) * rotZ(-back) * rotY(.85f), {.06f, .56f, -.42f});
  v3 nose = norm(f * (.55f + .3f * s.sheet) - wind * .65f), out = norm(v3{0, lerp(1, .74f, s.sheet), 0} + r * (lee * .62f * s.sheet));
  spPut(g.wing, spFrame(boom + out * .17f, out, nose));
}

static void spDrawLandsail(const SpModels& g, SpCords& cords) {
  const SpState& s = spS;
  v3 f = yawFwd(gPl.yaw), r = yawRight(gPl.yaw), apparent = norm(spFlat(windAt(gPl.p) - gPl.v));
  float side = s.lean < 0 ? -1.f : 1.f, lee = dot(apparent, r) < 0 ? -1.f : 1.f;
  v3 pivot = gPl.p + r * (side * .99f);
  m4 hull = translate(pivot) * rotY(gPl.yaw) * rotZ(s.lean) * translate({-side * .99f, 0, 0});
  spPut(g.yacht, hull);
  playerPose(hull, PERSON_LAND_YACHT, s.sheet * 3, s.sheet);
  float sheet = lee * lerp(1.25f, .28f, s.sheet) + .05f * sinf(gTime * 17) * (1 - s.sheet);
  m4 sail = hull * translate({0, 0, -.42f}) * rotY(-sheet) * scaleM({lee, 1, 1});
  spPut(g.sail, sail);
  cords.add(mulP(sail, {0, .97f, 1.7f}), mulP(hull, {0, .62f, .1f}), .005f, rgb(226, 220, 204));
}

static void spDrawRoller(const SpModels& g) {
  const SpState& s = spS;
  v3 up = norm(v3{0, cosf(s.lean), 0} + yawRight(gPl.yaw) * sinf(s.lean));
  m4 root = spFrame(gPl.p + v3{0, .13f * fabsf(sinf(s.lean)), 0}, up, yawFwd(gPl.yaw));
  playerPose(root, PERSON_ROLLER_SKATE, s.phase, s.power);
  float drive = lerp(.35f, 1, s.power);
  for (float side : {-1.f, 1.f}) {
    float push = std::max(0.f, -side * sinf(s.phase)) * drive, lift = std::max(0.f, -side * cosf(s.phase)) * push;
    spPut(g.skate, root * translate({side * (.09f + .24f * push), .16f * lift, -.145f + .34f * push}) * rotY(side * (.10f + .45f * push)));
  }
}

static void spDrawFrisbee(const SpModels& g) {
  const SpState& s = spS;
  m4 root = trs(gPl.p, gPl.yaw, 0, 0, {1, 1, 1});
  bool winding = s.holder == 0 && s.charge > 0, following = s.holder < 0 && s.thrower == 0 && s.wait < .5f;
  if (winding || following) playerPose(root, PERSON_FRISBEE_THROW, 0, winding ? s.charge * .45f : .5f + s.wait);
  else spOnFoot(root);
  personDraw(trs(s.mate, s.mateYaw, 0, 0, {1, 1, 1}), 1234, s.matePhase, s.mateSpeed, s.mateSpeed > .15f ? PERSON_WALK : PERSON_IDLE);
  v3 side = norm(cross(spFlat(s.discV) + v3{1e-3f, 0, 0}, v3{0, 1, 0}));
  spPut(g.disc, spFrame(s.disc, norm(v3{0, 1, 0} + side * (s.holder < 0 && s.disc.y > .1f ? s.clock * .5f : 0)), v3{1, 0, 0}) * rotY(gTime * 30));
}

static void spDrawSetups(const SpModels& g, SpCords& cords) {
  for (int i = 1; i < SP_COUNT; i++) {
    v3 at{spSpots[i].p.x, 0, spSpots[i].p.y};
    if (len(at - gCam.eye) > 420) continue;
    at.y = mapGround(at.x, at.z, 1);
    m4 place = translate(at) * rotY(spSpots[i].yaw) * translate({0, 0, -2.4f});
    spPut(g.setups[i], place);
    if (i != SP_KITESURF && i != SP_PARAGLIDE) continue;
    v3 foot = mulP(place, {-6, 0, -1}), top = foot + v3{0, 5.2f, 0}, wind = windAt(top);
    cords.add(foot, top, .03f, rgb(226, 226, 224));
    spPut(g.sock, spFrame(top, {0, 1, 0}, wind));
  }
}

void spDraw() {
  if (gMapId != MAP_TEMPELHOF) return;
  const SpModels& g = spModels();
  static SpCords cords;
  cords.n = 0;
  spDrawSetups(g, cords);
  switch (spS.sport) {
    case SP_KITESURF: spDrawKitesurf(g, cords); break;
    case SP_KITE: spDrawKite(g, cords); break;
    case SP_PARAGLIDE: spDrawParaglide(g); break;
    case SP_WINDSKATE: spDrawWindskate(g); break;
    case SP_LANDSAIL: spDrawLandsail(g, cords); break;
    case SP_ROLLER: spDrawRoller(g); break;
    case SP_RUN: spOnFoot(trs(gPl.p, gPl.yaw, 0, 0, {1, 1, 1})); break;
    case SP_FRISBEE: spDrawFrisbee(g); break;
  }
  rdInst(g.tube, cords.at, cords.tint, cords.n);
}

void spUi() {
  if (!spS.sport) return;
  float s = uiS(), x = gW * .5f, y = 44 * s;
  v3 wind = windAt(gPl.p + v3{0, 2, 0}), view = norm(spFlat(gCam.at - gCam.eye));
  v2 arrow = norm(v2{dot(wind, v3{-view.z, 0, view.x}), -dot(wind, view)}), side{-arrow.y, arrow.x}, c{x, y};
  char text[64];
  uiGlow(x, y, 40 * s, uiDark, .22f);
  uiRing(x, y, 21 * s, 1.3f * s, uiA(uiCream, .5f));
  uiTri(c + arrow * (15 * s), c - arrow * (10 * s) + side * (7 * s), c - arrow * (5 * s), uiCream);
  uiTri(c + arrow * (15 * s), c - arrow * (5 * s), c - arrow * (10 * s) - side * (7 * s), uiA(uiCream, .8f));
  snprintf(text, 64, "%.0f", len(wind) * 3.6f);
  uiShText(x - 34 * s, y - 12 * s, 21 * s, uiCream, text, 2);
  uiShText(x - 34 * s, y + 10 * s, 10 * s, uiA(uiCream, .8f), "km/h wind", 2);
  float height = gPl.p.y - spGround(gPl.p);
  const char* unit = "km/h";
  if (spS.sport == SP_RUN) { snprintf(text, 64, "%.2f", spS.dist / 1000); unit = "km around the field"; }
  else if (spS.sport == SP_FRISBEE) { snprintf(text, 64, "%d", spS.catches); unit = "catches"; }
  else if (spS.sport == SP_KITE) { snprintf(text, 64, "%.0f", 1.25f + spS.kite.y * SP_STRING); unit = "m high"; }
  else snprintf(text, 64, "%.0f", gPl.speed * 3.6f);
  uiShText(x + 34 * s, y - 12 * s, 21 * s, uiCream, text, 0);
  if (height > 1.5f && spS.sport != SP_KITE) { snprintf(text, 64, "km/h   %.0f m up", height); unit = text; }
  uiShText(x + 34 * s, y + 10 * s, 10 * s, uiA(uiCream, .8f), unit, 0);
  if (!(spS.learned >> spS.sport & 1)) uiShText(x, gH - 20 * s, 13 * s, uiA(uiCream, saturate(spS.t * 2)), spInfo(spS.sport).how, 1);
  uiFlush();
}
