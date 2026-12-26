Player gPl{{0, 0, 0}, {0, 0, 0}, 0, MD_FOOT, -1, 0};
int gScore = 0;
char gTrick[64] = "";
float gTrickT = 0;
float vehCamRoll(int);
float vehCamShake(int);
float vehLookAhead(int);
float vehCrank(int);
const float pyK = 32;
static float pyHY = 0, pyHP = 0;

static float pyVn(float x, float y) {
  int a = (int)floorf(x), b = (int)floorf(y);
  float u = x - a, v = y - b;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  auto corner = [](int i, int j) { return (hash2(i, j) & 1023) / 1023.f; };
  return lerp(lerp(corner(a, b), corner(a + 1, b), u), lerp(corner(a, b + 1), corner(a + 1, b + 1), u), v);
}

static uint32_t pyMix(uint32_t a, uint32_t b, float t) {
  t = saturate(t);
  auto channel = [&](int s) { return (int)lerp((float)((a >> s) & 255), (float)((b >> s) & 255), t); };
  return rgb(channel(0), channel(8), channel(16));
}

static float pyBump(float x, float y, float cx, float cy, float sx, float sy) {
  float a = (x - cx) / sx, b = (y - cy) / sy;
  return expf(-a * a - b * b);
}

struct PyGrid {
  int w, h;
  std::vector<v3> p;
  std::vector<uint32_t> tint;
  std::vector<uint8_t> ao;
  PyGrid(int columns, int rows) : w(columns), h(rows), p(columns * rows), tint(columns * rows), ao(columns * rows, 255) {}
  void set(int row, int col, v3 at, uint32_t colour, float occlusion = 1) {
    int i = row * w + col;
    p[i] = at;
    tint[i] = colour;
    ao[i] = (uint8_t)(255 * saturate(occlusion));
  }
};

static void pyStitch(Mesh& m, const m4& xf, const PyGrid& g, uint8_t mat, bool wrap) {
  uint32_t first = (uint32_t)m.v.size();
  float girth = 0;
  for (int k = 0; k + 1 < g.w; k++) girth += len(g.p[g.h / 2 * g.w + k + 1] - g.p[g.h / 2 * g.w + k]) / (g.w - 1);
  for (int j = 0; j < g.h; j++)
    for (int k = 0; k < g.w; k++) {
      int next = k + 1 < g.w ? k + 1 : wrap ? 1 : k, prev = k > 0 ? k - 1 : wrap ? g.w - 2 : k;
      v3 across = g.p[j * g.w + next] - g.p[j * g.w + prev];
      v3 along = g.p[std::min(j + 1, g.h - 1) * g.w + k] - g.p[std::max(j - 1, 0) * g.w + k];
      v3 n = cross(across, along);
      n = dot(across, across) > 1e-7f && dot(n, n) > 1e-16f ? n / len(n) : v3{0, j < g.h / 2 ? -1.f : 1.f, 0};
      v3 p = g.p[j * g.w + k];
      m.vert(mulP(xf, p), norm(mulD(xf, n)), mat, g.tint[j * g.w + k], {k * girth, fabsf(p.y + 1)}, g.ao[j * g.w + k]);
    }
  for (int j = 0; j + 1 < g.h; j++)
    for (int k = 0; k + 1 < g.w; k++) {
      uint32_t a = first + j * g.w + k, b = a + 1, c = b + g.w, d = a + g.w;
      m.tri(a, b, c);
      m.tri(a, c, d);
    }
}

struct PyRing { float y, rx, front, back, x = 0, z = 0; };

static PyRing pyRingAt(const PyRing* r, int n, int j, float t) {
  const PyRing &a = r[j], &b = r[j + 1], &before = r[std::max(j - 1, 0)], &after = r[std::min(j + 2, n - 1)];
  auto reach = [](const PyRing& p, const PyRing& q) { return fabsf(q.y - p.y) + .7f * fabsf(q.rx - p.rx) + 1e-4f; };
  float d = reach(a, b), d0 = d + (j ? reach(before, a) : 0), d1 = d + (j + 2 < n ? reach(b, after) : 0), t2 = t * t, t3 = t2 * t;
  auto blend = [&](float PyRing::*f) {
    float m0 = (b.*f - before.*f) / d0 * d, m1 = (after.*f - a.*f) / d1 * d;
    return a.*f * (2 * t3 - 3 * t2 + 1) + b.*f * (3 * t2 - 2 * t3) + m0 * (t3 - 2 * t2 + t) + m1 * (t3 - t2);
  };
  return {blend(&PyRing::y), std::max(.0005f, blend(&PyRing::rx)), std::max(.0005f, blend(&PyRing::front)),
          std::max(.0005f, blend(&PyRing::back)), blend(&PyRing::x), blend(&PyRing::z)};
}

struct PySurface { float lift = 0; uint32_t tint = 0xffffffff; float ao = 1; };

template <class Paint>
static void pyLoft(Mesh& m, const m4& xf, const PyRing* r, int n, float spacing, int seg, uint8_t mat, float roundness, Paint paint) {
  std::vector<PyRing> rows;
  for (int j = 0; j + 1 < n; j++) {
    int parts = std::max(1, (int)lrintf(fabsf(r[j + 1].y - r[j].y) / spacing));
    for (int s = 0; s < parts; s++) rows.push_back(pyRingAt(r, n, j, (float)s / parts));
  }
  rows.push_back(r[n - 1]);
  PyGrid g(seg + 1, (int)rows.size());
  for (int j = 0; j < g.h; j++)
    for (int k = 0; k <= seg; k++) {
      const PyRing& c = rows[j];
      float a = 2 * PI * (k % seg) / seg, cs = cosf(a), sn = sinf(a);
      float square = powf(powf(fabsf(cs), 2 / roundness) + powf(fabsf(sn), 2 / roundness), -roundness * .5f);
      cs *= square;
      sn *= square;
      PySurface s = paint(a, c.y, v3{c.x + c.rx * cs, c.y, c.z - (sn > 0 ? c.front : c.back) * sn});
      g.set(j, k, {c.x + (c.rx + s.lift) * cs, c.y, c.z - ((sn > 0 ? c.front : c.back) + s.lift) * sn}, s.tint, s.ao);
    }
  pyStitch(m, xf, g, mat, true);
}

static void pyLoft(Mesh& m, const m4& xf, const PyRing* r, int n, float spacing, int seg, uint8_t mat, uint32_t tint, float roundness = 1) {
  pyLoft(m, xf, r, n, spacing, seg, mat, roundness, [&](float, float, v3) { return PySurface{0, tint, 1}; });
}

static void pyBall(Mesh& m, const m4& xf, v3 c, v3 r, int seg, uint8_t mat, uint32_t tint) {
  int rows = std::max(4, seg / 2 + 1);
  PyGrid g(seg + 1, rows + 1);
  for (int j = 0; j <= rows; j++)
    for (int k = 0; k <= seg; k++) {
      float e = -PI / 2 + PI * j / rows, a = 2 * PI * (k % seg) / seg, ring = std::max(.002f, cosf(e));
      g.set(j, k, c + v3{r.x * ring * cosf(a), r.y * sinf(e), -r.z * ring * sinf(a)}, tint);
    }
  pyStitch(m, xf, g, mat, true);
}

static void pySweep(Mesh& m, const m4& xf, const v3* path, const float* radius, int n, int seg, uint8_t mat, uint32_t tint, float flat = 1) {
  PyGrid g(seg + 1, n + 2);
  v3 side{0, 0, 0};
  for (int j = 0; j < n + 2; j++) {
    int i = std::clamp(j - 1, 0, n - 1);
    v3 dir = norm(path[std::min(i + 1, n - 1)] - path[std::max(i - 1, 0)]);
    v3 guide = j ? side : fabsf(dir.x) > .8f ? v3{0, 1, 0} : v3{1, 0, 0};
    side = norm(guide - dir * dot(guide, dir));
    v3 other = cross(dir, side);
    float cap = j == 0 ? -1.f : j == n + 1 ? 1.f : 0, r = cap != 0 ? radius[i] * .35f : radius[i];
    for (int k = 0; k <= seg; k++) {
      float a = 2 * PI * (k % seg) / seg;
      g.set(j, k, path[i] + dir * (cap * radius[i] * .55f) + side * (r * cosf(a)) + other * (r * flat * sinf(a)), tint);
    }
  }
  pyStitch(m, xf, g, mat, true);
}

static void pyRod(Mesh& m, const m4& xf, v3 a, v3 b, float r0, float r1, int seg, uint8_t mat, uint32_t tint, float flat = 1) {
  v3 path[2] = {a, b};
  float radius[2] = {r0, r1};
  pySweep(m, xf, path, radius, 2, seg, mat, tint, flat);
}

static float pyFold(float angle, float y, float seed) {
  float wave = y * 20 + 1.7f * cosf(angle + seed) + .8f * sinf(2 * angle + seed * 2) + 1.7f * pyVn(cosf(angle) * 2 + seed * 7 + 9, y * 8 + sinf(angle) * 2 + 20);
  float ridge = 1 - fabsf(sinf(wave));
  return (ridge * ridge - .3f) * (.35f + 1.1f * pyVn(cosf(angle) * 1.6f + seed * 3 + 30, y * 12 + sinf(angle) + 40));
}

struct PyCloth { uint32_t tint; float depth, tightA, tightB, seed; float fade = 0; };

static PySurface pyClothAt(const PyCloth& c, float angle, float y) {
  float near = expf(-powf((y - c.tightA) / .075f, 2)) + expf(-powf((y - c.tightB) / .075f, 2)), fold = pyFold(angle, y, c.seed) * (.35f + near);
  float worn = c.fade * std::max(0.f, sinf(angle)) * pyBump(0, y, 0, -.22f, 1, .16f);
  float weave = .97f + .06f * pyVn(y * 34 + c.seed * 9 + 60, cosf(angle) * 4 + 60);
  return {fold * c.depth * 1.45f, shade(c.tint, weave * (1 + worn) * (.95f + .08f * saturate(fold + .4f))), clampf(.90f + fold * .34f, .50f, 1)};
}

enum LookTop { TOP_TEE, TOP_HOODIE, TOP_SHIRT, TOP_DENIM, TOP_RAIN, TOP_KNIT, TOP_TANK, TOP_PUFFER };
enum LookLegs { LEGS_JEANS, LEGS_CHINOS, LEGS_CARGO, LEGS_JOGGERS, LEGS_SHORTS, LEGS_LEGGINGS };
enum LookShoes { SHOES_SNEAKER, SHOES_HIGHTOP, SHOES_SKATE, SHOES_BOOT, SHOES_RUNNER };
enum LookHair { HAIR_BALD, HAIR_BUZZ, HAIR_SHORT, HAIR_CURLY, HAIR_AFRO, HAIR_BOB, HAIR_LONG, HAIR_PONYTAIL, HAIR_BUN, HAIR_BRAIDS };
enum LookHat { HAT_NONE, HAT_BEANIE, HAT_CAP, HAT_BUCKET, HAT_HELMET, HAT_HEADBAND, HAT_HEADPHONES };
enum LookFace { FACE_CLEAN, FACE_FRECKLES, FACE_STUBBLE, FACE_MOUSTACHE, FACE_SHORT_BEARD, FACE_FULL_BEARD };
enum LookBag { BAG_NONE, BAG_TOTE, BAG_BACKPACK, BAG_MESSENGER, BAG_FANNY };

// Heads: each character is sculpted once from blended solids into a small relief map (skin and hair); every detail level is cut from it.
enum PyMane : uint8_t { MN_NONE, MN_PART, MN_BOB, MN_LONG, MN_BUN, MN_PONY, MN_CURLS, MN_AFRO, MN_BRAIDS, MN_FRINGE, MN_CROP, MN_QUIFF, MN_PIXIE, MN_WAVES, MN_LOCS, MN_MOP, MN_VEIL };
enum PyWhisker : uint8_t { WH_NONE, WH_STUBBLE, WH_MOUSTACHE, WH_WALRUS, WH_FULL, WH_GOATEE };
struct PyFace { float wide, brow, nose, nostril, bulb, hook, tip, jaw, chin, drop, cheek, jowl, bag, hollow, lip, age, eye, ear; uint8_t mane, whisker; };
static const int pyHeadN = 18, pyHeroHead = 16;
static const PyFace pyFaces[pyHeadN] = {
  // wide brow  nose  nostr bulb   hook   tip    jaw  chin  drop   cheek jowl bag  hollow lip age  eye   ear
  {1.00f, 1.3f, .024f, 1.15f, .0125f, .005f, .004f, 1.05f, .004f, .002f, .3f, .2f, .6f, .3f, .9f, .6f, 1.10f, 1.45f, MN_PART, WH_MOUSTACHE},
  {.96f, .6f, .010f, .90f, .0085f, 0, -.003f, .86f, .002f, 0, .7f, 0, 0, 0, 1.4f, 0, 1.32f, 1.05f, MN_BOB, WH_NONE},
  {1.08f, 1.5f, .018f, 1.45f, .0165f, 0, .002f, 1.25f, .003f, .003f, .8f, 1.0f, .8f, 0, .9f, .5f, 1.08f, 1.40f, MN_FRINGE, WH_WALRUS},
  {.97f, .7f, .013f, 1.05f, .0095f, .002f, 0, .90f, .002f, 0, .8f, 0, .1f, 0, 1.5f, 0, 1.28f, 1.05f, MN_LONG, WH_NONE},
  {.94f, 1.1f, .029f, 1.00f, .0105f, .008f, .005f, .88f, .007f, .006f, .1f, 0, .5f, 1.0f, .8f, .5f, 1.12f, 1.55f, MN_WAVES, WH_NONE},
  {1.02f, 1.2f, .014f, 1.50f, .0135f, 0, 0, 1.12f, .003f, 0, .5f, 0, .2f, 0, 1.8f, 0, 1.18f, 1.20f, MN_CROP, WH_FULL},
  {1.00f, .7f, .011f, 1.35f, .0115f, 0, 0, .94f, .001f, 0, .9f, 0, 0, 0, 1.9f, 0, 1.30f, 1.05f, MN_AFRO, WH_NONE},
  {1.03f, .8f, .015f, 1.15f, .0135f, .002f, .003f, .98f, .002f, .001f, .9f, .9f, .9f, 0, .7f, 1.0f, 1.08f, 1.40f, MN_BUN, WH_NONE},
  {1.00f, 1.1f, .021f, 1.05f, .0100f, .004f, .001f, 1.10f, .005f, .002f, .4f, 0, .2f, .4f, 1.1f, .1f, 1.15f, 1.25f, MN_QUIFF, WH_STUBBLE},
  {1.06f, .4f, .004f, .85f, .0085f, 0, -.004f, .84f, -.004f, -.006f, 1.2f, .3f, 0, 0, 1.1f, 0, 1.50f, 1.30f, MN_MOP, WH_NONE},
  {.95f, .8f, .019f, .95f, .0090f, .005f, .002f, .88f, .004f, .002f, .5f, 0, .2f, .3f, 1.3f, .1f, 1.24f, 1.10f, MN_PIXIE, WH_NONE},
  {1.02f, 1.3f, .022f, 1.30f, .0150f, .003f, .004f, 1.10f, .002f, .004f, .4f, .7f, 1.0f, .4f, .8f, 1.0f, 1.05f, 1.65f, MN_FRINGE, WH_NONE},
  {.98f, .7f, .009f, 1.05f, .0090f, 0, -.001f, .94f, 0, 0, 1.0f, 0, .1f, 0, 1.2f, 0, 1.16f, 1.10f, MN_PONY, WH_NONE},
  {1.00f, 1.0f, .017f, 1.35f, .0120f, .002f, .001f, 1.02f, .004f, .001f, .6f, 0, .1f, .1f, 1.7f, 0, 1.18f, 1.15f, MN_LOCS, WH_GOATEE},
  {.99f, .8f, .018f, 1.05f, .0100f, .004f, .002f, .92f, .003f, 0, .7f, 0, .2f, 0, 1.5f, .1f, 1.28f, 1.05f, MN_VEIL, WH_NONE},
  {1.04f, 1.0f, .013f, 1.15f, .0140f, 0, -.002f, 1.08f, .002f, 0, 1.0f, .4f, .3f, 0, 1.0f, .2f, 1.18f, 1.30f, MN_CURLS, WH_FULL},
  {.99f, .8f, .013f, 1.00f, .0098f, 0, -.002f, .97f, .003f, 0, .7f, 0, 0, 0, 1.1f, 0, 1.24f, 1.22f, MN_NONE, WH_NONE},
  {.96f, .55f, .010f, .90f, .0084f, 0, -.003f, .87f, .001f, 0, .85f, 0, 0, 0, 1.4f, 0, 1.30f, 1.12f, MN_NONE, WH_NONE}};

static Sculpt pySculptSkin(const PyFace& f) {
  Sculpt s(M_SKIN, 0xffffffff);
  float w = f.wide, j = f.jaw, n = f.nose, a = f.age;
  s.ball({0, .192f, .014f}, {.0745f * w, .086f, .093f}, .02f);
  s.ball({0, .189f, -.0335f}, {.064f * w, .057f, .0525f}, .03f);
  s.ball({0, .125f, -.012f}, {.058f * w, .062f, .060f}, .03f);
  s.ball({0, .099f, -.058f}, {.029f, .026f, .025f}, .020f);
  s.ball({0, .061f - f.drop, -.064f - f.chin}, {.017f * j, .0145f, .0155f}, .016f);
  for (float q : {-1.f, 1.f}) {
    s.bone({q * .055f * j, .108f, .004f}, {q * .024f * j, .058f - f.drop, -.050f}, .017f, .018f, .028f);
    s.ball({q * .041f * w, .1335f, -.049f - .004f * f.cheek}, {.019f + .004f * f.cheek, .015f + .003f * f.cheek, .021f}, .020f);
    s.ball({q * .034f * w, .106f, -.050f}, {.018f + .006f * f.cheek, .021f, .020f + .003f * f.cheek}, .020f);
    if (f.jowl > 0) s.ball({q * .043f * j, .070f, -.030f}, {.014f + .011f * f.jowl, .014f + .010f * f.jowl, .022f + .006f * f.jowl}, .016f);
    if (f.hollow > 0) s.cutBall({q * .070f * w, .101f, -.046f}, {.008f + .008f * f.hollow, .020f, .022f}, .020f);
    s.bone({q * .012f, .1835f, -.0810f}, {q * .046f, .1815f, -.0655f}, .0060f + .0026f * f.brow, .0045f + .0020f * f.brow, .013f);
    s.cutBall({q * .0325f, .1595f, -.0960f}, {.0205f, .0132f, .0185f}, .010f);
    s.cutBall({q * .0325f, .1590f, -.0650f}, {.0142f * f.eye, .0086f * f.eye, .0150f}, .004f);
    if (f.bag > 0) s.ball({q * .0335f, .1405f, -.0680f}, {.0130f, .0046f, .0050f + .0035f * f.bag}, .005f);
  }
  if (f.jowl > .5f) s.ball({0, .049f, -.030f}, {.036f, .016f + .004f * f.jowl, .034f}, .018f);
  s.bone({0, .178f, -.0785f}, {0, .124f - f.tip, -.0880f - n}, .0055f * f.nostril, .0072f * f.nostril, .009f);
  if (f.hook > 0) s.ball({0, .151f, -.0835f - .55f * n - f.hook}, {.0068f, .0115f, .0065f}, .007f);
  s.ball({0, .1200f - f.tip, -.0890f - n}, {f.bulb, f.bulb * .88f, f.bulb}, .006f);
  for (float q : {-1.f, 1.f}) {
    s.ball({q * .0120f * f.nostril, .1165f - .7f * f.tip, -.0830f - .45f * n}, {.0074f * f.nostril, .0068f, .0100f}, .005f);
    s.cutBall({q * .0062f * f.nostril, .1080f - .8f * f.tip, -.0870f - .62f * n}, {.0036f * f.nostril, .0042f, .0050f}, .003f);
    s.cutBone({q * .0205f, .1190f, -.0900f}, {q * .0350f, .0860f, -.0790f}, .0016f + .0022f * a, .0010f + .0012f * a, .008f);
    if (a > .4f) for (float y : {.207f, .217f, .227f}) s.cutBone({0, y, -.0850f}, {q * .034f, y + .002f, -.0760f}, .0018f * a, .0008f, .004f);
  }
  s.ball({0, .0925f, -.0790f}, {.021f, .0075f + .0022f * f.lip, .0070f + .0014f * f.lip}, .008f);
  return s;
}

static Sculpt pySculptMane(const PyFace& f) {
  int k = f.mane;
  Sculpt s(k == MN_VEIL ? M_CLOTH : M_HAIR, 0xffffffff);
  float w = f.wide;
  if (k == MN_VEIL) {
    s.ball({0, .190f, .014f}, {.088f, .101f, .108f}, .02f).carve(SD_FOLDS, .0022f, 6);
    s.bone({0, .10f, .015f}, {0, .0f, .006f}, .082f, .108f, .04f, 0, 1.15f).carve(SD_FOLDS, .0060f, 6);
    s.bone({-.06f, .045f, -.075f}, {.07f, -.02f, -.085f}, .034f, .030f, .03f).carve(SD_FOLDS, .0050f, 5);
    s.cutBall({0, .142f, -.112f}, {.055f, .084f, .066f}, .012f);
    s.ball({0, .064f, -.052f}, {.040f, .018f, .034f}, .015f);
    return s;
  }
  auto cap = [&](float top, float side, uint8_t cut, float amp, float freq) {
    s.ball({0, .198f, .016f}, {.0750f * w + side, .084f + top, .094f + side}, .015f).carve(cut, amp, freq);
    s.ball({0, .142f, .040f}, {.0660f * w + side, .062f, .058f + side}, .030f).carve(cut, amp, freq);
    s.cutBall({0, .116f, -.112f}, {.074f, .121f, .070f}, .010f);
  };
  auto lock = [&](v3 a, v3 b, float r0, float r1, float wide = 1) { s.bone(a, b, r0, r1, .012f, 0, wide).carve(SD_HAIR, .0030f, 9); };
  switch (k) {
    case MN_PART: cap(.008f, .004f, SD_HAIR, .0026f, 24); lock({-.036f, .270f, -.052f}, {.052f, .250f, -.040f}, .020f, .018f); lock({-.036f, .274f, -.02f}, {.048f, .262f, .02f}, .022f, .022f); lock({-.044f, .266f, -.030f}, {-.070f, .225f, -.010f}, .016f, .014f); break;
    case MN_BOB: cap(.014f, .010f, SD_HAIR, .0030f, 26); for (float q : {-1.f, 1.f}) lock({q * .070f * w, .215f, .002f}, {q * .080f * w, .062f, -.014f}, .026f, .025f); lock({0, .19f, .070f}, {0, .072f, .056f}, .046f, .046f, 1.5f); for (int i = 0; i < 5; i++) lock({-.040f + i * .020f, .262f, -.050f}, {-.050f + i * .025f, .206f, -.082f + .005f * abs(i - 2)}, .013f, .010f); break;
    case MN_LONG: cap(.014f, .008f, SD_HAIR, .0032f, 24); for (float q : {-1.f, 1.f}) lock({q * .064f * w, .230f, -.020f}, {q * .082f, .090f, -.014f}, .022f, .024f), lock({q * .082f, .090f, -.012f}, {q * .088f, -.095f, -.040f}, .026f, .014f); lock({0, .20f, .070f}, {0, -.09f, .092f}, .048f, .040f, 1.7f); lock({-.020f, .272f, -.045f}, {.056f, .216f, -.056f}, .017f, .012f); break;
    case MN_BUN: cap(.006f, .003f, SD_HAIR, .0022f, 30); s.ball({0, .285f, .046f}, {.040f, .036f, .040f}, .006f).carve(SD_HAIR, .0040f, 8); break;
    case MN_PONY: cap(.008f, .004f, SD_HAIR, .0024f, 28); lock({0, .245f, .095f}, {0, .222f, .158f}, .020f, .030f); lock({0, .222f, .158f}, {0, .010f, .160f}, .032f, .010f); lock({-.020f, .268f, -.050f}, {.050f, .222f, -.060f}, .014f, .010f); break;
    case MN_CURLS: cap(.026f, .018f, SD_CURLS, .0095f, 42); break;
    case MN_AFRO: s.ball({0, .212f, .018f}, {.134f, .122f, .126f}, .02f).carve(SD_CURLS, .0060f, 60); s.cutBall({0, .110f, -.130f}, {.082f, .124f, .098f}, .012f); break;
    case MN_BRAIDS: cap(.006f, .003f, SD_HAIR, .0024f, 26); break;
    case MN_FRINGE: s.ball({0, .158f, .026f}, {.0815f * w, .046f, .078f}, .015f).carve(SD_HAIR, .0040f, 18); s.cutBall({0, .245f, .0f}, {.090f, .062f, .115f}, .010f); s.cutBall({0, .120f, -.090f}, {.085f, .10f, .070f}, .010f); break;
    case MN_CROP: cap(.004f, .002f, SD_ROUGH, .0010f, 160); break;
    case MN_QUIFF: cap(.008f, .0025f, SD_HAIR, .0026f, 24); lock({-.036f, .268f, -.058f}, {.040f, .274f, -.056f}, .022f, .025f); lock({-.03f, .284f, -.03f}, {.03f, .284f, .02f}, .020f, .020f, 1.3f); break;
    case MN_PIXIE: cap(.012f, .006f, SD_HAIR, .0030f, 20); for (int i = 0; i < 4; i++) lock({-.034f + i * .010f, .276f, -.040f}, {-.056f + i * .034f, .212f + .005f * i, -.074f}, .014f, .009f); break;
    case MN_WAVES: cap(.020f, .014f, SD_CURLS, .0080f, 27); break;
    case MN_LOCS: cap(.012f, .008f, SD_CURLS, .0040f, 50); for (int i = 0; i < 13; i++) { float a = PI * (-.02f + 1.04f * i / 12), c = cosf(a), z = sinf(a); lock({c * .076f, .225f, .012f + z * .085f}, {c * .098f, .020f - .035f * (i % 3), .004f + z * .098f}, .0115f, .0100f); } break;
    case MN_MOP: cap(.020f, .012f, SD_HAIR, .0044f, 14); for (int i = 0; i < 6; i++) lock({-.030f + i * .012f, .286f, -.030f}, {-.058f + i * .023f, .207f + .006f * (i & 1), -.078f + .004f * abs(i - 2)}, .014f, .008f); break;
    default: break;
  }
  if (f.whisker >= WH_FULL) {
    if (f.whisker == WH_FULL) for (float q : {-1.f, 1.f}) s.bone({q * .064f * f.jaw, .128f, -.002f}, {q * .032f * f.jaw, .052f, -.056f}, .010f, .025f, .02f).carve(SD_CURLS, .0032f, 85);
    s.ball({0, .047f - f.drop, -.070f}, f.whisker == WH_FULL ? v3{.036f, .034f, .027f} : v3{.018f, .024f, .018f}, .018f).carve(SD_CURLS, .0032f, 85);
    s.cutBall({0, .0915f, -.100f}, {.026f, .0100f, .030f}, .005f);
  }
  if (f.whisker >= WH_MOUSTACHE) for (float q : {-1.f, 1.f}) { bool big = f.whisker == WH_WALRUS; s.bone({q * .004f, .1070f, -.0940f}, {q * (big ? .036f : .031f), big ? .083f : .098f, -.0790f}, big ? .0110f : .0072f, big ? .0055f : .0030f, .003f).carve(SD_HAIR, .0016f, 9); }
  return s;
}

static const int pySkinW = 56, pySkinH = 48, pyManeW = 32, pyManeH = 28;
static const v3 pySkinO{0, .135f, 0}, pyManeO{0, .165f, .012f};
struct PyHeadMap {
  Sculpt skin{M_SKIN, 0}, mane{M_HAIR, 0};
  std::vector<float> r, h;
  std::vector<uint8_t> ao, hao;
  int row = 0;
  bool ready = false;
};
static PyHeadMap pyHeads[pyHeadN];
static int pyHeadNow = pyHeroHead;

static float pyTrace(const Sculpt& s, v3 o, v3 dir, float r) {
  for (int i = 0; i < 48; i++) {
    float d = s.dist(o + dir * r);
    if (d < .0004f) return r;
    r -= std::max(d * .85f, .0005f);
    if (r < .010f) return 0;
  }
  return r;
}
static v3 pySkinDir(float u, float v) {
  float s = 2 * u - 1, a = PI / 2 + PI * (.34f * s + .66f * s * s * s), e = v < .14f ? lerp(-1.55f, -.95f, v / .14f) : v < .82f ? lerp(-.95f, .76f, (v - .14f) / .68f) : lerp(.76f, PI / 2, (v - .82f) / .18f);
  return {cosf(e) * cosf(a), sinf(e), -cosf(e) * sinf(a)};
}
static v3 pyManeDir(float u, float v) {
  float a = PI / 2 + 2 * PI * (u - .5f), e = lerp(-1.38f, PI / 2, v);
  return {cosf(e) * cosf(a), sinf(e), -cosf(e) * sinf(a)};
}
static uint8_t pyOpen(const Sculpt& s, v3 p, v3 n) {
  float shut = 0;
  for (float q : {.006f, .016f, .036f}) shut += std::max(0.f, q - s.dist(p + n * q)) / q;
  return (uint8_t)(255 * clampf(1 - .34f * shut, .30f, 1));
}
// one row at a time, so that browsers without threads never stutter
static bool pyHeadStep(int kind) {
  PyHeadMap& H = pyHeads[kind];
  if (!H.row) {
    H.skin = pySculptSkin(pyFaces[kind]);
    H.mane = pySculptMane(pyFaces[kind]);
    H.r.assign((pySkinW + 1) * (pySkinH + 1), 0);
    H.ao.assign(H.r.size(), 255);
    H.h.assign(H.mane.p.empty() ? 0 : (pyManeW + 1) * (pyManeH + 1), 0);
    H.hao.assign(H.h.size(), 255);
  }
  int j = H.row++;
  if (j <= pySkinH) {
    for (int i = 0; i <= pySkinW; i++) {
      v3 d = pySkinDir((float)(i % pySkinW) / pySkinW, (float)j / pySkinH);
      float r = pyTrace(H.skin, pySkinO, d, .20f);
      H.r[j * (pySkinW + 1) + i] = r;
      H.ao[j * (pySkinW + 1) + i] = pyOpen(H.skin, pySkinO + d * r, d);
    }
    return false;
  }
  j -= pySkinH + 1;
  if (H.h.empty() || j > pyManeH) return true;
  for (int i = 0; i <= pyManeW; i++) {
    v3 d = pyManeDir((float)(i % pyManeW) / pyManeW, (float)j / pyManeH);
    float r = pyTrace(H.mane, pyManeO, d, .32f);
    if (r <= 0 || H.skin.dist(pyManeO + d * r) < .0012f) r = -std::max(.01f, pyTrace(H.skin, pyManeO, d, .2f) - .0025f);
    H.h[j * (pyManeW + 1) + i] = r;
    if (r > 0) H.hao[j * (pyManeW + 1) + i] = pyOpen(H.mane, pyManeO + d * r, d);
  }
  return false;
}
static std::atomic<int> pyHeadsDone{0};
static bool pyHeadReady(int kind) {
  if (kind >= pyHeroHead) {
    if (!pyHeads[kind].ready) { while (!pyHeadStep(kind)); pyHeads[kind].ready = true; }
    return true;
  }
#ifdef __EMSCRIPTEN__
  static float at = -1;
  int k = pyHeadsDone;
  if (k < pyHeroHead && gTime != at) { at = gTime; double t = plNow(); while (plNow() - t < .002) if (pyHeadStep(k)) { pyHeadsDone = k + 1; break; } }
#else
  static bool started = false;
  if (!started) { started = true; std::thread([] { for (int k = 0; k < pyHeroHead; k++) { while (!pyHeadStep(k)); pyHeadsDone = k + 1; } }).detach(); }
#endif
  if (gShotMode) while (pyHeadsDone <= kind) usleep(1000);
  return pyHeadsDone > kind;
}

struct PyCast;
struct PyDress {
  const Look& look;
  int lod;
  float belly = 0;
  int head = pyHeroHead;
  uint32_t garb = 0;
  bool crowd = false;
  int pick(int slot) const { return look.v[slot]; }
  uint32_t colour(int slot) const { return lookColour(slot, look.v[slot]); }
  bool slender() const { return look.v[LS_BODY] == 1; }
  float spacing(float fine) const { return fine * (lod ? 6.5f : 2.75f); }
  int seg(int fine) const { return std::max(5, lod ? fine * 2 / 7 : fine * 5 / 8); }
};

static const PyRing pySkull[] = {
  {.030f, .010f, .050f, .010f}, {.036f, .030f, .071f, .030f}, {.050f, .039f, .081f, .048f}, {.075f, .0505f, .083f, .062f}, {.100f, .0585f, .0835f, .071f},
  {.130f, .0665f, .084f, .083f}, {.160f, .070f, .0845f, .093f}, {.190f, .0735f, .088f, .099f}, {.215f, .0745f, .086f, .100f}, {.240f, .069f, .076f, .091f},
  {.262f, .051f, .054f, .068f}, {.274f, .026f, .028f, .036f}, {.278f, .002f, .002f, .002f}};
static const int pySkullN = 13;

static PyRing pySkullAt(float y) {
  int j = 0;
  while (j < pySkullN - 2 && pySkull[j + 1].y < y) j++;
  return pyRingAt(pySkull, pySkullN, j, saturate((y - pySkull[j].y) / (pySkull[j + 1].y - pySkull[j].y)));
}

static const float pyEyeX = .0325f, pyEyeY = .159f, pyEyeZ = -.0590f;
static float pyEyeK = 1.2f;
static v3 pyFaceAt(float x, float y) {
  const Sculpt& s = pyHeads[pyHeadNow].skin;
  float z = -.150f;
  for (int i = 0; i < 40 && z < 0; i++) {
    float d = s.dist({x, y, z});
    if (d < .0004f) break;
    z += std::max(d * .85f, .0004f);
  }
  return {x, y, z};
}

static float pyHairline(float turn) {
  static const float at[8] = {.226f, .222f, .205f, .150f, .176f, .128f, .088f, .078f};
  float t = clampf(turn / PI * 7, 0, 6.999f);
  int i = (int)t;
  return lerp(at[i], at[i + 1], smoothstep(0, 1, t - i));
}

