Player gPl{{0, 0, 0}, {0, 0, 0}, 0, MD_FOOT, -1, 0};
int gScore = 0;
char gTrick[64] = "";
float gTrickT = 0;
float vehCamRoll(int);
float vehCamShake(int);
float vehLookAhead(int);
float vehCrank(int);
const float pyK = 32;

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
  float wave = y * 31 + 1.5f * cosf(angle + seed) + .8f * sinf(2 * angle + seed * 2) + 1.7f * pyVn(cosf(angle) * 2 + seed * 7 + 9, y * 8 + sinf(angle) * 2 + 20);
  float ridge = 1 - fabsf(sinf(wave));
  return (ridge * ridge - .3f) * (.35f + 1.1f * pyVn(cosf(angle) * 1.6f + seed * 3 + 30, y * 12 + sinf(angle) + 40));
}

struct PyCloth { uint32_t tint; float depth, tightA, tightB, seed; float fade = 0; };

static PySurface pyClothAt(const PyCloth& c, float angle, float y) {
  float near = expf(-powf((y - c.tightA) / .075f, 2)) + expf(-powf((y - c.tightB) / .075f, 2)), fold = pyFold(angle, y, c.seed) * (.35f + near);
  float worn = c.fade * std::max(0.f, sinf(angle)) * pyBump(0, y, 0, -.22f, 1, .16f);
  float weave = .97f + .06f * pyVn(y * 34 + c.seed * 9 + 60, cosf(angle) * 4 + 60);
  return {fold * c.depth, shade(c.tint, weave * (1 + worn) * (.97f + .05f * saturate(fold + .4f))), clampf(.90f + fold * .26f, .55f, 1)};
}

enum LookTop { TOP_TEE, TOP_HOODIE, TOP_SHIRT, TOP_DENIM, TOP_RAIN, TOP_KNIT, TOP_TANK, TOP_PUFFER };
enum LookLegs { LEGS_JEANS, LEGS_CHINOS, LEGS_CARGO, LEGS_JOGGERS, LEGS_SHORTS, LEGS_LEGGINGS };
enum LookShoes { SHOES_SNEAKER, SHOES_HIGHTOP, SHOES_SKATE, SHOES_BOOT, SHOES_RUNNER };
enum LookHair { HAIR_BALD, HAIR_BUZZ, HAIR_SHORT, HAIR_CURLY, HAIR_AFRO, HAIR_BOB, HAIR_LONG, HAIR_PONYTAIL, HAIR_BUN, HAIR_BRAIDS };
enum LookHat { HAT_NONE, HAT_BEANIE, HAT_CAP, HAT_BUCKET, HAT_HELMET, HAT_HEADBAND, HAT_HEADPHONES };
enum LookFace { FACE_CLEAN, FACE_FRECKLES, FACE_STUBBLE, FACE_MOUSTACHE, FACE_SHORT_BEARD, FACE_FULL_BEARD };
enum LookBag { BAG_NONE, BAG_TOTE, BAG_BACKPACK, BAG_MESSENGER, BAG_FANNY };