static void pyHeadSkin(Mesh& m, const m4& xf, const PyDress& d) {
  const PyHeadMap& H = pyHeads[d.head];
  int step = d.lod == 2 ? 8 : d.lod ? 2 : 1, columns = pySkinW / step, rows = pySkinH / step, face = d.pick(LS_FACE), mane = pyFaces[d.head].mane;
  bool scalp = d.crowd ? mane != MN_NONE && mane != MN_FRINGE && mane != MN_VEIL : !d.lod && d.pick(LS_HAIR);
  bool slender = d.slender();
  uint32_t skin = d.colour(LS_SKIN), hair = d.colour(LS_HAIRCOL), lip = pyMix(skin, slender ? rgb(168, 62, 62) : rgb(150, 74, 68), slender ? .55f : .38f);
  PyGrid g(columns + 1, rows + 1);
  std::vector<uint8_t> bearded((columns + 1) * (rows + 1));
  for (int j = 0; j <= rows; j++) {
    for (int k = 0; k <= columns; k++) {
      int at = j * step * (pySkinW + 1) + k * step;
      v3 dir = pySkinDir((float)(k % columns) / columns, (float)j / rows), p = pySkinO + dir * H.r[at];
      float y = p.y, a = atan2f(-dir.z, dir.x), sn = sinf(a);
      uint32_t c = skin;
      float ao = lerp(.55f, 1, smoothstep(.030f, .062f, y)) * lerp(1, H.ao[at] / 255.f, .55f), ax = fabsf(p.x);
      if (sn > 0) {
        float mouth = .0925f + 7.6f * p.x * p.x, vermilion = saturate(1.5f * pyBump(p.x, y, 0, mouth + .0045f, .021f, .0045f) + 1.6f * pyBump(p.x, y, 0, mouth - .0058f, .0185f, .0052f) - .35f);
        c = pyMix(c, pyMix(skin, rgb(196, 84, 70), .55f), .22f * pyBump(ax, y, .045f, .131f, .018f, .015f) + .30f * pyBump(p.x, y, 0, .121f, .015f, .011f));
        c = pyMix(c, lip, vermilion * (d.lod ? 1 : .25f));
        c = shade(c, 1 - (d.lod ? .50f : .08f) * pyBump(p.x, y, 0, mouth, .021f, .0017f) - .50f * pyBump(ax, y, .0082f, .1118f, .0052f, .0028f) - .17f * pyBump(ax, y, .0185f, .121f, .003f, .010f) - .06f * pyBump(ax, y, pyEyeX, .150f, .015f, .005f));
        ao *= 1 - .30f * pyBump(ax, y, pyEyeX, .176f, .018f, .006f) - .20f * smoothstep(.066f, .050f, y) - .30f * pyBump(ax, y, .0140f, .160f, .007f, .014f) - .20f * pyBump(ax, y, .0165f, .128f, .005f, .013f) - .48f * pyBump(p.x, y, 0, .1085f, .015f, .0045f) - .26f * pyBump(p.x, y, 0, .078f, .017f, .004f);
        if (face >= FACE_STUBBLE) {
          float jaw = smoothstep(.112f, .092f, y - ax * .62f) * (1 - .97f * pyBump(p.x, y, 0, .124f, .022f, .014f)) * (1 - .95f * pyBump(p.x, y, 0, .0925f, .022f, .0085f)) * (1 - .7f * pyBump(p.x, y, 0, .079f, .007f, .004f));
          float bushy = face == FACE_MOUSTACHE ? 1.35f : 1, lipHair = std::min(1.f, 1.25f * pyBump(p.x, y, 0, .1035f - 7 * p.x * p.x, .025f * bushy, .0056f * bushy));
          float cover = face == FACE_MOUSTACHE ? lipHair : std::max(jaw, lipHair * .9f), grain = pyVn(p.x * 900 + 500, y * 260);
          float strength = face == FACE_STUBBLE ? .16f + .22f * grain : .80f + .2f * grain, thick = face == FACE_FULL_BEARD ? .013f : face == FACE_STUBBLE ? 0 : face == FACE_MOUSTACHE ? .0085f : .0045f;
          c = pyMix(c, shade(hair, .8f + .45f * grain), cover * strength);
          p += v3{p.x * 2.2f, -.35f, -1} * (cover * thick * (.7f + .5f * grain));
          bearded[j * (columns + 1) + k] = face >= FACE_MOUSTACHE && cover > .55f;
        }
      }
      if (scalp) {
        float turn = fabsf(wrapPi(a - PI / 2)), line = pyHairline(turn) + (d.crowd ? .014f : 0);
        c = pyMix(c, hair, .75f * smoothstep(line - lerp(.007f, .024f, smoothstep(.6f, 1.4f, turn)), line + .004f, y));
      }
      c = shade(c, .965f + .07f * pyVn(p.x * 80 + 90, y * 80 + p.z * 60 + 17));
      g.set(j, k, p, c, ao);
    }
  }
  size_t first = m.v.size();
  pyStitch(m, xf, g, M_SKIN, true);
  for (size_t i = 0; i < bearded.size(); i++)
    if (bearded[i]) m.v[first + i].a.mat = M_HAIR;
}

static v3 pyEyeAt(float side) { return {side * pyEyeX, pyEyeY, pyEyeZ}; }
static v3 pyEyeR{.0180f, .01464f, .0150f};
static void pyUseHead(int kind) { pyHeadNow = kind; pyEyeK = pyFaces[kind].eye; pyEyeR = {.0150f * pyEyeK, .0122f * pyEyeK, .0125f * pyEyeK}; }

static void pyEyeBall(Mesh& m, const m4& xf, const PyDress& d, v3 centre) {
  static const uint32_t irises[6] = {rgb(92, 60, 36), rgb(66, 42, 28), rgb(116, 92, 48), rgb(84, 116, 92), rgb(78, 118, 150), rgb(122, 100, 62)};
  uint32_t iris = d.pick(LS_SKIN) >= 4 ? irises[1] : irises[(d.pick(LS_HAIRCOL) + d.pick(LS_FACE)) % 6];
  int seg = d.lod ? 7 : 13;
  static const float reach[8] = {.02f, .21f, .23f, .42f, .49f, .55f, .95f, 1.40f};
  const uint32_t tints[8] = {rgb(8, 7, 7), rgb(8, 7, 7), shade(iris, .8f), shade(iris, 1.35f), shade(iris, .30f), rgb(238, 230, 218), rgb(228, 214, 200), rgb(188, 166, 154)};
  PyGrid ball(seg + 1, 8);
  for (int j = 0; j < 8; j++)
    for (int k = 0; k <= seg; k++) {
      float a = 2 * PI * (k % seg) / seg, off = reach[j], high = sinf(a) * sinf(off);
      ball.set(j, k, centre + v3{pyEyeR.x * sinf(off) * cosf(a) * (j == 7 ? 1.08f : .83f), pyEyeR.y * sinf(off) * sinf(a), -pyEyeR.z * cosf(off)}, shade(tints[j], j > 1 ? 1 - .42f * smoothstep(.12f, .42f, high) : 1), 1 - .40f * smoothstep(.10f, .40f, high));
    }
  pyStitch(m, xf, ball, M_SKIN, true);
  uint32_t first = (uint32_t)m.v.size();
  int n = d.lod ? 4 : 9;
  for (int k = 0; k < n; k++) {
    float a = 2 * PI * k / n;
    m.vert(mulP(xf, centre + v3{.0026f + .0017f * cosf(a), .0024f + .0017f * sinf(a), -pyEyeR.z * .990f - .0010f}), norm(mulD(xf, v3{0, .5f, -1})), M_FLAT, rgb(255, 253, 246), {0, 0});
  }
  for (int k = 1; k + 1 < n; k++) m.tri(first, first + k + 1, first + k);
}

static v3 pyLidAt(const v3& centre, float x, float y, float lift) {
  float q = 1 - powf(x / (.0166f * pyEyeK), 2) - powf(y / (.0135f * pyEyeK), 2);
  return centre + v3{x, y, -(pyEyeR.z + lift) * sqrtf(std::max(.06f, q))};
}

static void pyEye(Mesh& m, const m4& xf, const PyDress& d, float side) {
  const v3 centre = pyEyeAt(side);
  uint32_t skin = d.colour(LS_SKIN);
  if (d.lod && !d.crowd) pyEyeBall(m, xf, d, centre);
  int around = d.lod ? 8 : 22;
  PyGrid lid(around + 1, 5);
  for (int k = 0; k <= around; k++) {
    float a = 2 * PI * (k % around) / around, cs = cosf(a), sn = sinf(a), upper = std::max(0.f, sn);
    float ox = .0132f * pyEyeK * cs, oy = pyEyeK * ((sn > 0 ? .0072f - .0018f * pyFaces[d.head].age - (d.crowd ? .0008f : 0) : .0053f) * sn + side * cs * .0007f + (sn > 0 ? .0008f * -cs * side : 0));
    auto onBall = [&](float sx, float sy, float lift) { return pyLidAt(centre, ox * sx, oy * sy, lift); };
    v3 rim = pyFaceAt(centre.x + ox * (cs * side < 0 ? 1.20f : 1.42f), centre.y + (sn > 0 ? .0135f : .0112f) * pyEyeK * sn);
    rim.z += .0011f;
    uint32_t lash = upper > .1f ? rgb(24, 18, 16) : shade(pyMix(skin, rgb(170, 90, 80), .4f), .82f);
    lid.set(0, k, onBall(1, 1, -.0006f), lash);
    lid.set(1, k, onBall(1.01f, 1.03f, .0016f + (d.slender() ? .0014f * upper : 0)), lash);
    lid.set(2, k, onBall(1.05f, 1.22f, .0018f), shade(skin, .95f));
    lid.set(3, k, lerp(onBall(1.15f, 1.55f, .0014f), rim, .35f), shade(skin, 1 - .22f * upper), .84f);
    lid.set(4, k, rim, shade(skin, .97f));
  }
  pyStitch(m, xf, lid, M_SKIN, true);
  if (d.lod) return;
  for (int k = 0; k < 13; k++) {
    float a = PI * (.06f + .88f * k / 12), cs = cosf(a), sn = sinf(a), ox = .0132f * pyEyeK * cs, oy = pyEyeK * .0074f * sn, out = .0013f + .0022f * std::max(0.f, cs * side) + (d.slender() ? .0022f : 0);
    v3 p = pyLidAt(centre, ox, oy, .0012f), tip = p + v3{cs * out * .7f, out * .75f, -out}, w{.0009f, 0, 0};
    uint32_t i = (uint32_t)m.v.size();
    for (v3 v : {p - w, p + w, tip}) m.vert(mulP(xf, v), norm(mulD(xf, v3{0, .4f, -1})), M_HAIR, rgb(26, 19, 17), {0, 0});
    m.tri(i, i + 1, i + 2);
    m.tri(i, i + 2, i + 1);
  }
}

static void pyBlink(Mesh& m, const m4& xf, const PyDress& d) {
  uint32_t skin = shade(d.colour(LS_SKIN), .93f);
  for (float side : {-1.f, 1.f}) {
    PyGrid shut(13, 6);
    for (int j = 0; j < 6; j++)
      for (int k = 0; k < 13; k++) {
        static const float level[6] = {-1.12f, -.80f, -.62f, -.55f, .3f, 1.15f};
        float c = 1 - k / 6.f, wide = sqrtf(std::max(0.f, 1 - c * c * .96f));
        shut.set(j, k, pyLidAt(pyEyeAt(side), .0140f * pyEyeK * c, .0072f * pyEyeK * level[j] * wide, .0026f), j == 2 || j == 3 ? rgb(26, 19, 17) : skin, j < 2 ? .8f : 1);
      }
    pyStitch(m, xf, shut, M_SKIN, false);
  }
}

struct PyMood { float smile, open, brow, furrow, quirk; };
enum { MOOD_CALM, MOOD_EFFORT, MOOD_JOY, MOOD_WINCE, MOOD_CURIOUS, MOOD_COUNT };
static const PyMood pyMoods[MOOD_COUNT] = {{.35f, 0, .05f, 0, .15f}, {-.35f, .45f, -.45f, 1, 0}, {1.15f, .95f, .80f, -.2f, 0}, {-.85f, .60f, -.55f, 1.2f, 0}, {.30f, .28f, .85f, -.1f, .6f}};
static int pyMoodNow = MOOD_CALM;

static void pyBrow(Mesh& m, const m4& xf, const PyDress& d, float side, const PyMood& mood) {
  uint32_t hair = d.pick(LS_HAIRCOL) >= 7 ? shade(d.colour(LS_HAIRCOL), .7f) : shade(d.colour(LS_HAIRCOL), .85f);
  int strokes = d.lod ? 8 : 26;
  for (int i = 0; i < strokes; i++)
    for (int layer = 0; layer < (d.lod ? 1 : 2); layer++) {
      float t = (i + .5f * layer) / strokes, x = lerp(.0130f, .0510f, t), arch = .1825f + .0082f * sinf(PI * powf(t, 1.4f) * .85f) - .0015f * t + .0075f * (mood.brow + (side > 0 ? mood.quirk : -.4f * mood.quirk)) - .0070f * mood.furrow * (1 - t) * (1 - t);
      x -= .0030f * std::max(0.f, mood.furrow) * (1 - t);
      float width = (d.lod ? .0036f : .0024f) * (d.slender() ? .85f : 1.2f), length = lerp(.0088f, .0062f, t) * (d.slender() ? .8f : 1.1f), lean = lerp(.80f, 1.50f, t);
      v3 root = pyFaceAt(side * x, arch - .0022f + .0022f * layer), tip = pyFaceAt(side * (x + length * sinf(lean)), arch - .0022f + .0022f * layer + length * cosf(lean));
      root.z -= .0008f;
      tip.z -= .0014f;
      uint32_t first = (uint32_t)m.v.size();
      v3 n = norm(mulD(xf, norm(v3{side * x * 10, .25f, -1}))), across{width * cosf(lean), -side * width * sinf(lean), 0};
      for (v3 p : {root - across, root + across, tip + across * .3f, tip - across * .3f}) m.vert(mulP(xf, p), n, M_HAIR, hair, {0, 0});
      m.tri(first, first + 2, first + 1);
      m.tri(first, first + 3, first + 2);
    }
}

static void pyEar(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int style = d.crowd ? HAIR_SHORT : d.pick(LS_HAIR), hat = d.pick(LS_HAT);
  float size = (style >= HAIR_AFRO && style <= HAIR_LONG) || hat == HAT_HEADPHONES || hat == HAT_HELMET ? 1.08f : pyFaces[d.head].ear;
  m4 place = xf * translate({side * .0670f, .1470f, .012f}) * rotY(side * (-.42f - .35f * (size - 1))) * rotX(-.16f) * scaleM({size, size, size});
  static const float fineReach[11] = {.84f, .96f, 1.f, .97f, .88f, .80f, .66f, .54f, .42f, .24f, .03f}, fineOut[11] = {-.005f, .003f, .0085f, .0112f, .0098f, .0052f, .0088f, .0070f, .0010f, -.0030f, -.0075f}, fineTone[11] = {.78f, .92f, 1, 1.05f, .98f, .70f, .95f, .90f, .66f, .52f, .34f};
  static const float farReach[7] = {.86f, .98f, 1.f, .86f, .66f, .40f, .02f}, farOut[7] = {-.004f, .004f, .0090f, .0092f, .0046f, .0036f, -.0030f}, farTone[7] = {.8f, .92f, 1, .97f, .74f, .84f, .5f};
  const float *reach = d.lod ? farReach : fineReach, *out = d.lod ? farOut : fineOut, *tone = d.lod ? farTone : fineTone;
  int rings = d.lod ? 7 : 11;
  int around = d.lod ? 6 : 16;
  uint32_t skin = pyMix(d.colour(LS_SKIN), rgb(196, 90, 76), .16f);
  PyGrid g(around + 1, rings);
  for (int j = 0; j < rings; j++)
    for (int k = 0; k <= around; k++) {
      float a = 2 * PI * (k % around) / around, y = sinf(a), z = side * -cosf(a), lobe = 1 - .30f * smoothstep(-.2f, -1, y), back = z > 0 ? 1.f : .72f;
      g.set(j, k, {side * out[j] * (z < -.55f ? .45f : 1), y * .0305f * reach[j], z * .0175f * reach[j] * lobe * back}, shade(skin, tone[j]), tone[j]);
    }
  pyStitch(m, place, g, M_SKIN, true);
  if (d.lod) return;
  pyBall(m, place, {side * .0045f, -.003f, -.0085f}, {.0040f, .0058f, .0032f}, 6, M_SKIN, skin);
  pyBall(m, place, {side * .0035f, -.0235f, -.0015f}, {.0046f, .0072f, .0068f}, 6, M_SKIN, shade(skin, 1.03f));
}

static void pyMouth(Mesh& m, const m4& xf, const PyDress& d, const PyMood& mood) {
  static const float level[12] = {-1.04f, -.80f, -.45f, -.14f, -.02f, -.01f, .01f, .02f, .14f, .45f, .80f, 1.04f}, puff[12] = {-.0006f, .0018f, .0031f, .0018f, -.0010f, -.0012f, -.0012f, -.0010f, .0014f, .0026f, .0015f, -.0006f}, tone[12] = {.96f, 1, 1.10f, .84f, .34f, .30f, .30f, .32f, .72f, .90f, .96f, .98f};
  int across = d.lod ? 5 : 20;
  uint32_t skin = d.colour(LS_SKIN), lip = pyMix(skin, d.slender() ? rgb(172, 58, 62) : rgb(156, 74, 68), d.slender() ? .52f : .42f);
  PyGrid g(across + 1, 12);
  for (int j = 0; j < 12; j++)
    for (int k = 0; k <= across; k++) {
      float s = 1 - 2.f * k / across, x = s * .0285f * (1 + .16f * std::max(0.f, mood.smile) - .10f * std::max(0.f, -mood.smile)), full = powf(std::max(0.f, 1 - s * s), .62f), bow = 1 - .20f * expf(-powf(s / .13f, 2)), y = .0925f + (7.6f + 6.5f * mood.smile) * x * x;
      float part = j < 6 ? -.0092f * mood.open * full * (j < 5 ? 1 : .62f) : .0026f * mood.open * full * (j > 6 ? 1 : -1.3f);
      v3 p = pyFaceAt(x, y + level[j] * full * (level[j] > 0 ? .0078f * bow : .0092f) + part);
      bool edge = j == 0 || j == 11, inside = mood.open > 0 && j > 3 && j < 8;
      p.z -= .0006f + (inside ? .0012f : puff[j]) * full;
      g.set(j, k, p, inside ? (j >= 6 && fabsf(s) < .78f ? rgb(220, 208, 190) : rgb(74, 26, 26)) : edge ? pyMix(skin, lip, .45f) : shade(lip, tone[j]), inside ? .8f : j == 5 || j == 6 ? .5f : 1);
    }
  pyStitch(m, xf, g, M_SKIN, false);
}

static void pyFreckles(Mesh& m, const m4& xf, const PyDress& d) {
  Rng r{977};
  uint32_t tint = pyMix(d.colour(LS_SKIN), shade(d.colour(LS_SKIN), .62f), .7f);
  for (int i = 0; i < (d.lod ? 18 : 70); i++) {
    float x = (r.f() + r.f() - 1) * .056f, y = .133f + (r.f() + r.f() - 1) * .022f, size = r.r(.0005f, .0011f);
    uint32_t first = (uint32_t)m.v.size();
    for (int k = 0; k < 5; k++) {
      v3 p = pyFaceAt(x + size * cosf(k * 2 * PI / 5), y + size * sinf(k * 2 * PI / 5));
      m.vert(mulP(xf, p - v3{0, 0, .0004f}), norm(mulD(xf, norm(v3{x * 9, 0, -1}))), M_SKIN, tint, {0, 0});
    }
    for (int k = 1; k < 4; k++) m.tri(first, first + k + 1, first + k);
  }
}

static void pyHairCap(Mesh& m, const m4& xf, const PyDress& d, float top, float sides, float rough, float curl) {
  bool curly = d.pick(LS_HAIR) == HAIR_CURLY;
  int columns = d.lod ? 14 : curly ? 26 : 34, rows = d.lod ? 7 : curly ? 9 : 12;
  bool pressed = d.pick(LS_HAT) && d.pick(LS_HAT) != HAT_HEADPHONES && d.pick(LS_HAT) != HAT_HEADBAND;
  uint32_t hair = d.colour(LS_HAIRCOL);
  PyGrid g(columns + 1, rows + 1);
  for (int j = 0; j <= rows; j++) {
    for (int k = 0; k <= columns; k++) {
      float a = PI / 2 + 2 * PI * (k % columns) / columns, cs = cosf(a), sn = sinf(a), turn = fabsf(wrapPi(a - PI / 2)), line = pyHairline(turn), t = (float)j / rows;
      float y = lerp(line - .006f, .278f, .28f * t + .72f * (1 - powf(std::max(0.f, 1 - t), 1.6f)));
      PyRing r = pySkullAt(y);
      float strand = pyVn(a * 11 + 40 + 2 * sinf(y * 30), y * 9) - .5f, lock = 1 - fabsf(sinf(a * curl + 2.2f * sinf(y * 24 + a) + 7 * y)), clump = .55f * (pyVn(a * curl + 9, y * curl * 11 + 5) - .4f) + .62f * (sqrtf(lock) - .55f);
      float depth = lerp(sides, top, smoothstep(.165f, .245f, y));
      if (pressed) depth = std::min(depth, y > .185f ? .0015f : .012f);
      float edge = smoothstep(line - .005f, line + .014f, y), lift = lerp(-.0055f, depth + strand * std::min(.006f, depth * .5f) + clump * rough * (pressed ? .3f : 1), edge);
      v3 n = norm(v3{cs / r.rx, (y - .17f) * 90 * smoothstep(.16f, .26f, y) + .001f, -sn / (sn > 0 ? r.front : r.back)});
      v3 p = v3{r.rx * cs, y, -(sn > 0 ? r.front : r.back) * sn} + n * lift;
      uint32_t c = shade(hair, .60f + .80f * (strand + .5f) + .25f * clump);
      if (depth < .003f) c = pyMix(d.colour(LS_SKIN), c, .72f * edge);
      g.set(j, k, p, c, .70f + .3f * smoothstep(-.3f, .4f, strand + clump * rough * 60));
    }
  }
  pyStitch(m, xf, g, top < .003f ? M_SKIN : M_HAIR, true);
}

static void pyHairCurtain(Mesh& m, const m4& xf, const PyDress& d, float bottom, float open) {
  int half = d.lod ? 7 : 18, rows = d.lod ? 4 : 12;
  uint32_t hair = d.colour(LS_HAIRCOL);
  PyGrid g(2 * half + 3, rows + 1);
  for (int j = 0; j <= rows; j++) {
    float t = (float)j / rows, y = lerp(bottom, .215f, t);
    PyRing r = pySkullAt(std::max(y, .125f));
    float low = saturate((.12f - y) / .25f);
    for (int k = 0; k < 2 * half + 2; k++) {
      bool inner = k > half;
      float s = inner ? (float)(2 * half + 1 - k) / half : (float)k / half, a = PI / 2 + open + (2 * PI - 2 * open) * s;
      float strand = pyVn(s * 34 + 11, y * 7 + 30) - .5f, wave = .006f * sinf(y * 42 + s * 9), tip = smoothstep(0, .12f, t);
      float lift = (inner ? .001f : lerp(.004f, .017f, tip)) + strand * .008f + wave, back = 1 - low * .25f, tuck = .018f * low * smoothstep(-.5f, 1, sinf(a));
      float depthZ = sinf(a) > 0 ? r.front : r.back;
      g.set(j, k, {(r.rx + lift) * cosf(a) * (1 + low * .06f), y + strand * .014f * (1 - tip), -(depthZ * back + lift - tuck) * sinf(a)}, shade(hair, (inner ? .5f : .74f) + .55f * (strand + .5f)), inner ? .5f : .78f + .4f * strand);
    }
    int last = j * g.w + 2 * half + 2;
    g.p[last] = g.p[j * g.w];
    g.tint[last] = g.tint[j * g.w];
    g.ao[last] = g.ao[j * g.w];
  }
  pyStitch(m, xf, g, M_HAIR, true);
}

static void pyLock(Mesh& m, const m4& xf, const PyDress& d, v3 a, v3 b, v3 c, float radius, float plait) {
  const int n = 13;
  v3 path[n];
  float r[n];
  for (int i = 0; i < n; i++) {
    float t = (float)i / (n - 1);
    path[i] = a * ((1 - t) * (1 - t)) + b * (2 * t * (1 - t)) + c * (t * t);
    r[i] = radius * (1 - .55f * t * t) * (1 + plait * ((i & 1) ? .22f : -.12f));
  }
  pySweep(m, xf, path, r, n, d.seg(9), M_HAIR, shade(d.colour(LS_HAIRCOL), .95f), .8f);
}

static void pyTufts(Mesh& m, const m4& xf, const PyDress& d, int count, float reach, float girth, float curl) {
  bool pressed = d.pick(LS_HAT) && d.pick(LS_HAT) != HAT_HEADPHONES && d.pick(LS_HAT) != HAT_HEADBAND;
  Rng r{4242};
  uint32_t hair = d.colour(LS_HAIRCOL);
  for (int i = 0; i < count; i++) {
    float t = (i + .5f) / count, a = PI / 2 + i * 2.39996f, turn = fabsf(wrapPi(a - PI / 2)), y = std::min(.268f, lerp(pyHairline(turn) + .010f, .270f, powf(t, .75f)));
    float swirl = r.r(-.9f, .9f), size = r.r(.78f, 1.2f), tone = r.r(.70f, 1.02f);
    if (pressed && y > .175f) continue;
    PyRing q = pySkullAt(y);
    float cs = cosf(a), sn = sinf(a), depth = sn > 0 ? q.front : q.back;
    v3 p{q.rx * cs, y, -depth * sn}, n = norm(v3{cs / q.rx, (y - .17f) * 90 * smoothstep(.16f, .26f, y) + .001f, -sn / depth}), fall = norm(v3{cs * .3f, -1, -sn * .3f + .15f}), flow = norm(fall - n * dot(fall, n)), across = cross(n, flow);
    flow = norm(flow + across * swirl);
    float L = reach * size;
    v3 b = p + n * (L * .80f) + flow * (L * .30f), c = p + n * (L * (.18f + .26f * curl)) + flow * (L * 1.15f) + across * (curl * L * .65f * swirl), path[6];
    float w[6];
    int steps = d.lod ? 3 : 5;
    for (int q = 0; q < steps; q++) {
      float u = (float)q / (steps - 1);
      path[q] = p * ((1 - u) * (1 - u)) + b * (2 * u * (1 - u)) + c * (u * u);
      w[q] = girth * size * (.80f + .9f * u - 1.52f * u * u * u);
    }
    pySweep(m, xf, path, w, steps, d.lod ? 4 : 6, M_HAIR, shade(hair, tone), .70f);
  }
}

static void pyCurl(Mesh& m, const m4& xf, v3 root, v3 n, v3 flow, float length, float coil, float turns, float width, uint32_t hair, float phase, int steps) {
  v3 across = cross(n, flow), path[12], side{};
  for (int i = 0; i < steps; i++) {
    float t = (float)i / (steps - 1), a = phase + turns * 2 * PI * t, grow = coil * smoothstep(0, .30f, t) * (1 - .30f * t);
    path[i] = root + flow * (length * (t - .18f * t * t)) + n * (grow * (1.15f + cosf(a)) + length * .30f * t * (1 - t)) + across * (grow * sinf(a) * 1.15f);
  }
  PyGrid g(5, steps);
  for (int j = 0; j < steps; j++) {
    float t = (float)j / (steps - 1), w = width * (.80f + 2.6f * t * (1 - t)) * (j == steps - 1 ? .22f : 1 - .35f * t), deep = .5f + .5f * cosf(phase + turns * 2 * PI * t);
    v3 dir = norm(path[std::min(j + 1, steps - 1)] - path[std::max(j - 1, 0)]);
    side = norm((j ? side : across) - dir * dot(j ? side : across, dir));
    v3 other = cross(dir, side);
    for (int k = 0; k < 5; k++) {
      float a = 2 * PI * (k % 4) / 4 + .5f;
      g.set(j, k, path[j] + side * (w * cosf(a)) + other * (w * .62f * sinf(a)), shade(hair, (.56f + .52f * smoothstep(0, .8f, t)) * ((k & 1) ? .90f : 1.06f)), .55f + .45f * std::max(deep, t));
    }
  }
  pyStitch(m, xf, g, M_HAIR, true);
}

static void pyCurls(Mesh& m, const m4& xf, const PyDress& d) {
  bool pressed = d.pick(LS_HAT) && d.pick(LS_HAT) != HAT_HEADPHONES && d.pick(LS_HAT) != HAT_HEADBAND;
  Rng r{4242};
  uint32_t hair = pyMix(d.colour(LS_HAIRCOL), shade(d.colour(LS_HAIRCOL), .8f), .6f);
  const int count = 140;
  for (int i = 0; i < count + 9; i++) {
    bool stray = i >= count;
    float t = stray ? r.r(.15f, 1) : (i + .5f) / count, a = PI / 2 + i * 2.39996f, turn = fabsf(wrapPi(a - PI / 2)), low = pyHairline(turn), y = std::min(.270f, lerp(low + .004f, .274f, powf(t, .53f)));
    float swirl = r.r(-1, 1), size = r.r(.80f, 1.25f), tone = r.r(.78f, 1.12f), start = r.r(0, 6.28f);
    if (pressed && y > .175f) continue;
    PyRing q = pySkullAt(y);
    float cs = cosf(a), sn = sinf(a), depth = sn > 0 ? q.front : q.back, top = smoothstep(.17f, .25f, y);
    v3 p{q.rx * cs, y, -depth * sn}, n = norm(v3{cs / q.rx, (y - .17f) * 90 * smoothstep(.16f, .26f, y) + .001f, -sn / depth}), fall = norm(v3{cs * .3f, -1, -sn * .3f - .35f * top * (sn > 0)}), flow = norm(fall - n * dot(fall, n));
    flow = norm(flow + cross(n, flow) * swirl * (.30f + .35f * top));
    if (stray) {
      v3 mid = p + n * (.027f * size + .008f * top) + flow * .012f, tip = mid - n * .004f + flow * (.018f * size) + cross(n, flow) * (.014f * swirl), path[4] = {p + n * .012f, lerp(p, mid, .7f) + n * .008f, mid, tip};
      const float w[4] = {.0011f, .0011f, .0010f, .0006f};
      pySweep(m, xf, path, w, 4, 3, M_HAIR, shade(hair, 1.15f));
      continue;
    }
    float nape = smoothstep(.13f, .08f, y);
    pyCurl(m, xf, p + n * lerp(.010f, .002f, nape), n, flow, lerp(.048f, .032f, nape) * size, lerp(.0092f, .0042f, nape) * size * lerp(.85f, 1.25f, top), lerp(1.05f, .60f, nape) * (swirl < 0 ? -1 : 1), lerp(.0092f, .0068f, nape) * size, shade(hair, tone), start, nape > .5f ? 5 : 6);
  }
}

static void pyHair(Mesh& m, const m4& xf, const PyDress& d) {
  int style = d.pick(LS_HAIR);
  switch (style) {
    case HAIR_BALD: return;
    case HAIR_BUZZ: pyHairCap(m, xf, d, .0022f, .0016f, 0, 8); return;
    case HAIR_SHORT: pyHairCap(m, xf, d, .016f, .0062f, .010f, 5); pyTufts(m, xf, d, d.lod ? 5 : 26, .036f, .0150f, .3f); return;
    case HAIR_CURLY:
      if (d.lod) pyHairCap(m, xf, d, .024f, .013f, .016f, 6), pyTufts(m, xf, d, 7, .044f, .0215f, 1.0f);
      else pyHairCap(m, xf, d, .022f, .012f, .014f, 9), pyCurls(m, xf, d);
      return;
    case HAIR_AFRO: pyHairCap(m, xf, d, .064f, .054f, .018f, 9); return;
    case HAIR_BOB: pyHairCap(m, xf, d, .018f, .014f, .008f, 4); pyHairCurtain(m, xf, d, .035f, 1.02f); return;
    case HAIR_LONG: pyHairCap(m, xf, d, .018f, .014f, .008f, 4); pyHairCurtain(m, xf, d, -.155f, 1.05f); return;
    default: pyHairCap(m, xf, d, .012f, .008f, .006f, 4);
  }
  if (style == HAIR_PONYTAIL) pyLock(m, xf, d, {0, .225f, .088f}, {0, .245f, .215f}, {0, -.03f, .170f}, .034f, 0);
  if (style == HAIR_BUN) pyBall(m, xf, {0, .278f, .072f}, {.050f, .044f, .048f}, d.seg(16), M_HAIR, d.colour(LS_HAIRCOL));
  if (style == HAIR_BRAIDS)
    for (float s : {-1.f, 1.f}) pyLock(m, xf, d, {s * .060f, .105f, .040f}, {s * .112f, .0f, .010f}, {s * .092f, -.150f, -.152f}, .0225f, 1);
}

static void pyHat(Mesh& m, const m4& xf, const PyDress& d) {
  uint32_t c = d.colour(LS_HATCOL);
  int seg = d.seg(32);
  float fine = d.spacing(.010f);
  switch (d.pick(LS_HAT)) {
    case HAT_BEANIE: {
      const PyRing crown[] = {{.196f, .080f, .096f, .106f}, {.200f, .0855f, .1015f, .112f}, {.236f, .0855f, .101f, .113f}, {.243f, .081f, .095f, .107f}, {.268f, .073f, .083f, .098f}, {.296f, .050f, .056f, .072f}, {.311f, .022f, .026f, .034f}, {.314f, .002f, .002f, .002f}};
      pyLoft(m, xf, crown, 8, fine, d.lod ? seg : 48, M_CLOTH, 1, [&](float a, float y, v3) {
        float rib = cosf(a * 28), k = y < .241f ? 1.f : .6f;
        return PySurface{rib * .0011f * k, shade(c, (y < .241f ? 1.f : .93f) + .08f * rib), .86f + .14f * rib};
      });
      return;
    }
    case HAT_CAP: {
      const PyRing crown[] = {{.198f, .078f, .092f, .104f}, {.206f, .0815f, .096f, .108f}, {.235f, .080f, .094f, .104f}, {.268f, .064f, .076f, .084f}, {.290f, .034f, .042f, .046f}, {.297f, .002f, .002f, .002f}};
      pyLoft(m, xf, crown, 6, fine, seg, M_CLOTH, 1, [&](float a, float, v3) {
        float seam = powf(fabsf(cosf(a * 3)), 40);
        return PySurface{-seam * .0008f, shade(c, 1 - .22f * seam), 1};
      });
      pyBall(m, xf, {0, .297f, 0}, {.007f, .004f, .007f}, 8, M_CLOTH, shade(c, .85f));
      int across = d.lod ? 5 : 12;
      PyGrid brim(across + 1, 7);
      for (int j = 0; j < 7; j++)
        for (int k = 0; k <= across; k++) {
          static const float out[7] = {0, .5f, .96f, 1, .96f, .5f, 0};
          float s = 2.f * k / across - 1, a = PI / 2 + s * 1.12f, o = out[j] * .072f * powf(std::max(0.f, cosf(s * 1.45f)), .55f), droop = -.014f * s * s - .010f * out[j] + (j < 3 ? -.0035f : j > 3 ? .0f : -.0018f);
          brim.set(j, k, {(.0800f + o * .25f) * cosf(a), .2075f + droop, -.094f * sinf(a) - o}, shade(c, j < 3 ? .6f : .92f));
        }
      pyStitch(m, xf, brim, M_CLOTH, false);
      return;
    }
    case HAT_BUCKET: {
      const PyRing crown[] = {{.176f, .124f, .140f, .150f}, {.181f, .125f, .141f, .151f}, {.212f, .089f, .103f, .114f}, {.216f, .084f, .098f, .110f}, {.275f, .073f, .086f, .096f}, {.284f, .064f, .076f, .086f}, {.286f, .002f, .002f, .002f}};
      pyLoft(m, xf, crown, 7, fine, seg, M_CLOTH, 1, [&](float, float y, v3) {
        float stitch = y < .21f ? .5f + .5f * cosf(y * 900) : 1;
        return PySurface{0, shade(c, .86f + .14f * stitch), 1};
      });
      const PyRing under[] = {{.209f, .070f, .080f, .092f}, {.176f, .1235f, .1395f, .1495f}};
      pyLoft(m, xf, under, 2, .04f, seg, M_CLOTH, shade(c, .5f));
      return;
    }
    case HAT_HELMET: {
      const PyRing shell[] = {{.172f, .086f, .094f, .116f}, {.176f, .094f, .108f, .126f}, {.205f, .099f, .117f, .131f}, {.245f, .094f, .109f, .124f}, {.283f, .070f, .080f, .094f}, {.303f, .034f, .040f, .048f}, {.308f, .002f, .002f, .002f}};
      pyLoft(m, xf, shell, 7, fine, seg, M_CARPAINT, c);
      for (int i = -1; i <= 1; i++)
        for (float z : {-.045f, .025f}) pyBall(m, xf, {i * .032f, .3025f - abs(i) * .009f - (z < 0 ? .006f : 0), z}, {.006f, .003f, .013f}, 8, M_FLAT, rgb(18, 18, 20));
      for (float s : {-1.f, 1.f}) {
        const v3 strap[] = {{s * .082f, .180f, -.012f}, {s * .073f, .110f, -.012f}, {s * .052f, .045f, -.034f}, {0, .026f, -.052f}};
        const float w[] = {.0075f, .0075f, .0075f, .0075f};
        pySweep(m, xf, strap, w, 4, 6, M_CLOTH, rgb(28, 28, 31), .3f);
      }
      return;
    }
    case HAT_HEADBAND: {
      float puff = d.pick(LS_HAIR) == HAIR_AFRO ? .02f : .008f;
      const PyRing band[] = {{.198f, .074f + puff * .4f, .089f + puff * .4f, .100f + puff}, {.201f, .077f + puff, .091f + puff, .103f + puff}, {.224f, .077f + puff, .090f + puff, .103f + puff}, {.227f, .073f + puff * .4f, .087f + puff * .4f, .099f + puff}};
      pyLoft(m, xf, band, 4, .008f, seg, M_CLOTH, c);
      return;
    }
    case HAT_HEADPHONES: {
      v3 arc[15];
      float w[15];
      float lift = d.pick(LS_HAIR) == HAIR_AFRO ? .050f : d.pick(LS_HAIR) == HAIR_CURLY ? .024f : .013f;
      for (int i = 0; i < 15; i++) {
        float a = PI * i / 14;
        arc[i] = {(.084f + lift * .4f) * cosf(a), .165f + (.116f + lift) * sinf(a), .006f};
        w[i] = .0048f;
      }
      pySweep(m, xf, arc, w, 15, 6, M_FLAT, shade(c, .8f), 2.4f);
      for (float s : {-1.f, 1.f}) {
        pyBall(m, xf, {s * .083f, .152f, .010f}, {.014f, .046f, .040f}, d.seg(18), M_CLOTH, rgb(26, 26, 29));
        pyBall(m, xf, {s * .095f, .154f, .010f}, {.014f, .040f, .035f}, d.seg(18), M_CARPAINT, c);
      }
      return;
    }
  }
}

static void pyEyewear(Mesh& m, const m4& xf, const PyDress& d) {
  int kind = d.pick(LS_EYEWEAR);
  if (!kind) return;
  bool round = kind == 2, dark = kind == 3;
  uint32_t frame = round ? rgb(150, 122, 74) : rgb(26, 23, 22);
  float rx = round ? .0240f : .0265f, ry = round ? .0230f : .0205f, z = -.0965f, thick = round ? .0015f : .0026f;
  int n = d.lod ? 11 : 25;
  for (float s : {-1.f, 1.f}) {
    v3 loop[25];
    float w[25];
    PyGrid lens(n, 2);
    for (int i = 0; i < n; i++) {
      float a = 2 * PI * (i % (n - 1)) / (n - 1), q = round ? 1 : .80f, cs = cosf(a), sn = sinf(a);
      float x = rx * powf(fabsf(cs), q) * (cs < 0 ? -1.f : 1.f), y = ry * powf(fabsf(sn), q) * (sn < 0 ? -1.f : 1.f);
      loop[i] = {s * .0325f + x, .156f + y, z + .16f * fabsf(s * .0325f + x) - .003f};
      w[i] = thick;
      lens.set(0, i, {s * .0325f, .156f, z + .16f * .0325f - .005f}, rgb(20, 20, 22));
      lens.set(1, i, loop[i], rgb(34, 32, 30));
    }
    pySweep(m, xf, loop, w, n, d.lod ? 3 : 5, round ? M_CHROME : M_CARPAINT, frame);
    if (dark) pyStitch(m, xf, lens, M_CARGLASS, true);
    const v3 temple[] = {{s * .0565f, .163f, z + .009f}, {s * .0735f, .166f, -.055f}, {s * .0765f, .165f, .004f}, {s * .0735f, .150f, .022f}};
    const float tw[] = {thick * 1.1f, thick * 1.1f, thick, thick};
    pySweep(m, xf, temple, tw, 4, 4, round ? M_CHROME : M_CARPAINT, frame);
  }
  pyRod(m, xf, {-.0095f, .160f, z - .002f}, {.0095f, .160f, z - .002f}, thick, thick, 5, round ? M_CHROME : M_CARPAINT, frame);
}

static void pyMane(Mesh& m, const m4& xf, const PyDress& d) {
  const PyHeadMap& H = pyHeads[d.head];
  if (H.h.empty()) return;
  int step = d.lod == 2 ? 4 : 1, columns = pyManeW / step, rows = pyManeH / step, hat = d.pick(LS_HAT), mane = pyFaces[d.head].mane;
  bool pressed = hat && hat != HAT_HEADPHONES && hat != HAT_HEADBAND && mane != MN_VEIL;
  float rim = hat == HAT_HELMET || hat == HAT_BUCKET ? .172f : .197f;
  uint32_t hair = mane == MN_VEIL ? d.colour(LS_HATCOL) : d.colour(LS_HAIRCOL);
  PyGrid g(columns + 1, rows + 1);
  std::vector<uint8_t> hidden((columns + 1) * (rows + 1));
  for (int j = 0; j <= rows; j++)
    for (int k = 0; k <= columns; k++) {
      int at = j * step * (pyManeW + 1) + k * step;
      float r = H.h[at], open = H.hao[at] / 255.f;
      bool bare = r <= 0;
      v3 dir = pyManeDir((float)(k % columns) / columns, (float)j / rows), p = pyManeO + dir * fabsf(r);
      if (pressed && p.y > rim) bare = true, p = pyManeO + dir * .055f;
      hidden[j * (columns + 1) + k] = bare;
      float strand = mane == MN_VEIL ? .5f : pyVn(k * step * 1.7f + 9, j * step * .45f + 40);
      g.set(j, k, p, shade(hair, (.62f + .46f * open) * (.80f + .42f * strand)), open);
    }
  size_t first = m.v.size(), start = m.i.size(), keep = start;
  pyStitch(m, xf, g, mane == MN_VEIL ? M_CLOTH : M_HAIR, true);
  for (size_t i = start; i < m.i.size(); i += 3) {
    if (hidden[m.i[i] - first] && hidden[m.i[i + 1] - first] && hidden[m.i[i + 2] - first]) continue;
    for (int k = 0; k < 3; k++) m.i[keep++] = m.i[i + k];
  }
  m.i.resize(keep);
  if (mane != MN_BRAIDS) return;
  for (float q : {-1.f, 1.f}) for (int i = 0; i < 6; i++) pyBall(m, xf, {q * (.074f + .003f * i), .100f - .036f * i, .014f - .010f * i}, {.019f, .024f, .019f}, 6, M_HAIR, shade(hair, i & 1 ? .85f : 1));
}

static void pyHead(Mesh& m, const m4& xf, const PyDress& d) {
  pyUseHead(d.head);
  pyHeadSkin(m, xf, d);
  if (d.lod) pyMouth(m, xf, d, pyMoods[MOOD_CALM]);
  if (d.pick(LS_FACE) == FACE_FRECKLES) pyFreckles(m, xf, d);
  for (float s : {-1.f, 1.f}) {
    pyEye(m, xf, d, s);
    if (d.lod) pyBrow(m, xf, d, s, pyMoods[MOOD_CALM]);
    if (pyFaces[d.head].mane != MN_VEIL) pyEar(m, xf, d, s);
  }
  if (d.crowd) pyMane(m, xf, d);
  else pyHair(m, xf, d);
  pyHat(m, xf, d);
  pyEyewear(m, xf, d);
}

static v3 pyOn(const PyRing* r, int n, float a, float y, float lift, float roundness = .92f) {
  int j = 1;
  while (j < n - 2 && r[j + 1].y < y) j++;
  PyRing c = pyRingAt(r, n, j, saturate((y - r[j].y) / (r[j + 1].y - r[j].y)));
  float cs = cosf(a), sn = sinf(a), square = powf(powf(fabsf(cs), 2 / roundness) + powf(fabsf(sn), 2 / roundness), -roundness * .5f);
  cs *= square, sn *= square;
  return {c.x + (c.rx + lift) * cs, y, c.z - ((sn > 0 ? c.front : c.back) + lift) * sn};
}

template <class At>
static void pySlab(Mesh& m, const m4& xf, int columns, int rows, uint8_t mat, uint32_t tint, float thick, At at) {
  PyGrid g(columns + 3, rows + 3);
  for (int j = 0; j < g.h; j++)
    for (int k = 0; k < g.w; k++) {
      float u = saturate((k - 1.f) / columns), v = saturate((j - 1.f) / rows);
      bool under = !j || !k || j == g.h - 1 || k == g.w - 1;
      float rim = std::min(std::min(u, 1 - u) * columns, std::min(v, 1 - v) * rows);
      g.set(j, k, at(u, v, under ? 0.f : thick), shade(tint, under ? .55f : rim < .5f ? 1.10f : 1 - .05f * pyVn(u * 9 + 7, v * 9 + 3)), under ? .45f : 1);
    }
  pyStitch(m, xf, g, mat, false);
}

template <class At>
static void pyThread(Mesh& m, const m4& xf, float length, uint32_t tint, At at) {
  int n = std::max(2, (int)(length / .0150f));
  for (int i = 0; i < n; i++) {
    v3 a = at((i + .18f) / n), b = at((i + .82f) / n), out = norm(v3{a.x, 0, a.z * 1.6f}), w = norm(cross(b - a, out)) * .0013f;
    uint32_t first = (uint32_t)m.v.size();
    for (v3 p : {a - w, b - w, b + w, a + w}) m.vert(mulP(xf, p + out * .0011f), norm(mulD(xf, out)), M_CLOTH, tint, {0, 0});
    bool turned = dot(cross(b - a, w), out) < 0;
    m.tri(first, first + (turned ? 2 : 1), first + (turned ? 1 : 2));
    m.tri(first, first + (turned ? 3 : 2), first + (turned ? 2 : 3));
  }
}

static void pyButton(Mesh& m, const m4& xf, v3 p, v3 out, float size = .0105f) {
  v3 side = norm(cross(fabsf(out.y) > .8f ? v3{1, 0, 0} : v3{0, 1, 0}, out)), up = cross(out, side);
  uint32_t horn = rgb(70, 42, 26);
  PyGrid g(9, 4);
  for (int j = 0; j < 4; j++)
    for (int k = 0; k < 9; k++) {
      static const float ring[4] = {1.f, .92f, .66f, .02f}, high[4] = {-.002f, .0050f, .0036f, .0030f}, tone[4] = {.6f, 1.5f, .85f, .7f};
      float a = 2 * PI * (k % 8) / 8;
      g.set(j, k, p + side * (size * ring[j] * cosf(a)) + up * (size * ring[j] * sinf(a)) + out * high[j], shade(horn, tone[j]), 1);
    }
  pyStitch(m, xf, g, M_FLAT, true);
}

static float pyCrush(float a, float y, float centre, float spread) {
  float q = (y - centre) / spread, w = fabsf(sinf(y * 74 + 1.25f * cosf(a) + .7f * sinf(2 * a + centre * 9)));
  return expf(-q * q) * (.62f - 1.25f * sqrtf(w) + .30f * pyVn(cosf(a) * 2 + 9, y * 20 + 9));
}

static uint32_t pyCoatTint(const PyDress& d) { return pyMix(shade(d.colour(LS_TOPCOL), .86f), rgb(120, 84, 40), .16f); }

static void pyCoatTrim(Mesh& m, const m4& xf, const PyDress& d, const PyRing* r, int n) {
  uint32_t c = pyCoatTint(d), thread = pyMix(c, rgb(250, 226, 170), .45f);
  auto capeEdge = [](float u) { return .318f - .030f * sinf(PI * u) + .012f * powf(fabsf(2 * u - 1), 4); };
  auto cape = [&](float u, float v, float lift) {
    float a = lerp(PI - .30f, 2 * PI + .30f, u), y = lerp(capeEdge(u), .506f, v);
    return pyOn(r, n, a, y, .003f + lift * (1 + 1.6f * powf(1 - v, 3)) + .0030f * sinf(a * 9) * (1 - v));
  };
  pySlab(m, xf, 20, 5, M_CLOTH, c, .0085f, cape);
  for (float inset : {.05f, .11f}) pyThread(m, xf, .50f, thread, [&](float t) { return cape(lerp(.03f, .97f, t), inset, .0095f); });
  pyThread(m, xf, .24f, thread, [&](float t) { return pyOn(r, n, 1.5f * PI + .035f, lerp(.095f, .275f, t), .004f); });
  for (float s : {-1.f, 1.f}) {
    auto lapel = [&](float u, float v, float lift) {
      float y = lerp(.205f, .500f, v), a0 = PI / 2 - s * lerp(.02f, .30f, v), wide = lerp(.02f, .56f, powf(v, .8f)) * (v > .82f ? 1.12f : 1);
      return pyOn(r, n, a0 - s * wide * (s > 0 ? 1 - u : u), y, .004f + lift + .006f * sinf(PI * u));
    };
    pySlab(m, xf, 5, 8, M_CLOTH, shade(c, 1.04f), .008f, [&](float u, float v, float lift) { return lapel(u, v, lift); });
    pyThread(m, xf, .30f, thread, [&](float t) { return lapel(s > 0 ? .14f : .86f, lerp(.05f, .95f, t), .010f); });
    for (float y : {.115f, .175f, .235f}) {
      float a = PI / 2 - s * lerp(.34f, .42f, (y - .1f) / .15f);
      v3 p = pyOn(r, n, a, y, .006f);
      pyButton(m, xf, p, norm(v3{p.x * .6f, 0, p.z}), .0115f);
    }
    auto strap = [&](float u, float v, float lift) {
      float x = lerp(.098f, .196f, u), z = lerp(-.024f, .024f, v) * (u > .92f ? .8f : 1);
      return v3{s * x, .518f - .84f * (x - .098f) + 2.4f * (x - .098f) * (x - .098f) - 5 * z * z + lift, z + .004f};
    };
    pySlab(m, xf, 6, 3, M_CLOTH, shade(c, .96f), .010f, [&](float u, float v, float lift) { return strap(u, s > 0 ? 1 - v : v, lift); });
    pyButton(m, xf, strap(.16f, .5f, .012f), {0, 1, 0}, .008f);
  }
  auto collar = [&](float u, float v, float lift) {
    float a = lerp(PI / 2 + .62f, PI / 2 + 2 * PI - .62f, u), back = .5f - .5f * cosf(2 * PI * u), y = lerp(.488f, lerp(.540f, .574f, back), v), out = lerp(.098f, .117f + .010f * back, v) + lift + .003f * sinf(a * 5) * v;
    return v3{out * cosf(a) * 1.03f, y, .008f - out * sinf(a)};
  };
  pySlab(m, xf, 20, 3, M_CLOTH, shade(c, .97f), .010f, collar);
  pySlab(m, xf, 18, 2, M_CLOTH, shade(c, .72f), .0f, [&](float u, float v, float) { return collar(1 - u, v, -.001f); });
  for (float inset : {.80f, .16f}) pyThread(m, xf, .50f, thread, [&](float t) { return collar(lerp(.03f, .97f, t), inset, .0112f); });
  auto belt = [&](float y, float lift) { return [=](float u, float v, float thick) { return pyOn(r, n, PI / 2 + 2 * PI * u, y + .046f * (v - .5f), lift + thick); }; };
  pySlab(m, xf, 32, 1, M_CLOTH, shade(c, .90f), .007f, belt(.058f, .013f));
  auto half = [&](float u, float v, float lift) {
    float point = std::max(0.f, fabsf(2 * u - 1) - .88f) / .12f;
    return pyOn(r, n, lerp(PI + .42f, 2 * PI - .42f, u), .060f + .058f * (v - .5f) * (1 - .55f * point), .019f + lift);
  };
  pySlab(m, xf, 16, 3, M_CLOTH, shade(c, 1.05f), .009f, half);
  for (float v : {.14f, .86f}) pyThread(m, xf, .30f, thread, [&](float t) { return half(lerp(.07f, .93f, t), v, .010f); });
  for (float u : {.24f, .76f}) {
    v3 p = half(u, .5f, .009f);
    pyButton(m, xf, p, norm(v3{p.x * .5f, 0, p.z}), .0135f);
  }
  v3 buckle = pyOn(r, n, PI / 2, .058f, .024f);
  for (float s : {-1.f, 1.f}) {
    pyRod(m, xf, buckle + v3{s * .024f, -.027f, 0}, buckle + v3{s * .024f, .027f, 0}, .0036f, .0036f, 5, M_CHROME, rgb(150, 104, 52));
    pyRod(m, xf, buckle + v3{-.024f, s * .027f, 0}, buckle + v3{.024f, s * .027f, 0}, .0036f, .0036f, 5, M_CHROME, rgb(150, 104, 52));
  }
}

enum PyGarb : uint16_t { GB_SKIRT = 1, GB_LONG = 2, GB_SUIT = 4, GB_DUNGAREES = 8, GB_VEST = 16, GB_FAN = 32, GB_APRON = 64 };
enum PyHold : uint8_t { HO_NONE, HO_COFFEE, HO_PHONE, HO_BOOK, HO_BREAD, HO_BAG, HO_CASE, HO_CANE, HO_BALLOON };
struct PyShape { float wide, tall, old, belly, head, limp, bounce; };
struct PyCast { uint8_t head, skin, hair, top, topCol, legs, legsCol, shoes, shoesCol, hat, hatCol, eyewear, bag, bagCol, slender; uint16_t garb; uint8_t hold; PyShape shape; };
static const int pyCastN = 32;
static const PyCast pyCasts[pyCastN] = {
  {0, 1, 7, TOP_DENIM, 1, LEGS_CHINOS, 1, SHOES_BOOT, 8, HAT_NONE, 0, 1, BAG_NONE, 0, 0, GB_SUIT, HO_CASE, {.92f, 1.08f, .15f, 0, 1.04f, 0, 0}},
  {1, 1, 6, TOP_RAIN, 9, LEGS_LEGGINGS, 0, SHOES_BOOT, 10, HAT_NONE, 10, 0, BAG_MESSENGER, 8, 1, 0, HO_COFFEE, {.95f, 1.02f, 0, 0, 1.08f, 0, .3f}},
  {2, 2, 7, TOP_SHIRT, 6, LEGS_CHINOS, 7, SHOES_BOOT, 0, HAT_CAP, 4, 0, BAG_NONE, 0, 0, GB_DUNGAREES, HO_NONE, {1.20f, .92f, 0, .085f, 1.08f, .5f, 0}},
  {3, 5, 0, TOP_KNIT, 9, LEGS_JEANS, 5, SHOES_SNEAKER, 2, HAT_NONE, 0, 2, BAG_TOTE, 7, 1, GB_SKIRT, HO_BOOK, {.96f, 1.0f, 0, 0, 1.07f, 0, .4f}},
  {4, 0, 8, TOP_RAIN, 4, LEGS_CHINOS, 0, SHOES_BOOT, 8, HAT_BUCKET, 4, 2, BAG_NONE, 0, 0, GB_LONG, HO_CANE, {.88f, 1.03f, .75f, 0, 1.06f, .8f, 0}},
  {5, 7, 0, TOP_PUFFER, 10, LEGS_JOGGERS, 0, SHOES_HIGHTOP, 2, HAT_HEADPHONES, 9, 0, BAG_NONE, 0, 0, 0, HO_NONE, {1.12f, 1.05f, 0, 0, 1.0f, 0, 1.0f}},
  {6, 6, 0, TOP_DENIM, 6, LEGS_CARGO, 4, SHOES_BOOT, 9, HAT_NONE, 9, 0, BAG_BACKPACK, 8, 1, 0, HO_PHONE, {1.0f, .98f, 0, 0, 1.04f, 0, .5f}},
  {7, 1, 8, TOP_RAIN, 11, LEGS_LEGGINGS, 1, SHOES_BOOT, 0, HAT_NONE, 10, 2, BAG_NONE, 0, 1, GB_SKIRT, HO_BAG, {1.14f, .88f, .55f, .045f, 1.10f, .5f, 0}},
  {8, 2, 2, TOP_HOODIE, 3, LEGS_JEANS, 5, SHOES_SKATE, 0, HAT_NONE, 0, 0, BAG_BACKPACK, 0, 0, 0, HO_NONE, {1.0f, 1.03f, 0, 0, 1.03f, 0, .6f}},
  {9, 2, 4, TOP_PUFFER, 8, LEGS_JEANS, 5, SHOES_RUNNER, 9, HAT_BEANIE, 9, 0, BAG_BACKPACK, 6, 0, 0, HO_BALLOON, {.80f, .72f, 0, 0, 1.22f, 0, 1.2f}},
  {10, 2, 9, TOP_DENIM, 0, LEGS_JEANS, 0, SHOES_BOOT, 10, HAT_NONE, 0, 0, BAG_FANNY, 0, 1, 0, HO_NONE, {.92f, 1.05f, 0, 0, 1.04f, 0, .4f}},
  {11, 3, 8, TOP_KNIT, 10, LEGS_CHINOS, 7, SHOES_BOOT, 8, HAT_NONE, 0, 1, BAG_NONE, 0, 0, 0, HO_CANE, {1.02f, .93f, .9f, .040f, 1.08f, 1.0f, 0}},
  {12, 2, 0, TOP_RAIN, 7, LEGS_CHINOS, 0, SHOES_SNEAKER, 2, HAT_NONE, 3, 2, BAG_TOTE, 2, 1, GB_LONG, HO_PHONE, {.93f, .97f, 0, 0, 1.06f, 0, .2f}},
  {13, 6, 0, TOP_SHIRT, 9, LEGS_CHINOS, 4, SHOES_SNEAKER, 2, HAT_HEADBAND, 8, 3, BAG_MESSENGER, 4, 0, 0, HO_NONE, {.95f, 1.08f, 0, 0, 1.02f, 0, .8f}},
  {14, 3, 1, TOP_RAIN, 3, LEGS_CHINOS, 0, SHOES_SNEAKER, 2, HAT_NONE, 5, 0, BAG_TOTE, 9, 1, GB_LONG, HO_COFFEE, {.97f, .98f, 0, 0, 1.05f, 0, .2f}},
  {15, 4, 0, TOP_KNIT, 4, LEGS_JEANS, 5, SHOES_BOOT, 8, HAT_NONE, 0, 1, BAG_NONE, 0, 0, GB_APRON, HO_BREAD, {1.14f, .97f, 0, .060f, 1.05f, 0, .1f}},
  {2, 1, 2, TOP_HOODIE, 1, LEGS_CARGO, 1, SHOES_BOOT, 0, HAT_HELMET, 9, 0, BAG_NONE, 0, 0, GB_VEST, HO_NONE, {1.16f, .98f, 0, .055f, 1.03f, 0, 0}},
  {8, 3, 0, TOP_DENIM, 5, LEGS_CHINOS, 5, SHOES_BOOT, 0, HAT_NONE, 0, 0, BAG_NONE, 0, 0, GB_SUIT, HO_PHONE, {1.02f, 1.04f, 0, 0, 1.02f, 0, .1f}},
  {1, 3, 1, TOP_DENIM, 10, LEGS_LEGGINGS, 0, SHOES_BOOT, 0, HAT_NONE, 0, 1, BAG_MESSENGER, 0, 1, GB_SUIT | GB_SKIRT, HO_CASE, {.93f, 1.0f, 0, 0, 1.06f, 0, .1f}},
  {0, 2, 1, TOP_PUFFER, 4, LEGS_JEANS, 5, SHOES_RUNNER, 1, HAT_BEANIE, 10, 0, BAG_NONE, 0, 0, GB_FAN, HO_NONE, {1.10f, 1.0f, 0, .040f, 1.04f, 0, .4f}},
  {12, 0, 5, TOP_HOODIE, 11, LEGS_LEGGINGS, 0, SHOES_RUNNER, 9, HAT_HEADPHONES, 2, 0, BAG_FANNY, 9, 1, 0, HO_NONE, {.90f, 1.03f, 0, 0, 1.05f, 0, .9f}},
  {4, 1, 3, TOP_SHIRT, 2, LEGS_CHINOS, 1, SHOES_BOOT, 8, HAT_NONE, 0, 2, BAG_MESSENGER, 8, 0, 0, HO_BOOK, {.84f, 1.10f, .25f, 0, 1.03f, 0, 0}},
  {6, 7, 0, TOP_RAIN, 8, LEGS_CHINOS, 9, SHOES_HIGHTOP, 9, HAT_NONE, 9, 2, BAG_TOTE, 9, 1, GB_SKIRT, HO_NONE, {1.10f, .97f, 0, .020f, 1.03f, 0, .5f}},
  {9, 6, 0, TOP_HOODIE, 9, LEGS_JOGGERS, 1, SHOES_SNEAKER, 8, HAT_NONE, 0, 2, BAG_BACKPACK, 8, 1, 0, HO_NONE, {.84f, .80f, 0, 0, 1.18f, 0, 1.4f}},
  {3, 1, 4, TOP_RAIN, 5, LEGS_JEANS, 6, SHOES_BOOT, 8, HAT_BEANIE, 8, 0, BAG_TOTE, 2, 1, 0, HO_BAG, {1.02f, .99f, 0, .012f, 1.05f, 0, .2f}},
  {5, 4, 2, TOP_SHIRT, 10, LEGS_JEANS, 5, SHOES_BOOT, 8, HAT_BEANIE, 0, 0, BAG_NONE, 0, 0, GB_DUNGAREES, HO_COFFEE, {1.08f, 1.0f, 0, .020f, 1.02f, 0, .3f}},
  {10, 6, 0, TOP_RAIN, 0, LEGS_LEGGINGS, 0, SHOES_BOOT, 0, HAT_NONE, 2, 3, BAG_FANNY, 0, 1, 0, HO_NONE, {.90f, 1.08f, 0, 0, 1.02f, 0, .2f}},
  {7, 5, 7, TOP_KNIT, 5, LEGS_CHINOS, 10, SHOES_SNEAKER, 1, HAT_NONE, 0, 1, BAG_TOTE, 10, 1, GB_SKIRT, HO_NONE, {1.12f, .90f, .4f, .050f, 1.08f, .3f, 0}},
  {13, 7, 0, TOP_HOODIE, 2, LEGS_CARGO, 4, SHOES_HIGHTOP, 9, HAT_CAP, 9, 0, BAG_NONE, 0, 0, 0, HO_PHONE, {1.0f, 1.0f, 0, 0, 1.04f, 0, 1.1f}},
  {11, 1, 7, TOP_RAIN, 7, LEGS_CHINOS, 4, SHOES_BOOT, 8, HAT_BUCKET, 7, 1, BAG_NONE, 0, 0, 0, HO_BREAD, {1.10f, .92f, .5f, .060f, 1.07f, .3f, 0}},
  {14, 5, 0, TOP_DENIM, 5, LEGS_JEANS, 0, SHOES_SNEAKER, 2, HAT_NONE, 11, 2, BAG_BACKPACK, 5, 1, 0, HO_NONE, {.95f, .95f, 0, 0, 1.07f, 0, .5f}},
  {15, 2, 6, TOP_KNIT, 7, LEGS_JEANS, 1, SHOES_BOOT, 8, HAT_NONE, 0, 0, BAG_MESSENGER, 4, 0, 0, HO_COFFEE, {1.06f, 1.06f, 0, .015f, 1.02f, 0, .3f}}};

static void pyBrick(Mesh& m, const m4& xf, v3 c, v3 h, uint8_t mat, uint32_t tint) {
  auto P = [&](float x, float y, float z) { return mulP(xf, c + v3{h.x * x, h.y * y, h.z * z}); };
  m.quad(P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), mat, tint, {0, 0}, {h.x * 2, h.y * 2});
  m.quad(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), mat, tint, {0, 0}, {h.x * 2, h.y * 2});
  m.quad(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), mat, tint, {0, 0}, {h.z * 2, h.y * 2});
  m.quad(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), mat, tint, {0, 0}, {h.z * 2, h.y * 2});
  m.quad(P(1, 1, -1), P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1), mat, tint, {0, 0}, {h.x * 2, h.z * 2});
  m.quad(P(1, -1, 1), P(-1, -1, 1), P(-1, -1, -1), P(1, -1, -1), mat, tint, {0, 0}, {h.x * 2, h.z * 2});
}

// things in the right fist; the hand points along -y, and -z is up when the forearm points forward
static void pyHeld(Mesh& m, const m4& xf, int hold, int seg) {
  const v3 g{-.034f, -.104f, 0};
  uint32_t kraft = rgb(196, 158, 108), crust = rgb(206, 142, 70);
  switch (hold) {
    case HO_COFFEE: pyRod(m, xf, g + v3{0, 0, .040f}, g + v3{0, 0, -.066f}, .027f, .036f, seg, M_FLAT, rgb(238, 232, 220)); pyRod(m, xf, g + v3{0, 0, .012f}, g + v3{0, 0, -.030f}, .0325f, .0355f, seg, M_FLAT, rgb(132, 86, 52)); pyRod(m, xf, g + v3{0, 0, -.064f}, g + v3{0, 0, -.076f}, .0385f, .034f, seg, M_FLAT, rgb(46, 36, 32)); return;
    case HO_PHONE: pyBrick(m, xf * translate(g) * rotX(-.5f), {0, -.010f, -.045f}, {.036f, .005f, .074f}, M_FLAT, rgb(26, 28, 32)); pyBrick(m, xf * translate(g) * rotX(-.5f), {0, -.0035f, -.045f}, {.032f, .0015f, .068f}, M_FLAT, rgb(150, 190, 214)); return;
    case HO_BOOK: for (float q : {-1.f, 1.f}) { m4 at = xf * translate(g + v3{0, -.020f, -.030f}) * rotX(-.95f) * rotZ(q * .24f); pyBrick(m, at, {q * .062f, 0, -.012f}, {.062f, .010f, .092f}, M_FLAT, rgb(238, 230, 208)); pyBrick(m, at, {q * .064f, -.012f, -.012f}, {.066f, .003f, .097f}, M_CLOTH, rgb(150, 44, 40)); } return;
    case HO_BREAD: pyRod(m, xf, g + v3{0, 0, .13f}, g + v3{0, 0, -.12f}, .036f, .056f, seg, M_FLAT, kraft, .7f); for (float q : {-1.f, 1.f}) pyRod(m, xf, g + v3{q * .020f, 0, -.09f}, g + v3{q * .034f, .012f * q, -.31f}, .026f, .019f, seg, M_FLAT, q > 0 ? crust : shade(crust, .86f)); return;
    case HO_BAG: pyBrick(m, xf, {g.x, -.300f, 0}, {.052f, .118f, .098f}, M_FLAT, kraft); pyBrick(m, xf, {g.x - .053f, -.300f, 0}, {.0015f, .040f, .045f}, M_FLAT, rgb(160, 60, 44)); for (float q : {-1.f, 1.f}) pyRod(m, xf, {g.x, -.185f, q * .055f}, {g.x, -.100f, q * .030f}, .0042f, .0042f, 3, M_CLOTH, rgb(120, 84, 52)); pyRod(m, xf, {g.x + .012f, -.20f, .03f}, {g.x, -.09f, .10f}, .024f, .017f, seg, M_FLAT, crust); return;
    case HO_CASE: pyBrick(m, xf, {g.x, -.262f, 0}, {.040f, .118f, .182f}, M_CLOTH, rgb(104, 60, 36)); pyBrick(m, xf, {g.x, -.196f, 0}, {.0425f, .010f, .184f}, M_CLOTH, rgb(76, 42, 27)); for (float q : {-1.f, 1.f}) pyRod(m, xf, {g.x, -.150f, q * .062f}, {g.x, -.104f, q * .042f}, .007f, .007f, 4, M_CLOTH, rgb(70, 40, 26)), pyBrick(m, xf, {g.x, -.205f, q * .10f}, {.0445f, .013f, .012f}, M_CHROME, rgb(214, 176, 96)); return;
    case HO_CANE: pyRod(m, xf, g, {g.x, -.862f, -.02f}, .0105f, .0085f, 5, M_WOOD, rgb(112, 66, 36)); pyRod(m, xf, g + v3{0, .004f, .030f}, g + v3{0, .010f, -.066f}, .013f, .011f, 5, M_WOOD, rgb(132, 80, 44)); pyRod(m, xf, {g.x, -.835f, -.019f}, {g.x, -.872f, -.02f}, .0125f, .0125f, 5, M_RUBBER, rgb(34, 32, 32)); return;
    case HO_BALLOON: pyRod(m, xf, g, {.075f, 1.06f, .02f}, .0022f, .0022f, 3, M_FLAT, rgb(240, 236, 226)); pyBall(m, xf, {.075f, 1.24f, .02f}, {.145f, .180f, .145f}, seg + 5, M_CARPAINT, rgb(206, 52, 42)); return;
    default: return;
  }
}

static float pyChest(const PyDress& d, float angle, float y, v3 p);
static void pyGarment(Mesh& m, const m4& xf, const PyDress& d, const PyRing* r) {
  uint32_t legs = d.colour(LS_LEGSCOL), top = d.colour(LS_TOPCOL), accent = d.colour(LS_HATCOL);
  auto belly = [&](float a, float y) { return d.belly * pyBump(0, y, 0, .10f, 1, .15f) * sqrtf(std::max(0.f, sinf(a))) + pyChest(d, a, y, pyOn(r, 12, a, y, 0)); };
  auto patch = [&](int cols, int rows, uint32_t c, float thick, float half, float y0, float y1, float out, uint8_t mat = M_CLOTH) { pySlab(m, xf, cols, rows, mat, c, thick, [&](float u, float v, float lift) { return pyOn(r, 12, PI / 2 + lerp(-half, half, u), lerp(y0, y1, v), out + lift + belly(PI / 2 + lerp(-half, half, u), lerp(y0, y1, v))); }); };
  if ((d.garb & GB_SUIT) && d.pick(LS_TOP) == TOP_DENIM) {
    pySlab(m, xf, 2, 3, M_CLOTH, rgb(236, 232, 222), .003f, [&](float u, float v, float lift) { return pyOn(r, 12, PI / 2 + lerp(-.42f, .42f, u) * (.10f + .90f * v), lerp(.19f, .51f, v), .009f + lift); });
    if (!d.slender()) pySlab(m, xf, 1, 3, M_CLOTH, accent == rgb(38, 40, 46) ? rgb(150, 44, 44) : accent, .005f, [&](float u, float v, float lift) { return pyOn(r, 12, PI / 2 + lerp(-.13f, .13f, u) * (1 - .55f * v), lerp(.17f, .515f, v), .014f + lift); });
    for (float s : {-1.f, 1.f}) pySlab(m, xf, 1, 3, M_CLOTH, shade(top, 1.16f), .007f, [&](float u, float v, float lift) { return pyOn(r, 12, PI / 2 - s * lerp(.02f, .36f, v) - s * lerp(.03f, .40f, sinf(PI * (.15f + .6f * v))) * (s > 0 ? 1 - u : u), lerp(.17f, .52f, v), .013f + lift); });
    for (float y : {.145f, .075f}) pyBall(m, xf, pyOn(r, 12, PI / 2 + .05f, y, .008f), {.010f, .010f, .006f}, 5, M_FLAT, rgb(44, 32, 26));
  }
  if (d.garb & GB_DUNGAREES) {
    patch(6, 3, legs, .007f, .62f, .045f, .335f, .006f);
    patch(3, 1, shade(legs, .82f), .006f, .26f, .20f, .30f, .014f);
    pySlab(m, xf, 12, 1, M_CLOTH, legs, .006f, [&](float u, float v, float lift) { float a = PI / 2 + 2 * PI * u, y = lerp(-.10f, .075f, v); return pyOn(r, 12, a, y, .006f + lift + belly(a, y)); });
    for (float s : {-1.f, 1.f}) {
      const v3 strap[] = {{s * .078f, .325f, -.140f}, {s * .086f, .44f, -.122f}, {s * .092f, .512f, -.050f}, {s * .088f, .518f, .020f}, {s * .070f, .44f, .112f}, {s * .034f, .24f, .126f}, {s * .03f, .07f, .125f}};
      const float w[] = {.020f, .020f, .020f, .020f, .020f, .020f, .020f};
      pySweep(m, xf, strap, w, 7, 4, M_CLOTH, shade(legs, .92f), .28f);
      pyBall(m, xf, {s * .078f, .322f, -.152f}, {.012f, .012f, .006f}, 6, M_CHROME, rgb(206, 170, 96));
    }
  }
  if (d.garb & GB_VEST) {
    pySlab(m, xf, 14, 3, M_CLOTH, rgb(238, 112, 28), .008f, [&](float u, float v, float lift) { float a = PI / 2 + .05f + (2 * PI - .1f) * u, y = lerp(-.07f, .47f, v); return pyOn(r, 12, a, y, .016f + lift + belly(a, y)); });
    for (float y : {.06f, .20f}) pySlab(m, xf, 14, 1, M_CHROME, rgb(214, 220, 214), .004f, [&](float u, float v, float lift) { float a = PI / 2 + .05f + (2 * PI - .1f) * u; return pyOn(r, 12, a, y + .045f * v, .024f + lift + belly(a, y)); });
  }
  if (d.garb & GB_APRON) patch(6, 3, rgb(58, 74, 66), .006f, 1.05f, -.10f, .30f, .012f), patch(3, 1, rgb(44, 58, 52), .006f, .5f, .02f, .11f, .019f);
  if (d.garb & GB_FAN) {
    const PyRing wrap[] = {{.520f, .088f, .074f, .084f, 0, .004f}, {.545f, .115f, .102f, .108f, 0, .004f}, {.595f, .110f, .096f, .104f, 0, .005f}, {.612f, .072f, .064f, .070f, 0, .005f}};
    pyLoft(m, xf, wrap, 4, 9, 16, M_CLOTH, 1, [&](float a, float, v3) { return PySurface{0, ((int)floorf(a * 8 / PI + 40) & 2) ? rgb(188, 36, 36) : rgb(236, 230, 220), 1}; });
    for (float s : {-1.f, 1.f}) for (int i = 0; i < 6; i++) pySlab(m, xf, 1, 1, M_CLOTH, i & 1 ? rgb(236, 230, 220) : rgb(188, 36, 36), .010f, [&](float u, float v, float lift) { return v3{s * .062f + .030f - .060f * u, .54f - .055f * (i + 1 - v), -(.150f + .012f * sinf(i * .8f) + lift)}; });
  }
}