struct PyDress {
  const Look& look;
  int lod;
  int pick(int slot) const { return look.v[slot]; }
  uint32_t colour(int slot) const { return lookColour(slot, look.v[slot]); }
  bool slender() const { return look.v[LS_BODY] == 1; }
  float spacing(float fine) const { return fine * (lod ? 6.5f : 2.3f); }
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

static const float pyEyeX = .031f, pyEyeY = .159f, pyEyeZ = -.0595f;

static float pyFaceRelief(float x, float y, bool slender) {
  float a = fabsf(x), soft = slender ? .55f : 1.f;
  float along = saturate((.170f - y) / .046f), under = smoothstep(.1085f, .1165f, y), width = lerp(.0058f, .0098f, along * along);
  float nose = (y < .176f ? lerp(.006f, slender ? .0205f : .0235f, along) : .006f * smoothstep(.196f, .176f, y)) * under * expf(-powf(x / width, 2));
  float wings = .0085f * pyBump(a, y, .0118f, .1175f, .0062f, .0062f);
  float mouth = .0925f + 3.2f * x * x;
  float lips = .0046f * pyBump(x, y, 0, mouth + .0052f, .020f, .0040f) + .0054f * pyBump(x, y, 0, mouth - .0062f, .017f, .0046f) - .0040f * pyBump(x, y, 0, mouth, .024f, .0017f);
  float muzzle = .0055f * pyBump(x, y, 0, .094f, .027f, .019f) - .0014f * pyBump(x, y, 0, .1055f, .0035f, .005f) - .0036f * pyBump(x, y, 0, .0775f, .018f, .005f);
  float chin = .0062f * pyBump(x, y, 0, .057f, slender ? .014f : .020f, .012f);
  float brow = .0055f * soft * pyBump(a, y, .028f, .184f, .022f, .008f), socket = -.0090f * pyBump(a, y, pyEyeX, .162f, .018f, .0115f);
  float cheek = .0050f * pyBump(a, y, .047f, .137f, .017f, .014f) - .0030f * soft * pyBump(a, y, .050f, .100f, .013f, .018f);
  return nose + wings + lips + muzzle + chin + brow + socket + cheek;
}

static v3 pyFaceAt(float x, float y, bool slender) {
  PyRing r = pySkullAt(y);
  return {x, y, -r.front * sqrtf(std::max(.02f, 1 - x * x / (r.rx * r.rx))) - pyFaceRelief(x, y, slender)};
}

static void pyHeadSkin(Mesh& m, const m4& xf, const PyDress& d) {
  int columns = d.lod ? 16 : 36, rows = d.lod ? 16 : 38, face = d.pick(LS_FACE);
  bool slender = d.slender();
  uint32_t skin = d.colour(LS_SKIN), hair = d.colour(LS_HAIRCOL), lip = pyMix(skin, slender ? rgb(168, 62, 62) : rgb(150, 74, 68), slender ? .55f : .38f);
  PyGrid g(columns + 1, rows + 1);
  std::vector<uint8_t> bearded((columns + 1) * (rows + 1));
  for (int j = 0; j <= rows; j++) {
    float t = (float)j / rows, y = t < .06f ? lerp(.030f, .046f, t / .06f) : t < .80f ? lerp(.046f, .196f, (t - .06f) / .74f) : lerp(.196f, .278f, 1 - powf(std::max(0.f, 1 - (t - .80f) / .20f), 1.7f));
    PyRing r = pySkullAt(y);
    for (int k = 0; k <= columns; k++) {
      float s = 2.f * k / columns - 1, a = PI / 2 + PI * (.34f * s + .66f * s * s * s), cs = cosf(a), sn = sinf(a);
      v3 p{r.rx * cs * (slender ? .965f : 1), y, -(sn > 0 ? r.front : r.back) * sn};
      uint32_t c = skin;
      float ao = lerp(.62f, 1, smoothstep(.030f, .062f, y)), ax = fabsf(p.x);
      if (sn > 0) {
        float front = std::min(1.f, sn * 1.7f), ex = (ax - pyEyeX) / .0186f, ey = (y - pyEyeY) / .0105f, eye = smoothstep(1.15f, .55f, sqrtf(ex * ex + ey * ey));
        p.z -= front * pyFaceRelief(p.x, y, slender) - .0085f * eye;
        float mouth = .0925f + 3.2f * p.x * p.x, vermilion = saturate(1.5f * pyBump(p.x, y, 0, mouth + .0045f, .021f, .0045f) + 1.6f * pyBump(p.x, y, 0, mouth - .0058f, .0185f, .0052f) - .35f);
        c = pyMix(c, pyMix(skin, rgb(196, 84, 70), .55f), .34f * pyBump(ax, y, .043f, .133f, .018f, .015f) + .30f * pyBump(p.x, y, 0, .121f, .014f, .010f));
        c = pyMix(c, lip, vermilion);
        c = shade(c, 1 - .50f * pyBump(p.x, y, 0, mouth, .021f, .0017f) - .50f * pyBump(ax, y, .0068f, .1118f, .0044f, .0026f) - .17f * pyBump(ax, y, .0185f, .121f, .003f, .010f) - .14f * pyBump(ax, y, pyEyeX, .150f, .015f, .005f));
        ao *= 1 - .38f * pyBump(ax, y, .0165f, .158f, .008f, .014f) - .20f * pyBump(ax, y, .0165f, .128f, .005f, .013f) - .34f * pyBump(p.x, y, 0, .1085f, .013f, .0045f) - .26f * pyBump(p.x, y, 0, .078f, .017f, .004f);
        if (face >= FACE_STUBBLE) {
          float jaw = smoothstep(.128f, .098f, y - ax * .75f) * (1 - .95f * pyBump(p.x, y, 0, .0925f, .022f, .0085f)) * (1 - .7f * pyBump(p.x, y, 0, .079f, .007f, .004f));
          float lipHair = pyBump(p.x, y, 0, .1050f - 5 * p.x * p.x, .024f, .0052f);
          float cover = face == FACE_MOUSTACHE ? lipHair : std::max(jaw, lipHair * .9f), grain = pyVn(p.x * 900 + 500, y * 260);
          float strength = face == FACE_STUBBLE ? .16f + .22f * grain : .80f + .2f * grain, thick = face == FACE_FULL_BEARD ? .013f : face == FACE_STUBBLE ? 0 : .0035f;
          c = pyMix(c, shade(hair, .8f + .45f * grain), cover * strength);
          p += v3{p.x * 2.2f, -.35f, -1} * (cover * thick * (.7f + .5f * grain));
          bearded[j * (columns + 1) + k] = face >= FACE_MOUSTACHE && cover > .55f;
        }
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

static void pyEye(Mesh& m, const m4& xf, const PyDress& d, float side) {
  static const uint32_t irises[6] = {rgb(74, 48, 30), rgb(58, 38, 26), rgb(92, 74, 42), rgb(78, 98, 84), rgb(84, 112, 134), rgb(104, 88, 58)};
  const v3 centre{side * pyEyeX, pyEyeY, pyEyeZ}, radius{.0150f, .0122f, .0125f};
  uint32_t skin = d.colour(LS_SKIN), iris = d.pick(LS_SKIN) >= 4 ? irises[1] : irises[(d.pick(LS_HAIRCOL) + d.pick(LS_FACE)) % 6];
  int seg = d.lod ? 7 : 16;
  static const float reach[7] = {.02f, .20f, .22f, .40f, .47f, .52f, 1.40f};
  const uint32_t tints[7] = {rgb(8, 7, 7), rgb(8, 7, 7), shade(iris, 1.25f), iris, shade(iris, .35f), rgb(214, 205, 196), rgb(188, 166, 154)};
  PyGrid ball(seg + 1, 7);
  for (int j = 0; j < 7; j++)
    for (int k = 0; k <= seg; k++) {
      float a = 2 * PI * (k % seg) / seg, off = reach[j];
      ball.set(j, k, centre + v3{radius.x * sinf(off) * cosf(a) * (j == 6 ? 1.08f : .83f), radius.y * sinf(off) * sinf(a), -radius.z * cosf(off)}, tints[j], .95f - .35f * std::max(0.f, sinf(a)) * sinf(off));
    }
  pyStitch(m, xf, ball, M_SKIN, true);
  int around = d.lod ? 8 : 20;
  PyGrid lid(around + 1, 5);
  for (int k = 0; k <= around; k++) {
    float a = 2 * PI * (k % around) / around, cs = cosf(a), sn = sinf(a), upper = std::max(0.f, sn);
    float ox = .0132f * cs, oy = (sn > 0 ? .0052f : .0043f) * sn + side * cs * .0007f + (sn > 0 ? .0008f * -cs * side : 0);
    auto onBall = [&](float sx, float sy, float lift) {
      float x = ox * sx, y = oy * sy, q = 1 - powf(x / .0166f, 2) - powf(y / .0135f, 2);
      return centre + v3{x, y, -(radius.z + lift) * sqrtf(std::max(.06f, q))};
    };
    v3 rim = pyFaceAt(centre.x + ox * 1.46f, centre.y + (sn > 0 ? .0125f : .0112f) * sn, d.slender());
    rim.z -= .0004f;
    uint32_t lash = upper > .1f ? rgb(24, 18, 16) : shade(pyMix(skin, rgb(170, 90, 80), .4f), .82f);
    lid.set(0, k, onBall(1, 1, -.0006f), lash);
    lid.set(1, k, onBall(1.01f, 1.03f, .0013f + (d.slender() ? .0010f * upper : 0)), lash);
    lid.set(2, k, onBall(1.05f, 1.22f, .0014f), shade(skin, .93f));
    lid.set(3, k, lerp(onBall(1.15f, 1.55f, .0012f), rim, .35f), shade(skin, 1 - .28f * upper), .85f);
    lid.set(4, k, rim, shade(skin, .97f));
  }
  pyStitch(m, xf, lid, M_SKIN, true);
}

static void pyBrow(Mesh& m, const m4& xf, const PyDress& d, float side) {
  uint32_t hair = d.pick(LS_HAIRCOL) >= 7 ? shade(d.colour(LS_HAIRCOL), .7f) : shade(d.colour(LS_HAIRCOL), .85f);
  int strokes = d.lod ? 8 : 26;
  for (int i = 0; i < strokes; i++)
    for (int layer = 0; layer < (d.lod ? 1 : 2); layer++) {
      float t = (i + .5f * layer) / strokes, x = lerp(.0125f, .0475f, t), arch = .1775f + .0068f * sinf(PI * powf(t, 1.4f) * .85f) - .0015f * t;
      float width = (d.lod ? .0030f : .0018f) * (d.slender() ? .8f : 1.15f), length = lerp(.0062f, .0050f, t) * (d.slender() ? .8f : 1.f), lean = lerp(.80f, 1.50f, t);
      v3 root = pyFaceAt(side * x, arch - .0022f + .0022f * layer, d.slender()), tip = pyFaceAt(side * (x + length * sinf(lean)), arch - .0022f + .0022f * layer + length * cosf(lean), d.slender());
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
  m4 place = xf * translate({side * .0675f, .1500f, .010f}) * rotY(side * -.42f) * rotX(-.16f);
  static const float reach[7] = {.86f, .98f, 1.f, .86f, .66f, .40f, .02f}, out[7] = {-.004f, .004f, .0090f, .0092f, .0046f, .0036f, -.0030f}, tone[7] = {.8f, .92f, 1, .97f, .74f, .84f, .5f};
  int around = d.lod ? 6 : 14;
  uint32_t skin = pyMix(d.colour(LS_SKIN), rgb(196, 90, 76), .16f);
  PyGrid g(around + 1, 7);
  for (int j = 0; j < 7; j++)
    for (int k = 0; k <= around; k++) {
      float a = 2 * PI * (k % around) / around, y = sinf(a), z = side * -cosf(a), lobe = 1 - .30f * smoothstep(-.2f, -1, y), back = z > 0 ? 1.f : .72f;
      g.set(j, k, {side * out[j] * (z < -.55f ? .45f : 1), y * .0305f * reach[j], z * .0175f * reach[j] * lobe * back}, shade(skin, tone[j]), tone[j]);
    }
  pyStitch(m, place, g, M_SKIN, true);
}

static void pyMouth(Mesh& m, const m4& xf, const PyDress& d) {
  static const float level[9] = {-1.04f, -.80f, -.45f, -.14f, 0, .14f, .45f, .80f, 1.04f}, puff[9] = {-.0006f, .0016f, .0026f, .0012f, -.0022f, .0010f, .0021f, .0013f, -.0006f}, tone[9] = {.96f, 1, 1.06f, .84f, .34f, .72f, .90f, .96f, .98f};
  int across = d.lod ? 5 : 16;
  uint32_t skin = d.colour(LS_SKIN), lip = pyMix(skin, d.slender() ? rgb(172, 58, 62) : rgb(156, 74, 68), d.slender() ? .52f : .36f);
  PyGrid g(across + 1, 9);
  for (int j = 0; j < 9; j++)
    for (int k = 0; k <= across; k++) {
      float s = 1 - 2.f * k / across, x = s * .0245f, full = powf(std::max(0.f, 1 - s * s), .62f), bow = 1 - .20f * expf(-powf(s / .13f, 2)), y = .0925f + 3.2f * x * x;
      v3 p = pyFaceAt(x, y + level[j] * full * (level[j] > 0 ? .0078f * bow : .0092f), d.slender());
      p.z -= .0004f + puff[j] * full;
      bool edge = j == 0 || j == 8;
      g.set(j, k, p, edge ? pyMix(skin, lip, .45f) : shade(lip, tone[j]), j == 4 ? .5f : 1);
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
      v3 p = pyFaceAt(x + size * cosf(k * 2 * PI / 5), y + size * sinf(k * 2 * PI / 5), d.slender());
      m.vert(mulP(xf, p - v3{0, 0, .0004f}), norm(mulD(xf, norm(v3{x * 9, 0, -1}))), M_SKIN, tint, {0, 0});
    }
    for (int k = 1; k < 4; k++) m.tri(first, first + k + 1, first + k);
  }
}

static float pyHairline(float turn) {
  static const float at[8] = {.226f, .222f, .205f, .150f, .176f, .128f, .088f, .078f};
  float t = clampf(turn / PI * 7, 0, 6.999f);
  int i = (int)t;
  return lerp(at[i], at[i + 1], smoothstep(0, 1, t - i));
}

static void pyHairCap(Mesh& m, const m4& xf, const PyDress& d, float top, float sides, float rough, float curl) {
  int columns = d.lod ? 14 : 42, rows = d.lod ? 7 : 15;
  bool pressed = d.pick(LS_HAT) && d.pick(LS_HAT) != HAT_HEADPHONES && d.pick(LS_HAT) != HAT_HEADBAND;
  uint32_t hair = d.colour(LS_HAIRCOL);
  PyGrid g(columns + 1, rows + 1);
  for (int j = 0; j <= rows; j++) {
    for (int k = 0; k <= columns; k++) {
      float a = PI / 2 + 2 * PI * (k % columns) / columns, cs = cosf(a), sn = sinf(a), turn = fabsf(wrapPi(a - PI / 2)), line = pyHairline(turn), t = (float)j / rows;
      float y = lerp(line - .006f, .278f, .28f * t + .72f * (1 - powf(std::max(0.f, 1 - t), 1.6f)));
      PyRing r = pySkullAt(y);
      float strand = pyVn(a * 11 + 40 + 2 * sinf(y * 30), y * 9) - .5f, clump = pyVn(a * curl + 9, y * curl * 11 + 5) - .4f;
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

static void pyHair(Mesh& m, const m4& xf, const PyDress& d) {
  int style = d.pick(LS_HAIR);
  switch (style) {
    case HAIR_BALD: return;
    case HAIR_BUZZ: pyHairCap(m, xf, d, .0022f, .0016f, 0, 8); return;
    case HAIR_SHORT: pyHairCap(m, xf, d, .018f, .0052f, .010f, 5); return;
    case HAIR_CURLY: pyHairCap(m, xf, d, .030f, .017f, .022f, 9); return;
    case HAIR_AFRO: pyHairCap(m, xf, d, .056f, .047f, .013f, 13); return;
    case HAIR_BOB: pyHairCap(m, xf, d, .014f, .013f, .004f, 3); pyHairCurtain(m, xf, d, .035f, 1.02f); return;
    case HAIR_LONG: pyHairCap(m, xf, d, .015f, .013f, .004f, 3); pyHairCurtain(m, xf, d, -.155f, 1.05f); return;
    default: pyHairCap(m, xf, d, .009f, .007f, .002f, 3);
  }
  if (style == HAIR_PONYTAIL) pyLock(m, xf, d, {0, .225f, .088f}, {0, .245f, .215f}, {0, -.02f, .150f}, .027f, 0);
  if (style == HAIR_BUN) pyBall(m, xf, {0, .262f, .075f}, {.040f, .034f, .038f}, d.seg(16), M_HAIR, d.colour(LS_HAIRCOL));
  if (style == HAIR_BRAIDS)
    for (float s : {-1.f, 1.f}) pyLock(m, xf, d, {s * .060f, .105f, .040f}, {s * .098f, .0f, .035f}, {s * .088f, -.19f, -.105f}, .0185f, 1);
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
        pyBall(m, xf, {s * .083f, .152f, .010f}, {.013f, .040f, .035f}, d.seg(18), M_CLOTH, rgb(26, 26, 29));
        pyBall(m, xf, {s * .095f, .154f, .010f}, {.012f, .034f, .030f}, d.seg(18), M_CARPAINT, c);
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
  float rx = round ? .0215f : .0245f, ry = round ? .0205f : .0180f, z = -.0925f, thick = round ? .0011f : .0019f;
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

static void pyHead(Mesh& m, const m4& xf, const PyDress& d) {
  pyHeadSkin(m, xf, d);
  pyMouth(m, xf, d);
  if (d.pick(LS_FACE) == FACE_FRECKLES) pyFreckles(m, xf, d);
  for (float s : {-1.f, 1.f}) {
    pyEye(m, xf, d, s);
    pyBrow(m, xf, d, s);
    pyEar(m, xf, d, s);
  }
  pyHair(m, xf, d);
  pyHat(m, xf, d);
  pyEyewear(m, xf, d);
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
  uint32_t c = d.colour(LS_TOPCOL), skin = d.colour(LS_SKIN);
  bool jacket = top == TOP_DENIM || top == TOP_RAIN || top == TOP_PUFFER;
  float ease = top == TOP_PUFFER ? .030f : top == TOP_RAIN ? .016f : top == TOP_HOODIE ? .013f : top == TOP_DENIM ? .011f : top == TOP_KNIT ? .009f : top == TOP_TANK ? .003f : .005f;
  float hem = top == TOP_RAIN ? -.17f : top == TOP_SHIRT ? -.125f : top == TOP_DENIM ? -.055f : -.095f;
  const PyRing base[] = {{hem - .004f, .160f, .102f, .110f}, {hem, .174f, .118f, .126f}, {-.02f, .172f, .117f, .122f}, {.07f, .157f, .113f, .101f}, {.17f, .158f, .115f, .100f}, {.27f, .170f, .121f, .112f}, {.36f, .180f, .117f, .117f}, {.425f, .180f, .098f, .107f}, {.468f, .158f, .080f, .092f}, {.505f, .112f, .064f, .079f}, {.532f, .073f, .057f, .068f, 0, .004f}, {.545f, .062f, .054f, .062f, 0, .006f}};
  PyRing r[12];
  for (int i = 0; i < 12; i++) {
    r[i] = base[i];
    float k = pyWaist(d, r[i].y), e = ease * smoothstep(.54f, .46f, r[i].y);
    r[i].rx = r[i].rx * k + e;
    r[i].front = r[i].front * lerp(1, k, .7f) + e;
    r[i].back = r[i].back * lerp(1, k, .7f) + e;
  }
  float seed = 5 + top * 1.7f, depth = top == TOP_PUFFER ? .002f : top == TOP_KNIT ? .004f : top == TOP_TANK ? .0025f : .0070f;
  uint8_t mat = top == TOP_RAIN || top == TOP_PUFFER ? M_FLAT : M_CLOTH;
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
  pyLoft(m, xf, r, tank ? 7 : 12, d.spacing(.0145f), seg, mat, .92f, [&](float a, float y, v3 p) {
    PySurface s = pyClothAt({c, depth, .02f, .43f, seed}, a, y);
    float front = sinf(a) > 0 ? 1.f : 0, ax = fabsf(p.x);
    s.lift = s.lift * smoothstep(.54f, .46f, y) + pyChest(d, a, y, p) * (jacket ? .6f : 1);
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
    if (top == TOP_DENIM) {
      float seam = front * std::max(pyBump(ax, y, .095f - .14f * (.36f - y), y, .0035f, 1), pyBump(0, y, 0, .365f, 1, .0045f) * (ax > .012f)) + pyBump(0, y, 0, -.012f, 1, .004f);
      s.tint = pyMix(shade(s.tint, .92f + .14f * pyVn(p.x * 60 + 50, y * 60 + 50)), shade(c, .62f), std::min(.8f, seam));
    }
    if (jacket || top == TOP_SHIRT) s.tint = shade(s.tint, 1 - front * .42f * pyBump(p.x, 0, .010f, 0, .0042f, 1));
    if (y > .528f && (top == TOP_TEE || top == TOP_KNIT)) s.tint = shade(c, .86f);
    return s;
  });
  const PyRing neck[] = {{.470f, .072f, .056f, .074f, 0, .004f}, {.515f, .060f, .052f, .066f, 0, .008f}, {.555f, .0525f, .051f, .058f, 0, .008f}, {.600f, .0505f, .052f, .056f, 0, .003f}, {.655f, .052f, .050f, .060f, 0, .001f}};
  float slim = d.slender() ? .86f : .97f;
  PyRing throat[5];
  for (int i = 0; i < 5; i++) throat[i] = {neck[i].y, neck[i].rx * slim, neck[i].front * slim, neck[i].back * slim, 0, neck[i].z};
  pyLoft(m, xf, throat, 5, d.spacing(.016f), d.seg(20), M_SKIN, 1, [&](float a, float y, v3 p) {
    float tendon = .003f * pyBump(fabsf(p.x), y, .020f + (y - .52f) * .26f, y, .007f, 1) * (sinf(a) > 0), apple = d.slender() ? 0 : .004f * pyBump(p.x, y, 0, .598f, .010f, .012f) * (sinf(a) > 0);
    return PySurface{tendon + apple, shade(skin, .97f), lerp(1, .68f, smoothstep(.57f, .63f, y))};
  });
  if (top == TOP_HOODIE || top == TOP_RAIN) {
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

static void pyBag(Mesh& m, const m4& xf, const PyDress& d) {
  uint32_t c = d.colour(LS_BAGCOL), strap = shade(c, .72f);
  int seg = d.seg(24);
  float fine = d.spacing(.022f);
  auto fabric = [&](float a, float y, v3) { return pyClothAt({c, .005f, .08f, .36f, 12}, a, y); };
  switch (d.pick(LS_BAG)) {
    case BAG_TOTE: {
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
      pySweep(m, xf, across, w, 10, 6, M_CLOTH, strap, .22f);
      if (fanny) {
        const PyRing body[] = {{-.060f, .070f, .010f, .010f}, {-.050f, .108f, .034f, .020f}, {.0f, .122f, .044f, .022f}, {.045f, .108f, .034f, .020f}, {.055f, .070f, .010f, .010f}};
        pyLoft(m, xf * translate({.005f, .285f, -.162f}) * rotZ(.95f), body, 5, fine, seg, M_CLOTH, .8f, fabric);
      } else {
        const PyRing body[] = {{-.200f, .026f, .120f, .120f, .215f, .035f}, {-.185f, .046f, .142f, .142f, .215f, .035f}, {-.03f, .046f, .144f, .144f, .212f, .035f}, {.03f, .034f, .140f, .140f, .206f, .035f}, {.036f, .012f, .120f, .120f, .206f, .035f}};
        pyLoft(m, xf, body, 5, fine, seg, M_CLOTH, .62f, fabric);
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
  pyLoft(m, xf, r, 6, d.spacing(.016f), d.seg(28), M_CLOTH, .95f, [&](float a, float y, v3) { return pyClothAt({c, .004f, -.10f, -.06f, 1}, a, y); });
}

static void pyThigh(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int legs = d.pick(LS_LEGS);
  uint32_t c = d.colour(LS_LEGSCOL), skin = d.colour(LS_SKIN);
  float e = pyLegEase(legs), k = d.slender() ? 1.04f : 1;
  bool shorts = legs == LEGS_SHORTS;
  const PyRing bare[] = {{-.476f, .020f, .022f, .020f}, {-.462f, .043f, .046f, .042f}, {-.43f, .0535f, .056f, .053f}, {-.36f, .0545f, .056f, .058f}, {-.22f, .067f * k, .073f, .073f}, {-.08f, .0765f * k, .085f, .088f, -side * .003f}, {.0f, .068f * k, .078f, .092f, -side * .010f}, {.045f, .045f, .050f, .062f, -side * .016f}};
  if (shorts) pyLoft(m, xf, bare, 5, d.spacing(.03f), d.seg(18), M_SKIN, skin);
  PyRing r[8];
  for (int i = 0; i < 8; i++) r[i] = {bare[i].y, bare[i].rx + e, bare[i].front + e, bare[i].back + e, bare[i].x};
  if (shorts) {
    r[0] = {-.300f, .062f, .066f, .068f};
    r[1] = {-.306f, .080f, .086f, .086f};
    r[2] = {-.290f, .082f, .088f, .088f};
    r[3] = {-.24f, .082f, .088f, .088f};
    r[4] = {-.16f, .084f, .091f, .092f};
  }
  float depth = legs == LEGS_LEGGINGS ? .0008f : .0075f;
  pyLoft(m, xf, r, 8, d.spacing(.017f), d.seg(24), M_CLOTH, 1, [&](float a, float y, v3 p) {
    PySurface s = pyClothAt({c, depth, -.02f, shorts ? -.12f : -.43f, 20 + side, legs == LEGS_JEANS ? .30f : 0}, a, y);
    float seam = legs == LEGS_JEANS || legs == LEGS_CHINOS ? pyBump(side * cosf(a), 0, 1, 0, .05f, 1) : 0;
    s.tint = shade(s.tint, 1 - .20f * seam);
    if (legs == LEGS_JEANS) s.tint = shade(s.tint, .94f + .12f * pyVn(p.x * 160 + 50, y * 24 + 50));
    return s;
  });
  if (legs == LEGS_CARGO) {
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
  const PyRing r[] = {{-.392f, .036f, .040f, .042f, 0, .005f}, {-.404f, .040f + foot, .044f + foot, .050f + foot, 0, .003f}, {-.392f, .042f + foot, .046f + foot, .052f + foot, 0, .003f}, {-.34f, .044f + e, .048f + e, .053f + e, 0, .005f}, {-.22f, .049f + e, .049f + e, .064f + e, 0, .007f}, {-.10f, .052f + e, .051f + e, .064f + e, 0, .004f}, {.0f, .0535f + e, .0560f + e, .0540f + e}, {.034f, .041f + e, .044f + e, .041f + e}, {.050f, .016f, .018f, .016f}};
  pyLoft(m, xf, r, 9, d.spacing(.0155f), d.seg(24), M_CLOTH, 1, [&](float a, float y, v3) {
    PySurface s = pyClothAt({c, .0090f, -.345f, -.005f, 30 + side, legs == LEGS_JEANS ? .12f : 0}, a, y);
    if (y < -.37f) s.tint = shade(s.tint, cuffed ? .84f + .1f * cosf(a * 26) : .9f);
    if (y < -.395f) s.lift = 0;
    return s;
  });
}

static void pyFoot(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int kind = d.pick(LS_SHOES), seg = d.seg(26);
  uint32_t c = d.colour(LS_SHOESCOL), rubber = kind == SHOES_BOOT ? rgb(38, 33, 30) : kind == SHOES_SKATE ? rgb(196, 164, 122) : rgb(226, 222, 212);
  float sole = kind == SHOES_RUNNER ? .034f : kind == SHOES_BOOT ? .030f : .024f, width = kind == SHOES_RUNNER ? .044f : .0425f, inner = -side * .005f;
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
  static const float ease[8] = {.007f, .0085f, .006f, .009f, .012f, .007f, 0, .022f};
  return ease[top];
}

static void pyUpperArm(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int top = d.pick(LS_TOP);
  uint32_t c = d.colour(LS_TOPCOL), skin = d.colour(LS_SKIN);
  float k = d.slender() ? .86f : 1.04f, e = pySleeve(top);
  const PyRing bare[] = {{-.322f, .018f, .020f, .018f}, {-.305f, .032f, .034f, .032f}, {-.27f, .0385f, .0395f, .0385f}, {-.18f, .0420f, .0470f, .0440f}, {-.10f, .0445f, .0480f, .0480f, side * .001f}, {-.03f, .0480f, .0540f, .0540f, side * .001f}, {.012f, .0400f, .0500f, .0510f, -side * .011f}, {.036f, .0210f, .0300f, .0310f, -side * .026f}, {.044f, .005f, .008f, .008f, -side * .032f}};
  PyRing r[9];
  for (int i = 0; i < 9; i++) r[i] = {bare[i].y, bare[i].rx * k, bare[i].front * k, bare[i].back * k, bare[i].x};
  if (top == TOP_TEE || top == TOP_TANK || top == TOP_SHIRT)
    pyLoft(m, xf, r, top == TOP_TANK ? 9 : 6, d.spacing(.020f), d.seg(18), M_SKIN, skin);
  if (top == TOP_TANK) return;
  for (PyRing& q : r) q = {q.y, q.rx + e, q.front + e, q.back + e, q.x};
  if (top == TOP_TEE) {
    r[0] = {-.150f, .040f * k, .044f * k, .042f * k};
    r[1] = {-.158f, .058f * k, .064f * k, .062f * k};
    r[2] = {-.146f, .059f * k, .065f * k, .063f * k};
    r[3] = {-.115f, .057f * k, .064f * k, .062f * k};
    r[4] = {-.075f, .056f * k, .063f * k, .062f * k};
  }
  pyLoft(m, xf, r, 9, d.spacing(.0155f), d.seg(22), top == TOP_RAIN || top == TOP_PUFFER ? M_FLAT : M_CLOTH, 1, [&](float a, float y, v3) {
    PySurface s = pyClothAt({c, top == TOP_PUFFER ? .002f : .0070f, top == TOP_TEE ? -.10f : -.27f, -.02f, 50 + side + top}, a, y);
    if (top == TOP_PUFFER) {
      float bulge = fabsf(sinf((y + .32f) * PI / .062f));
      s.lift += .010f * sqrtf(bulge) - .006f;
      s.ao *= .6f + .4f * bulge;
    }
    if (top == TOP_KNIT) s.tint = shade(s.tint, .92f + .12f * cosf(a * 18));
    if (top == TOP_TEE && y < -.145f) s.lift = 0, s.tint = shade(c, .88f);
    s.lift *= smoothstep(.050f, .015f, y);
    return s;
  });
}

static void pyForearm(Mesh& m, const m4& xf, const PyDress& d, float side) {
  int top = d.pick(LS_TOP);
  uint32_t c = d.colour(LS_TOPCOL), skin = d.colour(LS_SKIN);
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
  const PyRing r[] = {{-.252f, .024f, .030f, .030f}, {-.262f, .031f + cuff, .037f + cuff, .037f + cuff}, {-.222f, .032f + cuff, .038f + cuff, .038f + cuff}, {-.205f, .031f * k + e, .036f * k + e, .036f * k + e}, {-.14f, .033f * k + e, .038f * k + e, .037f * k + e}, {-.07f, .0385f * k + e, .0420f * k + e, .0405f * k + e}, {.0f, .0390f * k + e, .0400f * k + e, .0405f * k + e}, {.030f, .0270f * k + e, .0280f * k + e, .0290f * k + e}, {.046f, .012f, .013f, .013f}};
  pyLoft(m, xf, r, 9, d.spacing(.0155f), d.seg(22), top == TOP_RAIN || top == TOP_PUFFER ? M_FLAT : M_CLOTH, 1, [&](float a, float y, v3) {
    PySurface s = pyClothAt({c, top == TOP_PUFFER ? .002f : .0070f, -.18f, -.01f, 54 + side + top}, a, y);
    if (top == TOP_PUFFER && y > -.21f) {
      float bulge = fabsf(sinf((y + .21f) * PI / .062f));
      s.lift += .010f * sqrtf(bulge) - .006f;
      s.ao *= .6f + .4f * bulge;
    }
    if (top == TOP_KNIT) s.tint = shade(s.tint, .92f + .12f * cosf(a * 18));
    if (y < -.212f) s = {0, shade(c, .84f + (cuff < 0 ? .10f * cosf(a * 26) : 0)), 1};
    return s;
  });
}

static void pyHand(Mesh& m, const m4& xf, const PyDress& d, float side, bool grip) {
  float k = d.slender() ? .92f : 1.03f, inward = -side;
  uint32_t skin = d.colour(LS_SKIN), knuckle = pyMix(skin, rgb(190, 90, 74), .16f);
  const PyRing palm[] = {{-.100f, .0095f, .036f, .036f, 0, -.002f}, {-.088f, .0125f, .0405f, .0400f, 0, -.002f}, {-.060f, .0140f, .0415f, .0390f, 0, -.001f}, {-.030f, .0155f, .034f, .033f}, {.0f, .0180f, .0265f, .0265f}, {.022f, .0180f, .0255f, .0255f}};
  PyRing p[6];
  for (int i = 0; i < 6; i++) p[i] = {palm[i].y * k, palm[i].rx * k, palm[i].front * k, palm[i].back * k, 0, palm[i].z * k};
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

enum PyPart { PP_TORSO, PP_HEAD, PP_THL, PP_THR, PP_SHL, PP_SHR, PP_FTL, PP_FTR, PP_UAL, PP_UAR, PP_FAL, PP_FAR, PP_PELVIS, PP_HDL, PP_HDR, PP_N };

struct PyJ {
  m4 m[PP_N]{};
  bool grip = false;
};

static void pyPart(Mesh& m, const m4& xf, int part, const PyDress& d, bool grip) {
  float side = part >= PP_HDL ? (part == PP_HDR ? 1.f : -1.f) : (part & 1) ? 1.f : -1.f;
  switch (part) {
    case PP_TORSO: pyTorso(m, xf, d); pyBag(m, xf, d); return;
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

struct PyBody { GpuMesh part[PP_N], fist[2]; };

static PyBody pyBodyBuild(const Look& look, int lod) {
  PyBody b{};
  PyDress d{look, lod};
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
  return b;
}

static void pyBodyFree(PyBody& b) {
  for (GpuMesh& g : b.part) rdFree(g);
  for (GpuMesh& g : b.fist) rdFree(g);
  b = {};
}

static m4 pyBuildScale(const Look& look) { return look.v[LS_BODY] == 1 ? scaleM({.925f, .945f, .935f}) : mIdent(); }

static void pyBodyDraw(const PyBody& b, const Look& look, const m4& root, const PyJ& j, uint32_t tint) {
  m4 frame = root * pyBuildScale(look), shrink = scaleM({1 / pyK, 1 / pyK, 1 / pyK});
  for (int i = 0; i < PP_HDL; i++) rdDrawAt(b.part[i], frame * j.m[i] * shrink, tint);
  for (int s = 0; s < 2; s++) rdDrawAt(j.grip ? b.fist[s] : b.part[PP_HDL + s], frame * j.m[PP_FAL + s] * translate({0, -.255f, 0}) * shrink, tint);
}

struct PyX{ float crouch=0,push=-1,air=0,tuck=0,grab=0,lean=0,wob=0,seat=.90f,wave=0,old=0,gait=1,hdy=0,hdz=0,tilt=0,axle=.125f; bool pedal=true; bool stand=false; };
static m4 pyBasis(v3 o,v3 down,v3 fwd){ v3 y=-norm(down),z=-norm(fwd-y*dot(fwd,y)),x=cross(y,z); return{{x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,o.x,o.y,o.z,1}}; }
static void pyLegIK(PyJ&J,int s,v3 hip,v3 ank,v3 pole,float footYaw,float footPitch){
  const float a=.43f,b=.42f; v3 d=ank-hip; float L=clampf(len(d),.2f,a+b-.004f); v3 u=norm(d),k=norm(pole-u*dot(pole,u)); float ca=clampf((a*a+L*L-b*b)/(2*a*L),-1,1),sa=sqrtf(1-ca*ca);
  v3 t=u*ca+k*sa,kn=hip+t*a,an=hip+u*L; v3 fw=k*ca-u*sa; J.m[PP_THL+s]=pyBasis(hip,t,fw); v3 sh=an-kn; J.m[PP_SHL+s]=pyBasis(kn,sh,fw+sh*.01f); J.m[PP_FTL+s]=trs(an,footYaw,footPitch,0,{1,1,1}); }
static float pyHY=0,pyHP=0;
static void pyArmIK(PyJ&J,int s,v3 hand,v3 pole){ const float a=.29f,b=.33f; m4&U=J.m[PP_UAL+s]; v3 o{U.m[12],U.m[13],U.m[14]},d=hand-o; float L=clampf(len(d),.12f,a+b-.004f); v3 u=norm(d),k=norm(pole-u*dot(pole,u)); float ca=clampf((a*a+L*L-b*b)/(2*a*L),-1,1),sa=sqrtf(1-ca*ca); v3 t=u*ca+k*sa,e=o+t*a,h=o+u*L,fw=norm(u*sa-k*ca); U=pyBasis(o,t,fw); J.m[PP_FAL+s]=pyBasis(e,h-e,norm(fw+v3{0,.15f,0})); }
static void pyUpper(PyJ&J,const m4&P,float sy,float sp,float sr,float hy,float hp,const float*sh,const float*out,const float*el){
  m4 T=P*rotY(sy)*rotX(sp)*rotZ(sr); J.m[PP_PELVIS]=P; J.m[PP_TORSO]=T; J.m[PP_HEAD]=T*translate({0,.548f,0})*rotY(hy+pyHY)*rotX(hp+pyHP)*scaleM(gFun.head?v3{2.3f,2.25f,2.3f}:v3{1.09f,1.09f,1.09f});
  for(int s=0;s<2;s++){ float d=s?1.f:-1.f; m4 A=T*translate({d*.183f,.448f,.002f})*rotX(sh[s])*rotZ(-d*out[s]); J.m[PP_UAL+s]=A; J.m[PP_FAL+s]=A*translate({0,-.29f,0})*rotX(el[s])*rotZ(d*.12f); } }

static float pyStride(float speed) { return speed < 1.5f ? .55f + .665f * speed : 1.55f + .46f * (speed - 1.5f); }

static void pyWalk(PyJ& J, float ph, float sp, const PyX& X) {
  float run = smoothstep(1.9f, 3.4f, sp), haste = saturate((sp - 3) / 4), duty = lerp(.60f, lerp(.42f, .30f, haste), run), travel = pyStride(sp) * duty, cs = cosf(ph), sn = sinf(ph), lively = saturate(sp / 1.1f);
  J.grip = run > .5f;
  float bob = lerp(.014f * lively, -.032f, run) * cosf(2 * (ph - duty * PI)), lean = lerp(.035f, .13f + .08f * haste, run) + X.old * .1f;
  m4 P = translate({-.018f * sn * (1 - run), lerp(.900f, .872f, run) + bob, 0}) * rotY(.13f * cs * lively) * rotX(-lean) * rotZ(-.035f * sn * lively);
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
  float swing = lerp(.42f * lively, .75f + .2f * haste, run) * X.gait, bend = lerp(.22f, 1.45f, run);
  float sh[2] = {-swing * cs + .04f, swing * cs + .04f}, out[2] = {.12f, .12f}, el[2] = {bend + .25f * std::max(0.f, -cs) * lively, bend + .25f * std::max(0.f, cs) * lively};
  pyUpper(J, P, -.24f * cs * lively, -X.old * .2f, .02f * sn * lively, .10f * cs * lively, lean * .8f + X.old * .2f, sh, out, el);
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
  if(pose==6){ m4 P=translate({0,.49f,.16f})*rotX(.10f); bool k=X.wave>.5f; float br=.015f*sinf(ph),sh[2]={.55f,.55f},out[2]={.16f,.16f},el[2]={1.05f,1.05f}; pyUpper(J,P,.05f,-.22f+br,0,k?.3f:-.2f,.12f-br,sh,out,el); for(int s=0;s<2;s++){float d=s?1.f:-1.f; bool cr=k&&s; pyLegIK(J,s,mulP(P,{d*.088f,-.02f,0}),cr?v3{-.03f,.30f,-.44f}:v3{d*.11f,.08f,-.30f-(s?.06f:0)},{d*.12f,1,-.6f},d*.1f,cr?.35f:0);} return; }
  if(pose>=7&&pose!=11){
    float a=sinf(ph),c2=cosf(ph),b2=sinf(2*ph); v3 pp{.022f,.915f,0},f0{-.12f,.08f,.02f},f1{.13f,.08f,-.05f}; float yw=0,pi=0,ro=.03f,sy=0,sp=0,hy=0,hp=0,sh[2]={.1f,.1f},out[2]={.15f,.15f},el[2]={.3f,.3f}; v3 h0{0,0,0},h1{0,0,0}; bool i0=false,i1=false;
    if(pose==7){pp={.055f*a,.885f+.022f*b2,.02f*c2};yw=.28f*a;ro=.07f*a;sy=-.24f*a;hy=.15f*c2;f0.y+=.05f*std::max(0.f,a);f1.y+=.05f*std::max(0.f,-a);i0=i1=true;h0={-.24f+.05f*a,1.18f+.09f*c2,-.34f};h1={.27f+.05f*a,1.26f-.10f*c2,-.32f};}
    else if(pose==8){pp={0,.90f,0};ro=.02f*a;sp=-.06f;hp=.22f;hy=.12f*a;float w=.045f*a;i0=i1=true;h0={-.27f-w,1.13f,-.24f};h1={.27f+w,1.16f,-.24f};}
    else if(pose==9){pi=-.12f;sp=-.16f;hp=.42f;float t=std::max(0.f,a);i1=true;h1={.24f+.10f*t,1.0f+.10f*t,-.34f-.18f*t};sh[0]=.45f;el[0]=1.2f;}
    else if(pose==10){pp={0,.86f,.10f};pi=.16f;sp=-.06f;f0={-.09f,.08f,-.18f};f1={.10f,.34f,.16f};i1=true;float t=smoothstep(.55f,.95f,a);h1=lerp(v3{.20f,1.03f,-.26f},v3{.06f,1.49f,-.22f},t);hp=.08f-.25f*t;sh[0]=-.1f;hy=-.3f*(1-t);}
    else if(pose==12){hp=.52f+.02f*a;sp=-.10f;i0=i1=true;h0={-.05f,1.20f,-.27f};h1={.055f,1.19f+.006f*b2,-.26f};}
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
  float py=lerp(1.12f,.12f,b),fold=.16f+.62f*c+.12f*b+.25f*X.grab; v3 pp{lerp(-.05f-.15f*c,.03f,b),dk+.795f-.37f*c-.07f*b+X.tuck*.10f,lerp(.02f,-.14f,b)};
  pp.z+=.13f*X.wave; m4 P=translate(pp)*rotZ(X.lean*.5f)*rotY(py)*rotX(-fold*.55f); float sw=sinf((pt-.2f)*2*PI)*b;
  float w=X.wob*sinf(gTime*9),o=.24f+.26f*c+.62f*X.air; float sh[2]={lerp(.25f,-.5f*sw+.1f,b)+w,lerp(.15f,.6f*sw+.1f,b)-w},out[2]={o*(1-.5f*b),o*(1-.5f*b)},el[2]={.62f+.35f*c,.50f+.45f*c};
  if(X.grab>0){sh[1]=lerp(sh[1],.55f,X.grab);out[1]=lerp(out[1],.12f,X.grab);el[1]=lerp(el[1],.15f,X.grab);out[0]=lerp(out[0],1.5f,X.grab);}
  pyUpper(J,P,lerp(-.18f,0,b),-fold*.6f,0,lerp(-.84f,-.1f,b),fold*.72f,sh,out,el);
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
  Look k = lookRandom((uint32_t)index * 7919u + 13u);
  uint8_t* v = k.v;
  if (climate == 1) {
    v[LS_TOP] = index % 3 == 0 ? TOP_RAIN : index % 3 == 1 ? TOP_PUFFER : TOP_DENIM;
    if (v[LS_LEGS] == LEGS_SHORTS) v[LS_LEGS] = LEGS_JEANS;
    if (v[LS_HAT] == HAT_NONE || v[LS_HAT] == HAT_HEADBAND) v[LS_HAT] = index % 4 ? HAT_BEANIE : HAT_NONE;
  }
  if (climate == 2) {
    v[LS_TOP] = index % 2 ? TOP_TANK : TOP_TEE;
    v[LS_TOPCOL] = v[LS_LEGSCOL] = 0;
    v[LS_BAG] = index % 3 ? BAG_NONE : BAG_FANNY;
  }
  if (climate == 3) {
    if (v[LS_TOP] != TOP_TANK && v[LS_TOP] != TOP_SHIRT) v[LS_TOP] = TOP_TEE;
    if (v[LS_HAT] == HAT_BEANIE) v[LS_HAT] = HAT_NONE;
    if (index % 3 == 0) v[LS_LEGS] = LEGS_SHORTS;
  }
  return k;
}

static void pyFarLimb(Mesh& m, const m4& a, float y0, float y1, float r0, float r1, uint32_t c) {
  const PyRing r[] = {{y1, r1, r1, r1}, {y0, r0, r0, r0}};
  pyLoft(m, a, r, 2, 9, 5, M_FLAT, c);
}

static GpuMesh pyFarBake(const Look& look, const PyJ& j) {
  Mesh m;
  PyDress d{look, 1};
  m4 grown = scaleM({pyK, pyK, pyK}) * pyBuildScale(look);
  uint32_t top = d.colour(LS_TOPCOL), legs = d.colour(LS_LEGSCOL), skin = d.colour(LS_SKIN), hair = d.pick(LS_HAIR) ? d.colour(LS_HAIRCOL) : skin;
  int kind = d.pick(LS_TOP), style = d.pick(LS_HAIR), hat = d.pick(LS_HAT);
  bool bare = kind == TOP_TEE || kind == TOP_TANK, capped = hat && hat != HAT_HEADPHONES;
  float bulk = kind == TOP_PUFFER ? .02f : pySleeve(kind) * .6f;
  const PyRing torso[] = {{-.10f, .150f, .10f, .11f}, {-.04f, .165f + bulk, .115f + bulk, .12f + bulk}, {.16f, .155f + bulk, .115f + bulk, .10f + bulk}, {.40f, .182f + bulk, .110f + bulk, .112f + bulk}, {.49f, .125f, .075f, .085f}, {.56f, .052f, .05f, .056f}};
  pyLoft(m, grown * j.m[PP_TORSO], torso, 6, 9, 6, M_FLAT, 1, [&](float, float y, v3) { return PySurface{0, y > .52f ? skin : y < -.08f ? legs : top, y < -.05f ? .8f : 1}; });
  float full = style == HAIR_AFRO ? .045f : style == HAIR_CURLY ? .02f : style ? .008f : 0;
  uint32_t crown = capped ? d.colour(LS_HATCOL) : hair;
  const PyRing head[] = {{.03f, .025f, .06f, .03f}, {.08f, .056f, .084f, .064f}, {.15f, .070f, .088f, .092f}, {.205f, .076f + full, .089f + full * .5f, .102f + full}, {.265f + full * .6f, .055f + full, .062f + full, .075f + full}, {.285f + full, .01f, .01f, .01f}};
  pyLoft(m, grown * j.m[PP_HEAD], head, 6, 9, 6, M_SKIN, 1, [&](float a, float y, v3) { return PySurface{0, y > .20f ? crown : sinf(a) < .1f && style && y > .07f ? hair : skin, y < .05f ? .7f : 1}; });
  if (style >= HAIR_BOB && style <= HAIR_PONYTAIL) pyFarLimb(m, grown * j.m[PP_HEAD] * translate({0, 0, .075f}), .20f, style == HAIR_BOB ? .03f : -.12f, .055f, .045f, hair);
  if (d.pick(LS_BAG) == BAG_BACKPACK) pyFarLimb(m, grown * j.m[PP_TORSO] * translate({0, 0, .17f}), .44f, .02f, .09f, .12f, d.colour(LS_BAGCOL));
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
    pyFarLimb(m, grown * j.m[PP_FAL + s], -.25f, -.42f, .030f, .018f, skin);
  }
  return rdUpload(m);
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
  static GpuMesh cache[5][2];
  if (pose < 8 || pose > 12) return;
  GpuMesh& prop = cache[pose - 8][odd];
  if (!prop) prop = pyPropBake(pose, odd);
  int mount = pyPropMount(pose);
  rdDrawAt(prop, root * (mount < 0 ? mIdent() : j.m[mount]) * scaleM({1 / pyK, 1 / pyK, 1 / pyK}));
}

static const int pyWardrobe = 28, pyNearMax = 10, pyFarMax = 224, pyPoseMax = 21;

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
    case 7: case 8: return phase + gTime * 2 * PI * .95f;
    case 13: return gTime * 7 + phase;
    default: return gTime * .9f + seed;
  }
}

static void pyPersonPose(PyJ& j, int pose, float phase, float speed, float seed, bool odd) {
  PyX x;
  x.crouch = pose == 4 ? 1.f : .25f;
  x.wave = pose == 6 && odd;
  if (pose == 3) pyStandStill(j, seed);
  else pyPose(j, pose, phase, speed, x);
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
  int climate = flags & (1 << 17) ? 2 : (flags & (1 << 16)) || gWorld.tempC < 7 ? 1 : gWorld.tempC > 23 ? 3 : 0;
  if (pose < 0 || pose >= pyPoseMax || (pose == 0 && speed < .15f)) pose = 3;
  bool odd = (h >> 20) & 1;
  float seed = (h & 1023) * .1f, size = .965f + ((h >> 8) & 255) / 255.f * .06f, turn = pyPosePhase(pose, phase, seed), pace = pyWalks(pose) && speed < 2.5f ? 1.42f : speed;
  m4 M = root * scaleM({size, size, size});
  uint32_t outfit = 1u | (uint32_t)index << 1 | (uint32_t)climate << 6;
  if (d < (shadow ? 7.f : 13.f)) {
    PyCrowd::Near* slot = &pyCrowd.near[0];
    for (PyCrowd::Near& n : pyCrowd.near) {
      if (n.key == outfit) { slot = &n; break; }
      if (n.used < slot->used) slot = &n;
    }
    bool stale = slot->key != outfit;
    if (stale && pyCrowd.budget == 3 && !shadow && slot->used < gTime) {
      pyCrowd.budget = 0;
      if (slot->key) pyBodyFree(slot->body);
      slot->body = pyBodyBuild(pyCrowdLook(index, climate), 1);
      slot->key = outfit;
      stale = false;
    }
    if (!stale) {
      PyJ j;
      slot->used = gTime;
      pyPersonPose(j, pose, turn, pace, seed, odd);
      pyBodyDraw(slot->body, pyCrowdLook(index, climate), M, j, pyDamp());
      pyPropDraw(pose, odd, M, j);
      if (!shadow && gWorld.tempC < 5 && fmodf(gTime * .31f + seed, 1) < .02f) {
        v3 f = mulD(root, {0, 0, -1});
        fxEmit(FX_BREATH, p + v3{0, 1.60f * size, 0} + f * .16f, f * (.45f + speed) + v3{0, .12f, 0}, .3f);
      }
      return;
    }
  }
  int frames = pyWalks(pose) || pose == 2 || pose == 19 ? 16 : pose == 7 || pose == 8 || pose == 13 ? 8 : 1;
  float cycle = turn / (2 * PI);
  int frame = (int)((cycle - floorf(cycle)) * frames) % frames;
  uint32_t key = outfit | (uint32_t)pose << 8 | (uint32_t)frame << 13 | (uint32_t)odd << 17 | (uint32_t)(speed > 2.5f) << 18;
  PyCrowd::Far* slot = &pyCrowd.far[0];
  for (PyCrowd::Far& f : pyCrowd.far) {
    if (f.key == key) { slot = &f; break; }
    if (f.used < slot->used) slot = &f;
  }
  if (slot->key != key) {
    if (pyCrowd.budget <= 0 || slot->used >= gTime) return;
    pyCrowd.budget--;
    PyJ j;
    pyPersonPose(j, pose, 2 * PI * frame / frames, pyWalks(pose) ? (speed > 2.5f ? 3.4f : 1.42f) : speed, seed, odd);
    if (slot->mesh) rdFree(slot->mesh);
    slot->mesh = pyFarBake(pyCrowdLook(index, climate), j);
    slot->key = key;
  }
  slot->used = gTime;
  if (pose >= 8 && pose <= 12) {
    PyJ j;
    pyPersonPose(j, pose, turn, pace, seed, odd);
    pyPropDraw(pose, odd, M, j);
  }
  rdDrawAt(slot->mesh, M * scaleM({1 / pyK, 1 / pyK, 1 / pyK}), pyDamp());
}

static struct PyState{
  bool gnd=true,grind=false,slide=false,actWas=false,init=false; float crouch=0,hold=0,airT=0,coy=0,push=-1,lean=0,pitch=0,roll=0,yOff=0,phase=0,bail=0,bailDir=1,spin=0,popT=9,cool=0,wob=0,land=0,gYaw=0,topY=0,pushRun=0;
  int trick=0,queued=0; float tT=0; bool popped=false; Rail rail{}; float rs=0,rdir=1,gTick=0; v3 board{}; float boardYaw=0;
  float yr=0,relT=9,pslide=0,camR=0,drift=0; float base=0; int mult=0; char txt[64]=""; float bank=0; v3 safe[2]{}; float safeT=0; int lastMode=-1; float vyaw=0,vlean=0;
  float ry=0,jb=0,jh=0,airK=0; bool eat=false,held=false; float vy=0,man=0,manT=0,sq=0,sqv=0,carve=0,carveT=0,bump=0,slipT=0,brT=0; int step=0; bool manOn=false; float still=0,idle=0,idT=0,idYaw=0,idUp=0,la=0,lav=0,zoom=1,ceil=99,hy=0,hp=0,shk=0; v3 fv{},ev{},eye{}; int lm=-1; float cy=0,cp=.14f,cd=3.2f,lookT=9,fov=1,ray=99; v3 foc{}; int tick=0; float sprint=0,breath=0; } pyS;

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
  float hy=clampf(wrapPi(S.cy-gPl.yaw),-1.05f,1.05f)*(as<3?1.f:.5f),hp=clampf(S.cp-.14f,-.3f,.35f)*.5f; if(fabsf(wrapPi(S.cy-gPl.yaw))>2.2f)hy=.25f*sinf(gTime*.4f); hy+=as<.3f?.16f*sinf(gTime*.37f)*sinf(gTime*.83f+1):0; S.hy+=(hy-S.hy)*(1-expf(-dt*4.5f)); S.hp+=(hp-S.hp)*(1-expf(-dt*4));
  if(gWorld.tempC<5){ float&bt=S.breath; bt+=dt*(1+saturate(as/5)*1.2f); if(bt>3.0f&&!gCamMode){bt=0;int k=gPl.mode==MD_VEHICLE?vehKind(gPl.veh):0;if(k<=VK_MOTORBIKE){v3 f=yawFwd(gPl.yaw+S.hy);fxEmit(FX_BREATH,gPl.p+v3{0,1.62f,0}+f*.18f,f*.5f+gPl.v*.75f+v3{0,.12f,0},1);}} } }

void playerStep(float dt){ PyState&S=pyS; if(!S.init)playerInit(gPl.p,gPl.yaw); if(gTrickT>0)gTrickT=std::max(0.f,gTrickT-dt); gPerk.mate=std::max(0.f,gPerk.mate-dt); gPerk.beer=std::max(0.f,gPerk.beer-dt);
  if(gPl.mode==MD_RIDE_U8){S.lastMode=gPl.mode;return;}
  if(S.lastMode!=(int)gPl.mode){ if(gPl.mode!=MD_VEHICLE&&S.lastMode>=MD_VEHICLE){ gPl.p.y=mapGround(gPl.p.x,gPl.p.z,gPl.p.y); gPl.v={0,0,0};gPl.speed=0;S.gnd=true;S.safe[0]=S.safe[1]=mapWater(gPl.p.x,gPl.p.z)&&gPl.p.y<-1?S.safe[1]:gPl.p; } S.grind=false;S.trick=0;S.bail=0;S.push=-1;S.crouch=0;S.hold=0;S.yOff=0;S.pitch=S.roll=S.lean=0;S.lastMode=gPl.mode;S.vyaw=gPl.yaw; }
  if(gIn.board&&S.bail<=0&&(gPl.mode==MD_FOOT||gPl.mode==MD_SKATE)){ if(gPl.mode==MD_FOOT){gPl.mode=MD_SKATE;gPl.speed=std::min(7.f,len(v3{gPl.v.x,0,gPl.v.z}));S.popped=false;S.airT=0;S.actWas=false;auPlay(SN_LAND,.5f);} else {gPl.mode=MD_FOOT;pyBank();if(S.grind){S.grind=false;S.gnd=false;}} S.push=-1;S.crouch=0;S.hold=0;S.trick=0;S.lean=S.pitch=S.roll=0;S.lastMode=gPl.mode; }
  if(gPl.mode==MD_VEHICLE){ gPl.p=vehPos(gPl.veh);gPl.yaw=vehYaw(gPl.veh);gPl.speed=vehSpeed(gPl.veh);gPl.v=yawFwd(gPl.yaw)*gPl.speed; float w=wrapPi(gPl.yaw-S.vyaw)/std::max(dt,1e-4f);S.vyaw=gPl.yaw; S.vlean+=(clampf(atanf(gPl.speed*w/9.8f)*.6f,-.55f,.55f)-S.vlean)*(1-expf(-dt*7)); {v3 f=yawFwd(gPl.yaw)*.5f;float tp=vehKind(gPl.veh)<=VK_MOTORBIKE?atan2f(mapGround(gPl.p.x+f.x,gPl.p.z+f.z,gPl.p.y)-mapGround(gPl.p.x-f.x,gPl.p.z-f.z,gPl.p.y),1):0;S.pitch+=(clampf(tp,-.4f,.4f)-S.pitch)*(1-expf(-dt*10));} S.phase+=dt*gPl.speed*1.6f; if(S.phase>200*PI)S.phase-=200*PI; }
  else { if(gPl.mode==MD_FOOT)pyFoot(dt); else pySkate(dt); pySafe(dt); }
  S.yOff*=expf(-dt*13); if(fabsf(S.yOff)>1.2f)S.yOff=0; S.gYaw+=((S.grind&&S.slide?1.35f:S.pslide*1.1f)-S.gYaw)*(1-expf(-dt*11)); pyLife(dt); pyCamera(dt); }

static void playerDrawLook(){ pyInitMeshes(); PyJ J; PyX X; pyHY=.12f*sinf(gTime*.5f); pyHP=.03f*sinf(gTime*.8f); pyPose(J,3,0,0,X); pyDrawMe(trs(lookSpot(),gPl.yaw,0,0,{1,1,1}),J); }
void playerDraw(){ if(gState==GS_LOOK){playerDrawLook();return;} if(gPl.mode==MD_RIDE_U8)return; pyInitMeshes(); if(gCamMode&&gPass==PS_MAIN)return; pyHY=pyHP=0;
  PyState&S=pyS; PyJ J; PyX X; m4 bs=scaleM({1/pyK,1/pyK,1/pyK}); v3 p=gPl.p; p.y+=S.yOff; if(gPl.mode!=MD_VEHICLE&&S.bail<=0){pyHY=S.hy;pyHP=S.hp;}
  if(gPl.mode==MD_VEHICLE){ int k=vehKind(gPl.veh); if(k>VK_MOTORBIKE)return; X.stand=k==VK_ESCOOTER; X.seat=k==VK_VESPA?.80f:k==VK_MOTORBIKE?.84f:.94f; float zo=k==VK_VESPA?.12f:k==VK_MOTORBIKE?.16f:0; if(zo>0){X.pedal=false;X.hdy=.13f;X.hdz=k==VK_VESPA?.18f:.22f;X.tilt=k==VK_VESPA?.06f:.16f;} bool ped=k<=VK_CARGO; X.axle=k==VK_CARGO?.475f:.125f; pyHY=clampf(S.hy*.45f+vehLookAhead(gPl.veh)*1.25f,-1.f,1.f); pyHP=S.hp*.5f; pyPose(J,2,ped?vehCrank(gPl.veh):0,ped?std::min(3.f,fabsf(gPl.speed)):0,X); pyDrawMe(vehTrickM(gPl.veh)*trs(p,gPl.yaw,S.pitch,vehCamRoll(gPl.veh)/.32f,{1,1,1})*translate({0,0,zo}),J); return; }
  if(len(p+v3{0,1.4f,0}-gCam.eye)<.5f)return;
  if(gPl.mode==MD_FOOT){ bool air=!S.gnd&&S.airT>.08f; if(!air&&gPl.speed<2.5f&&std::max(S.land,S.crouch)>.3f){X.crouch=std::max(S.land,S.crouch);pyPose(J,4,0,0,X);} else pyPose(J,air?5:gPl.speed>.12f?0:3,gPl.speed>.12f?S.phase:0,gPl.speed,X); pyDrawMe(trs(p,gPl.yaw,0,0,{1,1,1}),J);
    m4 B=J.m[PP_TORSO]*translate({0,.20f,gLook.v[LS_BAG]==BAG_BACKPACK?.315f:.185f})*rotZ(.5f)*rotX(PI/2)*translate({0,-.05f,0}); rdDrawAt(pyMe.board,trs(p,gPl.yaw,0,0,{1,1,1})*B*bs); return; }
  if(S.bail>0){ float t=1-S.bail,fall=smoothstep(0,.3f,t)*(1-smoothstep(.72f,1,t)),tum=smoothstep(0,.55f,t); X.crouch=.4f+.5f*sinf(PI*t); X.air=1; X.wob=1.6f*fall; pyPose(J,1,0,0,X); float roll=gPl.speed>1.5f||t<.6f?tum*2*PI:2*PI; 
    m4 R=translate(p+v3{0,.28f*fall,0})*rotY(gPl.yaw)*translate({0,.45f,0})*rotX(-S.bailDir*tum*2*PI)*rotZ(fall*.9f)*translate({0,-.45f-.10f*(1-fall),0}); pyDrawMe(R,J); rdDrawAt(pyMe.board,trs(S.board,S.boardYaw,0,PI*smoothstep(.1f,.4f,t)*(1-smoothstep(.8f,1,t)),{1,1,1})*translate({0,0,0})*bs); return; }
  bool air=!S.gnd&&!S.grind; float at=air?saturate(S.airT/.12f):0; float t=S.trick?S.tT:0,fl=smoothstep(0,1,t),h=S.trick&&S.trick!=4?sinf(PI*t):0;
  if(gPl.mode==MD_SKATE){pyHY=clampf(S.hy,-.35f,.35f);} X.wave=S.man; X.crouch=saturate(S.sq+S.man*.18f+S.crouch*.95f+(air?(S.popped?.42f:.25f)*at:0)+S.land*.20f+(S.grind?.38f:0)+.07f+saturate((gPl.speed-6)/8)*.25f+h*.25f+fabsf(S.pslide)*.45f); X.push=S.gnd?S.push:-1; X.air=at+(S.grind?.8f:0); X.tuck=h; X.grab=S.trick==4?sinf(PI*t):0; X.lean=S.lean; X.wob=S.wob*.35f;
  float pop=air&&S.popped?.50f*sinf(PI*saturate(S.popT/.30f)):0; pyPose(J,1,0,gPl.speed,X); v3 q=p; if(S.grind)q.y-=S.slide?.075f:.035f;
  pop+=(S.gnd?S.crouch*.09f:0)+S.man*(.27f+.03f*sinf(gTime*5)); q.y+=S.man*.055f; m4 R=trs(q,gPl.yaw+S.gYaw,S.pitch+pop*.45f,S.roll,{1,1,1}); pyDrawMe(R*rotZ(S.lean),J);
  m4 B=trs(q,gPl.yaw+S.gYaw,S.pitch+pop,S.roll+S.lean*.45f,{1,1,1})*translate({0,.075f-h*.10f,0}); if(S.trick==1)B=B*rotZ(-2*PI*fl); else if(S.trick==2)B=B*rotZ(2*PI*fl); else if(S.trick==3)B=B*rotY(2*PI*fl); else if(S.trick==4)B=B*rotZ(.25f*X.grab); rdDrawAt(pyMe.board,B*translate({0,-.075f,0})*bs); }