static float pyWaist(const PyDress& d, float y) {
  return d.slender() ? 1 - .15f * pyBump(0, y, 0, .15f, 1, .11f) - .05f * pyBump(0, y, 0, .40f, 1, .10f) + .02f * pyBump(0, y, 0, -.06f, 1, .06f) : 1;
}

static float pyChest(const PyDress& d, float angle, float y, v3 p) {
  if (sinf(angle) < 0) return -.006f * pyBump(p.x, y, 0, .26f, .022f, .16f) + .005f * pyBump(fabsf(p.x), y, .075f, .37f, .05f, .07f);
  return d.slender() ? .030f * pyBump(fabsf(p.x), y, .072f, .318f, .052f, .052f) : .008f * pyBump(fabsf(p.x), y, .070f, .355f, .060f, .045f);
}

static void pyTorso(Mesh& m, const m4& xf, const PyDress& d) {
  int top = d.pick(LS_TOP), seg = d.seg(34);
  bool suit = d.garb & GB_SUIT;
  bool coat = top == TOP_RAIN && !d.lod;
  uint32_t c = top == TOP_RAIN ? pyCoatTint(d) : d.colour(LS_TOPCOL), skin = d.colour(LS_SKIN);
  bool jacket = top == TOP_DENIM || top == TOP_RAIN || top == TOP_PUFFER;
  float ease = top == TOP_PUFFER ? .030f : top == TOP_RAIN ? .016f : top == TOP_HOODIE ? .013f : top == TOP_DENIM ? .011f : top == TOP_KNIT ? .009f : top == TOP_TANK ? .003f : .005f;
  float hem = top == TOP_RAIN ? -.075f : top == TOP_SHIRT ? -.125f : top == TOP_DENIM ? -.055f : -.095f;
  const PyRing base[] = {{hem - .004f, .165f, .112f, .116f}, {hem, .186f, .144f, .146f}, {-.02f, .179f, .130f, .132f}, {.07f, .157f, .113f, .101f}, {.17f, .158f, .115f, .100f}, {.27f, .170f, .121f, .112f}, {.36f, .180f, .117f, .117f}, {.425f, .180f, .098f, .107f}, {.468f, .158f, .080f, .092f}, {.505f, .112f, .064f, .079f}, {.532f, .073f, .057f, .068f, 0, .004f}, {.545f, .062f, .054f, .062f, 0, .006f}};
  PyRing r[12];
  for (int i = 0; i < 12; i++) {
    r[i] = base[i];
    float k = pyWaist(d, r[i].y), e = ease * smoothstep(.54f, .46f, r[i].y);
    r[i].rx = r[i].rx * k + e;
    r[i].front = r[i].front * lerp(1, k, .7f) + e;
    r[i].back = r[i].back * lerp(1, k, .7f) + e;
  }
  float seed = 5 + top * 1.7f, depth = top == TOP_PUFFER ? .002f : top == TOP_KNIT ? .004f : top == TOP_TANK ? .0025f : .0070f;
  uint8_t mat = top == TOP_PUFFER ? M_FLAT : M_CLOTH;
  bool tank = top == TOP_TANK;
  if (tank) {
    PyRing body[12];
    for (int i = 0; i < 12; i++) body[i] = {r[i].y, r[i].rx - .004f, r[i].front - .004f, r[i].back - .004f, 0, r[i].z};
    pyLoft(m, xf, body, 12, d.spacing(.02f), seg, M_SKIN, .92f, [&](float a, float y, v3 p) { return PySurface{pyChest(d, a, y, p), skin, 1}; });
    for (float s : {-1.f, 1.f}) {
      const v3 strap[] = {{s * .078f, .36f, -.122f}, {s * .080f, .43f, -.108f}, {s * .084f, .497f, -.052f}, {s * .084f, .508f, .010f}, {s * .080f, .47f, .084f}, {s * .074f, .37f, .118f}};
      const float w[] = {.021f, .018f, .017f, .017f, .018f, .022f};
      pySweep(m, xf, strap, w, 6, 6, M_CLOTH, c, .30f);
    }
  }
  if (d.crowd) depth *= 1.7f;
  pyLoft(m, xf, r, tank ? 7 : 12, d.spacing(d.lod ? .0100f : .0145f), d.lod ? 14 : seg, mat, .92f, [&](float a, float y, v3 p) {
    PySurface s = pyClothAt({c, depth, .02f, .43f, seed}, a, y);
    float front = sinf(a) > 0 ? 1.f : 0, ax = fabsf(p.x);
    if (coat) {
      float pull = pyCrush(a, y, .125f, .085f) + .8f * pyBump(fabsf(cosf(a)), 0, 1, 0, .45f, 1) * pyCrush(a + 1, y, .33f, .07f);
      s.lift = .45f * s.lift + .0085f * pull;
      s.ao = clampf(.90f + .42f * pull, .45f, 1);
      s.tint = shade(c, .97f + .10f * pull + .05f * pyVn(p.x * 40 + 30, y * 40 + 30));
      if (front > 0 && y > .215f && fabsf(a - PI / 2) < lerp(.03f, .36f, (y - .205f) / .295f)) s = {.0008f * cosf(a * 90), shade(rgb(206, 190, 158), .88f + .14f * cosf(a * 90)), .82f};
    }
    s.lift = s.lift * smoothstep(.54f, .46f, y) + pyChest(d, a, y, p) * (jacket ? .6f : 1) + d.belly * pyBump(0, y, 0, .10f, 1, .15f) * sqrtf(std::max(0.f, sinf(a)));
    if (top == TOP_PUFFER) {
      float bulge = fabsf(sinf((y + .1f) * PI / .062f));
      s.lift += .011f * sqrtf(bulge) * smoothstep(.52f, .44f, y) - .005f;
      s.ao *= .6f + .4f * bulge;
    }
    if (top == TOP_KNIT) {
      float rib = cosf(a * 34);
      s.tint = shade(s.tint, .92f + .12f * rib * (.6f + .4f * cosf(y * 380)));
      s.lift += .0007f * rib;
    }
    if ((top == TOP_HOODIE || top == TOP_KNIT) && y < hem + .05f) {
      s.lift = -.004f;
      s.tint = shade(c, .82f + .10f * cosf(a * 48));
    }
    if (top == TOP_DENIM && !suit) {
      float seam = front * std::max(pyBump(ax, y, .095f - .14f * (.36f - y), y, .0035f, 1), pyBump(0, y, 0, .365f, 1, .0045f) * (ax > .012f)) + pyBump(0, y, 0, -.012f, 1, .004f);
      s.tint = pyMix(shade(s.tint, .92f + .14f * pyVn(p.x * 60 + 50, y * 60 + 50)), shade(c, .62f), std::min(.8f, seam));
    }
    if (coat && y < .045f) s.lift = -.030f;
    if (jacket || top == TOP_SHIRT) s.tint = shade(s.tint, 1 - front * .42f * pyBump(p.x, 0, coat ? .030f : .010f, 0, .0042f, 1));
    if (y > .528f && (top == TOP_TEE || top == TOP_KNIT)) s.tint = shade(c, .86f);
    return s;
  });
  const PyRing neck[] = {{.470f, .072f, .056f, .074f, 0, .004f}, {.515f, .060f, .052f, .066f, 0, .008f}, {.555f, .0525f, .051f, .058f, 0, .008f}, {.600f, .0505f, .052f, .056f, 0, .003f}, {.655f, .052f, .050f, .060f, 0, .001f}};
  float slim = d.slender() ? .86f : .97f;
  PyRing throat[5];
  for (int i = 0; i < 5; i++) throat[i] = {neck[i].y, neck[i].rx * slim, neck[i].front * slim, neck[i].back * slim, 0, neck[i].z};
  pyLoft(m, xf, throat, 5, d.spacing(.016f), d.seg(20), M_SKIN, 1, [&](float a, float y, v3 p) {
    float tendon = .003f * pyBump(fabsf(p.x), y, .020f + (y - .52f) * .26f, y, .007f, 1) * (sinf(a) > 0), apple = d.slender() ? 0 : .004f * pyBump(p.x, y, 0, .598f, .010f, .012f) * (sinf(a) > 0);
    float cord = (.0035f * pyBump(fabsf(p.x), 0, .019f, 0, .008f, 1) - .0025f * pyBump(p.x, 0, 0, 0, .008f, 1)) * (sinf(a) < 0);
    return PySurface{tendon + apple + cord, shade(skin, .97f + 14 * (cord + tendon)), lerp(1, .68f, smoothstep(.57f, .63f, y))};
  });
  if (coat) pyCoatTrim(m, xf, d, r, 12);
  auto swell = [&](float a, float y) { return d.lod ? d.belly * pyBump(0, y, 0, .10f, 1, .15f) * sqrtf(std::max(0.f, sinf(a))) + .7f * std::max(0.f, pyChest(d, a, y, pyOn(r, 12, a, y, 0))) : 0; };
  if (d.lod && top == TOP_RAIN) {
    pySlab(m, xf, 9, 1, M_CLOTH, shade(c, .94f), .012f, [&](float u, float v, float lift) {
      float a = lerp(PI / 2 + .6f, PI / 2 + 2 * PI - .6f, u), out = lerp(.094f, .114f, v) + lift;
      return v3{out * cosf(a), lerp(.49f, .555f, v), .008f - out * sinf(a)};
    });
    pySlab(m, xf, 10, 1, M_CLOTH, shade(c, .80f), .008f, [&](float u, float v, float lift) { float a = PI / 2 + 2 * PI * u, y = .058f + .046f * (v - .5f); return pyOn(r, 12, a, y, .014f + lift + swell(a, y)); });
    pySlab(m, xf, 6, 1, M_CLOTH, shade(c, 1.05f), .010f, [&](float u, float v, float lift) { return pyOn(r, 12, lerp(PI - .2f, 2 * PI + .2f, u), lerp(.32f, .50f, v), .004f + lift); });
    for (float s : {-1.f, 1.f}) {
      pySlab(m, xf, 1, 2, M_CLOTH, shade(c, 1.08f), .009f, [&](float u, float v, float lift) { float a = PI / 2 - s * lerp(.02f, .25f, v) - s * lerp(.03f, .52f, v) * (s > 0 ? 1 - u : u), y = lerp(.21f, .50f, v); return pyOn(r, 12, a, y, .007f + lift + swell(a, y)); });
      for (float y : {.17f}) pyBall(m, xf, pyOn(r, 12, PI / 2 - s * .36f, y, .008f), {.011f, .011f, .006f}, 5, M_FLAT, rgb(52, 36, 28));
    }
  }
  if (d.lod && (top == TOP_RAIN || top == TOP_PUFFER) && d.look.v[LS_HATCOL] % 3 && !(d.garb & GB_FAN) && pyFaces[d.head].mane != MN_VEIL) {
    uint32_t wool = shade(d.colour(LS_HATCOL), 1.05f);
    const PyRing wrap[] = {{.525f, .085f, .070f, .080f, 0, .004f}, {.545f, .108f, .096f, .102f, 0, .004f}, {.590f, .104f, .090f, .098f, 0, .005f}, {.606f, .070f, .062f, .068f, 0, .005f}};
    pyLoft(m, xf, wrap, 4, 9, 9, M_CLOTH, 1, [&](float a, float, v3) { return PySurface{0, shade(wool, .9f + .1f * cosf(a * 5)), 1}; });
    pySlab(m, xf, 3, 4, M_CLOTH, shade(wool, .74f), .012f, [&](float u, float v, float lift) { float y = lerp(.27f, .53f, v); return pyOn(r, 12, PI / 2 + .02f + .30f * (u - .5f) * (1 + .5f * v) - .10f * v, y, .020f + .010f * sinf(PI * v) + .012f * v + .004f * sinf(u * 12) + lift + swell(PI / 2, y)); });
  }
  if (d.garb) pyGarment(m, xf, d, r);
  if (top == TOP_HOODIE) {
    const PyRing hood[] = {{.375f, .040f, .010f, .030f, 0, .104f}, {.41f, .098f, .030f, .060f, 0, .088f}, {.46f, .122f, .058f, .082f, 0, .060f}, {.515f, .118f, .070f, .086f, 0, .036f}, {.558f, .101f, .068f, .080f, 0, .020f}, {.582f, .088f, .062f, .072f, 0, .014f}, {.578f, .074f, .052f, .060f, 0, .014f}, {.545f, .064f, .046f, .052f, 0, .012f}};
    pyLoft(m, xf, hood, 8, d.spacing(.014f), d.seg(28), mat, 1, [&](float a, float y, v3) { return pyClothAt({shade(c, .95f), .008f, .45f, .55f, 8}, a, y); });
  }
  if (top == TOP_HOODIE && !d.lod)
    for (float s : {-1.f, 1.f}) {
      const v3 cord[] = {{s * .034f, .548f, -.052f}, {s * .038f, .48f, -.092f}, {s * .040f, .40f, -.128f}, {s * .043f, .335f, d.slender() ? -.160f : -.143f}};
      const float w[] = {.0030f, .0030f, .0030f, .0034f};
      pySweep(m, xf, cord, w, 4, 5, M_CLOTH, rgb(222, 216, 204));
      pyRod(m, xf, {s * .094f, .030f, -.124f}, {s * .064f, .118f, -.129f}, .0032f, .0032f, 5, M_CLOTH, shade(c, .66f), .5f);
      pyRod(m, xf, {s * .064f, .118f, -.129f}, {0, .118f, -.136f}, .0032f, .0032f, 5, M_CLOTH, shade(c, .66f), .5f);
    }
  if (top == TOP_SHIRT || top == TOP_DENIM)
    for (float s : {-1.f, 1.f}) {
      const v3 collar[] = {{0, .556f, .078f}, {s * .058f, .553f, .036f}, {s * .064f, .540f, -.024f}, {s * .030f, .497f, -.078f}};
      const float w[] = {.021f, .021f, .021f, .013f};
      pySweep(m, xf, collar, w, 4, d.seg(10), M_CLOTH, shade(c, .93f), .26f);
    }
  if (top == TOP_PUFFER || top == TOP_KNIT) {
    const PyRing roll[] = {{.512f, .090f, .068f, .082f, 0, .004f}, {.535f, .088f, .070f, .080f, 0, .005f}, {.562f, .078f, .066f, .074f, 0, .006f}, {.572f, .069f, .058f, .066f, 0, .006f}, {.560f, .058f, .050f, .056f, 0, .006f}};
    pyLoft(m, xf, roll, 5, d.spacing(.010f), d.seg(28), mat, 1, [&](float a, float, v3) { return PySurface{0, shade(c, .88f + .07f * cosf(a * 40)), 1}; });
  }
  if ((top == TOP_SHIRT || top == TOP_DENIM) && !d.lod)
    for (int i = 0; i < 6; i++) {
      float y = .47f - i * .088f, z = -(pyRingAt(r, 12, 6, 0).front + (d.slender() ? .004f : .006f)) + (y > .40f ? (y - .40f) * .42f : 0) + (y < .3f ? .006f : 0);
      pyBall(m, xf, {.002f, y, z}, {.0058f, .0058f, .0030f}, 8, top == TOP_DENIM ? M_CHROME : M_FLAT, top == TOP_DENIM ? rgb(186, 150, 98) : rgb(232, 226, 214));
    }
}

static void pyBag(Mesh& m, m4 xf, const PyDress& d) {
  uint32_t c = d.colour(LS_BAGCOL), strap = shade(c, .72f);
  int seg = d.seg(24);
  float fine = d.spacing(.022f);
  auto fabric = [&](float a, float y, v3) { return pyClothAt({c, .005f, .08f, .36f, 12}, a, y); };
  switch (d.pick(LS_BAG)) {
    case BAG_TOTE: {
      if (d.pick(LS_TOP) == TOP_RAIN) xf = xf * translate({.045f, 0, 0});
      const PyRing body[] = {{-.260f, .012f, .150f, .150f, .232f, .02f}, {-.245f, .038f, .165f, .165f, .232f, .02f}, {-.08f, .036f, .168f, .168f, .228f, .02f}, {.06f, .022f, .166f, .166f, .222f, .02f}, {.062f, .008f, .150f, .150f, .222f, .02f}};
      pyLoft(m, xf, body, 5, fine, seg, M_CLOTH, .6f, fabric);
      for (float z : {-.065f, .085f}) {
        const v3 handle[] = {{.232f, .05f, z}, {.215f, .30f, z * .8f}, {.158f, .492f, z * .35f}, {.150f, .488f, 0}};
        const float w[] = {.0035f, .0035f, .0035f, .0035f};
        pySweep(m, xf, handle, w, 4, 6, M_CLOTH, strap, 3.6f);
      }
      return;
    }
    case BAG_BACKPACK: {
      const PyRing body[] = {{.000f, .090f, .030f, .030f, 0, .180f}, {.015f, .132f, .052f, .062f, 0, .184f}, {.18f, .142f, .054f, .084f, 0, .186f}, {.34f, .136f, .052f, .066f, 0, .180f}, {.43f, .112f, .042f, .046f, 0, .166f}, {.465f, .060f, .022f, .024f, 0, .156f}};
      pyLoft(m, xf, body, 6, fine, seg, M_CLOTH, .74f, fabric);
      const PyRing pocket[] = {{.045f, .080f, .010f, .010f, 0, .256f}, {.060f, .102f, .018f, .026f, 0, .258f}, {.18f, .100f, .018f, .028f, 0, .262f}, {.215f, .086f, .010f, .010f, 0, .254f}};
      pyLoft(m, xf, pocket, 4, fine, seg, M_CLOTH, shade(c, .86f), .74f);
      for (float s : {-1.f, 1.f}) {
        const v3 path[] = {{s * .098f, .44f, .150f}, {s * .096f, .515f, .070f}, {s * .100f, .508f, -.040f}, {s * .112f, .43f, -.114f}, {s * .125f, .30f, -.136f}, {s * .150f, .17f, -.088f}, {s * .150f, .09f, .06f}, {s * .110f, .06f, .150f}};
        const float w[] = {.020f, .024f, .025f, .025f, .023f, .014f, .010f, .010f};
        pySweep(m, xf, path, w, 8, 8, M_CLOTH, strap, .28f);
      }
      return;
    }
    case BAG_MESSENGER:
    case BAG_FANNY: {
      bool fanny = d.pick(LS_BAG) == BAG_FANNY;
      const v3 across[] = {{-.115f, .500f, .050f}, {-.128f, .508f, -.010f}, {-.085f, .42f, -.120f}, {.020f, .27f, -.150f}, {.125f, .11f, -.122f}, {.190f, .02f, .0f}, {.130f, .10f, .120f}, {.0f, .30f, .140f}, {-.095f, .45f, .115f}, {-.115f, .500f, .050f}};
      float w[10];
      std::fill(w, w + 10, fanny ? .013f : .017f);
      bool coated = d.pick(LS_TOP) == TOP_RAIN && !d.lod;
      v3 path[28];
      float broad[28];
      for (int i = 0; i < 28; i++) {
        float t = i / 3.f, u = t - std::min(8, (int)t);
        int k = std::min(8, (int)t);
        v3 a = across[k ? k - 1 : 8], b = across[k], e = across[k + 1], f = across[k < 8 ? k + 2 : 1];
        path[i] = (b * 2 + (e - a) * u + (a * 2 - b * 5 + e * 4 - f) * (u * u) + (b * 3 - a - e * 3 + f) * (u * u * u)) * .5f;
        if (coated) path[i].x *= 1.13f, path[i].z *= 1.17f, path[i].y += .018f * smoothstep(.44f, .50f, path[i].y);
        broad[i] = w[0] * (coated ? 1.15f : 1);
      }
      if (d.lod) pySweep(m, xf, across, w, 10, 6, M_CLOTH, strap, .22f);
      else pySweep(m, xf, path, broad, 28, 6, M_FLAT, coated ? pyMix(strap, rgb(74, 40, 24), .55f) : strap, .22f);
      if (fanny) {
        const PyRing body[] = {{-.060f, .070f, .010f, .010f}, {-.050f, .108f, .034f, .020f}, {.0f, .122f, .044f, .022f}, {.045f, .108f, .034f, .020f}, {.055f, .070f, .010f, .010f}};
        pyLoft(m, xf * translate({.005f, .285f, -.162f}) * rotZ(.95f), body, 5, fine, seg, M_CLOTH, .8f, fabric);
      } else {
        const PyRing body[] = {{-.200f, .026f, .120f, .120f, .215f, .035f}, {-.185f, .046f, .142f, .142f, .215f, .035f}, {-.03f, .046f, .144f, .144f, .212f, .035f}, {.03f, .034f, .140f, .140f, .206f, .035f}, {.036f, .012f, .120f, .120f, .206f, .035f}};
        if (d.lod) { pyLoft(m, d.pick(LS_TOP) == TOP_RAIN ? xf * translate({.045f, 0, 0}) : xf, body, 5, fine, seg, M_CLOTH, .62f, fabric); return; }
        uint32_t hide = pyMix(c, rgb(104, 52, 28), .62f), dark = shade(hide, .62f), thread = pyMix(hide, rgb(246, 222, 170), .60f);
        m4 at = xf * translate({coated ? .040f : 0, 0, 0});
        pyLoft(m, at, body, 5, .03f, 20, M_FLAT, .50f, [&](float a, float y, v3) { return PySurface{.002f * sinf(a * 3 + y * 40), shade(hide, .84f + .16f * pyVn(cosf(a) * 4 + 9, y * 30 + 9)), y < -.17f ? .6f : 1}; });
        auto flap = [&](float u, float v, float lift) {
          float z = .035f + .142f * (1 - 2 * u), y = v < .22f ? .050f - .006f * sinf(v / .22f * PI) : lerp(.048f, -.118f - .014f * sinf(PI * u), (v - .22f) / .78f), x = v < .22f ? lerp(.172f, .258f, v / .22f) : .2600f + .008f * sinf(PI * (v - .22f) / .78f);
          return v3{x + (v < .22f ? 0 : lift), y + (v < .22f ? lift : 0), z};
        };
        pySlab(m, at, 12, 9, M_FLAT, hide, .0065f, [&](float u, float v, float lift) { return flap(u, 1 - v, lift); });
        pyThread(m, at, .52f, thread, [&](float t) {
          float u = t < .3f ? .05f : t > .7f ? .95f : lerp(.05f, .95f, (t - .3f) / .4f), v = t < .3f ? lerp(.26f, .94f, t / .3f) : t > .7f ? lerp(.94f, .26f, (t - .7f) / .3f) : .94f;
          return flap(u, v, .0068f);
        });
        for (float z : {-.040f, .110f}) {
          v3 band[5] = {{.262f, .046f, z}, {.274f, .0f, z}, {.277f, -.080f, z}, {.276f, -.150f, z}, {.268f, -.178f, z}};
          const float wide[5] = {.0125f, .0125f, .0125f, .0125f, .009f};
          pySweep(m, at, band, wide, 5, 6, M_FLAT, dark, .30f);
          for (float q : {-1.f, 1.f}) {
            pyRod(m, at, {.282f, -.118f + q * .013f, z - .017f}, {.282f, -.118f + q * .013f, z + .017f}, .0028f, .0028f, 5, M_CHROME, rgb(196, 146, 70));
            pyRod(m, at, {.282f, -.131f, z + q * .017f}, {.282f, -.105f, z + q * .017f}, .0028f, .0028f, 5, M_CHROME, rgb(196, 146, 70));
          }
        }
      }
    }
  }
}

static float pyLegEase(int legs) {
  static const float ease[6] = {.0045f, .0085f, .0150f, .0120f, .0150f, .0005f};
  return ease[legs];
}

static void pyPelvis(Mesh& m, const m4& xf, const PyDress& d) {
  float hips = d.slender() ? 1.05f : 1, e = std::min(.008f, pyLegEase(d.pick(LS_LEGS)));
  uint32_t c = d.colour(LS_LEGSCOL);
  const PyRing r[] = {{-.135f, .035f, .055f, .062f, 0, .004f}, {-.105f, .110f * hips, .092f, .108f, 0, .006f}, {-.060f, .150f * hips + e, .106f + e, .118f + e, 0, .004f}, {.0f, .148f * hips, .102f, .105f}, {.05f, .138f, .096f, .088f}, {.075f, .120f, .084f, .076f}};
  bool under = d.pick(LS_TOP) == TOP_RAIN && !d.lod;
  pyLoft(m, xf, r, 6, d.spacing(.016f), d.seg(28), M_CLOTH, .95f, [&](float a, float y, v3) { PySurface s = pyClothAt({c, .004f, -.10f, -.06f, 1}, a, y); if (under) s.lift -= .026f * smoothstep(-.12f, -.04f, y); return s; });
}

static void pyThigh(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int legs = d.pick(LS_LEGS);
  uint32_t c = d.colour(LS_LEGSCOL), skin = d.colour(LS_SKIN);
  float e = pyLegEase(legs), k = d.slender() ? 1.04f : 1;
  bool shorts = legs == LEGS_SHORTS;
  const PyRing bare[] = {{-.476f, .020f, .022f, .020f}, {-.462f, .043f, .046f, .042f}, {-.43f, .0535f, .056f, .053f}, {-.36f, .0545f, .056f, .058f}, {-.22f, .067f * k, .073f, .073f}, {-.08f, .0765f * k, .085f, .088f, -side * .003f}, {.0f, .068f * k, .078f, .092f, -side * .010f}, {.045f, .045f, .050f, .062f, -side * .016f}};
  if (shorts) pyLoft(m, xf, bare, 5, d.spacing(.03f), d.seg(18), M_SKIN, skin);
  PyRing r[8];
  for (int i = 0; i < 8; i++) { float q = i > 4 ? std::min(e, .005f) : e; r[i] = {bare[i].y, bare[i].rx + q, bare[i].front + q, bare[i].back + q, bare[i].x}; }
  if (shorts) {
    r[0] = {-.300f, .062f, .066f, .068f};
    r[1] = {-.306f, .080f, .086f, .086f};
    r[2] = {-.290f, .082f, .088f, .088f};
    r[3] = {-.24f, .082f, .088f, .088f};
    r[4] = {-.16f, .084f, .091f, .092f};
  }
  bool coated = d.pick(LS_TOP) == TOP_RAIN;
  if (coated) for (int i = 3; i < 8; i++) r[i].front *= .84f, r[i].rx *= .94f;
  float depth = legs == LEGS_LEGGINGS || coated ? .0008f : .0075f;
  pyLoft(m, xf, r, 8, d.spacing(.017f), d.seg(24), M_CLOTH, 1, [&](float a, float y, v3 p) {
    PySurface s = pyClothAt({c, depth, -.02f, shorts ? -.12f : -.43f, 20 + side, legs == LEGS_JEANS ? .30f : 0}, a, y);
    s.lift *= smoothstep(-.06f, -.20f, y);
    float seam = legs == LEGS_JEANS || legs == LEGS_CHINOS ? pyBump(side * cosf(a), 0, 1, 0, .05f, 1) : 0;
    if (!d.lod && legs != LEGS_LEGGINGS && legs != LEGS_SHORTS) { float q = pyCrush(a, y, -.42f, .07f); s.lift += .0065f * q; s.ao = clampf(s.ao + .3f * q, .45f, 1); }
    s.tint = shade(s.tint, 1 - .20f * seam);
    if (legs == LEGS_JEANS) s.tint = shade(s.tint, .94f + .12f * pyVn(p.x * 160 + 50, y * 24 + 50));
    return s;
  });
  if (legs == LEGS_CARGO && !coated) {
    const PyRing pocket[] = {{-.345f, .010f, .046f, .046f, side * .078f}, {-.335f, .021f, .056f, .056f, side * .078f}, {-.22f, .021f, .058f, .058f, side * .084f}, {-.212f, .026f, .060f, .060f, side * .085f}, {-.185f, .023f, .058f, .058f, side * .087f}, {-.180f, .008f, .048f, .048f, side * .084f}};
    pyLoft(m, xf, pocket, 6, d.spacing(.04f), d.seg(16), M_CLOTH, shade(c, .92f), .6f);
  }
}

static void pyShin(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int legs = d.pick(LS_LEGS);
  uint32_t c = d.colour(LS_LEGSCOL);
  if (legs == LEGS_SHORTS || legs == LEGS_LEGGINGS) {
    bool skin = legs == LEGS_SHORTS;
    const PyRing r[] = {{-.440f, .031f, .034f, .036f, 0, .004f}, {-.38f, .031f, .033f, .037f, 0, .006f}, {-.30f, .037f, .036f, .047f, 0, .008f}, {-.20f, .048f, .043f, .062f, 0, .008f}, {-.12f, .051f, .046f, .064f, 0, .006f}, {-.04f, .048f, .049f, .054f}, {.0f, .050f, .053f, .051f}, {.030f, .040f, .043f, .040f}, {.045f, .018f, .020f, .018f}};
    pyLoft(m, xf, r, 9, d.spacing(.020f), d.seg(18), skin ? M_SKIN : M_CLOTH, 1, [&](float a, float y, v3 p) {
      float knee = .004f * pyBump(p.x, y, 0, .002f, .024f, .026f) * (sinf(a) > 0);
      return PySurface{knee, shade(skin ? d.colour(LS_SKIN) : c, .97f + knee * 8), 1};
    });
    const PyRing sock[] = {{-.450f, .028f, .031f, .032f, 0, .004f}, {-.375f, .034f, .036f, .040f, 0, .006f}, {-.330f, .040f, .041f, .048f, 0, .007f}, {-.322f, .037f, .037f, .044f, 0, .007f}};
    if (skin) pyLoft(m, xf, sock, 4, d.spacing(.05f), d.seg(18), M_CLOTH, 1, [&](float a, float y, v3) { return PySurface{0, shade(rgb(226, 222, 212), y > -.35f ? .86f : .97f), .9f + .1f * cosf(a * 30)}; });
    return;
  }
  bool cuffed = legs == LEGS_JOGGERS;
  float e = pyLegEase(legs), foot = cuffed ? .006f : .016f;
  PyRing r[] = {{-.392f, .036f, .040f, .042f, 0, .005f}, {-.404f, .040f + foot, .044f + foot, .050f + foot, 0, .003f}, {-.392f, .042f + foot, .046f + foot, .052f + foot, 0, .003f}, {-.34f, .044f + e, .048f + e, .053f + e, 0, .005f}, {-.22f, .049f + e, .049f + e, .064f + e, 0, .007f}, {-.10f, .052f + e, .051f + e, .064f + e, 0, .004f}, {.0f, .0535f + e, .0560f + e, .0540f + e}, {.034f, .041f + e, .044f + e, .041f + e}, {.050f, .016f, .018f, .016f}};
  if (legs == LEGS_CHINOS) {
    const PyRing roll[] = {{-.352f, .044f + e, .047f + e, .052f + e, 0, .005f}, {-.360f, .058f + e, .062f + e, .066f + e, 0, .004f}, {-.338f, .061f + e, .065f + e, .069f + e, 0, .004f}, {-.312f, .060f + e, .064f + e, .069f + e, 0, .005f}, {-.306f, .046f + e, .048f + e, .056f + e, 0, .005f}};
    pyLoft(m, xf, roll, 5, d.spacing(.02f), d.seg(24), M_CLOTH, pyMix(c, rgb(214, 200, 172), .34f));
    const PyRing sock[] = {{-.440f, .034f, .038f, .040f, 0, .004f}, {-.385f, .036f, .039f, .043f, 0, .005f}, {-.330f, .040f, .042f, .049f, 0, .006f}};
    pyLoft(m, xf, sock, 3, d.lod ? .06f : .012f, d.lod ? 5 : 9, M_CLOTH, 1, [&](float a, float y, v3) { return PySurface{0, (int)floorf((y + .5f) / .018f) & 1 ? rgb(44, 96, 104) : rgb(232, 222, 198), .85f}; });
    r[0].y = -.340f, r[1].y = -.346f, r[2].y = -.330f, r[3].y = -.300f;
  }
  pyLoft(m, xf, r, 9, d.spacing(.0155f), d.seg(24), M_CLOTH, 1, [&](float a, float y, v3) {
    PySurface s = pyClothAt({c, .0090f, -.345f, -.005f, 30 + side, legs == LEGS_JEANS ? .12f : 0}, a, y);
    if (!d.lod) { float q = pyCrush(a, y, -.02f, .06f) + .8f * pyCrush(a + 1, y, -.30f, .055f), outer = pyBump(fabsf(cosf(a)), 0, 1, 0, .03f, 1); s.lift += .0065f * q; s.ao = clampf(s.ao + .3f * q, .45f, 1); s.tint = shade(s.tint, 1 - .22f * outer); }
    if (y < -.37f) s.tint = shade(s.tint, cuffed ? .84f + .1f * cosf(a * 26) : .9f);
    if (y < -.395f) s.lift = 0;
    return s;
  });
}

static void pyFoot(Mesh& m, const m4& base0, const PyDress& d, float side) {
  m4 xf = base0 * scaleM({1.17f, 1, 1.07f});
  int kind = d.pick(LS_SHOES), seg = d.seg(26);
  uint32_t c = d.colour(LS_SHOESCOL), rubber = kind == SHOES_BOOT ? rgb(38, 33, 30) : kind == SHOES_SKATE ? rgb(196, 164, 122) : rgb(226, 222, 212);
  float sole = kind == SHOES_RUNNER ? .040f : kind == SHOES_BOOT ? .037f : .031f, width = kind == SHOES_RUNNER ? .044f : .0425f, inner = -side * .005f;
  auto shaped = [&](float a, v3 p) {
    float waist = -.0055f * pyBump(p.z, 0, -.015f, 0, .035f, 1) * fabsf(cosf(a));
    return waist;
  };
  const PyRing base[] = {{-.0805f, .010f, .100f, .060f, inner, -.045f}, {-.080f, width - .004f, .146f, .070f, inner, -.040f}, {-.075f, width + .003f, .152f, .076f, inner, -.040f}, {-.080f + sole - .004f, width + .003f, .151f, .077f, inner, -.040f}, {-.080f + sole, width - .002f, .144f, .072f, inner, -.040f}};
  pyLoft(m, xf, base, 5, .012f, seg, M_FLAT, .86f, [&](float a, float y, v3 p) {
    bool stripe = kind == SHOES_RUNNER && y > -.066f;
    return PySurface{shaped(a, p), stripe ? shade(pyMix(rubber, c, .5f), 1) : rubber, y < -.078f ? .6f : 1};
  });
  float high = kind == SHOES_HIGHTOP ? .045f : kind == SHOES_BOOT ? .070f : 0, y0 = -.082f + sole;
  const PyRing upper[] = {{y0, width - .001f, .143f, .071f, inner, -.040f}, {y0 + .012f, width, .137f, .071f, inner, -.039f}, {y0 + .026f, width - .002f, .110f, .066f, inner * .8f, -.030f}, {y0 + .042f, .0375f, .078f, .059f, inner * .5f, -.016f}, {y0 + .060f, .0355f, .055f, .052f, 0, -.004f}, {.022f + high * .5f, .0370f, .046f, .050f, 0, .002f}, {.036f + high, .0385f, .045f, .049f, 0, .005f}, {.040f + high, .035f, .041f, .045f, 0, .005f}, {.028f + high, .029f, .034f, .037f, 0, .005f}};
  pyLoft(m, xf, upper, 9, d.spacing(.0085f), seg, kind == SHOES_BOOT ? M_FLAT : M_CLOTH, .90f, [&](float a, float y, v3 p) {
    PySurface s{shaped(a, p), c, 1};
    float crease = pyBump(p.z, 0, -.112f, 0, .010f, 1) * (sinf(a) > 0), panel = pyBump(p.z + (y + .03f) * .6f, 0, -.035f, 0, .0045f, 1);
    s.lift -= .0015f * crease;
    s.tint = shade(c, 1 - .16f * crease - (kind == SHOES_BOOT ? 0 : .22f * panel));
    if (kind != SHOES_BOOT && p.z < -.150f && y < y0 + .030f) s.tint = kind == SHOES_HIGHTOP ? rubber : shade(c, .84f);
    if (kind == SHOES_RUNNER && y > -.02f && p.z > .02f) s.tint = shade(c, .7f);
    return s;
  });
  if (d.lod) return;
  const v3 tongue[] = {{0, y0 + .040f, -.098f}, {0, y0 + .056f, -.070f}, {0, .030f + high * .8f, -.052f}, {0, .056f + high, -.050f}};
  const float tw[] = {.017f, .019f, .020f, .017f};
  pySweep(m, xf, tongue, tw, 4, 8, M_CLOTH, shade(c, .78f), .35f);
  uint32_t lace = kind == SHOES_BOOT ? rgb(150, 116, 66) : rgb(232, 228, 218);
  int holes = high > 0 ? 7 : 5;
  for (int i = 0; i < holes; i++) {
    float t = (float)i / (holes - 1), y = lerp(y0 + .042f, .026f + high * .85f, t), z = lerp(-.100f, -.050f, powf(t, .6f)) - .007f, w = lerp(.021f, .025f, t);
    for (float s : {-1.f, 1.f}) pyRod(m, xf, {-s * w, y - .002f, z + .006f}, {s * w * .2f, y + .003f, z - .001f}, .0026f, .0026f, 4, M_CLOTH, lace);
  }
}

static float pySleeve(int top) {
  static const float ease[8] = {.007f, .0085f, .006f, .009f, .0145f, .007f, 0, .022f};
  return ease[top];
}

static void pyUpperArm(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int top = d.pick(LS_TOP);
  bool coat = top == TOP_RAIN && !d.lod;
  uint32_t c = top == TOP_RAIN ? pyCoatTint(d) : d.colour(LS_TOPCOL), skin = d.colour(LS_SKIN);
  float k = d.slender() ? .86f : 1.04f, e = pySleeve(top);
  const PyRing bare[] = {{-.322f, .018f, .020f, .018f}, {-.305f, .032f, .034f, .032f}, {-.27f, .0385f, .0395f, .0385f}, {-.18f, .0420f, .0470f, .0440f}, {-.10f, .0445f, .0480f, .0480f, side * .001f}, {-.03f, .0480f, .0540f, .0540f, side * .001f}, {.012f, .0400f, .0500f, .0510f, -side * .011f}, {.036f, .0210f, .0300f, .0310f, -side * .026f}, {.044f, .005f, .008f, .008f, -side * .032f}};
  PyRing r[9];
  for (int i = 0; i < 9; i++) r[i] = {bare[i].y, bare[i].rx * k, bare[i].front * k, bare[i].back * k, bare[i].x};
  if (top == TOP_TEE || top == TOP_TANK || top == TOP_SHIRT)
    pyLoft(m, xf, r, top == TOP_TANK ? 9 : 6, d.spacing(.020f), d.seg(18), M_SKIN, skin);
  if (top == TOP_TANK) return;
  for (PyRing& q : r) { float flat = q.y > -.05f ? .88f : 1; q = {q.y, q.rx + e, (q.front + e) * flat, (q.back + e) * flat, q.x}; }
  if (top == TOP_TEE) {
    r[0] = {-.150f, .040f * k, .044f * k, .042f * k};
    r[1] = {-.158f, .058f * k, .064f * k, .062f * k};
    r[2] = {-.146f, .059f * k, .065f * k, .063f * k};
    r[3] = {-.115f, .057f * k, .064f * k, .062f * k};
    r[4] = {-.075f, .056f * k, .063f * k, .062f * k};
  }
  pyLoft(m, xf, r, 9, d.spacing(.0155f), d.seg(22), top == TOP_PUFFER ? M_FLAT : M_CLOTH, 1, [&](float a, float y, v3) {
    PySurface s = pyClothAt({c, top == TOP_PUFFER ? .002f : .0070f, top == TOP_TEE ? -.10f : -.27f, -.02f, 50 + side + top}, a, y);
    if (top == TOP_PUFFER) {
      float bulge = fabsf(sinf((y + .32f) * PI / .062f));
      s.lift += .010f * sqrtf(bulge) - .006f;
      s.ao *= .6f + .4f * bulge;
    }
    if (coat) {
      float crush = pyCrush(a, y, -.275f, .075f) + .55f * pyCrush(a + 2, y, -.07f, .05f), seam = pyBump(sinf(a), 0, -1, 0, .02f, 1);
      s.lift = .35f * s.lift + .0095f * crush;
      s.ao = clampf(.92f + .40f * crush, .45f, 1);
      s.tint = shade(c, (.97f + .10f * crush) * (1 - .30f * seam));
    }
    if (top == TOP_KNIT) s.tint = shade(s.tint, .92f + .12f * cosf(a * 18));
    if (top == TOP_TEE && y < -.145f) s.lift = 0, s.tint = shade(c, .88f);
    s.lift *= smoothstep(.030f, -.060f, y);
    return s;
  });
}

static void pyForearm(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int top = d.pick(LS_TOP);
  bool coat = top == TOP_RAIN && !d.lod;
  uint32_t c = top == TOP_RAIN ? pyCoatTint(d) : d.colour(LS_TOPCOL), skin = d.colour(LS_SKIN);
  float k = d.slender() ? .88f : 1.04f, e = pySleeve(top);
  bool bare = top == TOP_TEE || top == TOP_TANK || top == TOP_SHIRT;
  if (bare) {
    const PyRing r[] = {{-.262f, .0185f * k, .0265f * k, .0265f * k}, {-.225f, .0205f * k, .0280f * k, .0280f * k}, {-.15f, .0290f * k, .0345f * k, .0340f * k}, {-.07f, .0385f * k, .0420f * k, .0400f * k}, {-.02f, .0390f * k, .0400f * k, .0400f * k}, {.015f, .0345f * k, .0340f * k, .0360f * k}, {.034f, .015f, .015f, .016f}};
    pyLoft(m, xf, r, 7, d.spacing(.020f), d.seg(18), M_SKIN, skin);
    if (top == TOP_SHIRT) {
      const PyRing roll[] = {{-.115f, .038f * k, .042f * k, .042f * k}, {-.122f, .049f * k, .052f * k, .052f * k}, {-.095f, .051f * k, .054f * k, .054f * k}, {-.070f, .049f * k, .052f * k, .052f * k}, {-.01f, .0475f * k, .049f * k, .049f * k}, {.025f, .038f * k, .039f * k, .040f * k}, {.042f, .014f, .015f, .015f}};
      pyLoft(m, xf, roll, 7, d.spacing(.0155f), d.seg(22), M_CLOTH, 1, [&](float a, float y, v3) {
        PySurface s = pyClothAt({c, .007f, -.03f, -.01f, 57 + side}, a, y);
        if (y < -.068f) s = {.001f * cosf(y * 460), shade(c, .93f), 1};
        return s;
      });
    }
    return;
  }
  float cuff = top == TOP_HOODIE || top == TOP_KNIT || top == TOP_PUFFER ? -.004f : .004f;
  const PyRing r[] = {{-.252f, .024f, .030f, .030f}, {-.262f, .031f + cuff, .037f + cuff, .037f + cuff}, {-.222f, .032f + cuff, .038f + cuff, .038f + cuff}, {-.205f, .031f * k + e, .036f * k + e, .036f * k + e}, {-.14f, .033f * k + e, .038f * k + e, .037f * k + e}, {-.07f, .0385f * k + e, .0420f * k + e, .0405f * k + e}, {.0f, .0390f * k + e, .0400f * k + e, .0405f * k + e}, {.030f, .0340f * k + e, .0350f * k + e, .0360f * k + e}, {.050f, .020f, .021f, .021f}};
  pyLoft(m, xf, r, 9, d.spacing(.0155f), d.seg(22), top == TOP_PUFFER ? M_FLAT : M_CLOTH, 1, [&](float a, float y, v3) {
    PySurface s = pyClothAt({c, top == TOP_PUFFER ? .002f : .0070f, -.18f, -.01f, 54 + side + top}, a, y);
    if (top == TOP_PUFFER && y > -.21f) {
      float bulge = fabsf(sinf((y + .21f) * PI / .062f));
      s.lift += .010f * sqrtf(bulge) - .006f;
      s.ao *= .6f + .4f * bulge;
    }
    if (top == TOP_KNIT) s.tint = shade(s.tint, .92f + .12f * cosf(a * 18));
    if (coat) {
      float crush = pyCrush(a, y, -.035f, .060f) + .7f * pyCrush(a + 1, y, -.165f, .035f), seam = pyBump(sinf(a), 0, -1, 0, .02f, 1);
      s.lift = .35f * s.lift + .0090f * crush;
      s.ao = clampf(.92f + .40f * crush, .45f, 1);
      s.tint = shade(c, (.97f + .10f * crush) * (1 - .30f * seam));
    }
    if (y < -.212f) s = {0, shade(c, .84f + (cuff < 0 ? .10f * cosf(a * 26) : 0)), 1};
    return s;
  });
  if (!coat) return;
  uint32_t thread = pyMix(c, rgb(250, 226, 170), .45f);
  auto band = [&](float high, float low, float lift) { return [=](float u, float v, float thick) { float a = 2 * PI * u, y = lerp(low, high, v), o = lift + thick; return v3{(.0400f * k + o) * cosf(a), y, -(.0450f * k + o) * sinf(a)}; }; };
  auto cuffed = band(-.203f, -.268f, .0035f), strap = band(-.172f, -.196f, .006f);
  pySlab(m, xf, 16, 2, M_CLOTH, shade(c, 1.04f), .0075f, cuffed);
  pySlab(m, xf, 16, 1, M_CLOTH, shade(c, .84f), .0060f, strap);
  pyThread(m, xf, .22f, thread, [&](float t) { return cuffed(t, .80f, .0085f); });
  v3 p = strap(side > 0 ? .06f : .44f, .5f, .007f);
  pyButton(m, xf, p, norm(v3{p.x, 0, p.z}), .0085f);
}

static void pyHand(Mesh& m, const m4& xf, const PyDress& d, float side, bool grip) {
  float k = d.slender() ? 1.20f : 1.34f, inward = -side;
  uint32_t skin = d.colour(LS_SKIN), knuckle = pyMix(skin, rgb(190, 90, 74), .16f);
  const PyRing palm[] = {{-.100f, .0095f, .036f, .036f, 0, -.002f}, {-.088f, .0125f, .0405f, .0400f, 0, -.002f}, {-.060f, .0140f, .0415f, .0390f, 0, -.001f}, {-.030f, .0155f, .034f, .033f}, {.0f, .0180f, .0265f, .0265f}, {.022f, .0180f, .0255f, .0255f}};
  PyRing p[6];
  for (int i = 0; i < 6; i++) { float w = i > 3 ? k * .84f : k; p[i] = {palm[i].y * k, palm[i].rx * w, palm[i].front * w, palm[i].back * w, 0, palm[i].z * k}; }
  pyLoft(m, xf, p, 6, d.spacing(.016f), d.seg(16), M_SKIN, .88f, [&](float a, float y, v3 q) {
    float pad = side * cosf(a) < 0 ? 1.f : 0, bone = (1 - pad) * powf(fabsf(sinf(q.z * 165)), 3) * smoothstep(-.02f, -.09f, y);
    return PySurface{.0035f * pad * pyBump(q.z, y, -.018f, -.035f, .015f, .03f) - .0010f * bone, pyMix(skin, knuckle, .5f * smoothstep(-.07f, -.095f, y)), 1};
  });
  static const float length[4] = {.074f, .082f, .076f, .060f}, thick[4] = {.0088f, .0092f, .0087f, .0076f};
  for (int f = 0; f < 4; f++) {
    float z = (-.0300f + f * .0190f) * k, bend = grip ? 1.35f : .24f + f * .06f, turn = grip ? .55f : .04f;
    v3 at{0, -.092f * k + (f == 3 ? .007f : f == 0 ? .003f : 0), z}, path[6];
    float radius[6];
    path[0] = at + v3{0, .012f, 0};
    path[1] = at;
    const float part[3] = {.46f, .30f, .24f};
    for (int j = 0; j < 3; j++) {
      turn += j ? bend * (j == 1 ? 1 : .75f) : 0;
      path[2 + j] = path[1 + j] + v3{inward * sinf(turn), -cosf(turn), 0} * (length[f] * k * part[j]);
    }
    for (int j = 0; j < 5; j++) radius[j] = thick[f] * k * (j == 4 ? .80f : j == 2 ? 1.03f : 1);
    pySweep(m, xf, path, radius, 5, d.lod ? 3 : 6, M_SKIN, pyMix(skin, knuckle, .35f));
  }
  const v3 relaxed[] = {{inward * .002f, -.018f, -.022f}, {inward * .012f, -.046f, -.044f}, {inward * .020f, -.074f, -.053f}, {inward * .024f, -.098f, -.052f}};
  const v3 closed[] = {{inward * .002f, -.018f, -.022f}, {inward * .016f, -.050f, -.044f}, {inward * .036f, -.074f, -.040f}, {inward * .046f, -.088f, -.020f}};
  v3 thumb[4];
  for (int i = 0; i < 4; i++) thumb[i] = (grip ? closed[i] : relaxed[i]) * k;
  const float tr[] = {.0125f * k, .0118f * k, .0098f * k, .0080f * k};
  pySweep(m, xf, thumb, tr, 4, d.lod ? 3 : 6, M_SKIN, skin);
}

static void pyCoat(Mesh& m, const m4& xf, const PyDress& d) {
  int half = d.lod ? 13 : 21, rows = d.garb & GB_LONG ? 5 : d.lod ? 3 : 6;
  bool skirt = d.garb & GB_SKIRT && d.pick(LS_TOP) != TOP_RAIN;
  uint32_t c = d.colour(skirt ? LS_LEGSCOL : LS_TOPCOL);
  float reach = d.garb & GB_LONG ? -.560f : skirt ? -.390f : d.lod ? -.335f : -.375f;
  float hips = d.slender() ? 1.03f : 1;
  PyGrid g(2 * half + 3, rows + 1);
  for (int j = 0; j <= rows; j++) {
    float t = std::max(0.f, 1 - (float)j / (rows - 1)), tuck = j == rows ? .80f : 1, y = j == rows ? .070f : lerp(.040f, reach, t), open = skirt ? 0 : .06f + .48f * t * sqrtf(t), flare = powf(t, .8f);
    for (int k = 0; k < 2 * half + 2; k++) {
      bool inner = k > half;
      float s = inner ? (float)(2 * half + 1 - k) / half : (float)k / half, a = PI / 2 + open + (2 * PI - 2 * open) * s, cs = cosf(a), sn = sinf(a), box = lerp(2.1f, 2.7f, flare), square = tuck * powf(powf(fabsf(cs), box) + powf(fabsf(sn), box), -1 / box);
      cs *= square, sn *= square;
      float fold = sinf(a * (skirt ? 9 : 6) + 1.2f * sinf(a * 2)) * (sinf(a) > 0 && !skirt ? .006f : .013f) * t, lift = fold - (inner ? d.lod ? .045f : .017f : 0), edge = std::min(s, 1 - s);
      float wide = d.garb & GB_LONG ? .030f * flare : 0, rx = lerp(.180f * hips, .238f, flare) + lift + wide, rz = sn > 0 ? wide + lerp(.137f, d.lod ? .268f : .236f, flare) : lerp(.134f, .195f, flare);
      uint32_t tint = inner ? shade(c, .52f) : shade(c, (t > .93f || edge < .02f ? .82f : 1.f) * (.95f + 4 * fold));
      g.set(j, k, {rx * cs, y, -(rz + lift) * sn}, tint, inner ? .55f : .92f + 7 * fold);
    }
    int last = j * g.w + 2 * half + 2;
    g.p[last] = g.p[j * g.w];
    g.tint[last] = g.tint[j * g.w];
    g.ao[last] = g.ao[j * g.w];
  }
  pyStitch(m, xf, g, M_CLOTH, true);
  if (d.lod) return;
  for (float s : {-1.f, 1.f}) pyRod(m, xf, {s * .150f, -.085f, -.128f}, {s * .206f, -.105f, -.040f}, .0125f, .0125f, 6, M_CLOTH, shade(c, .86f), .86f);
}

static uint32_t pyStripe(int i) { return i & 1 ? rgb(30, 78, 88) : rgb(222, 208, 176); }

static void pyScarf(Mesh& m, const m4& xf) {
  const int around = 48, tube = 6;
  for (int wrap = 0; wrap < 2; wrap++) {
    PyGrid ring(around + 1, tube + 1);
    for (int j = 0; j <= tube; j++)
      for (int k = 0; k <= around; k++) {
        float a = 2 * PI * (k % around) / around, b = 2 * PI * (j % tube) / tube - PI / 2, rib = (k & 1) ? -.0022f : .0014f, puff = .0205f + .0035f * sinf(a * 3 + 1 + wrap * 2) + rib, low = -.016f * std::max(0.f, sinf(a));
        float out = (wrap ? .074f : .081f) + puff * cosf(b), y = (wrap ? .588f : .555f) + low * (wrap ? .6f : 1) + .022f * sinf(b) + .007f * sinf(a * 2 + wrap);
        ring.set(j, k, {out * cosf(a) * 1.04f, y, .008f - out * sinf(a) * 1.02f}, shade(pyStripe((k % around) / 4 + wrap), (k & 1) ? .74f : 1.05f), .50f + .50f * saturate(cosf(b) + .35f));
      }
    pyStitch(m, xf, ring, M_CLOTH, true);
  }
  pyBall(m, xf, {-.040f, .548f, -.088f}, {.030f, .034f, .024f}, 14, M_CLOTH, pyStripe(1));
}

enum PyPart { PP_TORSO, PP_HEAD, PP_THL, PP_THR, PP_SHL, PP_SHR, PP_FTL, PP_FTR, PP_UAL, PP_UAR, PP_FAL, PP_FAR, PP_PELVIS, PP_HDL, PP_HDR, PP_N };

struct PyJ {
  m4 m[PP_N]{};
  bool grip = false, held = false;
  float wrist[2] = {}, gazeYaw = 0, gazePitch = 0;
  float seat = 0, seatZ = -9;
};

static void pyPart(Mesh& m, const m4& xf, int part, const PyDress& d, bool grip) {
  float side = part >= PP_HDL ? (part == PP_HDR ? 1.f : -1.f) : (part & 1) ? 1.f : -1.f;
  switch (part) {
    case PP_TORSO: pyTorso(m, xf, d); pyBag(m, xf, d); if (d.pick(LS_TOP) == TOP_RAIN && !d.lod) pyScarf(m, xf); return;
    case PP_HEAD: pyHead(m, xf, d); return;
    case PP_PELVIS: pyPelvis(m, xf, d); return;
    case PP_THL: case PP_THR: pyThigh(m, xf, d, side); return;
    case PP_SHL: case PP_SHR: pyShin(m, xf, d, side); return;
    case PP_FTL: case PP_FTR: pyFoot(m, xf, d, side); return;
    case PP_UAL: case PP_UAR: pyUpperArm(m, xf, d, side); return;
    case PP_FAL: case PP_FAR: pyForearm(m, xf, d, side); return;
    default: pyHand(m, xf, d, side, grip);
  }
}

struct PyBody { GpuMesh part[PP_N], fist[2], eye, blink, coat, held, face[MOOD_COUNT]; };

static PyBody pyBodyBuild(const Look& look, int lod, const PyCast* cast = nullptr) {
  PyBody b{};
  PyDress d{look, lod, cast ? cast->shape.belly : 0, cast ? cast->head : look.v[LS_BODY] ? pyHeroHead + 1 : pyHeroHead, cast ? cast->garb : 0u, cast != nullptr};
  pyHeadReady(d.head);
  pyUseHead(d.head);
  m4 grown = scaleM({pyK, pyK, pyK});
  for (int i = 0; i < PP_N; i++) {
    Mesh m;
    pyPart(m, grown, i, d, false);
    b.part[i] = rdUpload(m);
  }
  for (int s = 0; s < 2; s++) {
    Mesh m;
    pyPart(m, grown, PP_HDL + s, d, true);
    b.fist[s] = rdUpload(m);
  }
  if (!lod) {
    Mesh eye, blink;
    pyEyeBall(eye, grown, d, {0, 0, 0});
    pyBlink(blink, grown, d);
    b.eye = rdUpload(eye);
    b.blink = rdUpload(blink);
    for (int k = 0; k < MOOD_COUNT; k++) {
      Mesh face;
      pyMouth(face, grown, d, pyMoods[k]);
      for (float s : {-1.f, 1.f}) pyBrow(face, grown, d, s, pyMoods[k]);
      b.face[k] = rdUpload(face);
    }
  }
  if (cast) {
    Mesh eye, blink, held;
    pyEyeBall(eye, grown, d, {0, 0, 0});
    pyBlink(blink, grown, d);
    b.eye = rdUpload(eye);
    b.blink = rdUpload(blink);
    if (cast->hold) {
      pyPart(held, grown, PP_HDR, d, true);
      pyHeld(held, grown, cast->hold, 7);
      b.held = rdUpload(held);
    }
  }
  if (lod && (d.pick(LS_TOP) == TOP_RAIN || d.garb & GB_SKIRT)) {
    Mesh m;
    pyCoat(m, grown, d);
    b.coat = rdUpload(m);
  }
  return b;
}

static void pyBodyFree(PyBody& b) {
  for (GpuMesh& g : b.part) rdFree(g);
  for (GpuMesh& g : b.fist) rdFree(g);
  for (GpuMesh& g : b.face) rdFree(g);
  for (GpuMesh* g : {&b.eye, &b.blink, &b.coat, &b.held})
    if (*g) rdFree(*g);
  b = {};
}

static m4 pyBuildScale(const Look& look) { return look.v[LS_BODY] == 1 ? scaleM({.925f, .945f, .935f}) : mIdent(); }

static m4 pyCoatAt(const PyJ& j) {
  const m4& P = j.m[PP_PELVIS];
  float ahead = 0, behind = 0;
  for (int s = 0; s < 2; s++) {
    const m4& T = j.m[PP_THL + s];
    float f = T.m[4] * P.m[8] + T.m[5] * P.m[9] + T.m[6] * P.m[10];
    ahead = std::max(ahead, f);
    behind = std::max(behind, -f);
  }
  float spread = std::max(ahead, behind), seated = smoothstep(.55f, .90f, ahead);
  return P * rotX(.65f * asinf(clampf(P.m[9], -.9f, .9f)) * smoothstep(.97f, .70f, fabsf(P.m[9])) - .10f * spread * (1 - seated)) * scaleM({1 + .06f * spread, 1 - .45f * seated, 1 + .90f * std::min(spread, .28f)});
}

static v3 pyInto(const m4& M, v3 w, bool point) {
  if (point) w = w - v3{M.m[12], M.m[13], M.m[14]};
  v3 out;
  float* o = &out.x;
  for (int i = 0; i < 3; i++) {
    v3 axis{M.m[i * 4], M.m[i * 4 + 1], M.m[i * 4 + 2]};
    o[i] = dot(axis, w) / dot(axis, axis);
  }
  return out;
}

static struct PyDrape {
  GpuMesh mesh = 0;
  float time = -1, yaw = 0, spin = 0, spinV = 0, vent = 0;
  m4 root{};
  v3 last{1e9f, 0, 0}, flow{}, rate{}, now[2][8], was[2][8];
} pyDrape;

static v3 pyShove(v3 p, v3 a, v3 b, float ra, float rb, v3 out) {
  v3 d = b - a;
  float t = saturate(dot(p - a, d) / std::max(1e-6f, dot(d, d))), R = lerp(ra, rb, t);
  v3 w = p - (a + d * t);
  float l = len(w);
  if (l >= R) return p;
  return p + (l > 1e-4f ? w / l : out) * (R - l);
}

static void pyDrapeSkirt(Mesh& m, const PyDress& d, const PyJ& J, v3 down, v3 flow) {
  const int half = 19, rows = 10, columns = 2 * (half + 1);
  static const float level[rows + 1] = {0, .09f, .20f, .32f, .44f, .56f, .68f, .80f, .90f, .955f, 1};
  const m4& P = J.m[PP_PELVIS];
  uint32_t c = pyCoatTint(d);
  float hips = d.slender() ? 1.03f : 1, drop = .438f, speed = std::min(1.f, len(flow) * 1.6f);
  v3 at[rows + 1][columns], up = norm(mulD(P, {0, 1, 0})), joint[2][3];
  for (int s = 0; s < 2; s++)
    for (int k = 0; k < 3; k++) {
      const m4& M = J.m[(k == 0 ? PP_THL : k == 1 ? PP_SHL : PP_FTL) + s];
      joint[s][k] = {M.m[12], M.m[13], M.m[14]};
    }
  v3 core = mulP(P, {0, .02f, 0}), rump = mulP(P, {0, -.09f, .02f});
  auto solid = [&](v3 p, v3 out) {
    p = pyShove(p, core, rump, .128f, .128f, out);
    for (int s = 0; s < 2; s++) {
      p = pyShove(p, joint[s][0], joint[s][1], .112f, .102f, out);
      p = pyShove(p, joint[s][1], joint[s][2], .102f, .088f, out);
    }
    float floor = (p.z > J.seatZ ? J.seat : 0) + .014f;
    if (p.y < floor) p.y = floor;
    return p;
  };
  auto angle = [&](int k) {
    float s = k <= half ? .512f * k / half : .488f + .512f * (k - half - 1) / half;
    return PI / 2 + .10f + (2 * PI - .20f) * s;
  };
  for (int k = 0; k < columns; k++) {
    float a = angle(k), cs = cosf(a), sn = sinf(a), square = powf(powf(fabsf(cs), 2.1f) + powf(fabsf(sn), 2.1f), -1 / 2.1f), side = k <= half ? 1.f : -1.f;
    float back = powf(std::max(0.f, -sn), 8), rim = powf(std::max(0.f, sn), 10);
    v3 p = mulP(P, {.176f * hips * cs * square, .060f, -(sn > 0 ? .128f : .122f) * sn * square}), out = norm(mulD(P, {cs, 0, -sn})), around = norm(cross(up, out));
    at[0][k] = p;
    for (int j = 1; j <= rows; j++) {
      float t = level[j], seg = (t - level[j - 1]) * drop;
      v3 hang = norm(lerp(-up, down, .25f + .75f * smoothstep(0, .5f, t))), sway = flow * (.25f + .95f * t);
      float flap = sinf(gTime * 13 + a * 2.5f - t * 4) * .22f * speed * t;
      v3 dir = norm(hang + sway + out * (.17f + .10f * rim + flap) + around * (pyDrape.spin * t + side * back * (.05f - pyDrape.vent * .30f * smoothstep(.30f, .80f, t))) + (rim > .1f ? around * (side * rim * .10f * t) : v3{0, 0, 0}));
      v3 q = p + dir * seg;
      float rest = 1;
      for (int pass = 0; pass < 2; pass++) {
        v3 free = q;
        q = solid(q, out);
        if (J.seat > 0 && free.y < J.seat && q.y >= J.seat) rest = .16f;
        q = p + norm(q - p) * (seg * rest);
      }
      at[j][k] = p = solid(q, out);
    }
  }
  for (int pass = 0; pass < 2; pass++)
    for (int j = 2; j <= rows; j++) {
      v3 line[columns];
      for (int k = 0; k < columns; k++) {
        int lo = k <= half ? 0 : half + 1, hi = k <= half ? half : columns - 1;
        line[k] = at[j][k] * .5f + (at[j][std::max(lo, k - 1)] + at[j][std::min(hi, k + 1)]) * .25f;
      }
      for (int k = 0; k < columns; k++) at[j][k] = pass ? solid(line[k], norm(mulD(P, {cosf(angle(k)), 0, -sinf(angle(k))}))) : line[k];
    }
  m4 grown = scaleM({pyK, pyK, pyK});
  for (int part = 0; part < 2; part++) {
    int from = part * (half + 1);
    PyGrid shell(half + 1, rows + 1), lining(half + 1, rows + 2);
    for (int j = 0; j <= rows; j++)
      for (int k = 0; k <= half; k++) {
        float t = level[rows - j], a = angle(from + k), sn = sinf(a), edge = std::min(k, half - k), pleat = sinf(a * 7 + 1.4f * sinf(a * 2)), fold = pleat * t;
        int i = from + k, l = std::max(0, k - 1) + from, h = std::min(half, k + 1) + from;
        v3 p = at[rows - j][i], along = at[std::max(0, rows - j - 1)][i] - at[std::min(rows, rows - j + 1)][i], out = norm(cross(at[rows - j][h] - at[rows - j][l], along));
        bool seam = t > .93f && t < .97f, pocket = sn > .05f && sn < .80f && t > .15f && t < .40f;
        float lift = .0125f + .0115f * fold + (part ? 0 : .005f * powf(std::max(0.f, -sn), 40)) + (pocket ? .007f : 0);
        shell.set(j, k, p + out * lift, shade(c, (seam ? .78f : t > .98f || edge < .5f ? 1.13f : 1) * (.96f + .13f * fold) * (pocket && t > .30f ? 1.08f : 1)), (.62f + .38f * smoothstep(.03f, .16f, t)) * (.86f + .20f * fold));
        lining.set(rows - j, k, p - out * .003f, shade(c, .46f), .55f);
        if (!j) lining.set(rows + 1, k, p + out * lift, shade(c, 1.05f), .7f);
      }
    pyStitch(m, grown, shell, M_CLOTH, false);
    pyStitch(m, grown, lining, M_CLOTH, false);
    for (int j = 0; j < rows; j++)
      for (int k : {0, half}) {
        v3 a = shell.p[j * shell.w + k], b = shell.p[(j + 1) * shell.w + k], e = lining.p[(rows - j) * lining.w + k], f = lining.p[(rows - j - 1) * lining.w + k];
        if (k) m.quad(a * pyK, e * pyK, f * pyK, b * pyK, M_CLOTH, shade(c, 1.05f), {0, 0}, {.01f, .04f});
        else m.quad(e * pyK, a * pyK, b * pyK, f * pyK, M_CLOTH, shade(c, 1.05f), {0, 0}, {.01f, .04f});
      }
  }
}

static void pyDrapeTail(Mesh& m, const m4& T, const v3* node, float turn) {
  const int rows = 21, around = 10;
  m4 grown = scaleM({pyK, pyK, pyK});
  v3 wide = norm(mulD(T, {cosf(turn), .10f, sinf(turn)}));
  PyGrid g(around + 1, rows + 1);
  v3 tip{}, along{}, side{}, out{};
  for (int j = 0; j <= rows; j++) {
    float t = 7 * (1 - (float)j / rows), u = t - std::min(6, (int)t);
    int i = std::min(6, (int)t);
    v3 a = node[std::max(0, i - 1)], b = node[i], c = node[i + 1], e = node[std::min(7, i + 2)];
    v3 p = (b * 2 + (c - a) * u + (a * 2 - b * 5 + c * 4 - e) * (u * u) + (b * 3 - a - c * 3 + e) * (u * u * u)) * .5f, dir = norm(node[std::min(7, i + 1)] - node[i]);
    v3 w = norm(wide - dir * dot(wide, dir)), o = norm(cross(w, dir));
    if (!j) tip = p, along = dir, side = w, out = o;
    float reach = .036f * (1 + .035f * t), curl = .010f * sinf(t * 1.1f + turn);
    for (int k = 0; k <= around; k++) {
      float q = 2 * PI * (k % around) / around, rib = (k & 1) ? .76f : 1.05f;
      g.set(j, k, p + w * (reach * cosf(q)) + o * ((.0085f + ((k & 1) ? -.0022f : .0016f)) * sinf(q) + curl * cosf(q) * cosf(q)), shade(pyStripe(j / 3), rib * ((j % 3) ? 1 : .90f)), (k & 1) ? .72f : 1);
    }
  }
  pyStitch(m, grown, g, M_CLOTH, true);
  for (int i = 0; i < 7; i++) {
    float x = (i - 3) / 3.f;
    v3 a = tip + side * (x * .034f) - along * .004f, b = a + along * .028f + side * (.004f * x + .003f * sinf(i * 4.f)) + out * (.004f * sinf(i * 2.3f)), e = b + along * .024f + side * (.006f * sinf(i * 7.f + gTime * 3));
    v3 path[3] = {a, b, e};
    const float w[3] = {.0032f, .0036f, .0022f};
    pySweep(m, grown, path, w, 3, 3, M_CLOTH, pyStripe(i & 1 ? 0 : 1));
  }
}

static float pyDrapeFloor = -1e9f;  // the scarf comes to rest here: on the grass or the bench somebody lies on
static void pyDrapeDraw(const m4& frame, const Look& look, const PyJ& J, const m4& shrink, uint32_t tint) {
  PyDrape& D = pyDrape;
  bool same = gTime == D.time && !memcmp(&D.root, &frame, sizeof frame);
  if (!same || !D.mesh) {
    v3 at{frame.m[12], frame.m[13], frame.m[14]}, step = at - D.last;
    float dt = clampf(gTime - D.time, 0, .05f), yaw = atan2f(frame.m[8], frame.m[10]);
    bool reset = len(step) > 1.2f || gTime - D.time > .5f || gTime < D.time;
    const m4& T = J.m[PP_TORSO];
    static const v3 anchor[2] = {{-.045f, .545f, -.108f}, {.045f, .592f, .108f}};
    if (reset) {
      D.flow = D.rate = {0, 0, 0};
      D.spin = D.spinV = 0;
      for (int k = 0; k < 2; k++)
        for (int i = 0; i < 8; i++) D.now[k][i] = D.was[k][i] = mulP(frame * T, anchor[k] + v3{0, -.045f * i, (k ? 1 : -1) * .06f});
    } else if (dt > 1e-4f) {
      v3 v = step / dt, want = v3{v.x, v.y * 1.3f, v.z} * -.085f;
      float l = len(want), turn = clampf(wrapPi(yaw - D.yaw) / dt * -.13f, -.7f, .7f);
      if (l > .85f) want = want * (.85f / l);
      D.rate += ((want - D.flow) * 150 - D.rate * 13) * dt;
      D.flow += D.rate * dt;
      D.spinV += ((turn - D.spin) * 130 - D.spinV * 11) * dt;
      D.spin += D.spinV * dt;
    }
    m4 body = frame * T;
    auto keepOut = [&](v3 w) {
      v3 p = pyInto(body, w, true);
      float x = p.x / .215f, z = (p.z - .004f) / (p.z < 0 ? .200f : .182f), q = sqrtf(x * x + z * z);
      if (q < 1 && p.y < .535f) p.x /= std::max(q, .2f), p.z = .004f + (p.z - .004f) / std::max(q, .2f);
      w = mulP(body, p);
      w.y = std::max(w.y, pyDrapeFloor);
      return w;
    };
    v3 fall{0, -1, 0};  // lying down, coat and scarf lie along the body instead of hanging at right angles to it
    if (pyDrapeFloor > -1e8f) fall = norm(norm(v3{body.m[4], body.m[5], body.m[6]}) * -1.f + v3{0, -.12f, 0});
    int substeps = reset ? 90 : std::clamp((int)lrintf(dt * 120), 0, 6);
    for (int n = 0; n < substeps; n++)
      for (int k = 0; k < 2; k++) {
        v3 root = mulP(body, anchor[k]);
        for (int i = 1; i < 8; i++) {
          v3 now = D.now[k][i], gust{.35f * sinf(gTime * 1.9f + i * .5f + k), 0, .35f * cosf(gTime * 1.4f + i * .6f + k)};
          D.now[k][i] = now + (now - D.was[k][i]) * .955f + (fall * 8.5f + gust) * (1 / 14400.f);
          D.was[k][i] = now;
        }
        D.now[k][0] = root;
        for (int pass = 0; pass < 3; pass++)
          for (int i = 1; i < 8; i++) {
            v3 d = D.now[k][i] - D.now[k][i - 1];
            float gap = len(d), fix = (gap - .047f) / std::max(gap, 1e-4f);
            if (i > 1) D.now[k][i - 1] += d * (fix * .5f), D.now[k][i] -= d * (fix * .5f);
            else D.now[k][i] -= d * fix;
            D.now[k][i] = keepOut(D.now[k][i]);
          }
      }
    v3 lift[2];
    for (int s = 0; s < 2; s++) lift[s] = mulP(frame, v3{J.m[PP_SHL + s].m[12], J.m[PP_SHL + s].m[13], J.m[PP_SHL + s].m[14]});
    D.vent = saturate(len(lift[0] - lift[1]) * 1.6f - .25f + len(D.flow) * .5f);
    D.time = gTime, D.last = at, D.yaw = yaw, D.root = frame;
    PyDress d{look, 0};
    Mesh m;
    pyDrapeSkirt(m, d, J, norm(pyInto(frame, fall, false)), pyInto(frame, D.flow, false));
    for (int k = 0; k < 2; k++) {
      v3 node[8];
      for (int i = 0; i < 8; i++) node[i] = pyInto(frame, D.now[k][i], true);
      pyDrapeTail(m, T, node, k ? .12f : -.25f);
    }
    if (D.mesh) rdFree(D.mesh);
    D.mesh = rdUpload(m);
  }
  rdDrawAt(D.mesh, frame * shrink, tint);
}

static void pyBodyDraw(const PyBody& b, const Look& look, const m4& root, const PyJ& j, uint32_t tint, float seed = -1) {
  m4 frame = root * pyBuildScale(look), shrink = scaleM({1 / pyK, 1 / pyK, 1 / pyK});
  bool hero = b.face[0], main = gPass == PS_MAIN;
  for (int i = 0; i < PP_HDL; i++)
    if (hero || main || i < PP_FTL || i > PP_FTR) rdDrawAt(b.part[i], frame * j.m[i] * shrink, tint);
  if (hero || main)
    for (int s = 0; s < 2; s++) rdDrawAt(s && j.held && b.held ? b.held : j.grip ? b.fist[s] : b.part[PP_HDL + s], frame * j.m[PP_FAL + s] * translate({0, -.238f, 0}) * rotX(j.wrist[s]) * shrink, tint);
  if (b.coat) rdDrawAt(b.coat, frame * pyCoatAt(j) * shrink, tint);
  if (hero && look.v[LS_TOP] == TOP_RAIN) pyDrapeDraw(frame, look, j, shrink, tint);
  if (!main) return;
  float now = gTime + std::max(0.f, seed), beat = now / 1.35f, k = floorf(beat), blink = fmodf(now + 1, 3.7f);
  auto aim = [&](float i, int axis) { uint32_t h = hash2((int)i + (int)(seed * 10), 91 + axis); return h & 1 ? 0.f : ((h >> 4) & 255) / 127.5f - 1; };
  float go = smoothstep(0, .07f, beat - k), yaw = clampf(lerp(aim(k - 1, 0), aim(k, 0), go) * .20f + (hero ? pyHY * .45f : j.gazeYaw), -.32f, .32f), pitch = lerp(aim(k - 1, 1), aim(k, 1), go) * .08f + j.gazePitch;
  for (int s = 0; s < 2; s++) rdDrawAt(b.eye, frame * j.m[PP_HEAD] * translate(pyEyeAt(s ? 1.f : -1.f)) * rotY(yaw) * rotX(pitch) * shrink, tint);
  if (hero) rdDrawAt(b.face[pyMoodNow], frame * j.m[PP_HEAD] * shrink, tint);
  if ((hero && pyMoodNow == MOOD_WINCE) || blink < .13f || (blink > 1.9f && blink < 2.0f && ((int)((now + 1) / 3.7f) & 1))) rdDrawAt(b.blink, frame * j.m[PP_HEAD] * shrink, tint);
}

struct PyX{ float crouch=0,push=-1,air=0,tuck=0,grab=0,lean=0,wob=0,seat=.90f,wave=0,old=0,gait=1,hdy=0,hdz=0,tilt=0,axle=.125f,limp=0,bounce=0; bool pedal=true; bool stand=false; };
static m4 pyBasis(v3 o,v3 down,v3 fwd){ v3 y=-norm(down),z=-norm(fwd-y*dot(fwd,y)),x=cross(y,z); return{{x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,o.x,o.y,o.z,1}}; }
static void pyLegIK(PyJ&J,int s,v3 hip,v3 ank,v3 pole,float footYaw,float footPitch){
  const float a=.43f,b=.42f; v3 d=ank-hip; float L=clampf(len(d),.2f,a+b-.004f); v3 u=norm(d),k=norm(pole-u*dot(pole,u)); float ca=clampf((a*a+L*L-b*b)/(2*a*L),-1,1),sa=sqrtf(1-ca*ca);
  v3 t=u*ca+k*sa,kn=hip+t*a,an=hip+u*L; v3 fw=k*ca-u*sa; J.m[PP_THL+s]=pyBasis(hip,t,fw); v3 sh=an-kn; J.m[PP_SHL+s]=pyBasis(kn,sh,fw+sh*.01f); J.m[PP_FTL+s]=trs(an,footYaw,footPitch,0,{1,1,1}); }
static void pyArmIK(PyJ&J,int s,v3 hand,v3 pole){ const float a=.29f,b=.33f; m4&U=J.m[PP_UAL+s]; v3 o{U.m[12],U.m[13],U.m[14]},d=hand-o; float L=clampf(len(d),.12f,a+b-.004f); v3 u=norm(d),k=norm(pole-u*dot(pole,u)); float ca=clampf((a*a+L*L-b*b)/(2*a*L),-1,1),sa=sqrtf(1-ca*ca); v3 t=u*ca+k*sa,e=o+t*a,h=o+u*L,fw=norm(u*sa-k*ca); U=pyBasis(o,t,fw); J.m[PP_FAL+s]=pyBasis(e,h-e,norm(fw+v3{0,.15f,0})); }
static void pyUpper(PyJ&J,const m4&P,float sy,float sp,float sr,float hy,float hp,const float*sh,const float*out,const float*el){
  m4 T=P*rotY(sy)*rotX(sp)*rotZ(sr); J.m[PP_PELVIS]=P; J.m[PP_TORSO]=T; J.m[PP_HEAD]=T*translate({0,.548f,0})*rotY(hy+pyHY)*rotX(hp+pyHP)*scaleM(gFun.head?v3{2.3f,2.25f,2.3f}:v3{1.17f,1.16f,1.17f});
  for(int s=0;s<2;s++){ float d=s?1.f:-1.f; m4 A=T*translate({d*.183f,.448f,.002f})*rotX(sh[s])*rotZ(-d*out[s]); J.m[PP_UAL+s]=A; J.m[PP_FAL+s]=A*translate({0,-.29f,0})*rotX(el[s])*rotZ(d*.12f); } }

static float pyStride(float speed) { return speed < 1.5f ? .55f + .665f * speed : 1.55f + .46f * (speed - 1.5f); }

static void pyWalk(PyJ& J, float ph, float sp, const PyX& X) {
  float run = smoothstep(1.9f, 3.4f, sp), haste = saturate((sp - 3) / 4), duty = lerp(.60f, lerp(.42f, .30f, haste), run), travel = pyStride(sp) * duty, cs = cosf(ph), sn = sinf(ph), lively = saturate(sp / 1.1f);
  J.grip = run > .5f;
  float bob = lerp(.028f * lively * (.8f + .9f * X.bounce), -.046f, run) * cosf(2 * (ph - duty * PI)) - .022f * X.limp * std::max(0.f, sn), lean = lerp(.045f, .16f + .09f * haste, run) + X.old * .16f;
  m4 P = translate({-.024f * sn * (1 - run), lerp(.896f, .872f, run) + bob, 0}) * rotY(.20f * cs * lively) * rotX(-lean) * rotZ(-(.072f + .060f * X.limp) * sn * lively);
  for (int s = 0; s < 2; s++) {
    float q = ph / (2 * PI) + s * .5f, d = s ? 1.f : -1.f;
    q -= floorf(q);
    bool planted = q < duty;
    float u = planted ? q / duty : (q - duty) / (1 - duty), strike = lerp(.30f, .05f, run) * lively, push = -lerp(.80f, 1.0f, run) * lively, glide = smoothstep(0, 1, u);
    float pitch = planted ? strike * saturate(1 - u / .16f) + push * powf(saturate((u - .50f) / .50f), 1.5f) : lerp(push, strike, smoothstep(.05f, .8f, u));
    float z = travel * (planted ? u - .44f : .56f - glide), heel = planted ? (u < .3f ? 1.f : 0) : glide, c = cosf(pitch), k = sinf(pitch), arm = lerp(.13f, -.055f, heel);
    v3 ankle{d * lerp(.088f, .055f, run), .080f * c - arm * k, z - arm + arm * c + .080f * k};
    if (!planted) ankle.y += lerp(.045f * lively, .20f + .16f * haste, run) * sinf(PI * powf(u, .8f));
    pyLegIK(J, s, mulP(P, {d * .088f, -.02f, 0}), ankle, {d * .10f, 0, -1}, d * .07f, pitch);
  }
  float swing = lerp(.62f * lively, .94f + .2f * haste, run) * X.gait, bend = lerp(.22f, 1.45f, run);
  float sh[2] = {-swing * cs + .04f, swing * cs + .04f}, out[2] = {.15f, .15f}, el[2] = {bend + .34f * std::max(0.f, -cs) * lively, bend + .25f * std::max(0.f, cs) * lively};
  pyUpper(J, P, -.40f * cs * lively, -X.old * .28f - .05f * run * cosf(2 * ph), .072f * sn * lively, .13f * cs * lively, lean * .8f + X.old * .26f + .035f * lively * sinf(2 * ph), sh, out, el);
}

static void pyStandStill(PyJ& J, float seed) {
  float t = gTime * .23f + seed, shift = sinf(t) + .35f * sinf(t * 2.3f + 1), breath = sinf(gTime * 1.65f + seed), look = sinf(t * .71f + 2);
  shift = clampf(shift, -1, 1);
  m4 P = translate({.030f * shift, .904f - .006f * fabsf(shift), .004f * breath}) * rotY(.06f * look) * rotX(-.012f) * rotZ(-.045f * shift);
  float sh[2] = {.05f + .015f * breath, .08f - .015f * breath}, out[2] = {.115f + .012f * breath, .115f + .012f * breath}, el[2] = {.26f + .06f * shift, .26f - .06f * shift};
  pyUpper(J, P, -.05f * look, .018f * breath, .055f * shift, .18f * look, .02f - .018f * breath, sh, out, el);
  pyLegIK(J, 0, mulP(P, {-.088f, -.02f, 0}), {-.118f, .08f, .015f}, {-.18f, 0, -1}, -.20f, 0);
  pyLegIK(J, 1, mulP(P, {.088f, -.02f, 0}), {.122f, .08f, -.045f}, {.20f, 0, -1}, .24f, 0);
}

static void pyArmIK(PyJ&, int, v3, v3);

static void pyIdleLife(PyJ& J, float still) {
  float t = fmodf(still, 17);
  auto span = [&](float a, float b) { return smoothstep(a, a + .55f, t) * (1 - smoothstep(b - .55f, b, t)); };
  float scarf = span(3.5f, 6.2f), tap = span(7.5f, 10.5f), shade0 = span(12, 15.5f);
  auto reach = [&](int s, v3 goal, float w, v3 pole) {
    if (w > .001f) pyArmIK(J, s, lerp(mulP(J.m[PP_FAL + s], {0, -.33f, 0}), goal, w), pole);
  };
  float tug = .014f * sinf(t * 7);
  if (scarf > 0) {
    reach(0, {-.085f, 1.375f + tug, -.185f}, scarf, {-1, -.8f, .1f});
    reach(1, {.095f, 1.375f - tug, -.185f}, scarf, {1, -.8f, .1f});
  }
  if (shade0 > 0) reach(1, {.050f, 1.665f, -.165f}, shade0, {1, .15f, -.2f}), J.wrist[1] = .25f * shade0;
  if (tap > 0) J.m[PP_FTR] = J.m[PP_FTR] * translate({0, -.06f, .055f}) * rotX(tap * .34f * std::max(0.f, sinf(t * 13))) * translate({0, .06f, -.055f});
}

static void pySportPose(PyJ& J, int pose, float ph, float amount);

static void pyPose(PyJ&J,int pose,float ph,float sp,const PyX&X){
  if(pose==0){pyWalk(J,ph,sp,X);return;} if(pose==3){pyStandStill(J,ph);return;} if(pose>=14){pySportPose(J,pose,ph,sp);return;}
  if(pose==5||(pose==2&&X.stand)){
    J.grip=pose==2; float w=0,run=0,amp=0,br=sinf(gTime*1.7f+ph)*.012f; float hip[2],kn[2],an[2]; amp*=X.gait*(1-.35f*X.old);
    for(int s=0;s<2;s++){float q=ph+(s?PI:0),c=std::max(0.f,cosf(q+.55f)); hip[s]=amp*sinf(q)+w*lerp(.05f,.24f,run); kn[s]=.05f+w*(.08f+.25f*run+lerp(.95f,1.55f,run)*c*sqrtf(c)); {float f=std::max(0.f,sinf(q)),bk=std::max(0.f,-sinf(q+.25f)); an[s]=-(hip[s]-kn[s])*.62f+w*(.42f*f*f*f*(1-run*.6f)-.34f*bk*bk);}
      if(pose==3){hip[s]=s?.02f:.10f;kn[s]=s?.03f:.20f;an[s]=s?.01f:.10f;} if(pose==5){hip[s]=s?.35f:.85f;kn[s]=s?.9f:1.0f;an[s]=-.3f;} if(pose==2){hip[s]=s?.02f:.12f;kn[s]=.12f;an[s]=0;} }
    m4 P=translate({pose==3?.022f:w*.020f*cosf(ph),.93f,0})*rotY(-amp*.22f*sinf(ph))*rotX(-w*lerp(.03f,.17f,run)-X.old*.10f)*rotZ(pose==3?.05f:w*.045f*cosf(ph));
    for(int s=0;s<2;s++){float d=s?1.f:-1.f; m4 A=P*translate({d*.088f,-.02f,0})*rotY(d*.10f)*rotX(hip[s])*rotZ(-d*(w>0?.0f:.045f)); m4 B=A*translate({0,-.43f,0})*rotX(-kn[s]); J.m[PP_THL+s]=A;J.m[PP_SHL+s]=B;J.m[PP_FTL+s]=B*translate({0,-.42f,0})*rotX(an[s]);}
    float a=amp*lerp(.75f,1.05f,run)*sinf(ph),sh[2]={-a+.05f,a+.05f},out[2]={.13f+br,.13f+br},el[2]={.22f+w*.12f+1.15f*run*w+.2f*std::max(0.f,-a),.22f+w*.12f+1.15f*run*w+.2f*std::max(0.f,a)};
    if(pose==5){sh[0]=.5f;sh[1]=-.3f;out[0]=out[1]=.75f;el[0]=el[1]=.7f;} if(pose==2){sh[0]=sh[1]=.72f;out[0]=out[1]=.16f;el[0]=el[1]=.75f;}
    pyUpper(J,P,amp*.42f*sinf(ph),-br*.7f-X.old*.22f,pose==3?-.06f:-w*.03f*cosf(ph),-amp*.2f*sinf(ph),w*lerp(.02f,.13f,run)+X.old*.26f,sh,out,el);
    float lo=1e9f; for(int s=0;s<2;s++){lo=std::min(lo,mulP(J.m[PP_FTL+s],{0,-.08f,.075f}).y);lo=std::min(lo,mulP(J.m[PP_FTL+s],{0,-.08f,-.18f}).y);}
    float up=-lo+(run*w>0?.055f*run*w*(1-cosf(2*ph+.9f))*.5f:0)+(X.stand?.17f:0); if(pose==5)up=-lo-.02f; for(auto&m:J.m)m.m[13]+=up; if(pose==2){ for(auto&m:J.m)m.m[13]-=.045f; for(int s=0;s<2;s++){ pyArmIK(J,s,{s?.23f:-.23f,1.12f,-.30f},{s?.8f:-.8f,-1,.4f}); const m4&h=J.m[PP_THL+s]; pyLegIK(J,s,{h.m[12],h.m[13],h.m[14]},s?v3{.030f,.25f,.23f}:v3{-.030f,.25f,-.06f},{s?.25f:-.12f,0,-1},s?.35f:-.05f,0); } } return; }
  if(pose==6){ pyMoodNow=MOOD_CALM; J.seat=.385f; J.seatZ=-.10f; m4 P=translate({0,.49f,.16f})*rotX(.10f); bool k=X.wave>.5f; float br=.015f*sinf(ph),sh[2]={.55f,.55f},out[2]={.16f,.16f},el[2]={1.05f,1.05f}; pyUpper(J,P,.05f,-.22f+br,0,k?.3f:-.2f,.12f-br,sh,out,el); for(int s=0;s<2;s++){float d=s?1.f:-1.f;pyArmIK(J,s,{d*.13f,s&&k?.66f:.60f,-.19f+(s?.03f:0)},{d*.9f,-.4f,.5f});J.wrist[s]=.25f;} for(int s=0;s<2;s++){float d=s?1.f:-1.f; bool cr=k&&s; pyLegIK(J,s,mulP(P,{d*.088f,-.02f,0}),cr?v3{-.03f,.30f,-.44f}:v3{d*.11f,.08f,-.30f-(s?.06f:0)},{d*.12f,1,-.6f},d*.1f,cr?.35f:0);} return; }
  if(pose>=7&&pose!=11){
    float a=sinf(ph),c2=cosf(ph),b2=sinf(2*ph); v3 pp{.022f,.915f,0},f0{-.12f,.08f,.02f},f1{.13f,.08f,-.05f}; float yw=0,pi=0,ro=.03f,sy=0,sp=0,hy=0,hp=0,sh[2]={.1f,.1f},out[2]={.15f,.15f},el[2]={.3f,.3f}; v3 h0{0,0,0},h1{0,0,0}; bool i0=false,i1=false;
    if(pose==7){pp={.055f*a,.885f+.022f*b2,.02f*c2};yw=.28f*a;ro=.07f*a;sy=-.24f*a;hy=.15f*c2;f0.y+=.05f*std::max(0.f,a);f1.y+=.05f*std::max(0.f,-a);i0=i1=true;h0={-.24f+.05f*a,1.18f+.09f*c2,-.34f};h1={.27f+.05f*a,1.26f-.10f*c2,-.32f};}
    else if(pose==8){pp={0,.90f,0};ro=.02f*a;sp=-.06f;hp=.22f;hy=.12f*a;float w=.045f*a;i0=i1=true;h0={-.27f-w,1.13f,-.24f};h1={.27f+w,1.16f,-.24f};}
    else if(pose==9){pi=-.12f;sp=-.16f;hp=.42f;float t=std::max(0.f,a);i1=true;h1={.24f+.10f*t,1.0f+.10f*t,-.34f-.18f*t};sh[0]=.45f;el[0]=1.2f;}
    else if(pose==10){pp={0,.86f,.10f};pi=.16f;sp=-.06f;f0={-.09f,.08f,-.18f};f1={.10f,.34f,.16f};i1=true;float t=smoothstep(.55f,.95f,a);h1=lerp(v3{.20f,1.03f,-.26f},v3{.06f,1.49f,-.22f},t);hp=.08f-.25f*t;sh[0]=-.1f;hy=-.3f*(1-t);}
    else if(pose==12){hp=-.40f+.02f*a;sp=-.10f;i0=i1=true;h0={-.05f,1.20f,-.27f};h1={.055f,1.19f+.006f*b2,-.26f};}
    else if(pose==13){i1=true;h1={.40f+.09f*a,1.72f,-.12f};ro=-.02f;hp=-.06f;}
    m4 P=translate(pp)*rotY(yw)*rotX(pi)*rotZ(ro); pyUpper(J,P,sy,sp+.008f*a,-ro*1.4f,hy,hp,sh,out,el); if(i0)pyArmIK(J,0,h0,{-.6f,-1,.35f}); if(i1)pyArmIK(J,1,h1,pose==13?v3{1,-.6f,.1f}:v3{.6f,-1,.35f});
    pyLegIK(J,0,mulP(P,{-.088f,-.02f,0}),f0,{-.12f,0,-1},-.18f,0); pyLegIK(J,1,mulP(P,{.088f,-.02f,0}),f1,{.12f,0,-1},.2f,pose==10?-.9f:0); return; }
  if(pose==11){ pyPose(J,0,ph,std::max(.4f,sp),X); pyArmIK(J,1,v3{.17f,1.22f,-.24f}+v3{0,.012f*cosf(2*ph),0},{.5f,-1,.4f}); return; }
  if(pose==2){ J.grip=true;
    float bz=X.pedal?X.axle-.125f:0,zs=X.pedal?.315f+bz:.21f,rk=X.pedal?.022f*sinf(ph)*saturate(sp*.4f):0; m4 P=translate({rk*.5f,X.seat,zs})*rotX(-.24f-X.tilt-(X.pedal?.10f:0))*rotZ(rk); float sh[2]={1.12f,1.12f},out[2]={.20f,.20f},el[2]={.42f,.42f}; pyUpper(J,P,rk*1.5f,-.12f,-rk*1.6f,0,X.pedal?.44f:.32f,sh,out,el);
    for(int s=0;s<2;s++)pyArmIK(J,s,{s?.27f:-.27f,X.seat+.09f+X.hdy,-.36f+bz-X.hdz},{s?.7f:-.7f,-1,.2f});
    for(int s=0;s<2;s++){float d=s?1.f:-1.f; v3 hp=mulP(P,{d*.088f,-.02f,0}); if(!X.pedal){pyLegIK(J,s,hp,{d*.13f,X.seat-.56f,-.10f},{d*.22f,.35f,-1},d*.06f,-.05f);continue;}
      float y=-d*.16f*cosf(ph),z=-d*.16f*sinf(ph),fp=-.10f-.22f*saturate(z/.16f*.5f+.5f-y); pyLegIK(J,s,hp,{d*.115f,.29f+y+.092f+.11f*-sinf(fp),X.axle+z+.105f},{d*.07f,.45f,-1},d*.05f,fp); } return; }
  if(pose==4){ float c=std::max(X.crouch,.6f); m4 P=translate({0,.90f-.30f*c,.06f})*rotX(-.35f); float sh[2]={.7f,.7f},out[2]={.25f,.25f},el[2]={.9f,.9f}; pyUpper(J,P,0,-.25f,0,0,.5f,sh,out,el);
    for(int s=0;s<2;s++){float d=s?1.f:-1.f;pyLegIK(J,s,mulP(P,{d*.088f,-.02f,0}),{d*.13f,.08f,s?.10f:-.08f},{d*.25f,0,-1},d*.15f,0);} return; }
  float c=saturate(X.crouch),b=0,dk=.112f+.08f,pt=0; if(X.push>=0){b=smoothstep(0,.22f,X.push)*(1-smoothstep(.76f,1,X.push));pt=X.push;}
  float py=lerp(1.12f,.12f,b),fold=.16f+.62f*c+.30f*b+.25f*X.grab; v3 pp{lerp(-.05f-.15f*c,.03f,b),dk+.795f-.37f*c-.095f*b-.03f*sinf((pt-.1f)*2*PI)*b+X.tuck*.10f,lerp(.02f,-.14f,b)};
  pp.z+=.13f*X.wave; m4 P=translate(pp)*rotZ(X.lean*.5f)*rotY(py)*rotX(-fold*.55f); float sw=sinf((pt-.2f)*2*PI)*b;
  float w=X.wob*sinf(gTime*9),o=.24f+.26f*c+.80f*X.air+.75f*fabsf(X.lean); float sh[2]={lerp(.25f,-.75f*sw+.15f,b)+w,lerp(.15f,.90f*sw+.1f,b)-w},out[2]={o*(1-.5f*b),o*(1-.5f*b)},el[2]={.62f+.35f*c,.50f+.45f*c};
  if(X.grab>0){sh[1]=lerp(sh[1],.55f,X.grab);out[1]=lerp(out[1],.12f,X.grab);el[1]=lerp(el[1],.15f,X.grab);out[0]=lerp(out[0],1.5f,X.grab);}
  pyUpper(J,P,lerp(-.18f,-.28f*sw,b)+X.lean*.6f,-fold*.6f,-X.lean*.25f,lerp(-.84f,-.1f+.15f*sw,b)+X.lean*.4f,fold*.72f,sh,out,el);
  float tk=X.tuck*.13f; v3 f0{.0f,dk+tk,lerp(-.235f,-.17f,b)},f1{0,dk+tk,.255f}; float fp=0;
  if(b>0){ float t=clampf((pt-.18f)/.56f,0,1),z=t<.62f?lerp(-.32f,.50f,t/.62f):lerp(.50f,.15f,(t-.62f)/.38f),y=.08f+(t<.12f?(.12f-t)*1.0f:t>.55f?.24f*sinf((t-.55f)/.45f*PI*.8f):0); f1=lerp(f1,v3{.24f,y,z},b); fp=-b*.6f*smoothstep(.45f,.7f,t); }
  v3 fw=yawFwd(py),rt=yawRight(py); pyLegIK(J,0,mulP(P,{-.088f,-.02f,0}),f0,fw*1.0f-rt*.35f,lerp(.98f,.08f,b),0); pyLegIK(J,1,mulP(P,{.088f,-.02f,0}),f1,fw*1.0f+rt*.35f,lerp(1.50f,.1f,b),fp);
}

uint32_t playerHoodie(int i){ static const uint32_t C[6]={rgb(112,108,103),rgb(176,162,138),rgb(66,84,70),rgb(118,62,60),rgb(70,86,108),rgb(158,118,58)}; return C[((i%6)+6)%6]; }
uint32_t playerBoard(int i){ static const uint32_t C[6]={rgb(150,58,46),rgb(56,92,98),rgb(182,146,74),rgb(52,54,60),rgb(98,112,78),rgb(172,158,136)}; return C[((i%6)+6)%6]; }

static void pyBuildBoard(Mesh&m){ const int N=20,W=6; m4 S=scaleM({pyK,pyK,pyK}); auto P=[&](int i,int j,float d){ float t=(float)i/N*2-1,z=t*.405f,a=fabsf(t),e=saturate((a-.74f)/.26f),w=.105f*sqrtf(std::max(.0004f,1-e*e*.98f)); float k=saturate((a-.64f)/.36f),s=(float)j/W*2-1; return v3{s*w,.100f+.060f*k*k*(2-k)+.007f*s*s*(1-k)-d,z}; };
  for(int side=0;side<2;side++){ uint32_t b=(uint32_t)m.v.size(); for(int i=0;i<=N;i++)for(int j=0;j<=W;j++){ v3 a=P(std::min(i+1,N),j,0)-P(std::max(i-1,0),j,0),c=P(i,std::min(j+1,W),0)-P(i,std::max(j-1,0),0); v3 n=norm(cross(a,c)); if(n.y<0)n=-n; bool str=(i/2+j)%5<2; m.vert(P(i,j,side?.012f:0)*pyK,side?-n:n,side?M_CARPAINT:M_RUBBER,side?(str?shade(playerBoard(gPerk.board),1.35f):playerBoard(gPerk.board)):rgb(38,38,41),{j*.03f,i*.04f}); }
    for(int i=0;i<N;i++)for(int j=0;j<W;j++){uint32_t q=b+i*(W+1)+j,r=q+W+1; if(side){m.tri(q,q+1,r+1);m.tri(q,r+1,r);}else{m.tri(q,r+1,q+1);m.tri(q,r,r+1);}} }
  auto edge=[&](v3 a,v3 b,v3 out){ v3 d{0,.012f,0}; if(dot(cross(b-a,d),out)<0)std::swap(a,b); m.quad((a-d)*pyK,(b-d)*pyK,b*pyK,a*pyK,M_FLAT,rgb(206,160,104),{0,0},{0,0}); };
  for(int i=0;i<N;i++){edge(P(i,0,0),P(i+1,0,0),{-1,0,0});edge(P(i,W,0),P(i+1,W,0),{1,0,0});} for(int j=0;j<W;j++){edge(P(0,j,0),P(0,j+1,0),{0,0,-1});edge(P(N,j,0),P(N,j+1,0),{0,0,1});}
  for (float z : {-.215f, .215f}) {
    m.box(v3{0, .083f, z} * pyK, v3{.028f, .006f, .04f} * pyK, 0, M_CHROME, rgb(170, 172, 176));
    const PyRing hanger[] = {{.03f, .02f, .018f, .018f, 0, z}, {.05f, .026f, .024f, .024f, 0, z}, {.08f, .018f, .022f, .022f, 0, z}};
    pyLoft(m, S, hanger, 3, .03f, 8, M_CHROME, rgb(176, 178, 184));
    pyRod(m, S, {-.095f, .0285f, z}, {.095f, .0285f, z}, .009f, .009f, 8, M_CHROME, rgb(190, 192, 196));
    m4 axle = S * translate({0, .0285f, z}) * rotZ(PI / 2);
    for (float s : {-.084f, .084f}) {
      const PyRing wheel[] = {{s - .0172f, .001f, .001f, .001f}, {s - .017f, .020f, .020f, .020f}, {s - .012f, .0275f, .0275f, .0275f}, {s + .012f, .0275f, .0275f, .0275f}, {s + .017f, .020f, .020f, .020f}, {s + .0172f, .001f, .001f, .001f}};
      pyLoft(m, axle, wheel, 6, .03f, 14, M_FLAT, rgb(236, 228, 204));
    }
  }
}

static struct PyMe {
  Look look{{255}};
  PyBody body{};
  GpuMesh board = 0;
  int deck = -1;
} pyMe;

static void pyInitMeshes() {
  if (memcmp(&pyMe.look, &gLook, sizeof(Look))) {
    if (pyMe.body.part[0]) pyBodyFree(pyMe.body);
    pyMe.look = gLook;
    pyMe.body = pyBodyBuild(gLook, 0);
  }
  if (pyMe.deck != gPerk.board) {
    if (pyMe.deck >= 0) rdFree(pyMe.board);
    pyMe.deck = gPerk.board;
    Mesh m;
    pyBuildBoard(m);
    pyMe.board = rdUpload(m);
  }
}

static uint32_t pyDamp() { return shade(rgb(255, 255, 255), 1 - .25f * gWorld.wet * saturate(gWorld.rain * 3)); }

static void pyDrawMe(const m4& root, const PyJ& j) { pyBodyDraw(pyMe.body, pyMe.look, root, j, pyDamp()); }

static Look pyCrowdLook(int index, int climate) {
  const PyCast& c = pyCasts[index % pyCastN];
  const PyFace& f = pyFaces[c.head];
  Look k{{c.slender, c.skin, (uint8_t)(f.mane == MN_FRINGE ? HAIR_BALD : f.mane == MN_AFRO ? HAIR_AFRO : HAIR_SHORT), c.hair, (uint8_t)(f.whisker == WH_STUBBLE ? FACE_STUBBLE : FACE_CLEAN), c.top, c.topCol, c.legs, c.legsCol, c.shoes, c.shoesCol, c.hat, c.hatCol, c.eyewear, c.bag, c.bagCol}};
  uint8_t* v = k.v;
  bool warm = v[LS_TOP] == TOP_RAIN || v[LS_TOP] == TOP_PUFFER, veil = f.mane == MN_VEIL;
  if (climate == 1) {
    if (!warm && !(c.garb & (GB_DUNGAREES | GB_VEST | GB_APRON))) v[LS_TOP] = c.garb & GB_SUIT || index % 2 ? TOP_RAIN : TOP_PUFFER;
    if (c.garb & (GB_DUNGAREES | GB_APRON)) v[LS_TOP] = TOP_KNIT;
    if (!veil && v[LS_HAT] == HAT_NONE && index % 3 != 1) v[LS_HAT] = HAT_BEANIE, v[LS_HATCOL] = (uint8_t)((index * 5 + 8) % 12);
  }
  if (climate == 2 && !veil) {
    v[LS_TOP] = index % 3 == 0 ? TOP_PUFFER : index % 2 ? TOP_TANK : TOP_TEE;
    v[LS_TOPCOL] = v[LS_LEGSCOL] = 0;
    v[LS_BAG] = index % 3 ? BAG_NONE : BAG_FANNY;
  }
  if (climate == 3) {
    if (warm || v[LS_TOP] == TOP_KNIT || v[LS_TOP] == TOP_HOODIE) v[LS_TOP] = index % 2 ? TOP_SHIRT : TOP_TEE;
    if (v[LS_HAT] == HAT_BEANIE) v[LS_HAT] = HAT_CAP;
    if (index % 5 == 3) v[LS_LEGS] = LEGS_SHORTS;
  }
  return k;
}

static const PyShape& pyShapeOf(int index) { return pyCasts[index % pyCastN].shape; }
static m4 pyShapeScale(const PyShape& k, int pose) {
  bool fixed = pose == 1 || pose == 2 || pose == 6 || pose >= 14;
  return scaleM({fixed ? lerp(1, k.wide, .35f) : k.wide, fixed ? 1 : k.tall, fixed ? lerp(1, k.wide, .35f) : k.wide});
}

static void pyFarLimb(Mesh& m, const m4& a, float y0, float y1, float r0, float r1, uint32_t c) {
  const PyRing r[] = {{y1, r1, r1, r1}, {y0, r0, r0, r0}};
  pyLoft(m, a, r, 2, 9, 5, M_CLOTH, c);
}

static GpuMesh pyFarBake(const Look& look, const PyJ& j, const PyCast& cast) {
  Mesh m;
  float belly = cast.shape.belly;
  PyDress d{look, 2, belly, cast.head, cast.garb, true};
  m4 grown = scaleM({pyK, pyK, pyK}) * pyBuildScale(look);
  uint32_t top = d.colour(LS_TOPCOL), legs = d.colour(LS_LEGSCOL), skin = d.colour(LS_SKIN);
  int kind = d.pick(LS_TOP), hat = d.pick(LS_HAT);
  bool bare = kind == TOP_TEE || kind == TOP_TANK, capped = hat && hat != HAT_HEADPHONES && hat != HAT_HEADBAND;
  float bulk = kind == TOP_PUFFER ? .02f : pySleeve(kind) * .6f;
  const PyRing torso[] = {{-.10f, .150f, .10f, .11f}, {-.04f, .165f + bulk, .115f + bulk, .12f + bulk}, {.12f, .155f + bulk + belly * .5f, .115f + bulk + belly, .10f + bulk}, {.38f, .186f + bulk, .112f + bulk, .114f + bulk}, {.455f, .176f + bulk, .088f, .098f}, {.515f, .090f, .062f, .075f}, {.522f, .056f, .050f, .056f}, {.60f, .050f, .048f, .054f}};
  pyLoft(m, grown * j.m[PP_TORSO], torso, 8, 9, 6, M_CLOTH, .92f, [&](float, float y, v3) { return PySurface{0, y > .52f ? skin : top, y < -.05f ? .8f : 1}; });
  {
    m4 at = grown * j.m[PP_HEAD];
    pyHeadSkin(m, at, d);
    pyMane(m, at, d);
    if (capped) {
      float brim = hat == HAT_BUCKET ? .04f : .004f;
      const PyRing crown[] = {{.186f, .086f + brim, .102f + brim, .112f + brim}, {.215f, .088f, .102f, .114f}, {.268f, .070f, .082f, .094f}, {.300f, .012f, .012f, .012f}};
      pyLoft(m, at, crown, 4, 9, 7, M_CLOTH, d.colour(LS_HATCOL));
    }
    for (float q : {-1.f, 1.f}) {
      uint32_t i = (uint32_t)m.v.size();
      for (v3 p : {v3{q * .0325f - .0085f, .154f, -.0835f}, v3{q * .0325f - .0070f, .166f, -.0850f}, v3{q * .0325f + .0070f, .166f, -.0850f}, v3{q * .0325f + .0085f, .154f, -.0835f}}) m.vert(mulP(at, p), norm(mulD(at, v3{0, .1f, -1})), M_SKIN, rgb(62, 44, 38), {0, 0});
      m.tri(i, i + 1, i + 2);
      m.tri(i, i + 2, i + 3);
    }
  }
  if (d.pick(LS_BAG) == BAG_BACKPACK) pyFarLimb(m, grown * j.m[PP_TORSO] * translate({0, 0, .17f}), .44f, .02f, .09f, .12f, d.colour(LS_BAGCOL));
  if (kind == TOP_RAIN || d.garb & GB_SKIRT) {
    const PyRing skirt[] = {{d.garb & GB_LONG ? -.55f : -.33f, d.garb & GB_LONG ? .262f : .228f, d.garb & GB_LONG ? .310f : .235f, d.garb & GB_LONG ? .260f : .200f}, {.04f, .180f, .135f, .138f}};
    pyLoft(m, grown * pyCoatAt(j), skirt, 2, 9, 7, M_CLOTH, shade(kind == TOP_RAIN ? top : legs, .94f));
  }
  for (int s = 0; s < 2; s++) {
    float e = pyLegEase(d.pick(LS_LEGS));
    uint32_t shin = d.pick(LS_LEGS) == LEGS_SHORTS ? skin : legs, lower = bare ? skin : top;
    pyFarLimb(m, grown * j.m[PP_THL + s], .03f, -.44f, .083f + e, .055f + e, legs);
    pyFarLimb(m, grown * j.m[PP_SHL + s], .02f, -.41f, .055f + e, .040f + e, shin);
    const PyRing shoe[] = {{-.08f, .045f, .150f, .075f, 0, -.04f}, {-.04f, .042f, .13f, .07f, 0, -.035f}, {.02f, .038f, .05f, .05f}};
    pyLoft(m, grown * j.m[PP_FTL + s], shoe, 3, 9, 5, M_FLAT, d.colour(LS_SHOESCOL));
    const PyRing sleeve[] = {{-.29f, .042f + bulk, .042f + bulk, .042f + bulk}, {-.02f, .050f + bulk, .054f + bulk, .054f + bulk}, {.035f, .022f, .030f, .030f, s ? -.024f : .024f}};
    pyLoft(m, grown * j.m[PP_UAL + s], sleeve, 3, 9, 5, M_FLAT, top);
    pyFarLimb(m, grown * j.m[PP_FAL + s], .01f, -.25f, .041f + bulk, .027f + bulk, lower);
    pyFarLimb(m, grown * j.m[PP_FAL + s], -.24f, -.43f, .040f, .026f, skin);
  }
  if (j.held) pyHeld(m, grown * j.m[PP_FAL + 1] * translate({0, -.238f, 0}), cast.hold, 4);
  return rdUpload(m);
}

static const int pyGuitar = 27 + 100;

static void pyGuitarBake(Mesh& m, const m4& S) {
  m4 at = S * translate({.03f, 1.07f, -.235f}) * rotZ(1.18f) * rotX(-.08f);
  const PyRing body[] = {{-.235f, .03f, .040f, .040f}, {-.225f, .095f, .046f, .046f}, {-.15f, .150f, .048f, .048f}, {-.06f, .138f, .048f, .048f}, {.02f, .098f, .046f, .046f}, {.10f, .116f, .046f, .046f}, {.17f, .100f, .044f, .044f}, {.205f, .03f, .040f, .040f}};
  pyLoft(m, at, body, 8, .03f, 22, M_WOOD, .45f, [&](float a, float y, v3 p) { bool front = sinf(a) > .55f; return PySurface{0, front ? rgb(206, 148, 84) : rgb(112, 58, 34), 1}; });
  pyBall(m, at, {0, .045f, -.046f}, {.036f, .036f, .006f}, 14, M_FLAT, rgb(30, 20, 16));
  pyRod(m, at, {0, .16f, -.050f}, {0, .60f, -.050f}, .023f, .020f, 6, M_WOOD, rgb(76, 46, 30), .5f);
  pyRod(m, at, {0, .60f, -.046f}, {0, .72f, -.030f}, .030f, .034f, 6, M_WOOD, rgb(60, 36, 26), .4f);
  pyRod(m, at, {-.045f, -.115f, -.052f}, {.045f, -.115f, -.052f}, .009f, .009f, 6, M_WOOD, rgb(50, 30, 22));
  for (float q : {-.010f, 0.f, .010f}) pyRod(m, at, {q, -.11f, -.062f}, {q, .60f, -.066f}, .0012f, .0012f, 3, M_CHROME, rgb(210, 200, 180));
  for (int i = 0; i < 6; i++) pyBall(m, at, {i & 1 ? .040f : -.040f, .63f + .03f * (i / 2), -.036f}, {.009f, .006f, .006f}, 6, M_CHROME, rgb(210, 206, 196));
}

static int pyPropMount(int pose) { return pose == 9 ? PP_FAL : pose == 10 ? PP_FAR : -1; }

static GpuMesh pyPropBake(int pose, bool odd) {
  Mesh m;
  m4 S = scaleM({pyK, pyK, pyK});
  if (pose == 11) {
    uint32_t c = odd ? rgb(34, 36, 42) : rgb(112, 40, 42);
    const PyRing canopy[] = {{1.93f, .56f, .56f, .56f, .10f, -.10f}, {1.97f, .52f, .52f, .52f, .10f, -.10f}, {2.06f, .36f, .36f, .36f, .10f, -.10f}, {2.115f, .16f, .16f, .16f, .10f, -.10f}, {2.13f, .01f, .01f, .01f, .10f, -.10f}};
    const PyRing lining[] = {{1.932f, .005f, .005f, .005f, .10f, -.10f}, {1.93f, .555f, .555f, .555f, .10f, -.10f}};
    pyLoft(m, S, canopy, 5, 9, 16, M_CLOTH, c);
    pyLoft(m, S, lining, 2, 9, 16, M_CLOTH, shade(c, .6f));
    pyRod(m, S, {.17f, 1.17f, -.26f}, {.10f, 2.12f, -.10f}, .008f, .007f, 5, M_CHROME, rgb(120, 120, 124));
  }
  if (pose == 12) {
    m.box(v3{0, 1.225f, -.30f} * pyK, v3{.036f, .07f, .006f} * pyK, 0, M_FLAT, rgb(20, 20, 24));
    m.box(v3{0, 1.225f, -.292f} * pyK, v3{.032f, .065f, .002f} * pyK, 0, M_EMISSIVE, rgb(104, 124, 150));
  }
  if (pose == 10) {
    v3 h = {0, -.36f, -.02f};
    pyRod(m, S, h + v3{0, -.07f, 0}, h + v3{0, .07f, 0}, .030f, .029f, 10, M_CARGLASS, rgb(96, 56, 20));
    pyRod(m, S, h + v3{0, .08f, 0}, h + v3{0, .17f, 0}, .020f, .012f, 10, M_CARGLASS, rgb(96, 56, 20));
  }
  if (pose == 8) {
    for (int e = -1; e <= 1; e += 2) m.box(v3{e * .21f, 1.16f, -.27f} * pyK, v3{.045f, .17f, .085f} * pyK, 0, M_CARPAINT, rgb(116, 24, 26));
    for (int i = 0; i < 9; i++) m.box(v3{lerp(-.16f, .16f, (i + .5f) / 9), 1.16f, -.27f} * pyK, v3{.0144f, (i & 1) ? .16f : .145f, (i & 1) ? .082f : .070f} * pyK, 0, M_CLOTH, (i & 1) ? rgb(30, 28, 30) : rgb(150, 140, 118));
  }
  if (pose == 9) m.box(v3{.03f, -.38f, -.03f} * pyK, v3{.05f, .075f, .035f} * pyK, .3f, M_CLOTH, rgb(170, 134, 92));
  return rdUpload(m);
}

static void pyPropDraw(int pose, bool odd, const m4& root, const PyJ& j) {
  static GpuMesh cache[5][2], guitar;
  if (pose == pyGuitar) {
    if (!guitar) {
      Mesh m;
      pyGuitarBake(m, scaleM({pyK, pyK, pyK}));
      guitar = rdUpload(m);
    }
    rdDrawAt(guitar, root * scaleM({1 / pyK, 1 / pyK, 1 / pyK}));
    return;
  }
  if (pose == 27) pose = 8;
  if (pose < 8 || pose > 12) return;
  GpuMesh& prop = cache[pose - 8][odd];
  if (!prop) prop = pyPropBake(pose, odd);
  int mount = pyPropMount(pose);
  rdDrawAt(prop, root * (mount < 0 ? mIdent() : j.m[mount]) * scaleM({1 / pyK, 1 / pyK, 1 / pyK}));
}

static void pyPramDraw(const m4& root) {
  static GpuMesh pram;
  if (!pram) {
    Mesh m;
    m4 S = scaleM({pyK, pyK, pyK});
    uint32_t c = rgb(44, 66, 78), steel = rgb(176, 176, 180);
    m4 tub = S * translate({0, .62f, -.86f}) * rotX(PI / 2);
    const PyRing body[] = {{-.36f, .10f, .06f, .10f}, {-.33f, .19f, .10f, .20f}, {.0f, .21f, .11f, .22f}, {.30f, .20f, .10f, .21f}, {.35f, .10f, .06f, .10f}};
    pyLoft(m, tub, body, 5, 9, 12, M_CLOTH, c, .8f);
    const PyRing hood[] = {{.66f, .20f, .02f, .24f, 0, -.66f}, {.80f, .205f, .06f, .25f, 0, -.70f}, {.93f, .17f, .08f, .19f, 0, -.72f}, {.99f, .04f, .03f, .05f, 0, -.72f}};
    pyLoft(m, S, hood, 4, 9, 12, M_CLOTH, shade(c, 1.15f));
    for (float s : {-1.f, 1.f}) {
      const v3 bar[] = {{s * .20f, .60f, -.70f}, {s * .20f, .86f, -.50f}, {s * .18f, 1.01f, -.42f}};
      const float w[] = {.010f, .010f, .010f};
      pySweep(m, S, bar, w, 3, 4, M_CHROME, steel);
      pyRod(m, S, {s * .20f, .52f, -.66f}, {s * .21f, .16f, -1.14f}, .010f, .010f, 4, M_CHROME, steel);
      pyRod(m, S, {s * .20f, .52f, -1.06f}, {s * .21f, .16f, -.58f}, .010f, .010f, 4, M_CHROME, steel);
      for (float z : {-1.14f, -.58f}) {
        m4 hub = S * translate({s * .235f, .16f, z}) * rotZ(PI / 2);
        const PyRing tyre[] = {{-.018f, .13f, .13f, .13f}, {-.018f, .16f, .16f, .16f}, {.018f, .16f, .16f, .16f}, {.018f, .13f, .13f, .13f}, {.004f, .02f, .02f, .02f}};
        pyLoft(m, hub, tyre, 5, 9, 12, M_RUBBER, rgb(40, 40, 42));
      }
    }
    pyRod(m, S, {-.18f, 1.01f, -.42f}, {.18f, 1.01f, -.42f}, .014f, .014f, 6, M_RUBBER, rgb(50, 40, 34));
    pram = rdUpload(m);
  }
  rdDrawAt(pram, root * scaleM({1 / pyK, 1 / pyK, 1 / pyK}));
}

static const int pyWardrobe = pyCastN, pyNearMax = 10, pyFarMax = 224, pyPoseMax = 30;

static struct PyCrowd {
  struct Near { uint32_t key = 0; PyBody body{}; float used = -1; } near[pyNearMax];
  struct Far { uint32_t key = 0; GpuMesh mesh = 0; float used = -1; } far[pyFarMax];
  float frame = -1;
  int budget = 0;
} pyCrowd;

static bool pyWalks(int pose) { return pose == 0 || pose == 11; }

static float pyPosePhase(int pose, float phase, float seed) {
  switch (pose) {
    case 0: case 2: case 11: case 19: return phase;
    case 7: case 8: case 27: return phase + gTime * 2 * PI * .95f;
    case 28: return phase + gTime * 2 * PI * 1.7f;
    case 13: return gTime * 7 + phase;
    default: return gTime * .9f + seed;
  }
}

static void pyPersonPose(PyJ& j, int pose, float phase, float speed, float seed, bool odd, const PyCast& cast, bool pram, bool live) {
  const PyShape& shape = cast.shape;
  PyX x;
  x.old = shape.old;
  x.gait = .85f + .35f * fmodf(seed, 1);
  x.limp = shape.limp;
  x.bounce = shape.bounce;
  x.crouch = pose == 4 ? 1.f : .25f;
  x.wave = pose == 6 && odd;
  if (pose == 3) pyStandStill(j, seed);
  else pyPose(j, pose, phase, speed, x);
  bool easy = pose == 0 || pose == 3;
  j.held = easy && cast.hold && !pram && speed < 2.5f;
  if (j.held && cast.hold <= HO_BREAD) {
    float sip = live && cast.hold == HO_COFFEE ? smoothstep(.80f, .86f, fmodf(gTime * .07f + seed, 1)) * smoothstep(1, .94f, fmodf(gTime * .07f + seed, 1)) : 0;
    pyArmIK(j, 1, lerp(v3{.13f, (cast.hold == HO_BREAD ? 1.10f : 1.19f) + .010f * cosf(2 * phase), -.27f}, v3{.075f, 1.47f, -.235f}, sip), {.8f, -1, .3f});
    if (cast.hold == HO_BOOK && pose == 3) pyArmIK(j, 0, {-.045f, 1.17f, -.29f}, {-.8f, -1, .3f});
  } else if (j.held && cast.hold == HO_CANE) pyArmIK(j, 1, {.27f, .90f, -.12f + (pose ? 0 : .13f * sinf(phase))}, {.5f, 0, 1});
  else if (live && pose == 3 && !j.held) {
    // talking with the hands, now and then
    float t = fmodf(gTime * .11f + seed, 1), w = smoothstep(.10f, .18f, t) * smoothstep(.62f, .52f, t), beat = gTime * 4.2f + seed;
    if (w > 0) for (int s = 0; s < 2; s++) if (s || odd) pyArmIK(j, s, lerp(mulP(j.m[PP_FAL + s], {0, -.33f, 0}), v3{(s ? 1 : -1) * (.21f + .05f * sinf(beat * .7f)), 1.12f + .07f * sinf(beat + s * 1.9f), -.31f}, w), {s ? .8f : -.8f, -1, .3f});
  }
  m4 k = pyShapeScale(shape, pose);
  j.m[PP_HEAD] = j.m[PP_HEAD] * translate({0, -.026f, .004f}) * scaleM({shape.head / k.m[0], shape.head / k.m[5], shape.head / k.m[10]});
  if (pram)
    for (int s = 0; s < 2; s++) pyArmIK(j, s, {s ? .13f : -.13f, 1.05f, -.40f}, {s ? .8f : -.8f, -1, .3f});
}

void personDraw(const m4& root, int look, float phase, float speed, int pose) {
  if (gFun.dance && (pose == 0 || pose == 3 || pose == 9 || pose == 12)) pose = 7, speed = 0, phase = gTime * 5.5f + (look & 15);
  v3 p{root.m[12], root.m[13], root.m[14]};
  float d = len(p - gCam.eye);
  if (d > 110 || !rdVisible(p + v3{0, .9f, 0}, 1.3f)) return;
  if (gTime != pyCrowd.frame) pyCrowd.frame = gTime, pyCrowd.budget = 3;
  bool shadow = gPass != PS_MAIN;
  uint32_t h = hash2(look <= -100 ? look : look & 0xffff, 77);
  int flags = look <= -100 ? 0 : look, index = look <= -100 ? (-look - 100) % pyWardrobe : (int)((h >> 3) % (uint32_t)pyWardrobe);
  int climate = flags & (1 << 17) ? 2 : (flags & (1 << 16)) || gWorld.tempC < 11 ? 1 : gWorld.tempC > 23 ? 3 : 0;
  if (pose < 0 || pose >= pyPoseMax || (pose == 0 && speed < .15f)) pose = 3;
  bool odd = (h >> 20) & 1;
  float seed = (h & 1023) * .1f, size = .965f + ((h >> 8) & 255) / 255.f * .06f, turn = pyPosePhase(pose, phase, seed), pace = pyWalks(pose) && speed < 2.5f ? 1.42f : speed;
  const PyCast& cast = pyCasts[index];
  const PyShape& shape = cast.shape;
  m4 M = root * scaleM({size, size, size}) * pyShapeScale(shape, pose);
  uint32_t outfit = 1u | (uint32_t)index << 1 | (uint32_t)climate << 6;
  bool pram = pose == 0 && speed < 1.9f && look > -100 && (index == 3 || index == 8 || index == 24);
  if (pram && d < 60) pyPramDraw(root);
  if (d < (shadow ? 7.f : 13.f)) {
    PyCrowd::Near* slot = &pyCrowd.near[0];
    for (PyCrowd::Near& n : pyCrowd.near) {
      if (n.key == outfit) { slot = &n; break; }
      if (n.used < slot->used) slot = &n;
    }
    bool stale = slot->key != outfit;
    if (stale && pyHeadReady(cast.head) && pyCrowd.budget == 3 && !shadow && slot->used < gTime) {
      pyCrowd.budget = 0;
      if (slot->key) pyBodyFree(slot->body);
      slot->body = pyBodyBuild(pyCrowdLook(index, climate), 1, &cast);
      slot->key = outfit;
      stale = false;
    }
    if (!stale) {
      PyJ j;
      slot->used = gTime;
      const float hy = pyHY, hp = pyHP;
      v3 to = gPl.p - p, ahead = mulD(root, {0, 0, -1});
      float off = wrapPi(yawOf(to) - yawOf(ahead)), notice = root.m[5] > .5f && pose != 12 ? smoothstep(6.5f, 3.5f, len(to)) * smoothstep(1.9f, 1.2f, fabsf(off)) : 0;
      pyHY = lerp(.22f * sinf(gTime * .37f + seed), clampf(off, -1.0f, 1.0f), notice);
      pyHP = lerp(.05f * sinf(gTime * .51f + seed) - (cast.hold == HO_BOOK || cast.hold == HO_PHONE ? .22f * (pose == 0 || pose == 3) : 0), .02f, notice);
      j.gazeYaw = clampf(off - pyHY, -.3f, .3f) * notice;
      pyPersonPose(j, pose, turn, pace, seed, odd, cast, pram, true);
      pyHY = hy;
      pyHP = hp;
      pyBodyDraw(slot->body, pyCrowdLook(index, climate), M, j, pyDamp(), seed);
      pyPropDraw(pose, odd, M, j);
      if (!shadow && gWorld.tempC < 5 && fmodf(gTime * .31f + seed, 1) < .02f) {
        v3 f = mulD(root, {0, 0, -1});
        fxEmit(FX_BREATH, p + v3{0, 1.60f * size, 0} + f * .16f, f * (.45f + speed) + v3{0, .12f, 0}, .3f);
      }
      return;
    }
  }
  int frames = pyWalks(pose) || pose == 2 || pose == 19 ? 16 : pose == 7 || pose == 8 || pose == 13 || pose == 21 || pose == 25 || pose >= 27 ? 8 : 1;
  float cycle = turn / (2 * PI);
  int frame = (int)((cycle - floorf(cycle)) * frames) % frames;
  uint32_t key = outfit | (uint32_t)pose << 8 | (uint32_t)frame << 13 | (uint32_t)odd << 17 | (uint32_t)(speed > 2.5f) << 18 | (uint32_t)pram << 19;
  PyCrowd::Far* slot = &pyCrowd.far[0];
  for (PyCrowd::Far& f : pyCrowd.far) {
    if (f.key == key) { slot = &f; break; }
    if (f.used < slot->used) slot = &f;
  }
  if (slot->key != key) {
    if (pyCrowd.budget <= 0 || slot->used >= gTime || !pyHeadReady(cast.head)) return;
    pyCrowd.budget--;
    PyJ j;
    pyPersonPose(j, pose, 2 * PI * frame / frames, pyWalks(pose) ? (speed > 2.5f ? 3.4f : 1.42f) : speed, seed, odd, cast, pram, false);
    if (slot->mesh) rdFree(slot->mesh);
    slot->mesh = pyFarBake(pyCrowdLook(index, climate), j, cast);
    slot->key = key;
  }
  slot->used = gTime;
  if ((pose >= 8 && pose <= 12) || pose == 27) {
    PyJ j;
    pyPersonPose(j, pose, turn, pace, seed, odd, cast, false, false);
    pyPropDraw(pose, odd, M, j);
  }
  rdDrawAt(slot->mesh, M * scaleM({1 / pyK, 1 / pyK, 1 / pyK}), pyDamp());
}

static struct PyState{
  bool gnd=true,grind=false,slide=false,actWas=false,init=false; float crouch=0,hold=0,airT=0,coy=0,push=-1,lean=0,pitch=0,roll=0,yOff=0,phase=0,bail=0,bailDir=1,spin=0,popT=9,cool=0,wob=0,land=0,gYaw=0,topY=0,pushRun=0;
  int trick=0,queued=0; float tT=0; bool popped=false; Rail rail{}; float rs=0,rdir=1,gTick=0; v3 board{}; float boardYaw=0;
  float yr=0,relT=9,pslide=0,camR=0,drift=0; float base=0; int mult=0; char txt[64]=""; float bank=0; v3 safe[2]{}; float safeT=0; int lastMode=-1; float vyaw=0,vlean=0;
  float ry=0,jb=0,jh=0,airK=0; bool eat=false,held=false; float vy=0,man=0,manT=0,sq=0,sqv=0,carve=0,carveT=0,bump=0,slipT=0,brT=0; int step=0; bool manOn=false; float still=0,idle=0,idT=0,idYaw=0,idUp=0,la=0,lav=0,zoom=1,ceil=99,hy=0,hp=0,shk=0; v3 fv{},ev{},eye{}; int lm=-1; float cy=0,cp=.14f,cd=3.2f,lookT=9,fov=1,ray=99; v3 foc{}; int tick=0; float sprint=0,breath=0,fyaw=0,flean=0,fast=0,fturn=0; } pyS;

static void pyShow(float t){ if(pyS.mult>1)snprintf(gTrick,64,"%s  x%d",pyS.txt,pyS.mult);else snprintf(gTrick,64,"%s",pyS.txt); gTrickT=t; }
static void pyAdd(const char*n,float pts){ size_t a=strlen(pyS.txt),b=strlen(n); if(a+b+4>52){const char*c=strstr(pyS.txt," + ");if(c&&a>20){char tmp[64];snprintf(tmp,64,"%s",c+3);while(strlen(tmp)+b+8>52&&(c=strstr(tmp," + ")))memmove(tmp,c+3,strlen(c+3)+1);snprintf(pyS.txt,64,"..%.44s",tmp);}else pyS.txt[0]=0;}
  a=strlen(pyS.txt); snprintf(pyS.txt+a,64-a,"%s%s",a?" + ":"",n); pyS.base+=pts; pyS.mult++; pyS.bank=0; pyShow(2); }
static void pyClear(){pyS.base=0;pyS.mult=0;pyS.txt[0]=0;pyS.bank=0;pyS.gTick=0;}
static void pyBank(){ if(pyS.mult>0){int pts=(int)pyS.base*pyS.mult;gScore+=pts;pyShow(1.8f);if(pts>=600)auPlay(SN_COIN,.5f);} pyClear(); }
static void pyBail(){ if(pyS.bail>0)return; pyS.bail=1; pyS.board=gPl.p; pyS.boardYaw=gPl.yaw; pyS.grind=false; pyS.trick=pyS.queued=0; pyS.push=-1; pyS.crouch=0; pyS.bailDir=gPl.speed>=0?1.f:-1.f; pyClear(); snprintf(gTrick,64,"Bail!"); gTrickT=1.2f; auPlay(SN_BAIL); }
static void pyRespawn(){ gPl.p=pyS.safe[1]; gPl.p.y=mapGround(gPl.p.x,gPl.p.z,gPl.p.y+.3f); gPl.v={0,0,0}; gPl.speed=0; pyS.gnd=true;pyS.grind=false;pyS.bail=0;pyS.trick=0;pyS.push=-1;pyS.yOff=0; pyClear(); snprintf(gTrick,64,"Splash!"); gTrickT=1.5f; auPlay(SN_BAIL,.6f); }
void playerInit(v3 p,float yaw){ pyS=PyState{}; p.y=mapGround(p.x,p.z,p.y); Mode m=gPl.mode; if(m!=MD_SKATE&&m!=MD_FOOT)m=MD_FOOT; gPl={p,{0,0,0},yaw,m,-1,0}; pyS.safe[0]=pyS.safe[1]=p; pyS.cy=pyS.vy=pyS.ry=yaw; pyS.foc=p+v3{0,1.3f,0}; pyS.init=true; gTrick[0]=0; gTrickT=0;
  v3 f=yawFwd(yaw); gCam={pyS.foc-f*3.4f+v3{0,.4f,0},pyS.foc,1.0f}; }

static float pyMove(float dt,float step,v3&wn){ v3 o=gPl.p,v=gPl.v; float hit=0; v3 q=o+v3{v.x*dt,0,v.z*dt}; q.y=gPl.p.y;
  if(pyS.gnd){ float g=mapGround(q.x,q.z,o.y); if(g>o.y+step){ float gx=mapGround(q.x,o.z,o.y),gz=mapGround(o.x,q.z,o.y); if(gx<=o.y+step){q.z=o.z;wn={0,0,v.z>0?-1.f:1.f};}else if(gz<=o.y+step){q.x=o.x;wn={v.x>0?-1.f:1.f,0,0};}else{q.x=o.x;q.z=o.z;wn=norm(v3{-v.x,0,-v.z});} hit=std::max(0.f,-dot(wn,v)); } }
  v3 b=q; float lift=.22f; q.y+=lift; if(mapPush(q,.3f,1.75f-lift)){ v3 n{q.x-b.x,0,q.z-b.z}; if(dot(n,n)>1e-10f){n=norm(n);float vn=-dot(n,v);if(vn>0){hit=std::max(hit,vn);wn=n;}} } q.y=b.y; gPl.p=q; if(hit>0)gPl.v+=wn*std::max(0.f,-dot(wn,gPl.v)); return hit; }
static void pySafe(float dt){ pyS.safeT+=dt; if(pyS.gnd&&pyS.safeT>.5f){ v3 p=gPl.p; if(p.y>-1.6f&&!mapWater(p.x,p.z)&&!mapWater(p.x+1.2f,p.z)&&!mapWater(p.x-1.2f,p.z)&&!mapWater(p.x,p.z+1.2f)&&!mapWater(p.x,p.z-1.2f)){pyS.safe[1]=pyS.safe[0];pyS.safe[0]=p;pyS.safeT=0;} }
  if((gPl.p.y<-1.1f&&mapWater(gPl.p.x,gPl.p.z))||gPl.p.y<-30)pyRespawn(); }

static float pyMate(){return (gPerk.mate>0?1.35f:1.f)*(gFun.turbo?1.5f:1.f);}
m4 vehTrickM(int);
bool gTour=false; v3 gTourDir={0,0,-1}; float gTourM=0;
static v3 pyThumb(float&m){ if(gTour){m=gTourM;return m>0?gTourDir:v3{0,0,0};} if(gCamMode){m=0;return{0,0,0};} m=std::min(1.f,len(gIn.move)); if(m<.10f){m=0;return{0,0,0};} m=saturate((m-.10f)/.85f); float t=atan2f(gIn.move.x,gIn.move.y);
  float v=fabsf(gPl.speed)>len(v2{gPl.v.x,gPl.v.z})?fabsf(gPl.speed):len(v2{gPl.v.x,gPl.v.z}),w=std::max(gPl.mode==MD_FOOT?smoothstep(.07f,.30f,fabsf(t)):smoothstep(.45f,1.30f,fabsf(t)),1-smoothstep(.6f,1.5f,v));
  if(pyS.lookT<.9f)w=1; else if(pyS.lookT<1.4f)w=std::max(w,1-(pyS.lookT-.9f)/.5f);
  return yawFwd(gPl.yaw+wrapPi(pyS.ry-gPl.yaw)*w+t+pyS.drift); }
static const float pyCh=.55f; static float pyJumpV(float hold){ return lerp(3.15f,5.45f,smoothstep(0,1,hold/pyCh)); }
static float pyGrav(float vy){ return gFun.moon?3.6f:fabsf(vy)<.9f?8.5f:vy>0?11.f:15.f; }
static void pyFoot(float dt){ PyState&S=pyS; float m; v3 th=pyThumb(m),want{0,0,0}; if(m>0){ S.sprint=saturate(S.sprint+(m>.95f||gIn.gas>.3f?dt*.6f:-dt*2)); float sp=(m<.55f?lerp(.7f,2.0f,m/.55f):lerp(2.0f,5.2f,(m-.55f)/.45f))+2.6f*smoothstep(gIn.gas>.3f?0.f:.6f,1,S.sprint); want=th*(sp*pyMate()); }
  float k=1-expf(-dt*(S.gnd?17.f:3.f)); gPl.v.x+=(want.x-gPl.v.x)*k; gPl.v.z+=(want.z-gPl.v.z)*k; if(m>0)gPl.yaw=wrapPi(gPl.yaw+wrapPi(yawOf(th)-gPl.yaw)*(1-expf(-dt*15)));
  { bool act=gIn.act,rel=gIn.actUp||(S.actWas&&!act); if(act)S.hold+=dt; S.actWas=act; S.jb-=dt; if(rel){S.jh=S.hold;S.jb=.15f;} if(!act)S.hold=0; S.crouch+=((act&&S.gnd?.35f+.65f*saturate(S.hold/pyCh):0)-S.crouch)*(1-expf(-dt*(act?11:22))); if(S.jb>0&&(S.gnd||S.coy>0)){gPl.v.y=pyJumpV(S.jh);S.gnd=false;S.coy=0;S.jb=0;auPlay(SN_OLLIE,.3f);} }
  v3 wn; pyMove(dt,.35f,wn); float g=mapGround(gPl.p.x,gPl.p.z,gPl.p.y);
  if(S.gnd){ if(g<gPl.p.y-.4f){S.gnd=false;S.coy=.12f;gPl.v.y=0;} else {S.yOff+=gPl.p.y-g;gPl.p.y=g;gPl.v.y=0;} S.airT=0; }
  else { S.coy-=dt;S.airT+=dt;gPl.v.y-=pyGrav(gPl.v.y)*dt;gPl.p.y+=gPl.v.y*dt; if(gPl.v.y<=0&&gPl.p.y<=g){if(gPl.v.y<-4)auPlay(SN_LAND,.35f);S.land=saturate(-gPl.v.y/9);gPl.p.y=g;gPl.v.y=0;S.gnd=true;} }
  S.land=std::max(0.f,S.land-dt*4); gPl.speed=sqrtf(gPl.v.x*gPl.v.x+gPl.v.z*gPl.v.z); S.phase+=dt*2*PI*gPl.speed/pyStride(gPl.speed); if(S.phase>200*PI)S.phase-=200*PI; int st=(int)floorf(S.phase/PI); if(st!=S.step){S.step=st; if(S.gnd&&gPl.speed>.3f){ float sg=(st&1)?1.f:-1.f; v3 f=yawFwd(gPl.yaw),q=gPl.p+yawRight(gPl.yaw)*(.09f*sg)+f*.2f; if(gWorld.snowCover>.15f){int tk=60+(st&1);fxSkid(tk,q-f*.13f,.095f,gWorld.snowCover);fxSkid(tk,q+f*.13f,.095f,gWorld.snowCover);fxSkid(tk,q+f*.13f,.095f,0);if(gPl.speed>3)fxEmit(FX_DUST,q,gPl.v*.3f+v3{0,.6f,0},.3f);} else if(gWorld.wet>.45f&&gPl.speed>2.5f)fxEmit(FX_SPLASH,q,gPl.v*.25f+v3{0,.7f,0},.35f*gWorld.wet); } } }

static void pyPop(float vy){ PyState&S=pyS; S.gnd=false;S.grind=false;S.airT=0;S.coy=0;S.popped=true;S.popT=0;S.spin=0;S.push=-1;S.topY=gPl.p.y;gPl.v.y=vy;gPl.p.y+=.02f;auPlay(SN_OLLIE,.5f+vy*.08f); }
static void pyTrick(int t){ PyState&S=pyS; if(S.trick){if(S.tT>.6f)S.queued=t;return;} S.trick=t;S.tT=0; }
static void pyTrickDone(){ static const char*N[5]={"","Kickflip","Heelflip","360 Shove-it","Grab"}; static const float P[5]={0,100,100,150,80}; PyState&S=pyS; if(S.trick)pyAdd(N[S.trick],P[S.trick]); S.trick=0;S.tT=0; if(S.queued&&!S.gnd){S.trick=S.queued;} S.queued=0; }
static bool pyTryGrind(){ PyState&S=pyS; if(S.cool>0||gPl.v.y>.6f)return false; Rail r; if(!mapRailNear(gPl.p,.6f,r))return false; v3 d=r.b-r.a; float L=len(d); if(L<.5f)return false; d=d/L; float s=clampf(dot(gPl.p-r.a,d),0,L); v3 c=r.a+d*s;
  if(gPl.p.y<c.y-.30f)return false; v3 h{gPl.v.x,0,gPl.v.z}; float sp=len(h); if(sp<1)return false; float al=dot(h/sp,d); if(fabsf(al)<.3f)return false; if((al>0&&L-s<.25f)||(al<0&&s<.25f))return false;
  float under=mapGround(c.x+d.z*.45f,c.z-d.x*.45f,c.y+.05f),un2=mapGround(c.x-d.z*.45f,c.z+d.x*.45f,c.y+.05f); bool low=c.y-std::min(under,un2)<.2f; v3 off=gPl.p-c; if(low&&(!S.popped||fabsf(al)<.9f||len(off)>.35f))return false;
  S.grind=true;S.rail=r;S.rs=s;S.rdir=al>0?1.f:-1.f; v3 td=d*S.rdir; float ang=fabsf(wrapPi(yawOf(td)-gPl.yaw)); if(ang>PI/2)ang=PI-ang; S.slide=ang>.6f; S.yOff+=gPl.p.y-c.y; gPl.speed=std::max(3.f,sp*(.6f+.4f*fabsf(al))); if(S.trick)pyTrickDone(); pyAdd(S.slide?"Boardslide":"50-50",S.slide?90:70); S.wob=.7f;S.sqv+=2.2f;S.bump=.6f;S.gTick=0;S.hold=0; auPlay(SN_GRIND); return true; }

static void pySkate(float dt){ PyState&S=pyS; v3 f=yawFwd(gPl.yaw); float m; v3 th=pyThumb(m); float lx=m*dot(th,yawRight(gPl.yaw)); if(!S.gnd)S.pslide*=expf(-dt*9);
  S.cool-=dt; S.popT+=dt; S.wob=std::max(0.f,S.wob-dt*1.2f);
  if(S.bail>0){ S.bail-=dt; float k=expf(-dt*3.2f); gPl.v.x*=k;gPl.v.z*=k; v3 wn; pyMove(dt,.35f,wn); float g=mapGround(gPl.p.x,gPl.p.z,gPl.p.y); gPl.v.y-=(gFun.moon?3.6f:13.f)*dt;gPl.p.y+=gPl.v.y*dt; if(gPl.p.y<=g||(S.gnd&&g>gPl.p.y-.3f)){gPl.p.y=g;gPl.v.y=0;S.gnd=true;}
    gPl.speed=len(v3{gPl.v.x,0,gPl.v.z}); S.board+=v3{gPl.v.x,0,gPl.v.z}*(dt*1.25f); S.board.y=mapGround(S.board.x,S.board.z,gPl.p.y); S.boardYaw+=dt*5*S.bail; if(S.bail<=0){S.bail=0;gPl.speed=0;gPl.v={0,0,0};S.push=-1;S.crouch=0;S.trick=0;S.pitch=S.roll=S.lean=0;} return; }
  bool act=gIn.act; if(act)S.hold+=dt; bool rel=gIn.actUp||(S.actWas&&!act); S.actWas=act; float hold=S.hold; if(!act)S.hold=0; float cTar=act&&(S.gnd||S.grind)?.35f+.65f*saturate(hold/pyCh):0.f; S.crouch+=(cTar-S.crouch)*(1-expf(-dt*(act?12:26))); S.jb-=dt; if(rel){ if(S.eat){S.eat=false;rel=false;} else if(!S.gnd&&!S.grind){S.jb=.15f;S.jh=hold;} }
  int fl=0; if(len(gIn.flick)>.3f){ if(fabsf(gIn.flick.x)>fabsf(gIn.flick.y))fl=gIn.flick.x<0?1:2; else fl=gIn.flick.y>0?3:4; }
  if(S.grind){ v3 d=S.rail.b-S.rail.a; float L=len(d); d=d/L; v3 td=d*S.rdir; gPl.speed=std::max(2.6f,gPl.speed-(.5f+9.8f*td.y)*dt); S.rs+=S.rdir*gPl.speed*dt; v3 c=S.rail.a+d*clampf(S.rs,0,L); {v3 o=c-gPl.p;v3 al=td*dot(o,td);gPl.p+=al+(o-al)*(1-expf(-dt*13));} gPl.p.y=c.y; S.man*=expf(-dt*10); gFeel.slip=.6f; gFeel.surf=.3f; S.slipT-=dt; if(S.slipT<=0){S.slipT=.05f;fxEmit(FX_SPARK,c,gPl.v*.4f+v3{0,.8f,0},.35f);}
    float ty=yawOf(td); gPl.yaw=wrapPi(gPl.yaw+wrapPi(ty-gPl.yaw)*(1-expf(-dt*12))); gPl.v=td*gPl.speed; S.gnd=false; S.lean+=(lx*.12f-S.lean)*(1-expf(-dt*6)); S.pitch+=(asinf(clampf(td.y,-1,1))-S.pitch)*(1-expf(-dt*12)); S.roll*=expf(-dt*10);
    S.gTick+=dt; pyS.base+=45*dt; gTrickT=std::max(gTrickT,1.f); if(S.gTick>.45f){S.gTick=0;auPlay(SN_GRIND,.6f);}
    if((rel&&hold<8)||fl){ v3 v=gPl.v+yawRight(gPl.yaw)*(lx*1.6f); S.eat=act; pyPop(pyJumpV(hold)*.92f); gPl.v.x=v.x;gPl.v.z=v.z; S.cool=.28f; if(fl)pyTrick(fl); }
    else if(S.rs<0||S.rs>L){ Rail n; v3 e=(S.rs<0?S.rail.a:S.rail.b)+td*.12f; bool cont=false; if(mapRailNear(e,.3f,n)){v3 nd=n.b-n.a;float nl=len(nd);if(nl>.3f){nd=nd/nl;float al=dot(nd,td),s=clampf(dot(e-n.a,nd),0,nl);if(fabsf(al)>.8f&&(al>0?nl-s:s)>.25f){S.rail=n;S.rs=s;S.rdir=al>0?1.f:-1.f;cont=true;}}}
      if(!cont){S.grind=false;S.cool=.3f;S.airT=.2f;S.popped=true;S.spin=0;S.topY=gPl.p.y;gPl.v=td*gPl.speed;gPl.v.y=1.1f;} }
    return; }
  if(S.gnd){ v3 n{0,1,0}; uint8_t mat=0; mapGround(gPl.p.x,gPl.p.z,gPl.p.y,&n,&mat); if(n.y<.3f)n={0,1,0}; float sp=gPl.speed,as=fabsf(sp);
    float df=m>0?wrapPi(yawOf(th)-gPl.yaw):0,ad=fabsf(df); if(ad>2.3f&&gIn.move.y>-.5f*len(gIn.move)){float o=wrapPi(gPl.yaw-S.ry);if(fabsf(o)>.3f&&fabsf(o)<2.8f&&o*df>0)df-=df>0?2*PI:-2*PI;} if(sp<0){if(m>0){sp=std::min(0.f,sp+6*dt);}} bool ps=m>0&&ad>1.75f&&as>1.8f&&(act||len(gIn.move)>=.62f||as<3.f); S.pslide+=((ps?(df>0?1.f:-1.f):0)-S.pslide)*(1-expf(-dt*(ps?16:7)));
    float raw=len(gIn.move),snw=gWorld.snowCover,grip=clampf(1-.38f*gWorld.wet-.62f*snw,.22f,1); bool mc=m>0&&raw<.62f&&ad>1.9f&&!act&&as>(S.manOn?1.6f:3.f)&&fabsf(S.pslide)<.3f; if(mc){S.manT+=dt;if(!S.manOn&&S.manT>.06f){S.manOn=true;S.wob=.5f;}}else{S.manT=0;S.manOn=false;} S.man+=((S.manOn?1.f:0)-S.man)*(1-expf(-dt*10)); if(S.manOn){ps=false;df=clampf(lx*.6f,-.3f,.3f);if(S.manT>.4f&&S.manT-dt<=.4f)pyAdd("Manual",40);if(S.manT>.4f){S.base+=30*dt;S.bank=0;gTrickT=std::max(gTrickT,1.f);}}
    float mx=clampf(15.5f/std::max(as,.1f),1.8f,7.5f)*lerp(.62f,1.f,grip); if(fabsf(S.pslide)>.3f)mx=std::max(mx,6.2f); { bool st=fabsf(S.pslide)>.3f; float rt=st?26.f:m>0?18.f:45.f,ks=S.manOn?1.f:smoothstep(0,.25f,m); S.yr+=(clampf(df*rt*.25f,-mx,mx)*ks-S.yr)*(1-expf(-dt*rt)); } gPl.yaw=wrapPi(gPl.yaw+S.yr*dt); S.lean+=(clampf(atanf(S.yr*as/9.8f)*.55f,-.52f,.52f)-S.lean)*(1-expf(-dt*11)); f=yawFwd(gPl.yaw);
    float rf=mat==M_GRASS?1.3f:mat==M_GRAVEL?.8f:mat==M_COBBLE?.25f:.05f,mt=pyMate(),tgt=lerp(2.2f,7.6f,m)*mt*(1-.18f*snw),sl=9.8f*dot(n,f)*n.y*.9f; if(snw>.3f)rf=.03f; sp+=sl*dt; if(sl>.15f&&S.crouch>.4f)sp+=std::min(1.6f,sl*.55f)*dt; else if(sl<-.15f&&S.crouch<.3f&&S.sqv<-.5f)sp+=.8f*dt;
    S.carveT+=dt; if(as>2.2f&&fabsf(S.yr)>.9f){float c=S.yr>0?1.f:-1.f;if(c!=S.carve){if(S.carve!=0&&S.carveT<1.5f&&sp<tgt+2.2f){S.brT=.35f;S.sqv+=1.2f;}S.carve=c;S.carveT=0;}} if(S.brT>0){S.brT-=dt;sp+=2.4f*dt;}
    if(S.manOn){S.relT=0;sp-=.40f*dt;} else if(m>0){ S.relT=0; if(ps)sp-=15*lerp(.45f,1.f,grip)*dt*(sp>1.6f); else if(ad<1.2f){ if(sp<tgt)sp=std::min(tgt,sp+(3.2f+4.f*saturate(1-sp/3))*mt*dt); else sp-=std::min(sp-tgt,.8f*dt); } sp-=rf*.5f*dt; if(S.push<0&&!act&&ad<.9f&&sp<tgt-.5f&&S.land<=.2f)S.push=.12f; }
    else { S.relT+=dt; float fr=(.40f+.62f*S.relT+rf)*(1-.45f*snw)*dt; sp=fabsf(sp)<fr?0:sp-(sp>0?fr:-fr); }
    if(S.push>=0){ float o=S.push; S.push+=dt/(sp<3?.60f:.78f); if(o<.27f&&S.push>=.27f)auPlay(SN_PUSH,.7f); if(S.push>.27f&&S.push<.55f&&sp<tgt+.2f)sp+=dt*5.5f*mt; if(S.push>=1||act||ps)S.push=-1; }
    sp=clampf(sp,-4,17);
    S.vy=wrapPi(S.vy+wrapPi(gPl.yaw-S.vy)*(1-expf(-dt*lerp(3.6f,42.f,grip*grip)))); float sa=fabsf(wrapPi(gPl.yaw-S.vy)),slp=std::max(fabsf(S.pslide)*saturate(as/3),saturate(sa*1.6f)*saturate(as/3));
    { v3 bx=yawFwd(gPl.yaw+S.gYaw)*.21f; for(int e=0;e<2;e++)fxSkid(62+e,gPl.p+bx*(e?-1.f:1.f),snw>.2f?.10f:.05f,snw>.2f&&as>.4f?snw*.8f:slp>.25f?slp*.7f:0); S.slipT-=dt; if(slp>.3f&&S.slipT<=0){S.slipT=.035f;v3 sv=gPl.v*.35f+v3{0,.5f,0};fxEmit(snw>.2f?FX_DUST:gWorld.wet>.3f?FX_SPRAY:FX_SMOKE,gPl.p+v3{0,.04f,0},sv,slp*(snw>.2f?.9f:.45f));} else if(gWorld.wet>.4f&&as>3.5f&&S.slipT<=0){S.slipT=.07f;fxEmit(FX_SPRAY,gPl.p-f*.3f+v3{0,.05f,0},f*(-as*.12f)+v3{0,.5f,0},.25f*gWorld.wet);} }
    gFeel.slip=slp;gFeel.surf=mat==M_COBBLE?1.f:mat==M_GRAVEL?.75f:mat==M_GRASS?.5f:mat==M_MOSAIC?.45f:mat==M_SLABS?.3f:.08f; gFeel.surf*=1-.6f*snw; S.sqv+=gFeel.surf*saturate(as/6)*(pyVn(gTime*17,5)-.5f)*22*dt; if(gFeel.surf>.8f&&as>2)S.wob=std::max(S.wob,.10f);
    gPl.v=yawFwd(S.vy)*sp; v3 wn{0,0,1}; float oy=gPl.p.y,hit=pyMove(dt,.22f,wn);
    if(hit>0){ if(hit>9){gPl.speed=sp;pyBail();return;} v3 t{gPl.v.x,0,gPl.v.z}; float tl=len(t); if(tl>.35f&&sp>0){gPl.yaw=wrapPi(gPl.yaw+wrapPi(yawOf(t)-gPl.yaw)*(1-expf(-dt*14)));sp=std::max(tl,sp-hit*dt*6-.01f);if(sp>tl)sp+=(tl-sp)*(1-expf(-dt*20));} else {if(hit>2.5f){auPlay(SN_LAND,.4f);S.wob=.8f;}sp=hit>1?-.12f*sp:0;} }
    float g=mapGround(gPl.p.x,gPl.p.z,oy),dy=g-oy; gPl.speed=sp;
    if(dy<(as<6?-.21f:-.10f)){ S.gnd=false;S.popped=false;S.airT=0;S.coy=.12f;S.spin=0;S.topY=oy;gPl.v.y=0; } else { if(dy>.05f){S.wob=std::max(S.wob,.35f);S.bump=.5f;S.sqv+=1.4f;gPl.speed*=.97f;S.pitch+=.10f;if(fabsf(sp)>2)auPlay(SN_LAND,.2f);} S.yOff-=dy; if(dy<-.05f)S.sqv+=1.2f; gPl.p.y=g; }
    float ti=atan2f(-dot(n,f),n.y),ro=atan2f(dot(n,yawRight(gPl.yaw)),n.y),k=1-expf(-dt*14); S.pitch+=(ti-S.pitch)*k; S.roll+=(ro-S.roll)*k; S.land=std::max(0.f,S.land-dt*3.5f);
    if(S.mult>0){S.bank+=dt;if(S.bank>.55f&&!act)pyBank();}
    if((rel&&hold>0)||(act&&fl)||S.jb>0){ if(S.jb>0&&!rel&&!(act&&fl))hold=S.jh; S.jb=0; S.eat=act; v3 v=yawFwd(S.vy)*gPl.speed; gPl.v=v; S.manOn=false; pyPop(pyJumpV(hold)); S.hold=0; if(fl)pyTrick(fl); }
    return; }
  if(S.coy>0){S.coy-=dt; if(rel&&!S.popped){S.jb=0;pyPop(pyJumpV(hold));}}
  S.airT+=dt; gPl.v.y-=pyGrav(gPl.v.y)*dt; float ty=lx*(S.popped?3.3f:1.f)*dt; gPl.yaw=wrapPi(gPl.yaw+ty); S.spin+=ty; { float a=lx*.5f*dt,c=cosf(a),s=sinf(a),x=gPl.v.x,z=gPl.v.z; gPl.v.x=x*c-z*s; gPl.v.z=x*s+z*c; }
  if(fl&&(S.popped||S.airT>.12f))pyTrick(fl); if(S.trick){ S.tT+=dt/.45f; if(S.tT>=1)pyTrickDone(); }
  float kk=1-expf(-dt*5); S.lean+=(lx*.15f-S.lean)*kk; S.pitch-=S.pitch*kk; S.roll-=S.roll*kk;
  v3 wn{0,0,1}; float hit=pyMove(dt,.35f,wn); if(hit>9.5f){pyBail();return;} gPl.p.y+=gPl.v.y*dt; S.topY=std::max(S.topY,gPl.p.y); gPl.speed=len(v3{gPl.v.x,0,gPl.v.z});
  if(pyTryGrind())return;
  float g=mapGround(gPl.p.x,gPl.p.z,gPl.p.y); if(gPl.v.y<=0&&gPl.p.y<=g){ float vy=-gPl.v.y; S.yOff+=gPl.p.y-g; S.yOff=clampf(S.yOff,-.35f,.35f); gPl.p.y=g; gPl.v.y=0; S.gnd=true;
    if((S.trick&&S.trick!=4&&S.tT<.55f&&gPl.speed>2)||vy>14){pyBail();return;} if(S.trick)pyTrickDone();
    v3 h{gPl.v.x,0,gPl.v.z}; float sp=len(h); if(S.popped&&fabsf(S.spin)>2.4f)pyAdd(fabsf(S.spin)>5.4f?"360":"180",fabsf(S.spin)>5.4f?250:120);
    if(sp>.3f){ float a=wrapPi(yawOf(h)-gPl.yaw); if(fabsf(a)>PI/2){gPl.yaw=wrapPi(gPl.yaw+PI);a=wrapPi(a-PI);} sp*=1-.12f*fabsf(a); gPl.yaw=wrapPi(gPl.yaw+a*.5f); }
    gPl.speed=sp; if(S.popped&&S.mult==0&&S.topY-g>.25f)pyAdd(S.topY-g>2?"Big drop":"Ollie",S.topY-g>2?150:25); if(S.airT>.15f){auPlay(SN_LAND,clampf(vy*.12f,.2f,1));S.land=saturate(vy/8);} S.popped=false;S.bank=0;S.spin=0; S.vy=gPl.yaw; S.sqv+=clampf(vy*.75f,0,6.5f); S.bump=saturate(vy/7); if(vy>3){if(gWorld.snowCover>.2f)fxEmit(FX_DUST,gPl.p,{0,.8f,0},.8f);else if(gWorld.wet>.4f)fxEmit(FX_SPLASH,gPl.p,{0,1,0},.8f);else fxEmit(FX_DUST,gPl.p,gPl.v*.2f+v3{0,.5f,0},.45f);} } }

static void pySpr(float&x,float&v,float t,float w,float dt){ float d=x-t,k=(v+w*d)*dt,e=expf(-w*dt); v=(v-w*k)*e; x=t+(d+k)*e; }
struct PyLm{float la,lo;uint8_t map;float h;}; static const PyLm pyLm[]={{52.51907f,13.40110f,0,75},{52.52083f,13.40945f,0,220},{52.51952f,13.39870f,0,18},{52.52105f,13.41330f,0,10},{52.51690f,13.40270f,0,40},{52.51864f,13.40816f,0,70},{52.53390f,13.41780f,0,30},{52.53935f,13.41290f,0,24},{52.54130f,13.41220f,0,9},{52.49905f,13.41820f,1,9},{52.49920f,13.41790f,1,34},{52.50100f,13.42440f,1,40},{52.49910f,13.42790f,1,10},{52.50160f,13.44550f,1,30},{52.50330f,13.42460f,1,30},{52.52083f,13.40945f,1,220}};
static void pyCamera(float dt){ PyState&S=pyS; bool foot=gPl.mode==MD_FOOT,veh=gPl.mode==MD_VEHICLE,sk=gPl.mode==MD_SKATE; float as=fabsf(gPl.speed); if(dt<=0)return;
  bool look=gIn.look.x!=0||gIn.look.y!=0; if(look){ float k=sk&&!S.gnd&&!S.grind?.3f:1.f; if(gCamMode)k=S.zoom; S.cy=wrapPi(S.cy+gIn.look.x*k); S.ry=wrapPi(S.ry+gIn.look.x*k); S.cp=clampf(S.cp-gIn.look.y*k,gCamMode?-1.2f:-.45f,1.15f); S.lookT=0; } else S.lookT+=dt;
  float ml=len(gIn.move); bool busy=look||ml>.05f||gIn.act||as>.25f||gIn.gas>.05f||gIn.brake>.05f||gCamMode||S.bail>0||gShotMode; S.still=busy?0:S.still+dt;
  if(gCamMode){ S.zoom=clampf(S.zoom*expf(-gIn.move.y*dt*.9f),.35f,1.1f); v3 e=gPl.p+v3{0,(foot?1.63f:sk?1.66f:1.45f)+S.yOff,0}+yawFwd(S.cy)*.10f; e.y+=.006f*sinf(gTime*1.5f)*S.zoom; if(len(e-S.eye)>3)S.eye=e; pySpr(S.eye.x,S.ev.x,e.x,26,dt);pySpr(S.eye.y,S.ev.y,e.y,14,dt);pySpr(S.eye.z,S.ev.z,e.z,26,dt); float cp=cosf(S.cp),t=gTime; v3 f=yawFwd(S.cy+.0035f*S.zoom*sinf(t*.8f)); gCam.eye=S.eye; gCam.at=S.eye+v3{f.x*cp,-sinf(S.cp)+.003f*S.zoom*sinf(t*1.1f),f.z*cp}*3; gCam.fov=S.zoom; S.foc=e; S.fv={0,0,0}; S.fov=S.zoom; return; }
  S.zoom=.9f; bool bike=veh&&vehKind(gPl.veh)<=VK_ESCOOTER; float vd=veh?clampf(vehCamDist(gPl.veh)*(bike?.84f:1.f),2.5f,22):0, base=foot?.16f:bike?.10f:veh?.18f:.11f;
  float cr=0; if(S.lookT>1.2f&&S.bail<=0){ float ramp=smoothstep(1.2f,2.2f,S.lookT),d=wrapPi(gPl.yaw-S.cy); if(veh)cr=clampf(d*3.2f,-4,4)*(as>.4f); else { float w=ml>.1f?smoothstep(-.35f,.9f,gIn.move.y/ml):as>.6f?.8f:0; if((fabsf(d)>2.6f&&ml>.1f)||S.manOn)w=0; if(!S.gnd&&!S.grind)w*=.3f; float cap=1.22f*std::min(1.f,.25f+as/4); cap=std::min(cap,1.05f); cr=clampf(d*1.4f,-cap,cap)*w; } cr*=ramp; if(!foot||as>.4f)S.cp+=(base-S.cp)*(1-expf(-dt*2.2f*ramp)); }
  S.camR+=(cr-S.camR)*(1-expf(-dt*(S.lookT==0?60.f:veh?14.f:6.5f))); S.cy=wrapPi(S.cy+S.camR*dt);
  if(ml<.10f)S.ry=S.cy; else S.ry=wrapPi(S.ry+wrapPi(S.cy-S.ry)*(1-expf(-dt/.5f)));
  v3 tg=gPl.p; tg.y+=S.yOff*.4f+(foot?1.46f:bike?1.22f:veh?std::min(3.2f,.85f+vd*.09f):1.10f-.12f*S.crouch); S.airK+=((veh&&!gFeel.ground?1.f:0)-S.airK)*(1-expf(-dt*4)); float wh=veh?15.f:22.f,wv=veh?10.f:7.5f; if(len(tg-S.foc)>9){S.foc=tg;S.fv={0,0,0};} v3 hv{gPl.v.x,0,gPl.v.z}; v3 lg=hv*(2/wh*(veh?.93f:1.f)); if(!S.gnd&&!veh)wv=5.f; if(veh)wv=lerp(wv,5.f,S.airK); pySpr(S.foc.x,S.fv.x,tg.x+lg.x,wh,dt);pySpr(S.foc.z,S.fv.z,tg.z+lg.z,wh,dt);pySpr(S.foc.y,S.fv.y,tg.y,wv,dt);
  float la=veh?vehLookAhead(gPl.veh):sk?clampf(S.yr*.03f,-.07f,.07f)*saturate(as/4):0; pySpr(S.la,S.lav,clampf(la,-.5f,.5f),veh?4.5f:3.2f,dt);
  if(S.still>8&&S.lm<0){ float best=1e9f; for(int i=0;i<(int)(sizeof(pyLm)/sizeof(pyLm[0]));i++){if(pyLm[i].map!=gMapId)continue;v2 q=geo(gMapId,pyLm[i].la,pyLm[i].lo);float d=len(q-v2{gPl.p.x,gPl.p.z});if(d<14)continue;float sc=d/(20+pyLm[i].h*2.2f);if(sc<best){best=sc;S.lm=i;S.idYaw=atan2f(q.x-gPl.p.x,-(q.y-gPl.p.z));S.idUp=clampf(atanf(pyLm[i].h*.55f/d),0,.32f);}} S.idT=0; }
  S.idle+=((S.still>8?1.f:0)-S.idle)*(1-expf(-dt*(S.still>8?.45f:7.f))); if(S.still>8)S.idT+=dt; else if(S.idle<.02f)S.lm=-1; float id=smoothstep(0,1,S.idle);
  if(S.still>8&&S.lm>=0){ float t=S.idYaw+.20f*sinf(S.idT*.075f); S.cy=wrapPi(S.cy+wrapPi(t-S.cy)*(1-expf(-dt*.32f*id))); }
  float br=(as<.3f?.010f:.004f)*sinf(gTime*1.1f),want=(foot?3.1f+std::max(0.f,as-2)*.08f:veh?vd*(1+std::min(as,40.f)*.0035f)*(1+.15f*S.airK):3.45f+.075f*as)+id*(1.5f+.4f*sinf(S.idT*.05f)); float pit=lerp(S.cp,.015f+.035f*sinf(S.idT*.06f),id)+br*.4f; v3 cf=yawFwd(S.cy); float cp=cosf(pit),sn=sinf(pit); v3 back=v3{-cf.x*cp,sn,-cf.z*cp},rt=yawRight(S.cy);
  int tk=S.tick++%6; if(tk==0||tk==3){ float r=99; for(int i=-1;i<=1;i++){ if(i&&tk==0)continue; v3 o=S.foc+rt*(i*.05f),dv=norm(back*want+rt*(i*.30f)); Hit h=mapRay(o,dv,want+.35f); if(h.on)r=std::min(r,std::max(.5f,h.t-.30f)); } if(tk==0)S.ray=r;else S.ray=std::min(S.ray,r); } else if(tk==1){ Hit h=mapRay(S.foc,{0,1,0},9); S.ceil=h.on?h.p.y:99; if(!h.on&&S.cd>1){h=mapRay(S.foc+back*(S.cd*.8f),{0,1,0},9);if(h.on)S.ceil=h.p.y;} }
  float lim=std::min(want,S.ray); S.cd+=(lim-S.cd)*(1-expf(-dt*(lim<S.cd?24.f:2.6f))); v3 e=S.foc+back*S.cd; if(S.ceil<90&&S.ceil>gPl.p.y+2){float low=lerp(S.ceil-.6f,gPl.p.y+1.15f,.45f);if(e.y>low)e.y=lerp(e.y,low,.75f);} 
  float g=mapGround(e.x,e.z,std::max(e.y,gPl.p.y)); if(e.y<g+.28f)e.y=g+.28f; if(e.y<-1.9f)e.y=-1.9f; if(len(e-S.eye)>6||S.eye.y==0){S.eye=e;S.ev={0,0,0};} S.ev.y=0; S.eye.x=e.x;S.eye.z=e.z;S.eye.y+=(e.y-S.eye.y)*(1-expf(-dt*18));
  S.shk=std::max(S.shk*expf(-dt*7),std::max(veh?vehCamShake(gPl.veh)*(1-S.airK):0.f,sk?S.bump*.35f+(S.gnd?gFeel.surf*saturate(as/8)*.10f:0):0)); float t=gTime*31,a=S.shk*.05f; v3 shv{a*(pyVn(t,3)-.5f),a*(pyVn(t,9)-.5f)*1.4f,a*(pyVn(t,17)-.5f)};
  float fd=(foot?55+std::max(0.f,as-2)*1.3f:bike?58+std::min(as,14.f)*1.3f:veh?56+std::min(as,40.f)*.55f:58+std::min(as,14.f)*1.5f)-id*7-(veh?0:5.f*S.crouch); S.fov+=(fd*PI/180-S.fov)*(1-expf(-dt*2.6f)); v3 lf=yawFwd(S.cy+S.la); gCam.eye=S.eye+shv*.4f; gCam.at=S.foc+v3{lf.x*1.3f,(foot?.02f:.10f)+id*(.35f+S.idUp*2.f)+br,lf.z*1.3f}+rt*(id*.55f+(bike?.016f*sinf(vehCrank(gPl.veh))*saturate(as*.3f):0))+shv; gCam.fov=S.fov;
  if(gPerk.beer>0){ float k=std::min(1.f,gPerk.beer*.2f),t=gTime; v3 r=yawRight(S.cy); gCam.at+=r*(sinf(t*.83f)*.16f*k)+v3{0,sinf(t*1.27f)*.07f*k,0}; gCam.eye+=r*(sinf(t*.61f+1)*.22f*k)+v3{0,fabsf(sinf(t*.9f))*.10f*k,0}; gCam.fov*=1+.045f*k*sinf(t*.7f); S.drift=.24f*k*sinf(t*.55f); } else S.drift=0;
}
static void pyLife(float dt){ PyState&S=pyS; S.sqv+=(-150*S.sq-15*S.sqv)*dt; S.sq=clampf(S.sq+S.sqv*dt,-.25f,.75f); S.bump*=expf(-dt*9); bool sk=gPl.mode==MD_SKATE; float as=fabsf(gPl.speed);
  if(gPl.mode!=MD_VEHICLE){ if(!sk){gFeel=Feel{};} gFeel.kind=-1; gFeel.speed=sk?gPl.speed:0; gFeel.ground=sk&&(S.gnd||S.grind)&&S.bail<=0; gFeel.rpm=sk?saturate(as/12):0; gFeel.load=S.push>.27f&&S.push<.55f?1.f:0; gFeel.steer=clampf(S.yr/3.3f,-1,1); gFeel.bump=S.bump; if(!S.gnd&&!S.grind)gFeel.slip=0; }
  if(!sk||!S.gnd||S.bail>0){for(int e=0;e<2;e++)fxSkid(62+e,gPl.p,.05f,0);}
  float hy=clampf(wrapPi(S.cy-gPl.yaw),-1.05f,1.05f)*(as<3?1.f:.5f),hp=clampf(S.cp-.14f,-.3f,.35f)*.5f; if(fabsf(wrapPi(S.cy-gPl.yaw))>2.2f)hy=.25f*sinf(gTime*.4f); hy+=as<.3f?.16f*sinf(gTime*.37f)*sinf(gTime*.83f+1):0; { float yr=clampf(wrapPi(gPl.yaw-S.fyaw)/std::max(dt,1e-4f),-6,6); S.fyaw=gPl.yaw; S.fturn+=(yr-S.fturn)*(1-expf(-dt*9)); S.flean+=(clampf(S.fturn*as*.030f,-.24f,.24f)-S.flean)*(1-expf(-dt*8)); S.fast+=(as-S.fast)*(1-expf(-dt*4.5f)); if(gPl.mode==MD_FOOT)hy=clampf(hy+S.fturn*.11f,-1.1f,1.1f); } S.hy+=(hy-S.hy)*(1-expf(-dt*4.5f)); S.hp+=(hp-S.hp)*(1-expf(-dt*4));
  if(gWorld.tempC<5){ float&bt=S.breath; bt+=dt*(1+saturate(as/5)*1.2f); if(bt>3.0f&&!gCamMode){bt=0;int k=gPl.mode==MD_VEHICLE?vehKind(gPl.veh):0;if(k<=VK_MOTORBIKE){v3 f=yawFwd(gPl.yaw+S.hy);fxEmit(FX_BREATH,gPl.p+v3{0,1.62f,0}+f*.18f,f*.5f+gPl.v*.75f+v3{0,.12f,0},1);}} } }

void playerStep(float dt){ PyState&S=pyS; if(!S.init)playerInit(gPl.p,gPl.yaw); if(gTrickT>0)gTrickT=std::max(0.f,gTrickT-dt); gPerk.mate=std::max(0.f,gPerk.mate-dt); gPerk.beer=std::max(0.f,gPerk.beer-dt);
  if(gPl.mode==MD_RIDE_U8){S.lastMode=gPl.mode;return;}
  if(S.lastMode!=(int)gPl.mode){ if(gPl.mode!=MD_VEHICLE&&S.lastMode>=MD_VEHICLE){ gPl.p.y=mapGround(gPl.p.x,gPl.p.z,gPl.p.y); gPl.v={0,0,0};gPl.speed=0;S.gnd=true;S.safe[0]=S.safe[1]=mapWater(gPl.p.x,gPl.p.z)&&gPl.p.y<-1?S.safe[1]:gPl.p; } S.grind=false;S.trick=0;S.bail=0;S.push=-1;S.crouch=0;S.hold=0;S.yOff=0;S.pitch=S.roll=S.lean=0;S.lastMode=gPl.mode;S.vyaw=gPl.yaw; }
  if(gIn.board&&S.bail<=0&&(gPl.mode==MD_FOOT||gPl.mode==MD_SKATE)){ if(gPl.mode==MD_FOOT){gPl.mode=MD_SKATE;gPl.speed=std::min(7.f,len(v3{gPl.v.x,0,gPl.v.z}));S.popped=false;S.airT=0;S.actWas=false;auPlay(SN_LAND,.5f);} else {gPl.mode=MD_FOOT;pyBank();if(S.grind){S.grind=false;S.gnd=false;}} S.push=-1;S.crouch=0;S.hold=0;S.trick=0;S.lean=S.pitch=S.roll=0;S.lastMode=gPl.mode; }
  if(gPl.mode==MD_VEHICLE){ gPl.p=vehPos(gPl.veh);gPl.yaw=vehYaw(gPl.veh);gPl.speed=vehSpeed(gPl.veh);gPl.v=yawFwd(gPl.yaw)*gPl.speed; float w=wrapPi(gPl.yaw-S.vyaw)/std::max(dt,1e-4f);S.vyaw=gPl.yaw; S.vlean+=(clampf(atanf(gPl.speed*w/9.8f)*.6f,-.55f,.55f)-S.vlean)*(1-expf(-dt*7)); {v3 f=yawFwd(gPl.yaw)*.5f;float tp=vehKind(gPl.veh)<=VK_MOTORBIKE?atan2f(mapGround(gPl.p.x+f.x,gPl.p.z+f.z,gPl.p.y)-mapGround(gPl.p.x-f.x,gPl.p.z-f.z,gPl.p.y),1):0;S.pitch+=(clampf(tp,-.4f,.4f)-S.pitch)*(1-expf(-dt*10));} S.phase+=dt*gPl.speed*1.6f; if(S.phase>200*PI)S.phase-=200*PI; }
  else { if(gPl.mode==MD_FOOT)pyFoot(dt); else pySkate(dt); pySafe(dt); }
  S.yOff*=expf(-dt*13); if(fabsf(S.yOff)>1.2f)S.yOff=0; S.gYaw+=((S.grind&&S.slide?1.35f:S.pslide*1.1f)-S.gYaw)*(1-expf(-dt*11)); pyLife(dt); pyCamera(dt); }

static void playerDrawLook(){ pyInitMeshes(); PyJ J; PyX X; pyHY=.12f*sinf(gTime*.5f); pyHP=.03f*sinf(gTime*.8f); pyPose(J,3,0,0,X); pyDrawMe(trs(lookSpot(),gPl.yaw,0,0,{1,1,1}),J); }
static int pyMoodOf() {
  const PyState& S = pyS;
  if (S.bail > 0 || S.land > .42f) return MOOD_WINCE;
  if (!S.gnd && !S.grind && S.airT > .12f) return MOOD_JOY;
  if (gTrickT > .3f && S.mult > 0) return MOOD_JOY;
  if (S.grind || (S.push > .15f && S.push < .75f) || S.crouch > .5f || (gPl.mode == MD_FOOT && gPl.speed > 5.6f)) return MOOD_EFFORT;
  return fabsf(gPl.speed) < 1.6f && (fabsf(S.hy) > .45f || fmodf(S.still, 17) > 12) ? MOOD_CURIOUS : MOOD_CALM;
}
void playerDraw(){ pyMoodNow=gState==GS_LOOK?(fmodf(gTime,8)>6?MOOD_JOY:MOOD_CALM):pyMoodOf(); if(gState==GS_LOOK){playerDrawLook();return;} if(gPl.mode==MD_RIDE_U8)return; pyInitMeshes(); if(gCamMode&&gPass==PS_MAIN)return; pyHY=pyHP=0;
  PyState&S=pyS; PyJ J; PyX X; m4 bs=scaleM({1/pyK,1/pyK,1/pyK}); v3 p=gPl.p; p.y+=S.yOff; if(gPl.mode!=MD_VEHICLE&&S.bail<=0){pyHY=S.hy;pyHP=S.hp;}
  if(gPl.mode==MD_VEHICLE){ int k=vehKind(gPl.veh); if(k>VK_MOTORBIKE)return; X.stand=k==VK_ESCOOTER; X.seat=k==VK_VESPA?.80f:k==VK_MOTORBIKE?.84f:.94f; float zo=k==VK_VESPA?.12f:k==VK_MOTORBIKE?.16f:0; if(zo>0){X.pedal=false;X.hdy=.13f;X.hdz=k==VK_VESPA?.18f:.22f;X.tilt=k==VK_VESPA?.06f:.16f;} bool ped=k<=VK_CARGO; X.axle=k==VK_CARGO?.475f:.125f; pyHY=clampf(S.hy*.45f+vehLookAhead(gPl.veh)*1.25f,-1.f,1.f); pyHP=S.hp*.5f; pyPose(J,2,ped?vehCrank(gPl.veh):0,ped?std::min(3.f,fabsf(gPl.speed)):0,X); pyDrawMe(vehTrickM(gPl.veh)*trs(p,gPl.yaw,S.pitch,vehCamRoll(gPl.veh)/.32f,{1,1,1})*translate({0,0,zo}),J); return; }
  if(len(p+v3{0,1.4f,0}-gCam.eye)<.5f)return;
  if(gPl.mode==MD_FOOT){ bool air=!S.gnd&&S.airT>.08f; if(!air&&gPl.speed<2.5f&&std::max(S.land,S.crouch)>.3f){X.crouch=std::max(S.land,S.crouch);pyPose(J,4,0,0,X);} else pyPose(J,air?5:gPl.speed>.12f?0:3,gPl.speed>.12f?S.phase:0,gPl.speed,X); float sq=air?-.05f*saturate(fabsf(gPl.v.y)*.2f):.10f*saturate(S.land); if(!air&&gPl.speed<=.12f&&S.still>0)pyIdleLife(J,S.still); m4 R0=trs(p,gPl.yaw,air?0:clampf((S.fast-gPl.speed)*.060f,-.20f,.16f),air?0:S.flean,{1+sq,1-sq,1+sq}); pyDrawMe(R0,J);
    m4 B=J.m[PP_TORSO]*translate({0,.20f,gLook.v[LS_BAG]==BAG_BACKPACK?.315f:.205f})*rotZ(.5f)*rotX(PI/2)*translate({0,-.05f,0}); rdDrawAt(pyMe.board,R0*B*bs); return; }
  if(S.bail>0){ float t=1-S.bail,fall=smoothstep(0,.3f,t)*(1-smoothstep(.72f,1,t)),tum=smoothstep(0,.55f,t); X.crouch=.4f+.5f*sinf(PI*t); X.air=1; X.wob=1.6f*fall; pyPose(J,1,0,0,X); float roll=gPl.speed>1.5f||t<.6f?tum*2*PI:2*PI; 
    m4 R=translate(p+v3{0,.28f*fall,0})*rotY(gPl.yaw)*translate({0,.45f,0})*rotX(-S.bailDir*tum*2*PI)*rotZ(fall*.9f)*translate({0,-.45f-.10f*(1-fall),0}); pyDrawMe(R,J); rdDrawAt(pyMe.board,trs(S.board,S.boardYaw,0,PI*smoothstep(.1f,.4f,t)*(1-smoothstep(.8f,1,t)),{1,1,1})*translate({0,0,0})*bs); return; }
  bool air=!S.gnd&&!S.grind; float at=air?saturate(S.airT/.12f):0; float t=S.trick?S.tT:0,fl=smoothstep(0,1,t),h=S.trick&&S.trick!=4?sinf(PI*t):0;
  if(gPl.mode==MD_SKATE){pyHY=clampf(S.hy,-.35f,.35f);} X.wave=S.man; X.crouch=saturate(S.sq+S.man*.18f+S.crouch*.95f+(air?(S.popped?.42f:.25f)*at:0)+S.land*.20f+(S.grind?.38f:0)+.07f+saturate((gPl.speed-6)/8)*.25f+h*.25f+fabsf(S.pslide)*.45f); X.push=S.gnd?S.push:-1; X.air=at+(S.grind?.8f:0); X.tuck=h; X.grab=S.trick==4?sinf(PI*t):0; X.lean=S.lean; X.wob=S.wob*.35f;
  float pop=air&&S.popped?.50f*sinf(PI*saturate(S.popT/.30f)):0; pyPose(J,1,0,gPl.speed,X); v3 q=p; if(S.grind)q.y-=S.slide?.075f:.035f;
  pop+=(S.gnd?S.crouch*.09f:0)+S.man*(.27f+.03f*sinf(gTime*5)); q.y+=S.man*.055f; m4 R=trs(q,gPl.yaw+S.gYaw,S.pitch+pop*.45f,S.roll,{1,1,1}); pyDrawMe(R*rotZ(S.lean),J);
  m4 B=trs(q,gPl.yaw+S.gYaw,S.pitch+pop,S.roll+S.lean*.45f,{1,1,1})*translate({0,.075f-h*.10f,0}); if(S.trick==1)B=B*rotZ(-2*PI*fl); else if(S.trick==2)B=B*rotZ(2*PI*fl); else if(S.trick==3)B=B*rotY(2*PI*fl); else if(S.trick==4)B=B*rotZ(.25f*X.grab); rdDrawAt(pyMe.board,B*translate({0,-.075f,0})*bs); }
