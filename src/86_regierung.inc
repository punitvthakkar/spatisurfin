struct TgeSite {
  v2 pos, front;
  float ownX, ownZ;
  bool walkIn;
  void (*build)(LmF&);
};

struct TgeVisitor {
  float x, z, yaw;
  int pose, look;
};

struct TgeState {
  std::vector<uint8_t> owned;
  std::vector<int> stelae, tents, fronts;
  int adlon = -1, philharmonie = -1, kammermusik = -1, kollhoff = -1, piano = -1, bahntower = -1;
};
static TgeState tge;
static v2 tgeO{0, 0};   // coordinates below are local to MAP_TIERGARTEN; tgeO moves them to the loaded map
static bool tgeHere() { return gMapId == MAP_TIERGARTEN || gMapId == MAP_MITTE; }

static const uint32_t tgeSand = rgb(206, 192, 172), tgeStone = rgb(198, 204, 214), tgeWhite = rgb(244, 244, 240);
static const uint32_t tgePatina = rgb(132, 190, 168), tgeBronze = rgb(92, 96, 78), tgeGold = rgb(236, 190, 88);
static const uint32_t tgeStele = rgb(150, 152, 156), tgeGranite = rgb(214, 210, 202), tgeOlive = rgb(84, 94, 66);

static void tgeFaceQuad(const LmF& F, float x0, float x1, float y0, float y1, float z, uint8_t mat, uint32_t c) {
  F.m->quad(F.at(x1, y0, z), F.at(x0, y0, z), F.at(x0, y1, z), F.at(x1, y1, z), mat, c, {0, 0}, {x1 - x0, y1 - y0});
}

static const v3 tgeCarved{.985f, .885f, .715f};   // relief has no stone texture of its own: this brings it to the tone of the textured blocks
static uint32_t tgeTone(uint32_t c) { return rgb((int)((c & 255) * tgeCarved.x), (int)((c >> 8 & 255) * tgeCarved.y), (int)((c >> 16 & 255) * tgeCarved.z)); }

static void tgeRelief(const LmF& G, float x0, float x1, float y0, float y1, float z, int cell, uint32_t c, bool mirror = false, uint8_t ao = 255) {
  v2 a, b;
  reliefUV(cell, a, b);
  if (mirror) std::swap(a.x, b.x);
  G.m->quad(G.at(x1, y0, z), G.at(x0, y0, z), G.at(x0, y1, z), G.at(x1, y1, z), M_RELIEF, tgeTone(c), a, b, ao);
}

static void tgeReliefRow(const LmF& G, float x0, float x1, float y0, float y1, float z, int cell, uint32_t c, int n = 0) {
  if (!n) n = std::max(1, (int)lrintf((x1 - x0) / (y1 - y0)));
  reliefRow(*G.m, G.at(x1, y0, z), G.at(x0, y0, z), G.at(x0, y1, z), G.at(x1, y1, z), cell, tgeTone(c), n);
}

// sweeps a moulding profile (overhang, height) round a rectangle with mitred corners
static void tgeMoulding(const LmF& F, float x, float z, float hx, float hz, const v2* p, int n, uint8_t mat, uint32_t c, int sides = 15) {
  const float sx[4] = {1, -1, -1, 1}, sz[4] = {1, 1, -1, -1};
  float run = 0;
  for (int k = 0; k + 1 < n; k++) {
    const bool soffit = p[k + 1].x > p[k].x + .02f && p[k + 1].y - p[k].y < (p[k + 1].x - p[k].x) * .6f;
    const float step = len(p[k + 1] - p[k]);
    for (int i = 0; i < 4; i++) {
      if (!(sides >> i & 1)) continue;
      const int j = (i + 1) & 3;
      auto at = [&](int q, const v2& o) { return F.at(x + sx[q] * (hx + o.x), o.y, z + sz[q] * (hz + o.x)); };
      F.m->quad(at(i, p[k]), at(j, p[k]), at(j, p[k + 1]), at(i, p[k + 1]), mat, c, {0, run}, {2 * (i & 1 ? hz : hx), run + step}, soffit ? 110 : 255);
    }
    run += step;
  }
}

static void tgeDoric(const LmF& F, float x, float z, float y, float r, float h, uint32_t c, bool grand) {
  Mesh& m = *F.m;
  const v3 foot = F.at(x, y, z);
  if (F.lod) {
    const v2 p[6] = {{r * 1.32f, 0}, {r * 1.25f, r * .45f}, {r, r * .6f}, {r * .84f, h - r * .95f}, {r * 1.2f, h - r * .45f}, {r * 1.2f, h}};
    m.lathe(foot, p, grand ? 6 : 5, grand ? 12 : 7, M_STONE, c);
    return;
  }
  lmBox(F, x, y, z, r * 1.38f, r * .20f, r * 1.38f, M_STONE, shade(c, .96f));
  const v2 base[9] = {{r * 1.34f, r * .20f}, {r * 1.38f, r * .29f}, {r * 1.32f, r * .39f}, {r * 1.20f, r * .43f}, {r * 1.14f, r * .49f}, {r * 1.20f, r * .55f}, {r * 1.22f, r * .61f}, {r * 1.14f, r * .67f}, {r * 1.02f, r * .69f}};
  m.lathe(foot, base, 9, grand ? 28 : 16, M_STONE, c);
  const int flutes = grand ? 20 : 16, cuts = grand ? 6 : 4, edges = flutes * cuts;
  const float y0 = r * .69f, y1 = h - r * 1.05f;
  const float level[5] = {0, .30f, .60f, .85f, 1.f}, girth[5] = {1, .985f, .94f, .885f, .85f};
  const int rings = grand ? 5 : 3;
  const uint32_t first = (uint32_t)m.v.size();
  for (int k = 0; k < rings; k++) {
    const int q = grand ? k : k * 2;
    for (int s = 0; s <= edges; s++) {
      const float t = (float)(s % cuts) / cuts, a = 2 * PI * (s / cuts + t) / flutes;
      const float w = clampf((t - .5f) / .42f, -1, 1), dig = sqrtf(std::max(0.f, 1 - w * w));
      const float radius = r * girth[q] * (1 - .085f * dig);
      const v3 out = F.r * cosf(a) + F.f * sinf(a), along = F.f * cosf(a) - F.r * sinf(a);
      const v3 n = norm(out - along * (dig > 0 ? w * .85f : 0.f));
      m.vert(foot + out * radius + v3{0, y0 + (y1 - y0) * level[q], 0}, n, M_STONE, c, {a * r, y0 + (y1 - y0) * level[q]}, (uint8_t)(255 - 120 * dig));
    }
  }
  for (int k = 0; k + 1 < rings; k++)
    for (int s = 0; s < edges; s++) {
      const uint32_t a = first + k * (edges + 1) + s, b = a + edges + 1;
      m.tri(a, a + 1, b + 1);
      m.tri(a, b + 1, b);
    }
  const v2 head[10] = {{r * .87f, y1}, {r * .92f, y1 + r * .04f}, {r * .86f, y1 + r * .08f}, {r * .86f, h - r * .72f}, {r * .94f, h - r * .69f}, {r * .94f, h - r * .64f}, {r * 1.0f, h - r * .62f}, {r * 1.14f, h - r * .50f}, {r * 1.22f, h - r * .36f}, {r * 1.20f, h - r * .30f}};
  m.lathe(foot, head, 10, grand ? 28 : 14, M_STONE, c);
  if (grand)
    for (int i = 0; i < 20; i++) {
      const float a = 2 * PI * i / 20, b = 2 * PI * (i + 1) / 20;
      auto rim = [&](float t, float rr, float hh) { return foot + F.r * (cosf(t) * rr) + F.f * (sinf(t) * rr) + v3{0, hh, 0}; };
      relief(m, rim(a, r * 1.03f, h - r * .62f), rim(b, r * 1.03f, h - r * .62f), rim(b, r * 1.27f, h - r * .32f), rim(a, r * 1.27f, h - r * .32f), RL_EGG_DART, tgeTone(c));
    }
  lmBox(F, x, y + h - r * .30f, z, r * 1.30f, r * .22f, r * 1.30f, M_STONE, c);
  lmBox(F, x, y + h - r * .08f, z, r * 1.36f, r * .08f, r * 1.36f, M_STONE, shade(c, 1.04f));
}

// one side of a Doric frieze: triglyph blocks, carved metopes, regulae with guttae below and mutules above
static void tgeFrieze(const LmF& G, float half, float z, float y, float h, int fields, uint32_t c, bool drops) {
  Mesh& m = *G.m;
  const float pitch = 2 * half / (fields + .40f), tw = pitch * .20f, out = .10f;
  static const int story[8] = {RL_METOPE, 48, 49, RL_METOPE, 49, 48, RL_METOPE, 49};
  for (int i = 0; i <= fields; i++) {
    const float x = -half + tw + i * pitch;
    tgeRelief(G, x - tw, x + tw, y, y + h, z + out, RL_TRIGLYPH, c);
    if (i < fields) tgeRelief(G, x + tw, x + pitch - tw, y, y + h, z, story[(i * 5 + 1) & 7], shade(c, .97f), (i * 7 & 4) != 0, 235);
    if (G.lod) continue;
    for (int e = -1; e <= 1; e += 2) {
      v3 a = G.at(x + e * tw, y, z), b = G.at(x + e * tw, y, z + out), u{0, h, 0};
      if (e > 0) m.quad(a, b, b + u, a + u, M_STONE, c, {0, 0}, {out, h}, 170);
      else m.quad(b, a, a + u, b + u, M_STONE, c, {0, 0}, {out, h}, 170);
    }
    if (!drops) continue;
    lmBox(G, x, y - .22f, z + .09f, tw, .09f, .09f, M_STONE, c);
    for (int k = 0; k < 6; k++) m.cyl(G.at(x + tw * (k - 2.5f) * .34f, y - .33f, z + .10f), .062f, .042f, .11f, 5, M_STONE, c, false);
  }
  if (!G.lod && drops)
    for (int i = 0; i <= fields * 2; i++) {
      const float x = -half + tw + i * pitch * .5f;
      m.quad(G.at(x - tw, y + h + .20f, z + .16f), G.at(x - tw, y + h + .20f, z + .62f), G.at(x + tw, y + h + .20f, z + .62f), G.at(x + tw, y + h + .20f, z + .16f), M_STONE, shade(c, .9f), {0, 0}, {.5f, .8f}, 130);
      m.quad(G.at(x + tw, y + h + .20f, z + .62f), G.at(x - tw, y + h + .20f, z + .62f), G.at(x - tw, y + h + .30f, z + .62f), G.at(x + tw, y + h + .30f, z + .62f), M_STONE, c, {0, 0}, {.8f, .1f}, 200);
    }
}

static void tgeEntablature(const LmF& F, float x, float z, float hx, float hz, float y, float archi, float frieze, float reach, int nx, int nz, uint32_t c, bool drops) {
  const v2 beam[6] = {{0, y}, {0, y + archi * .46f}, {.05f, y + archi * .48f}, {.05f, y + archi - .14f}, {.17f, y + archi - .12f}, {.17f, y + archi}};
  tgeMoulding(F, x, z, hx, hz, F.lod ? beam + 3 : beam, F.lod ? 3 : 6, M_STONE, c);
  if (F.lod) tgeMoulding(F, x, z, hx, hz, beam, 2, M_STONE, c);
  const float fy = y + archi, cy = fy + frieze;
  for (int side = 0; side < 4; side++) {
    LmF G = lmSub(F, x, 0, z, side * PI * .5f);
    tgeFrieze(G, side & 1 ? hz : hx, side & 1 ? hx : hz, fy, frieze, side & 1 ? nz : nx, c, drops);
  }
  const v2 crown[10] = {{0, cy}, {.14f, cy}, {.14f, cy + .12f}, {.20f, cy + .28f}, {reach, cy + .24f}, {reach, cy + .56f}, {reach + .06f, cy + .58f}, {reach + .10f, cy + .66f}, {reach + .22f, cy + .80f}, {reach + .22f, cy + .88f}};
  const v2 crownFar[5] = {{0, cy}, {.14f, cy + .2f}, {reach, cy + .24f}, {reach, cy + .6f}, {reach + .22f, cy + .88f}};
  tgeMoulding(F, x, z, hx, hz, F.lod ? crownFar : crown, F.lod ? 5 : 10, M_STONE, c);
  const float X = hx + reach + .22f, Z = hz + reach + .22f;
  F.m->quad(F.at(x + X, cy + .88f, z + Z), F.at(x - X, cy + .88f, z + Z), F.at(x - X, cy + .88f, z - Z), F.at(x + X, cy + .88f, z - Z), M_STONE, shade(c, .9f), {0, 0}, {2 * X, 2 * Z});
}

static void tgeGatehouse(const LmF& F, float side) {
  Mesh& m = *F.m;
  const float x = side * 25.4f, zc = 8.7f, hx = 5.9f, hz = 14.f, h = 8.f;
  const uint32_t c = tgeSand;
  for (int k = 0; k < (F.lod ? 1 : 3); k++) lmBox(F, x, 0, zc, hx + .75f - k * .28f, .17f * (k + 1) + (F.lod ? .34f : 0), hz + .75f - k * .28f, M_STONE, shade(c, .88f + .04f * k));
  lmBox(F, x, .5f, zc, hx - 1.75f, h, hz - 1.9f, M_STONE, shade(c, .97f));
  for (int i = 0; i < 9; i++)
    for (int e = -1; e <= 1; e += 2) tgeDoric(F, x + e * (hx - .58f), zc - hz + .6f + i * (2 * hz - 1.2f) / 8, .5f, .48f, h, c, false);
  for (int i = 1; i < 4; i++)
    for (int e = -1; e <= 1; e += 2) tgeDoric(F, x - hx + .58f + i * (2 * hx - 1.16f) / 4, zc + e * (hz - .6f), .5f, .48f, h, c, false);
  m.quad(F.at(x - hx, 8.52f, zc + hz), F.at(x + hx, 8.52f, zc + hz), F.at(x + hx, 8.52f, zc - hz), F.at(x - hx, 8.52f, zc - hz), M_STONE, c, {0, 0}, {2 * hx, 2 * hz}, 150);
  tgeEntablature(F, x, zc, hx, hz, 8.5f, .75f, .85f, .55f, 8, 20, c, false);
  const float top = 8.5f + .75f + .85f + .88f, X = hx + .77f, Z = hz + .77f, rise = 2.35f;
  for (int e = -1; e <= 1; e += 2) {
    LmF G = lmSub(F, x, 0, zc, e > 0 ? 0 : PI);
    m.quad(G.at(X, top - .02f, Z - .42f), G.at(-X, top - .02f, Z - .42f), G.at(0, top + rise + .1f, Z - .42f), G.at(0, top + rise + .1f, Z - .42f), M_STONE, shade(c, .95f), {0, 0}, {2 * X, rise}, 215);
    if (!F.lod) tgeRelief(G, -.95f, .95f, top + .10f, top + 1.7f, Z - .37f, RL_TROPHY, c);
    for (int s = -1; s <= 1; s += 2) {
      const v2 rake[4] = {{-.42f, -.02f}, {-.10f, .02f}, {-.10f, .24f}, {.05f, .42f}};
      for (int k = 0; k < 3; k++) {
        v3 a = G.at(s * X, top + rake[k].y, Z + rake[k].x), b = G.at(0, top + rise + rake[k].y, Z + rake[k].x), d = G.at(s * X, top + rake[k + 1].y, Z + rake[k + 1].x), q = G.at(0, top + rise + rake[k + 1].y, Z + rake[k + 1].x);
        if (s > 0) m.quad(a, b, q, d, M_STONE, c, {0, 0}, {X, .3f}, k ? 255 : 120);
        else m.quad(b, a, d, q, M_STONE, c, {0, 0}, {X, .3f}, k ? 255 : 120);
      }
    }
    if (!F.lod) {
      LmF D = lmSub(F, x, .5f, zc, e > 0 ? 0 : PI);
      const float w = hz - 1.9f;
      lmBox(D, 0, 0, w, 1.35f, 4.5f, .16f, M_STONE, c);
      lmBox(D, 0, 4.5f, w + .1f, 1.75f, .30f, .32f, M_STONE, shade(c, 1.04f));
      tgeRelief(D, -1.05f, 1.05f, .05f, 4.1f, w + .21f, RL_DOOR, rgb(112, 84, 56));
      tgeReliefRow(D, -1.3f, 1.3f, 4.16f, 4.46f, w + .21f, RL_EGG_DART, c);
      for (int s = -1; s <= 1; s += 2) tgeRelief(D, s * 2.7f - .75f, s * 2.7f + .75f, 4.9f, 6.4f, w + .05f, RL_ROUNDEL, c);
    }
  }
  for (int s = -1; s <= 1; s += 2) {
    LmF G = lmSub(F, x, 0, zc, s * PI * .5f);
    const float slope = hypotf(X + .05f, rise);
    m.quad(G.at(Z, top + .42f, X + .05f), G.at(-Z, top + .42f, X + .05f), G.at(-Z, top + rise + .42f, 0), G.at(Z, top + rise + .42f, 0), M_COPPER, lmGreen, {0, 0}, {2 * Z, slope});
    m.quad(G.at(Z, top, X), G.at(-Z, top, X), G.at(-Z, top + .42f, X + .05f), G.at(Z, top + .42f, X + .05f), M_STONE, c, {0, 0}, {2 * Z, .4f});
    if (F.lod) continue;
    for (int i = 0; i <= 18; i++) {
      const float q = -Z + .3f + i * (2 * Z - .6f) / 18;
      m.tube(G.at(q, top + .44f, X + .02f), G.at(q, top + rise + .44f, 0), .045f, 3, M_COPPER, shade(lmGreen, .86f));
    }
    for (int i = 0; i < 8; i++) {
      const float q = zc * 0 - hz + 2.35f + (i + .5f) * (2 * hz - 4.7f) / 8, w = hx - 1.75f;
      lmBox(G, q, 1.6f, w, .82f, .16f, .18f, M_STONE, c);
      lmBox(G, q, 4.75f, w, .86f, .20f, .22f, M_STONE, shade(c, 1.03f));
      tgeRelief(G, q - .62f, q + .62f, 1.76f, 4.75f, w + .05f, RL_SASH, rgb(206, 214, 220));
    }
  }
  lmSolid(F, x, zc, hx - .3f, hz - .3f, 0, 13);
}

// a raised stone frame round a sunk panel
static void tgeFramed(const LmF& G, float x, float y, float hw, float hh, float z, uint32_t c) {
  for (int e = -1; e <= 1; e += 2) {
    lmBox(G, x, y + e * (hh + .07f) - .09f, z, hw + .18f, .18f, .13f, M_STONE, shade(c, 1.04f));
    lmBox(G, x + e * (hw + .07f), y - hh, z, .09f, 2 * hh, .10f, M_STONE, c);
  }
}

static void tgeGate(LmF& F) {
  Mesh& m = *F.m;
  const uint32_t c = tgeSand;
  const float columnX[6] = {-14.8f, -9.25f, -3.7f, 3.7f, 9.25f, 14.8f};
  const float shaft = 13.5f;
  for (int n = 0; n < 6; n++) {
    const float x = columnX[n];
    for (int e = -1; e <= 1; e += 2) tgeDoric(F, x, e * 4.62f, .06f, .87f, shaft - .06f, c, true);
    lmBox(F, x, 0, 0, .70f, shaft, 3.45f, M_STONE, c);
    if (!F.lod) {
      lmBox(F, x, 0, 0, .80f, .62f, 3.55f, M_STONE, shade(c, .92f));
      lmBox(F, x, .62f, 0, .75f, .10f, 3.50f, M_STONE, c);
      lmBox(F, x, 12.55f, 0, .78f, .22f, 3.53f, M_STONE, c);
      lmBox(F, x, 13.1f, 0, .84f, .40f, 3.60f, M_STONE, c);
      for (int e = -1; e <= 1; e += 2) {
        LmF G = lmSub(F, x, 0, 0, e * PI * .5f);
        if (G.f.x * F.r.x + G.f.z * F.r.z > 0 ? n == 5 : n == 0) {   // the outer walls hold Mars and Minerva
          lmBox(G, 0, 3.0f, .70f, 1.75f, .34f, .75f, M_STONE, shade(c, 1.03f));
          lmBox(G, 0, 2.55f, .70f, 1.35f, .45f, .45f, M_STONE, c);
          lmArch(G, 0, 3.34f, .80f, 1.35f, 4.6f, M_PLASTER, shade(c, .52f), M_STONE, shade(c, 1.04f));
          lmStatue(G, 0, 3.36f, 1.05f, 3.3f, tgeTone(shade(c, 1.1f)), n ? ST_ATHENA : ST_WARRIOR);
          continue;
        }
        tgeReliefRow(G, -3.4f, 3.4f, 12.78f, 13.08f, .75f, RL_MEANDER, c);
        tgeFramed(G, 0, 6.55f, 2.35f, .78f, .72f, c);
        for (int k = -1; k <= 1; k++) tgeRelief(G, k * 1.5f - .75f, k * 1.5f + .75f, 5.82f, 7.28f, .76f, 48 + ((n * 2 + k + 1 + (e > 0)) & 3), shade(c, .97f), (n + k) & 1);
        tgeRelief(G, -1.45f, 1.45f, 8.5f, 10.5f, .76f, RL_ROUNDEL, c, n & 1);
      }
    }
    lmSolid(F, x, 0, 1.0f, 5.5f, 0, shaft);
  }
  // ceilings: cross beams on the columns and three lanes of deep coffers between them
  for (int n = 0; n < 5; n++) {
    const float x0 = columnX[n] + .70f, x1 = columnX[n + 1] - .70f;
    const int across = n == 2 ? 5 : 3, deep = 7;
    if (F.lod) {
      m.quad(F.at(x0, shaft, 5.4f), F.at(x1, shaft, 5.4f), F.at(x1, shaft, -5.4f), F.at(x0, shaft, -5.4f), M_STONE, shade(c, .8f), {0, 0}, {x1 - x0, 11});
      continue;
    }
    for (int i = 0; i < across; i++)
      for (int k = 0; k < deep; k++) {
        const float a = lerp(x0, x1, (float)i / across), b = lerp(x0, x1, (i + 1.f) / across), p = lerp(-3.75f, 3.75f, (float)k / deep), q = lerp(-3.75f, 3.75f, (k + 1.f) / deep);
        relief(m, F.at(b, shaft + .12f, p), F.at(a, shaft + .12f, p), F.at(a, shaft + .12f, q), F.at(b, shaft + .12f, q), RL_COFFER, tgeTone(c), 215);
      }
    for (int e = -1; e <= 1; e += 2) {
      lmBox(F, (x0 + x1) * .5f, shaft, e * 4.62f, (x1 - x0) * .5f, .20f, .86f, M_STONE, c);
      LmF G = lmSub(F, (x0 + x1) * .5f, 0, 0, 0);
      const float w = (x1 - x0) * .5f, z = e * 3.72f;
      if (e < 0) tgeReliefRow(G, -w, w, shaft - .02f, shaft + .14f, z, RL_EGG_DART, c);
      else tgeReliefRow(lmSub(G, 0, 0, 0, PI), -w, w, shaft - .02f, shaft + .14f, -z, RL_EGG_DART, c);
    }
  }
  tgeEntablature(F, 0, 0, 16.0f, 5.55f, shaft, 1.42f, 1.42f, .82f, 16, 5, c, true);
  const float roof = shaft + 1.42f + 1.42f + .88f;
  // the stepped attic climbs towards the relief block that carries the Quadriga
  const float stepX[4] = {15.4f, 13.3f, 11.2f, 9.2f}, stepH = .66f;
  for (int k = 0; k < 4; k++) {
    lmBox(F, 0, roof + k * stepH, 0, stepX[k], stepH, 5.0f - .12f * k, M_STONE, shade(c, 1 - .015f * k));
    if (!F.lod) {
      const v2 lip[4] = {{0, roof + (k + 1) * stepH - .16f}, {.10f, roof + (k + 1) * stepH - .13f}, {.10f, roof + (k + 1) * stepH - .03f}, {0, roof + (k + 1) * stepH + .01f}};
      tgeMoulding(F, 0, 0, stepX[k], 5.0f - .12f * k, lip, 4, M_STONE, shade(c, 1.03f));
    }
  }
  const float ax = 7.6f, az = 5.15f, ab = roof, at = 20.0f;
  lmBox(F, 0, ab, 0, ax, at - ab, az, M_STONE, c);
  const v2 plinth[5] = {{.16f, ab}, {.16f, ab + .42f}, {.10f, ab + .52f}, {.05f, ab + .56f}, {0, ab + .60f}};
  tgeMoulding(F, 0, 0, ax, az, plinth, 5, M_STONE, c);
  const v2 cap[9] = {{0, at - .34f}, {.10f, at - .30f}, {.12f, at - .20f}, {.34f, at - .16f}, {.34f, at + .06f}, {.40f, at + .10f}, {.50f, at + .22f}, {.50f, at + .30f}, {0, at + .34f}};
  tgeMoulding(F, 0, 0, ax, az, cap, 9, M_STONE, shade(c, 1.03f));
  m.quad(F.at(ax, at + .34f, az), F.at(-ax, at + .34f, az), F.at(-ax, at + .34f, -az), F.at(ax, at + .34f, -az), M_STONE, shade(c, .92f), {0, 0}, {2 * ax, 2 * az});
  static const int pageant[10] = {RL_FIGURES, RL_HORSES, 52, RL_FIGURES2, RL_FIGURES, 52, RL_HORSES, RL_FIGURES2, RL_FIGURES, RL_FIGURES2};
  for (int e = 0; e < 2; e++) {
    LmF G = lmSub(F, 0, 0, 0, e * PI);
    const float y0 = ab + .72f, y1 = at - .50f, w = 1.18f;
    tgeFramed(G, 0, (y0 + y1) * .5f, 5 * w, (y1 - y0) * .5f, az, c);
    for (int i = 0; i < 10; i++) tgeRelief(G, (i - 5) * w, (i - 4) * w, y0, y1, az + .06f, pageant[(i + e * 3) % 10], c);
  }
  lmBox(F, 0, 20.3f, 0, 5.2f, .42f, 4.6f, M_STONE, tgeSand);
  statuePut(ST_QUADRIGA, F.at(0, 20.7f, .4f), F.yaw, 1.75f, rgb(206, 240, 226));
  for (int side = -1; side <= 1; side += 2) tgeGatehouse(F, (float)side);
  for (int i = 0; i < 6; i++) {
    lmFlood(F, columnX[i], 1.0f, 8.6f, 9, 17);
    lmFlood(F, columnX[i], 1.0f, -8.6f, 9, 17);
  }
  for (int i = 0; i < 5; i++) lmFlood(F, (columnX[i] + columnX[i + 1]) * .5f, 5, 0, 5, 12);
  for (int i = -1; i <= 1; i++) lmFlood(F, i * 6.f, 16.8f, 8.4f, 6, 10);
  for (int e = -1; e <= 1; e += 2) lmFlood(F, e * 3.6f, 21.8f, 8.2f, 13, 13, LK_SHOP, {1, .88f, .70f});
  for (int side = -1; side <= 1; side += 2) lmFlood(F, side * 25.4f, 2.5f, 25.5f, 6, 14);
  if (!F.lod)
    for (int k = 0; k < 2; k++) {
      float z0 = k ? -5.5f : 5.5f, z1 = k ? -24.f : 100.f;
      v3 a = F.at(3.0f, .135f, z0), b = F.at(-3.0f, .135f, z0), d = F.at(-3.0f, .135f, z1), e = F.at(3.0f, .135f, z1);
      if (k) m.quad(b, a, e, d, M_GRANITE, tgeGranite, {0, 0}, {6, 18.5f});
      else m.quad(a, b, d, e, M_GRANITE, tgeGranite, {0, 0}, {6, 94.5f});
    }
}

// a Corinthian capital: carved faces around the bell of a plain shaft
static void tgeCapital(const LmF& F, float x, float y, float z, float hw, float h, uint32_t c, int sides) {
  for (int k = 0; k < sides; k++) tgeRelief(lmSub(F, x, 0, z, (k == 3 ? 2 : k == 2 ? -1 : k) * PI * .5f), -hw, hw, y, y + h, hw * .79f, RL_COR_CAPITAL, c);
}

static void tgeReichstagBays(const LmF& G, float x0, float x1, float z, int bays) {
  const uint32_t c = tgeStone;
  const float w = (x1 - x0) / bays;
  for (int i = 0; i < bays; i++) {
    float x = x0 + w * (i + .5f);
    if (G.lod) {
      tgeFaceQuad(G, x - w * .32f, x + w * .32f, 7.6f, 16.6f, z + .06f, M_STONE, shade(c, 1.06f));
      lmArch(G, x, 8.2f, z + .14f, w * .25f, 7.6f, M_WINDOW, 0xffffffff, M_STONE, c);
      tgeFaceQuad(G, x - w * .19f, x + w * .19f, 17.6f, 20.4f, z + .1f, M_WINDOW, 0xffffffff);
      tgeFaceQuad(G, x - w * .2f, x + w * .2f, 1.8f, 4.6f, z + .6f, M_WINDOW, 0xffffffff);
      lmBox(G, x0 + w * i, 6.6f, z + .4f, .5f, 14.6f, .5f, M_STONE, shade(c, 1.04f));
      continue;
    }
    tgeFaceQuad(G, x - w * .2f, x + w * .2f, 1.8f, 4.6f, z + .42f, M_WINDOW, 0xffffffff);
    lmBox(G, x, 4.7f, z + .5f, w * .28f, .35f, .2f, M_STONE, shade(c, 1.05f));
    lmArch(G, x, 8.2f, z + .06f, w * .25f, 7.6f, M_WINDOW, 0xffffffff, M_STONE, shade(c, 1.04f));
    lmBox(G, x, 7.5f, z + .3f, w * .34f, .5f, .35f, M_STONE, shade(c, 1.05f));
    tgeFaceQuad(G, x - w * .19f, x + w * .19f, 17.6f, 20.4f, z + .08f, M_WINDOW, 0xffffffff);
    lmBox(G, x, 17.2f, z + .2f, w * .24f, .3f, .22f, M_STONE, c);
    lmColumn(G, x0 + w * i, 6.6f, z + .5f, .52f, 14.6f, M_STONE, shade(c, 1.03f), false);
    tgeCapital(G, x0 + w * i, 19.62f, z + .5f, .74f, 1.30f, c, 3);
    tgeRelief(G, x - .55f, x + .55f, 15.75f, 16.95f, z + .34f, RL_MASK, c);
    tgeReliefRow(G, x - w * .24f, x + w * .24f, 17.22f, 17.48f, z + .46f, RL_MEANDER, c);
  }
  if (!G.lod) lmColumn(G, x1, 6.6f, z + .5f, .52f, 14.6f, M_STONE, shade(c, 1.03f), false);
}

static void tgeFlagpole(const LmF& F, float x, float y, float z, float h, int pattern) {
  static const uint32_t stripes[3][3] = {{rgb(28, 28, 30), rgb(200, 30, 36), rgb(244, 196, 40)}, {rgb(0, 78, 150), rgb(0, 78, 150), rgb(0, 78, 150)}, {rgb(28, 28, 30), rgb(200, 30, 36), rgb(244, 196, 40)}};
  Mesh& m = *F.m;
  m.cyl(F.at(x, y, z), .11f, .05f, h, F.lod ? 4 : 8, M_FLAT, rgb(236, 236, 236), false);
  const float width = h * .42f, height = width * .6f;
  const int cols = F.lod ? 2 : 10;
  auto cloth = [&](float u, float v) {
    return F.at(x + .1f + u * width, y + h - .2f - v * height - u * u * .35f * height, z + sinf(u * 8.f + v) * .16f * u * width * .5f);
  };
  for (int s = 0; s < 3; s++)
    for (int i = 0; i < cols; i++) {
      float u0 = (float)i / cols, u1 = (float)(i + 1) / cols, v0 = s / 3.f, v1 = (s + 1) / 3.f;
      v3 a = cloth(u0, v1), b = cloth(u1, v1), c = cloth(u1, v0), d = cloth(u0, v0);
      m.quad(a, b, c, d, M_FABRIC, stripes[pattern][s], {0, 0}, {.4f, .4f});
      m.quad(b, a, d, c, M_FABRIC, stripes[pattern][s], {0, 0}, {.4f, .4f});
    }
  if (pattern == 1 && !F.lod)
    for (int i = 0; i < 12; i++) {   // the ring of stars
      const float t = 2 * PI * i / 12, r = height * .035f;
      const v3 p = cloth(.5f + cosf(t) * .2f, .5f + sinf(t) * .33f), x = F.r * r, y{0, r, 0}, z = F.f * .05f;
      m.quad(p - x - y + z, p + x - y + z, p + x + y + z, p - x + y + z, M_FABRIC, rgb(250, 208, 40), {0, 0}, {.1f, .1f});
      m.quad(p + x - y - z, p - x - y - z, p - x + y - z, p + x + y - z, M_FABRIC, rgb(250, 208, 40), {0, 0}, {.1f, .1f});
    }
}

static void tgeDomeOfGlass(const LmF& F, float y) {
  Mesh& m = *F.m;
  const float R = 20, H = 23.5f;
  const int rings = 17, ribs = 24;
  auto radius = [&](float t) { return R * sqrtf(std::max(0.f, 1 - powf(t, 2.15f) * .985f)); };
  const uint32_t steel = rgb(226, 230, 232), glass = rgb(196, 218, 226);
  const bool night = lmNightNow();
  if (F.lod) {
    for (int k = 0; k < 9; k++) {
      const float t0 = k / 9.f, t1 = (k + .74f) / 9.f;
      v2 band[2] = {{radius(t0), H * t0}, {radius(t1), H * t1}};
      m.lathe(F.at(0, y, 0), band, 2, 24, M_CARGLASS, glass);
    }
    for (int s = 0; s < 24; s++)
      for (int k = 0; k < 4; k++) {
        const float a = 2 * PI * s / 24, t0 = k * .25f, t1 = t0 + .25f;
        m.tube(F.at(cosf(a) * radius(t0), y + H * t0, sinf(a) * radius(t0)), F.at(cosf(a) * radius(t1), y + H * t1, sinf(a) * radius(t1)), .16f, 3, M_FLAT, steel);
      }
    m.cyl(F.at(0, y + 1, 0), 1.6f, 8.2f, 18, 14, night ? M_EMISSIVE : M_CHROME, night ? lmGlowHi : rgb(226, 232, 238), false);
    return;
  }
  for (int k = 0; k <= rings; k++) {
    float t = (float)k / rings, t1 = t + .62f / rings;
    for (int s = 0; s < ribs; s++) {
      float a = 2 * PI * s / ribs, b = 2 * PI * (s + 1) / ribs;
      auto P = [&](float ang, float u, float extra) { return F.at(cosf(ang) * (radius(u) + extra), y + H * u, sinf(ang) * (radius(u) + extra)); };
      m.tube(P(a, t, 0), P(b, t, 0), .09f, 4, M_FLAT, steel);
      if (k == rings) continue;
      m.tube(P(a, t, 0), P(a, (k + 1.f) / rings, 0), .13f, 4, M_FLAT, steel);
      m.quad(P(a, t, .14f), P(b, t, .14f), P(b, t1, -.05f), P(a, t1, -.05f), M_CARGLASS, glass, {0, 0}, {3, 1});
      m.quad(P(b, t, .12f), P(a, t, .12f), P(a, t1, -.07f), P(b, t1, -.07f), M_CARGLASS, shade(glass, .8f), {0, 0}, {3, 1});
    }
  }
  const int facets = 20;
  for (int k = 0; k < 9; k++)
    for (int s = 0; s < facets; s++) {
      auto C = [&](int ks, int ss) {
        float t = ks / 9.f, r = lerp(1.6f, 8.2f, powf(t, 1.7f)), a = 2 * PI * ss / facets;
        return F.at(cosf(a) * r, y + 1.f + t * 18.f, sinf(a) * r);
      };
      m.quad(C(k, s + 1), C(k, s), C(k + 1, s), C(k + 1, s + 1), night && (s + k) % 3 == 0 ? M_EMISSIVE : M_CHROME, night && (s + k) % 3 == 0 ? lmGlowHi : rgb(226, 232, 238), {0, 0}, {1, 1});
    }
  for (int helix = 0; helix < 2; helix++) {
    const int steps = 72;
    auto ramp = [&](int i, float inset, float lift) {
      float t = (float)i / steps, a = helix * PI + t * 2 * PI * 1.6f, u = t * 16.5f / H;
      return F.at(cosf(a) * (radius(u) - inset), y + .6f + t * 16.5f + lift, sinf(a) * (radius(u) - inset));
    };
    for (int i = 0; i < steps; i++) {
      m.quad(ramp(i, .8f, 0), ramp(i + 1, .8f, 0), ramp(i + 1, 2.9f, 0), ramp(i, 2.9f, 0), M_CONCRETE, tgeWhite, {0, 0}, {2, 2});
      m.quad(ramp(i + 1, .8f, -.25f), ramp(i, .8f, -.25f), ramp(i, 2.9f, -.25f), ramp(i + 1, 2.9f, -.25f), M_CONCRETE, tgeWhite, {0, 0}, {2, 2});
      m.quad(ramp(i, .8f, -.25f), ramp(i + 1, .8f, -.25f), ramp(i + 1, .8f, .9f), ramp(i, .8f, .9f), M_FLAT, steel, {0, 0}, {2, 1});
      m.quad(ramp(i + 1, 2.9f, -.25f), ramp(i, 2.9f, -.25f), ramp(i, 2.9f, .9f), ramp(i + 1, 2.9f, .9f), M_FLAT, steel, {0, 0}, {2, 1});
    }
  }
  lmFlood(F, 0, y + 6, 0, 16, 30, LK_LAMP, {1, .82f, .56f});
  lmFlood(F, 0, y + 16, 0, 12, 24, LK_LAMP, {1, .82f, .56f});
}

// the crowned turrets beside the portico
static void tgePinnacle(const LmF& F) {
  const uint32_t c = tgeStone;
  lmBox(F, 0, 0, 0, 2.5f, 3.9f, 2.5f, M_STONE, c);
  lmCornice(F, 0, 0, 2.5f, 2.5f, 3.6f, c, M_STONE);
  const v2 body[12] = {{1.9f, 4.7f}, {1.9f, 5.3f}, {1.5f, 5.6f}, {1.4f, 8.0f}, {1.75f, 8.3f}, {1.75f, 8.6f}, {1.1f, 8.9f}, {1.0f, 9.5f}, {1.35f, 9.9f}, {1.3f, 10.5f}, {.6f, 11.1f}, {0, 11.5f}};
  F.m->lathe(F.at(0, 0, 0), body, 12, F.lod ? 8 : 20, M_STONE, c);
  for (int k = 0; k < 4; k++) {
    LmF G = lmSub(F, 0, 0, 0, k * PI * .5f);
    lmStatue(G, 1.75f, 4.95f, 1.75f, 2.9f, tgeTone(c), k & 1 ? ST_WARRIOR : ST_GODDESS);
    if (F.lod) continue;
    tgeRelief(G, -1.6f, 1.6f, .3f, 3.4f, 2.55f, k & 1 ? RL_EAGLE : RL_TROPHY, c);
    tgeRelief(G, -.8f, .8f, 5.9f, 7.9f, 1.52f, RL_CARTOUCHE, c);
    tgeRelief(G, -.9f, .9f, 9.6f, 10.7f, 1.36f, RL_CROWN, c);
  }
}

static void tgeReichstag(LmF& F) {
  Mesh& m = *F.m;
  const uint32_t c = tgeStone;
  const float hx = 66, hz = 43, roof = 24;
  lmBox(F, 0, 0, 0, hx + .5f, 6.2f, hz + .5f, M_STONE, shade(c, .84f));
  lmBox(F, 0, 6.2f, 0, hx, roof - 6.2f, hz, M_STONE, c);
  lmCornice(F, 0, 0, hx, hz, 21.4f, c, M_STONE);
  lmBox(F, 0, roof - .4f, 0, hx - .6f, 1.8f, hz - .6f, M_STONE, shade(c, 1.02f));
  lmBox(F, 0, roof + 1.4f, 0, hx - 1.6f, .05f, hz - 1.6f, M_CONCRETE, rgb(236, 234, 228));
  for (int side = 0; side < 4; side++) {
    LmF G = lmSub(F, 0, 0, 0, side * PI * .5f);
    const float half = side & 1 ? hz : hx, z = side & 1 ? hx : hz;
    if (side == 0) {
      tgeReichstagBays(G, -50, -15.5f, z, 6);
      tgeReichstagBays(G, 15.5f, 50, z, 6);
    } else tgeReichstagBays(G, -half + 16, half - 16, z, side & 1 ? 9 : 17);
  }
  for (int i = 0; i < 4; i++) {
    const float sx = i & 1 ? 1.f : -1.f, sz = i & 2 ? 1.f : -1.f, x = sx * 59.5f, z = sz * 37.5f;
    lmBox(F, x, 0, z, 8.7f, 6.4f, 8.7f, M_STONE, shade(c, .84f));
    lmBox(F, x, 6.4f, z, 8.2f, 23.4f, 8.2f, M_STONE, c);
    lmCornice(F, x, z, 8.2f, 8.2f, 22.f, c, M_STONE);
    lmCornice(F, x, z, 8.2f, 8.2f, 29.f, c, M_STONE);
    lmBox(F, x, 30.2f, z, 7.4f, 7.2f, 7.4f, M_STONE, c);
    lmCornice(F, x, z, 7.4f, 7.4f, 36.6f, shade(c, 1.03f), M_STONE);
    lmBox(F, x, 37.9f, z, 6.6f, 1.2f, 6.6f, M_STONE, c);
    for (int side = 0; side < 4; side++) {
      LmF G = lmSub(F, x, 0, z, side * PI * .5f);
      tgeReichstagBays(G, -5.2f, 5.2f, 8.2f, 2);
      for (int k = -1; k <= 1; k++) {
        tgeFaceQuad(G, k * 4.2f - 1.0f, k * 4.2f + 1.0f, 31.6f, 35.2f, 7.5f, M_WINDOW, 0xffffffff);
        if (!F.lod) lmBox(G, k * 4.2f + 2.1f, 30.6f, 7.45f, .4f, 5.6f, .3f, M_STONE, shade(c, 1.04f));
      }
      lmBox(G, 6.1f, 39.1f, 6.1f, 1.f, .9f, 1.f, M_STONE, shade(c, 1.03f));
      lmStatue(G, 6.1f, 40.0f, 6.1f, 3.6f, tgeTone(c), side & 1 ? ST_GODDESS : ST_WARRIOR);
    }
    tgeFlagpole(F, x, 39.1f, z, 10, i == 2 ? 1 : 0);
  }
  const float portico = 51.5f;
  lmBox(F, 0, 0, 47.5f, 15, 4.5f, 5, M_STONE, shade(c, .86f));
  for (int i = 0; i < 6; i++) lmColumn(F, -12.25f + i * 4.9f, 4.5f, portico - .6f, .95f, 15, M_STONE, shade(c, 1.03f), false);
  if (!F.lod)
    for (int i = 0; i < 6; i++) tgeCapital(F, -12.25f + i * 4.9f, 16.68f, portico - .6f, 1.36f, 2.32f, c, 4);
  lmBox(F, 0, 19.5f, 47.8f, 14.4f, 1.0f, 4.7f, M_STONE, c);
  lmBox(F, 0, 20.5f, 47.8f, 14.2f, 1.9f, 4.5f, M_STONE, shade(c, 1.02f));
  lmCornice(F, 0, 47.8f, 14.2f, 4.5f, 22.1f, c, M_STONE);
  lmPediment(F, 0, 23.4f, 38, 52.5f, 15, 5.2f, M_COPPER, lmGreen, M_STONE, c);
  tgeFaceQuad(F, -14, 14, 4.5f, 19.5f, 43.06f, M_STONE, shade(c, .5f));
  textMesh(m, F.at(0, 21.45f, 52.36f), F.f, 1.25f, rgb(64, 54, 42), "DEM DEUTSCHEN VOLKE", M_FLAT, 25);
  if (!F.lod) {
    tgeRelief(F, -1.35f, 1.35f, 23.6f, 27.2f, 52.7f, RL_CARTOUCHE, c);
    for (int e = -1; e <= 1; e += 2)
      for (int i = 0; i < 4; i++) tgeRelief(F, e * (2.5f + i * 2.3f) - 1.15f, e * (2.5f + i * 2.3f) + 1.15f, 23.6f, 27.1f - i * .82f, 52.6f, i & 1 ? RL_FIGURES2 : RL_FIGURES, shade(c, .86f), e > 0);
    for (int k = -1; k <= 1; k++) lmArch(F, k * 4.9f, 4.5f, 43.4f, 1.5f, 9, M_WINDOW, 0xffffffff, M_STONE, c);
    tgeReliefRow(F, -14.2f, 14.2f, 20.0f, 20.44f, 52.56f, RL_EGG_DART, c);
    tgeReliefRow(F, -14, 14, 13.9f, 14.9f, 43.14f, RL_GARLAND, shade(c, .66f));
    for (int e = -1; e <= 1; e += 2) tgeRelief(F, e * 9.8f - 1.5f, e * 9.8f + 1.5f, 8, 11, 43.14f, RL_EAGLE, shade(c, .70f));
    for (int i = 0; i < 9; i++)
      for (int k = 0; k < 3; k++) {
        const float a = -14 + i * 28.f / 9, b = a + 28.f / 9, p = 43.3f + k * 2.9f, q = p + 2.9f;
        relief(m, F.at(b, 19.44f, p), F.at(a, 19.44f, p), F.at(a, 19.44f, q), F.at(b, 19.44f, q), RL_COFFER, tgeTone(c), 200);
      }
    for (int e = -1; e <= 1; e += 2) {
      tgeReliefRow(F, e > 0 ? 15 : -50.5f, e > 0 ? 50.5f : -15, 20.75f, 21.4f, 43.3f, RL_LEAF_BAND, c);
      for (int f = 0; f < 2; f++) tgeReliefRow(lmSub(F, 0, 0, 0, f ? PI : 0), f == (e > 0) ? -50.5f : 15, f == (e > 0) ? -15 : 50.5f, roof + 1.45f, roof + 2.75f, f ? -42.3f : 42.4f, RL_BALUSTER, c);
    }
  }
  ldGable(F, 0, 23.42f, 52.95f, 15, 5.2f, c);
  for (int e = -1; e <= 1; e += 2) tgePinnacle(lmSub(F, e * 17.9f, roof + 1.4f, 40.4f, 0));
  const int steps = F.lod ? 4 : 18;
  for (int i = 0; i < steps; i++) {
    float h = 4.5f * (steps - i) / (steps + 1), z = 52.5f + 11.f * i / steps, d = 11.f / steps;
    lmBox(F, 0, 0, z + d * .5f, 15.5f, h, d * .5f, M_STONE, rgb(214, 206, 192));
    lmSolid(F, 0, z + d * .5f, 15.5f, d * .5f, 0, h);
  }
  for (int e = -1; e <= 1; e += 2) {
    lmBox(F, e * 17.2f, 0, 55, 1.7f, 4.6f, 6, M_STONE, shade(c, .92f));
    lmSolid(F, e * 17.2f, 55, 1.7f, 6, 0, 4.6f);
    lmFlood(F, e * 30.f, 1.5f, 52, 8, 24);
    lmFlood(F, e * 55.f, 1.5f, 52, 8, 26);
    lmFlood(F, e * 8.f, 6, 55, 6, 18);
    lmFlood(F, e * 59.f, 32, 50, 5, 16);
  }
  lmSolid(F, 0, 0, hx, hz, 0, roof);
  lmSolid(F, 0, 47.5f, 15, 5, 0, 4.5f);
  for (int i = 0; i < 4; i++) lmSolid(F, i & 1 ? 59.5f : -59.5f, i & 2 ? 37.5f : -37.5f, 8.6f, 8.6f, 0, 38);
  m.cyl(F.at(0, roof + 1.4f, 0), 20.6f, 20.6f, .5f, F.lod ? 16 : 40, M_CONCRETE, tgeWhite);
  tgeDomeOfGlass(F, roof + 1.8f);
  tgeFlagpole(F, 34, 0, 62, 22, 0);
  tgeFlagpole(F, -34, 0, 62, 22, 1);
}

static void tgeFieldOfStelae(Mesh& m, v2 lo, v2 hi, int lod) {
  for (int id : tge.stelae) {
    const Bld& b = gMap.b[id];
    v2 c = (b.p[0] + b.p[1] + b.p[2] + b.p[3]) * .25f;
    if (c.x < lo.x || c.x >= hi.x || c.y < lo.y || c.y >= hi.y) continue;
    const v2 q = c - tgeO;
    const float inX = saturate(std::min(q.x - 1488, 1652 - q.x) / 62), inZ = saturate(std::min(q.y + 60, 92 - q.y) / 62);
    const float wave = .5f + .5f * sinf(q.x * .083f + 1.1f * sinf(q.y * .057f)) * cosf(q.y * .071f + .7f);
    const uint32_t seed = hash2((int)(q.x * 8), (int)(q.y * 8));
    const float jitter = (seed & 255) / 255.f;
    const float rise = powf(std::min(inX, inZ), .72f);
    const float h = clampf(.2f + rise * (2.3f + 1.75f * wave) + jitter * .5f * rise, .2f, 4.7f);
    v2 along = b.p[1] - b.p[0], across = b.p[2] - b.p[1];
    if (len(across) > len(along)) std::swap(along, across);
    along = norm(along);
    const float yaw = yawOf({-along.y, 0, along.x});
    const uint32_t tone = shade(tgeStele, .93f + .12f * jitter);
    if (lod) {
      m.box({c.x, h * .5f, c.y}, {1.19f, h * .5f, .475f}, yaw, M_CONCRETE, tone);
      continue;
    }
    const float tilt = ((seed >> 8 & 255) / 255.f - .5f) * .022f;
    v3 r = yawRight(yaw) * 1.19f, f = yawFwd(yaw) * .475f, base{c.x, 0, c.y}, top{c.x + tilt * h, h, c.y + tilt * h * .6f};
    v3 g[4] = {base + r + f, base - r + f, base - r - f, base + r - f}, t[4] = {top + r + f, top - r + f, top - r - f, top + r - f};
    for (int i = 0; i < 4; i++) {
      int j = (i + 1) & 3;
      float w = i & 1 ? .95f : 2.38f;
      m.quad(g[i], g[j], t[j], t[i], M_CONCRETE, tone, {jitter * 4, 0}, {jitter * 4 + w, h});
    }
    m.quad(t[0], t[1], t[2], t[3], M_CONCRETE, shade(tone, 1.06f), {0, 0}, {2.38f, .95f});
    mapSolid(c, {1.19f, .475f}, yaw, 0, h, M_CONCRETE);
  }
}

static void tgeDrum(Mesh& m, v3 a, v3 b, float r, int seg, uint8_t mat, uint32_t c) {
  m.tube(a, b, r, seg, mat, c);
  const v3 axis = norm(b - a), x = norm(cross(v3{0, 1, 0}, axis)), y = cross(axis, x);
  for (int end = 0; end < 2; end++) {
    const v3 o = end ? b : a, n = end ? axis : -axis;
    const uint32_t k = (uint32_t)m.v.size();
    m.vert(o, n, mat, c, {r, r});
    for (int i = 0; i <= seg; i++) {
      const float t = (end ? 1.f : -1.f) * 2 * PI * i / seg;
      m.vert(o + x * (cosf(t) * r) + y * (sinf(t) * r), n, mat, c, {r + cosf(t) * r, r + sinf(t) * r});
    }
    for (int i = 0; i < seg; i++) m.tri(k, k + i + 1, k + i + 2);
  }
}

static void tgeTank(const LmF& F, float x, float y, float z) {
  Mesh& m = *F.m;
  const uint32_t c = tgeOlive;
  lmBox(F, x, 0, z, 2.6f, y, 4.0f, M_GRANITE, tgeGranite);
  lmBox(F, x, y + .75f, z, 1.0f, .75f, 2.9f, M_METAL, c);
  m.quad(F.at(x + 1.45f, y + .95f, z + 3.0f), F.at(x - 1.45f, y + .95f, z + 3.0f), F.at(x - 1.35f, y + 1.62f, z + 1.7f), F.at(x + 1.35f, y + 1.62f, z + 1.7f), M_METAL, c, {0, 0}, {3, 1.5f});
  lmBox(F, x, y + 1.3f, z - .55f, 1.45f, .32f, 2.3f, M_METAL, c);
  for (int side = -1; side <= 1; side += 2) {
    const float tx = x + side * 1.28f;
    lmBox(F, tx, y + .98f, z, .25f, .1f, 2.7f, M_METAL, shade(c, .7f));
    lmBox(F, tx, y, z, .25f, .08f, 2.3f, M_METAL, shade(c, .6f));
    if (!F.lod)
      for (int i = 0; i < 5; i++) {
        v3 hub = F.at(tx, y + .5f, z - 1.95f + i * .95f);
        tgeDrum(m, hub - F.r * .24f, hub + F.r * .24f, .42f, 14, M_METAL, shade(c, .85f));
        tgeDrum(m, hub - F.r * .3f, hub + F.r * .3f, .2f, 10, M_METAL, shade(c, .7f));
      }
    lmBox(F, tx, y + .1f, z + 2.75f, .25f, .8f, .12f, M_METAL, shade(c, .65f));
    lmBox(F, tx, y + .1f, z - 2.75f, .25f, .8f, .12f, M_METAL, shade(c, .65f));
  }
  v2 turret[5] = {{1.12f, 0}, {1.18f, .25f}, {1.0f, .62f}, {.72f, .74f}, {0, .78f}};
  m.lathe(F.at(x, y + 1.62f, z + .55f), turret, 5, F.lod ? 8 : 18, M_METAL, c);
  m.tube(F.at(x, y + 1.98f, z + 1.4f), F.at(x, y + 2.12f, z + 4.9f), .085f, F.lod ? 4 : 10, M_METAL, c);
  lmSolid(F, x, z, 2.6f, 4, 0, y + 2.3f);
}

static void tgeHowitzer(const LmF& F, float x, float y, float z) {
  Mesh& m = *F.m;
  const uint32_t c = tgeOlive;
  lmBox(F, x, 0, z, 1.9f, y, 3.4f, M_GRANITE, tgeGranite);
  for (int side = -1; side <= 1; side += 2) {
    v3 hub = F.at(x + side * 1.0f, y + .62f, z);
    tgeDrum(m, hub - F.r * .16f, hub + F.r * .16f, .62f, F.lod ? 8 : 18, M_RUBBER, rgb(42, 42, 40));
    tgeDrum(m, hub - F.r * .19f, hub + F.r * .19f, .34f, F.lod ? 6 : 12, M_METAL, c);
    m.tube(F.at(x + side * .3f, y + .55f, z - .2f), F.at(x + side * .75f, y + .18f, z - 3.1f), .1f, 6, M_METAL, c);
  }
  m.tube(F.at(x, y + 1.05f, z - 1.0f), F.at(x, y + 1.95f, z + 3.6f), .12f, F.lod ? 5 : 10, M_METAL, c);
  m.tube(F.at(x, y + 1.95f, z + 3.6f), F.at(x, y + 2.02f, z + 3.95f), .18f, F.lod ? 5 : 10, M_METAL, c);
  lmBox(F, x, y + .7f, z + .35f, .95f, .95f, .05f, M_METAL, c);
  lmSolid(F, x, z, 1.9f, 3.4f, 0, y + 1.6f);
}

static void tgeEhrenmal(LmF& F) {
  Mesh& m = *F.m;
  const uint32_t c = rgb(214, 208, 198);
  for (int i = 0; i < 4; i++) {
    lmBox(F, 0, 0, 1.f, 27.f - i * 1.1f, .2f * (i + 1), 11.f - i * 1.1f, M_GRANITE, c);
    lmSolid(F, 0, 1.f, 27.f - i * 1.1f, 11.f - i * 1.1f, 0, .2f * (i + 1));
  }
  const float base = .8f;
  for (int side = -1; side <= 1; side += 2)
    for (int i = 0; i < 3; i++) {
      const float t = (i + .75f) / 3.f, x = side * (3.4f + t * 15.6f), z = -1.5f + t * t * 7.5f;
      LmF P = lmSub(F, x, base, z, -side * t * .72f);
      lmBox(P, 0, 0, 0, 1.15f, 6.6f, .85f, M_GRANITE, c);
      lmSolid(P, 0, 0, 1.15f, .85f, 0, 6.6f);
      if (!F.lod) {
        lmBox(P, 0, 1.6f, .9f, .75f, 3.2f, .06f, M_METAL, rgb(152, 122, 70));
        lmBox(P, 0, .1f, 0, 1.35f, .5f, 1.05f, M_GRANITE, shade(c, .9f));
      }
    }
  const int arc = F.lod ? 6 : 14;
  for (int side = -1; side <= 1; side += 2)
    for (int i = 0; i < arc; i++) {
      auto along = [&](int k) { float t = (float)k / arc; return v2{side * (1.5f + t * 19.8f), -1.6f + t * t * 9.0f}; };
      v2 a = along(i), b = along(i + 1), mid = (a + b) * .5f, d = b - a;
      LmF S = lmSub(F, mid.x, base + 6.6f, mid.y, atan2f(-d.y, d.x) * 1.f);
      const float half = len(d) * .5f + .12f;
      lmBox(S, 0, 0, 0, half, 1.0f, 1.15f, M_GRANITE, c);
      lmBox(S, 0, 1.0f, 0, half, .28f, 1.45f, M_GRANITE, shade(c, 1.05f));
    }
  lmBox(F, 0, base, -1.4f, 2.3f, 9.6f, 2.1f, M_GRANITE, c);
  lmBox(F, 0, base + 9.6f, -1.4f, 2.6f, .5f, 2.4f, M_GRANITE, shade(c, 1.05f));
  lmBox(F, 0, base + 10.1f, -1.4f, 1.5f, .9f, 1.5f, M_GRANITE, c);
  lmSolid(F, 0, -1.4f, 2.3f, 2.1f, 0, 11);
  lmStatue(F, 0, base + 11.f, -1.4f, 8, tgeBronze, ST_WARRIOR);
  if (!F.lod) {
    v2 wreath[5] = {{.95f, 0}, {1.02f, .1f}, {.95f, .2f}, {.7f, .24f}, {.65f, .1f}};
    m.lathe(F.at(0, base, 4.2f), wreath, 5, 20, M_CLOTH, rgb(60, 92, 48));
    m.box(F.at(0, base + 6.4f, .75f), {1.3f, .8f, .05f}, F.yaw, M_METAL, rgb(170, 136, 74));
  }
  auto place = [&](float wx, float wz) { v3 d = v3{wx, 0, wz} - F.o; return v2{dot(d, F.r), dot(d, F.f)}; };
  v2 west = place(1079, -236), east = place(1157, -244), gunWest = place(1095, -256), gunEast = place(1137, -262);
  tgeTank(F, west.x, 1.9f, west.y);
  tgeTank(F, east.x, 1.9f, east.y);
  tgeHowitzer(F, gunWest.x, 1.5f, gunWest.y);
  tgeHowitzer(F, gunEast.x, 1.5f, gunEast.y);
  for (int e = -1; e <= 1; e++) lmFlood(F, e * 13.f, 1.4f, 8, 5, 17);
}

static void tgeRoundOpening(const LmF& G, float x, float y, float z, float r, float from, float to, uint8_t mat, uint32_t c) {
  Mesh& m = *G.m;
  const int n = G.lod ? 14 : 36;
  uint32_t k = (uint32_t)m.v.size();
  m.vert(G.at(x, y, z), G.f, mat, c, {r, r});
  for (int i = 0; i <= n; i++) {
    float a = lerp(from, to, (float)i / n);
    m.vert(G.at(x + cosf(a) * r, y + sinf(a) * r, z), G.f, mat, c, {r + cosf(a) * r, r + sinf(a) * r});
  }
  for (int i = 0; i < n; i++) m.tri(k, k + i + 2, k + i + 1);
  for (int i = 0; i < n; i++) {
    float a = lerp(from, to, (float)i / n), b = lerp(from, to, (float)(i + 1) / n);
    m.tube(G.at(x + cosf(a) * r, y + sinf(a) * r, z), G.at(x + cosf(b) * r, y + sinf(b) * r, z), .42f, G.lod ? 3 : 6, M_PLASTER, rgb(255, 255, 255));
  }
}

static void tgeKanzlerCube(LmF& F) {
  Mesh& m = *F.m;
  const float half = 27, H = 36;
  lmBox(F, 0, 0, 0, half - 1.5f, H - 1, half - 1.5f, M_CONCRETE, tgeWhite);
  lmBox(F, 0, H - 1.2f, 0, half + 1.2f, 1.2f, half + 1.2f, M_CONCRETE, tgeWhite);
  for (int side = 0; side < 4; side++) {
    LmF G = lmSub(F, 0, 0, 0, side * PI * .5f);
    if (side & 1) {
      lmBox(G, 0, 0, half - .8f, half, H, .8f, M_CONCRETE, tgeWhite);
      tgeRoundOpening(G, 0, 21.5f, half + .06f, 9, 0, 2 * PI, M_WINDOW, 0xffffffff);
      tgeFaceQuad(G, -half + 3, half - 3, 1.2f, 7, half + .06f, M_WINDOW, 0xffffffff);
      continue;
    }
    lmWindowGrid(m, G.at(half - 2, 0, half - 1.4f), G.at(-half + 2, 0, half - 1.4f), 1, H - 2, 12, 8, .94f, .92f, F.lod);
    for (int e = -1; e <= 1; e += 2) {
      lmBox(G, e * (half - 1), 0, half - 1, 1, H, 1.4f, M_CONCRETE, tgeWhite);
      lmBox(G, e * 14.5f, 27, half - .6f, 12, H - 27, .5f, M_CONCRETE, tgeWhite);
      tgeRoundOpening(G, e * 14.5f, 27.5f, half - .04f, 8.4f, PI, 2 * PI, M_WINDOW, 0xffffffff);
    }
    if (!F.lod)
      for (int i = 0; i < 6; i++) {
        float x = -20.f + i * 8.f;
        v3 stem[5] = {G.at(x, 0, half + 1.5f), G.at(x + .5f, 6, half + 1.9f), G.at(x - .4f, 12, half + 1.4f), G.at(x + .5f, 19, half + 1.8f), G.at(x, 26, half + 1.5f)};
        float r[5] = {.95f, .7f, .85f, .65f, .8f};
        inLimb(m, stem, r, 5, 12, M_CONCRETE, tgeWhite);
      }
  }
  lmSolid(F, 0, 0, half, half, 0, H);
  if (F.lod) return;
  for (int e = -1; e <= 1; e += 2) {
    auto claw = [&](float a, float b, float d) { return F.at(e * a, b, 92 + e * d); };
    v3 p[7] = {claw(2.4f, .1f, 0), claw(2.5f, 1.6f, 0), claw(2.2f, 3.2f, .1f), claw(1.2f, 4.5f, .3f), claw(-.4f, 5.2f, .5f), claw(-1.6f, 4.7f, .6f), claw(-2.0f, 3.6f, .6f)};
    float r[7] = {.5f, .5f, .48f, .45f, .42f, .4f, .36f};
    inLimb(m, p, r, 7, 8, M_METAL, rgb(132, 78, 52));
  }
  lmFlood(F, 0, 2, half + 6, 8, 26, LK_SHOP, {1, .86f, .66f});
}

static void tgeOfficeBar(LmF& F, float hx, float hz, float h, int bays, int rows) {
  lmBox(F, 0, 0, 0, hx, h, hz, M_CONCRETE, tgeWhite);
  lmFourGrids(F, 0, 0, hx, hz, .8f, h - 1.2f, bays, 4, rows, .9f, .8f);
  lmBox(F, 0, h - .5f, 0, hx + .6f, .5f, hz + .6f, M_CONCRETE, tgeWhite);
  if (!F.lod)
    for (int i = 0; i <= bays; i++)
      for (int e = -1; e <= 1; e += 2) lmBox(F, lerp(-hx, hx, (float)i / bays), 0, e * (hz + .25f), .2f, h, .3f, M_CONCRETE, tgeWhite);
  lmSolid(F, 0, 0, hx, hz, 0, h);
}

static void tgeKanzlerWing(LmF& F) { tgeOfficeBar(F, 38, 11.4f, 18, 14, 5); }

static void tgeLoebeHalf(LmF& F) {
  const float H = 23;
  lmBox(F, 0, 0, 0, 43.5f, H - 2, 18, M_CONCRETE, tgeWhite);
  lmFourGrids(F, 0, 0, 43.5f, 18, 1, H - 3, 12, 5, 6, .92f, .84f);
  lmBox(F, 0, H, 0, 46, .5f, 19, M_CONCRETE, tgeWhite);
  lmSolid(F, 0, 0, 43.5f, 18, 0, H);
  for (int e = -1; e <= 1; e += 2) {
    for (int i = 0; i < 3; i++) {
      LmF rib = lmSub(F, -36.f + i * 36.f, 0, e * 33.5f, 0);
      tgeOfficeBar(rib, 7.8f, 16.4f, H - 1.5f, 4, 6);
    }
    for (int i = 0; i < 2; i++) {
      const float x = -18.f + i * 36.f, z = e * 32.f;
      F.m->cyl(F.at(x, 0, z), 9.2f, 9.2f, H - 3, F.lod ? 12 : 32, M_WINDOW, 0xffffffff);
      if (!F.lod)
        for (int k = 0; k <= 6; k++) F.m->cyl(F.at(x, k * 3.3f, z), 9.45f, 9.45f, .32f, 32, M_CONCRETE, tgeWhite);
      lmSolid(F, x, z, 8, 8, 0, H - 3);
    }
  }
}

static void tgeRiverCanopy(LmF& F) {
  lmBox(F, 0, 23, 0, 18, .5f, 16.5f, M_CONCRETE, tgeWhite);
  for (int i = 0; i < 4; i++) {
    float x = 6, z = -13.5f + i * 9;
    F.m->cyl(F.at(x, 0, z), .3f, .3f, 23, F.lod ? 5 : 12, M_CONCRETE, tgeWhite, false);
    lmSolid(F, x, z, .3f, .3f, 0, 23);
  }
}

static void tgeLuedersHaus(LmF& F) {
  Mesh& m = *F.m;
  const float H = 23;
  lmBox(F, 14, 0, 0, 56, H - 2, 16, M_CONCRETE, tgeWhite);
  lmFourGrids(F, 14, 0, 56, 16, 1, H - 3, 16, 5, 6, .92f, .84f);
  lmBox(F, -7.5f, H, 0, 72.5f, .5f, 16.5f, M_CONCRETE, tgeWhite);
  lmSolid(F, 14, 0, 56, 16, 0, H);
  LmF north = lmSub(F, 12, 0, 36, 0), south = lmSub(F, 30, 0, -36, 0);
  tgeOfficeBar(north, 58, 14, H - 2, 18, 6);
  tgeOfficeBar(south, 40, 13.6f, H - 2, 13, 6);
  LmF drum = lmSub(F, -57.5f, 0, 30.5f, 0);
  lmBox(drum, 0, 0, 0, 10.5f, 20, 9.5f, M_CONCRETE, tgeWhite);
  lmSolid(drum, 0, 0, 10.5f, 9.5f, 0, 20);
  for (int side = 0; side < 4; side++) tgeRoundOpening(lmSub(drum, 0, 0, 0, side * PI * .5f), 0, 11, (side & 1 ? 10.5f : 9.5f) + .06f, 6.2f, 0, 2 * PI, M_WINDOW, 0xffffffff);
  const int steps = F.lod ? 5 : 26;
  for (int i = 0; i < steps; i++) {
    const float h = 5.f * (steps - i) / steps, z = -19.f - i * 22.f / steps;
    lmBox(F, -26, 0, z, 16, h, 11.f / steps, M_CONCRETE, rgb(222, 222, 218));
    lmSolid(F, -26, z, 16, 11.f / steps, 0, h);
  }
  for (int i = 0; i < 4; i++) m.cyl(F.at(-54, 0, -13.5f + i * 9), .3f, .3f, H, F.lod ? 5 : 12, M_CONCRETE, tgeWhite, false);
}

static void tgeSpreeBridge(LmF& F) {
  Mesh& m = *F.m;
  lmBox(F, 0, 17.8f, 30, 33, .4f, 2, M_CONCRETE, tgeWhite);
  lmBox(F, 0, 22.4f, 30, 33, .35f, 2.2f, M_CONCRETE, tgeWhite);
  for (int i = 0; i <= (F.lod ? 4 : 16); i++) {
    float x = lerp(-33, 33, i / (F.lod ? 4.f : 16.f));
    for (int e = -1; e <= 1; e += 2) m.tube(F.at(x, 18, 30 + e * 1.8f), F.at(x, 22.4f, 30 + e * 1.8f), .07f, 5, M_FLAT, tgeWhite);
  }
}

static void tgeCarillon(LmF& F) {
  Mesh& m = *F.m;
  const uint32_t c = rgb(52, 52, 56);
  for (int i = 0; i < 4; i++) {
    const float sx = i & 1 ? 1.f : -1.f, sz = i & 2 ? 1.f : -1.f;
    lmBox(F, sx * 4.6f, 0, sz * 4.6f, 1.55f, 41, 1.55f, M_GRANITE, c);
    lmSolid(F, sx * 4.6f, sz * 4.6f, 1.55f, 1.55f, 0, 41);
  }
  lmBox(F, 0, 40.6f, 0, 6.2f, 1.4f, 6.2f, M_GRANITE, c);
  lmBox(F, 0, 24.5f, 0, 3.4f, 3.0f, 3.4f, M_GRANITE, shade(c, 1.1f));
  tgeFaceQuad(F, -2.6f, 2.6f, 25, 27, 3.46f, M_WINDOW, 0xffffffff);
  for (int k = 0; k < 4; k++) {
    lmBox(F, 0, 29.f + k * 2.9f, 0, 4.8f, .16f, .16f, M_METAL, c);
    lmBox(F, 0, 29.f + k * 2.9f, 0, .16f, .16f, 4.8f, M_METAL, c);
    if (F.lod) continue;
    for (int i = 0; i < 16; i++) {
      const float r = lerp(.62f, .26f, (k * 16 + i) / 64.f), a = i * 2 * PI / 16, d = 3.5f;
      v2 bell[6] = {{r, 0}, {r * .82f, r * .3f}, {r * .62f, r * .9f}, {r * .52f, r * 1.4f}, {r * .3f, r * 1.7f}, {0, r * 1.75f}};
      m.lathe(F.at(cosf(a) * d, 29.f + k * 2.9f - r * 1.75f, sinf(a) * d), bell, 6, 10, M_METAL, rgb(160, 118, 66));
    }
  }
}

static void tgeOyster(LmF& F) {
  Mesh& m = *F.m;
  const float hx = 41, hz = 32;
  lmBox(F, 0, 0, 2, 47, 8, 40, M_CONCRETE, rgb(232, 224, 208));
  lmBox(F, 0, 8, 2, 48.5f, .6f, 41.5f, M_CONCRETE, tgeWhite);
  lmWindowGrid(m, F.at(44, 0, 42.1f), F.at(-44, 0, 42.1f), .8f, 7.4f, 20, 1, .9f, .95f, F.lod);
  lmSolid(F, 0, 2, 47, 40, 0, 8);
  const int nx = F.lod ? 12 : 40, nz = F.lod ? 6 : 16;
  auto roof = [&](float u, float v) {
    const float arch = 1 - u * u, spread = hz * sqrtf(std::max(.02f, arch * .97f + .03f));
    const float y = 8.6f + arch * (5.4f + 6.8f * v * v);
    return F.at(u * hx, y, v * spread);
  };
  for (int i = 0; i < nx; i++)
    for (int k = 0; k < nz; k++) {
      const float u0 = -1 + 2.f * i / nx, u1 = -1 + 2.f * (i + 1) / nx, v0 = -1 + 2.f * k / nz, v1 = -1 + 2.f * (k + 1) / nz;
      v3 a = roof(u0, v1), b = roof(u1, v1), c = roof(u1, v0), d = roof(u0, v0), t{0, .55f, 0};
      m.quad(b + t, a + t, d + t, c + t, M_PLASTER, tgeWhite, {0, 0}, {2, 4});
      m.quad(a, b, c, d, M_PLASTER, rgb(236, 228, 214), {0, 0}, {2, 4});
      if (k == 0) m.quad(d, c, c + t, d + t, M_PLASTER, tgeWhite, {0, 0}, {2, .5f});
      if (k == nz - 1) m.quad(b, a, a + t, b + t, M_PLASTER, tgeWhite, {0, 0}, {2, .5f});
    }
  const int wall = F.lod ? 12 : 36;
  auto hall = [&](int i, bool top) {
    float a = 2 * PI * i / wall, x = cosf(a) * 26, z = sinf(a) * 23, u = x / hx, arch = 1 - u * u, v = z / (hz * sqrtf(arch));
    return F.at(x, top ? 8.6f + arch * (5.4f + 6.8f * v * v) : 8.4f, z);
  };
  for (int i = 0; i < wall; i++) m.quad(hall(i, false), hall(i + 1, false), hall(i + 1, true), hall(i, true), i % 2 && !F.lod ? M_WINDOW : M_CONCRETE, i % 2 && !F.lod ? 0xffffffff : rgb(206, 176, 130), {0, 0}, {4.4f, 6});
  const float pool = 81;
  lmBox(F, 0, 0, pool, 41.6f, .32f, 34, M_GRANITE, tgeGranite);
  m.quad(F.at(40.8f, .36f, pool + 33.2f), F.at(-40.8f, .36f, pool + 33.2f), F.at(-40.8f, .36f, pool - 33.2f), F.at(40.8f, .36f, pool - 33.2f), M_WATER, rgb(118, 146, 150), {0, 0}, {80, 66});
  lmBox(F, 10, 0, pool + 6, 3.2f, .7f, 2.2f, M_CONCRETE, rgb(196, 194, 188));
  for (int e = -1; e <= 1; e += 2) {
    v3 lobe[7] = {F.at(10 + e * 1.2f, .7f, pool + 6), F.at(10 + e * 2.3f, 2.4f, pool + 6.3f), F.at(10 + e * 2.6f, 4.6f, pool + 6.1f), F.at(10 + e * 2.0f, 6.6f, pool + 6.f), F.at(10 + e * 1.0f, 8.0f, pool + 6.1f), F.at(10 - e * .1f, 8.5f, pool + 6), F.at(10 - e * .5f, 8.3f, pool + 6)};
    float r[7] = {.7f, 1.1f, 1.25f, 1.1f, .95f, .7f, .3f};
    inLimb(m, lobe, r, 7, F.lod ? 6 : 14, M_COPPER, rgb(150, 122, 78));
  }
  lmFlood(F, 0, 9.5f, 26, 7, 24, LK_SHOP, {1, .84f, .6f});
}

static void tgeTent(Mesh& m, const Bld& b, float wall0, float wall1, float peak, uint32_t c, int lod) {
  v2 mid = lmCentroid(b);
  const int rings = lod ? 3 : 7;
  for (int i = 0; i < b.n; i++) {
    v2 p = b.p[i], q = b.p[(i + 1) % b.n], e = q - p;
    if (len(e) < .1f) continue;
    auto eave = [&](v2 s) { return lerp(wall0, wall1, .5f + .5f * sinf(atan2f(s.y - mid.y, s.x - mid.x) * 3 + .6f)); };
    const float hp = eave(p), hq = eave(q);
    m.quad({p.x, 0, p.y}, {q.x, 0, q.y}, {q.x, 3.4f, q.y}, {p.x, 3.4f, p.y}, M_WINDOW, 0xffffffff, {0, 0}, {len(e), 3.4f});
    m.quad({p.x, 3.4f, p.y}, {q.x, 3.4f, q.y}, {q.x, hq, q.y}, {p.x, hp, p.y}, M_PANEL, c, {0, 0}, {len(e), hp});
    auto at = [&](v2 s, float h, float t) {
      v2 g = lerp(s, mid, t);
      return v3{g.x, h + (peak - h) * powf(t, 1.7f), g.y};
    };
    for (int k = 0; k < rings; k++) {
      const float t0 = (float)k / rings, t1 = (float)(k + 1) / rings;
      m.quad(at(p, hp, t0), at(q, hq, t0), at(q, hq, t1), at(p, hp, t1), M_PANEL, rgb(238, 226, 196), {0, t0 * 30}, {len(e), t1 * 30});
    }
  }
}

static void tgeSonyRoof(LmF& F) {
  Mesh& m = *F.m;
  const int seg = F.lod ? 18 : 48, rings = F.lod ? 3 : 7;
  auto at = [&](int s, int k) {
    float a = 2 * PI * s / seg, t = (float)k / rings, r = lerp(1.f, .16f, t);
    return F.at(cosf(a) * 50 * r, 41 + 20 * powf(t, 1.9f) + (s % 2 ? .9f : 0) * (1 - t), sinf(a) * 38 * r);
  };
  for (int s = 0; s < seg; s++)
    for (int k = 0; k < rings; k++) {
      m.quad(at(s + 1, k), at(s, k), at(s, k + 1), at(s + 1, k + 1), M_SAIL, s % 4 == 0 ? rgb(176, 198, 214) : rgb(248, 248, 246), {0, 0}, {4, 6});
    }
  m.tube(F.at(0, 28, 0), F.at(6, 70, 0), .9f, F.lod ? 6 : 14, M_FLAT, tgeWhite);
  for (int s = 0; s < seg; s += F.lod ? 3 : 2) {
    m.tube(F.at(0, 30, 0), at(s, 0), .11f, 4, M_FLAT, rgb(210, 214, 220));
    m.tube(at(s, 0), at(s + 2, 0), .4f, 5, M_FLAT, tgeWhite);
    m.tube(F.at(5.4f, 66, 0), at(s, rings), .09f, 4, M_FLAT, rgb(210, 214, 220));
  }
  lmFlood(F, 0, 30, 0, 12, 36, LK_LAMP, {.72f, .62f, 1.f});
}

static std::vector<v2> tgeClip(const v2* p, int n, v2 origin, v2 normal) {
  std::vector<v2> out;
  for (int i = 0; i < n; i++) {
    v2 a = p[i], b = p[(i + 1) % n];
    const float da = dot(a - origin, normal), db = dot(b - origin, normal);
    if (da >= 0) out.push_back(a);
    if ((da >= 0) != (db >= 0)) out.push_back(lerp(a, b, da / (da - db)));
  }
  return out;
}

static std::vector<v2> tgeInset(const Bld& b, float d) {
  std::vector<v2> out;
  float area = 0;
  for (int i = 0; i < b.n; i++) area += cross(b.p[i], b.p[(i + 1) % b.n]);
  const float turn = area > 0 ? 1.f : -1.f;
  for (int i = 0; i < b.n; i++) {
    v2 p = b.p[i], u = norm(p - b.p[(i + b.n - 1) % b.n]), w = norm(b.p[(i + 1) % b.n] - p);
    v2 nu{-u.y * turn, u.x * turn}, nw{-w.y * turn, w.x * turn}, bisector = norm(nu + nw);
    out.push_back(p + bisector * std::min(2 * d, d / std::max(.4f, dot(bisector, nu))));
  }
  return out;
}

static void tgeKollhoff(Mesh& m, const Bld& b, int lod) {
  static const float cut[5] = {1270, 1296, 1310, 1322, 1330}, top[5] = {30, 48, 66, 84, 101};
  const uint32_t brick = rgb(206, 150, 128);
  float below = 0;
  for (int i = 0; i < 5; i++) {
    std::vector<v2> p = tgeClip(b.p, b.n, {cut[i], 560}, norm(v2{.98f, -.2f}));
    if (p.size() < 3) continue;
    lmExtrude(m, p.data(), (int)p.size(), below, top[i], M_BRICK_RED, i ? brick : rgb(164, 160, 152), M_ROOF_BITUMEN, lmWhite, (int)((top[i] - below) / 3.9f), 2.6f, lod, .48f, .62f);
    for (size_t k = 0; k < p.size(); k++) {
      v2 a = p[k], e = p[(k + 1) % p.size()];
      if (len(e - a) > .3f) m.tube({a.x, top[i], a.y}, {e.x, top[i], e.y}, .35f, 4, M_STONE, tgeGranite);
    }
    below = top[i];
  }
  std::vector<v2> crown = tgeClip(b.p, b.n, {1341, 545}, norm(v2{.98f, -.2f}));
  if (crown.size() > 2) lmExtrude(m, crown.data(), (int)crown.size(), 101, 105, M_METAL, tgeGold, M_METAL, tgeGold, 0, 3, lod);
}

static void tgeCurtainTower(Mesh& m, const Bld& b, float h, uint8_t mat, uint32_t wall, float bay, float glazing, int lod) {
  lmExtrude(m, b.p, b.n, 0, h, mat, wall, M_ROOF_BITUMEN, lmWhite, (int)(h / 3.9f), bay, lod, glazing, .82f);
  if (lod) return;
  for (int i = 0; i < b.n; i++) {
    v2 p = b.p[i], q = b.p[(i + 1) % b.n];
    if (len(q - p) < 1) continue;
    for (int k = 1; k <= 4; k++) m.tube({p.x, h * k * .25f, p.y}, {q.x, h * k * .25f, q.y}, .22f, 4, M_FLAT, rgb(210, 216, 222));
  }
}

static void tgeNationalgalerie(LmF& F) {
  Mesh& m = *F.m;
  const uint32_t steel = rgb(44, 46, 50);
  const float podium = 1.4f, roof = 8.4f;
  lmBox(F, 0, 0, 0, 52, podium, 48, M_GRANITE, tgeGranite);
  lmSolid(F, 0, 0, 52, 48, 0, podium);
  for (int side = 0; side < 4; side++) {
    LmF G = lmSub(F, 0, podium, 0, side * PI * .5f);
    const int steps = 7;
    if (side == 0)
      for (int i = 0; i < steps; i++) {
        const float h = podium * (steps - i) / (steps + 1);
        lmBox(F, 0, 0, 48.25f + i * .4f, 20, h, .25f, M_GRANITE, tgeGranite);
        lmSolid(F, 0, 48.25f + i * .4f, 20, .25f, 0, h);
      }
    lmBox(G, 0, roof, 31.9f, 32.4f, 1.8f, .5f, M_METAL, steel);
    for (int e = -1; e <= 1; e += 2) {
      const float x = e * 18;
      lmBox(G, x, 0, 31.6f, .62f, roof, .07f, M_METAL, steel);
      lmBox(G, x, 0, 31.6f, .07f, roof, .62f, M_METAL, steel);
      if (!F.lod)
        for (int k = -1; k <= 1; k += 2) lmBox(G, x + k * .62f, 0, 31.6f, .05f, roof, .3f, M_METAL, steel);
      lmSolid(G, x, 31.6f, .62f, .62f, 0, roof);
    }
    lmWindowGrid(m, G.at(25.2f, 0, 25.2f), G.at(-25.2f, 0, 25.2f), F.o.y + podium, podium + roof - .1f, F.lod ? 7 : 14, 1, .96f, .98f, F.lod);
    for (int i = 0; i <= 14 && !F.lod; i++) lmBox(G, -25.2f + i * 3.6f, 0, 25.3f, .08f, roof, .12f, M_METAL, steel);
  }
  lmBox(F, 0, podium + roof + .1f, 0, 32, 1.6f, 32, M_METAL, steel);
  lmBox(F, 0, podium, 0, 25, roof, 25, M_METAL, steel);
  lmSolid(F, 0, 0, 25.2f, 25.2f, podium, podium + roof);
  for (int k = -1; k <= 1; k += 2) lmFlood(F, k * 14.f, podium + 5, 28, 5, 18, LK_SHOP, {1, .88f, .7f});
}

static void tgePool(LmF& F) {
  Mesh& m = *F.m;
  v2 rim[3] = {{12.2f, 0}, {12.2f, .22f}, {11.6f, .22f}};
  m.lathe(F.o, rim, 3, F.lod ? 20 : 56, M_GRANITE, rgb(92, 92, 94));
  v2 water[2] = {{11.6f, .2f}, {0, .2f}};
  m.lathe(F.o, water, 2, F.lod ? 20 : 56, M_CHROME, rgb(30, 32, 36));
  uint32_t k = (uint32_t)m.v.size();
  for (int i = 0; i < 3; i++) {
    float a = 2 * PI * i / 3 + PI * .5f;
    m.vert(F.at(cosf(a) * 1.1f, .34f, sinf(a) * 1.1f), {0, 1, 0}, M_GRANITE, rgb(86, 86, 88), {cosf(a) + 1, sinf(a) + 1});
  }
  m.tri(k, k + 1, k + 2);
  m.tri(k, k + 2, k + 1);
  if (!F.lod) {
    m.cyl(F.at(0, .34f, 0), .03f, .03f, .1f, 6, M_CLOTH, rgb(150, 60, 110));
    Rng r{77};
    for (int i = 0; i < 90; i++) {
      float a = r.f() * 2 * PI, d = 12.6f + r.f() * 2.2f;
      m.cyl(F.at(cosf(a) * d, .1f, sinf(a) * d), r.r(.2f, .4f), r.r(.2f, .36f), .06f, 6, M_GRANITE, shade(rgb(150, 150, 146), r.r(.8f, 1.1f)));
    }
  }
}

static void tgePlinthStatue(LmF& F) {
  const uint32_t marble = rgb(236, 232, 224);
  lmBox(F, 0, 0, 0, 2.6f, .35f, 2.6f, M_GRANITE, tgeGranite);
  lmBox(F, 0, .35f, 0, 1.5f, .5f, 1.5f, M_STONE, marble);
  lmBox(F, 0, .85f, 0, 1.1f, 2.2f, 1.1f, M_STONE, marble);
  lmBox(F, 0, 3.05f, 0, 1.3f, .25f, 1.3f, M_STONE, marble);
  lmStatue(F, 0, 3.3f, 0, 2.75f, marble, ST_SCHOLAR);
  static const uint8_t arts[3] = {ST_MUSE, ST_SEATED, ST_ANGEL};
  for (int i = 0; i < 3; i++) lmStatue(lmSub(F, 0, 0, 0, i * 2 * PI / 3), 0, .85f, 1.55f, 1.5f, marble, arts[i]);
  lmSolid(F, 0, 0, 1.6f, 1.6f, 0, 6);
}

static void tgeAvenueLamps(Mesh& m, v2 lo, v2 hi, int lod) {
  const v2 along{.9935f, -.1141f}, side{.1141f, .9935f}, gate = v2{1504.1f, -251.5f} + tgeO;
  for (int i = 2; i < 24; i++)
    for (int e = -1; e <= 1; e += 2) {
      v2 p = gate - along * (i * 32.f) + side * (e * 20.5f);
      if (p.x < 746 + tgeO.x || p.x < lo.x || p.x >= hi.x || p.y < lo.y || p.y >= hi.y) continue;
      LmF F;
      F.m = &m;
      F.o = {p.x, 0, p.y};
      F.yaw = yawOf({along.x, 0, along.y});
      F.r = yawRight(F.yaw);
      F.f = yawFwd(F.yaw);
      F.lod = lod;
      const uint32_t iron = rgb(62, 70, 64);
      m.cyl(F.o, .3f, .24f, .9f, lod ? 4 : 10, M_METAL, iron, false);
      m.cyl(F.at(0, .9f, 0), .15f, .1f, 5.6f, lod ? 4 : 10, M_METAL, iron, false);
      lmBox(F, 0, 6.3f, 0, 1.0f, .1f, .07f, M_METAL, iron);
      for (int k = -1; k <= 1; k += 2) {
        m.cyl(F.at(k * .9f, 5.15f, 0), .2f, .26f, 1.1f, lod ? 5 : 12, lmNightNow() ? M_EMISSIVE : M_CARGLASS, lmNightNow() ? rgb(255, 214, 150) : rgb(240, 238, 228));
        if (!lod) m.cyl(F.at(k * .9f, 6.25f, 0), .32f, .1f, .22f, 12, M_METAL, iron);
      }
      lmFlood(F, 0, 5.3f, 0, 3.4f, 15, LK_LAMP);
      lmSolid(F, 0, 0, .25f, .25f, 0, 6);
    }
}

static const TgeSite tgeSites[] = {
  {{1504.1f, -251.5f}, {.9935f, -.1141f}, 34, 26, true, tgeGate},
  {{1396.f, -508.2f}, {-1, 0}, 72, 56, true, tgeReichstag},
  {{1112.9f, -290.f}, {.1016f, .9948f}, 28, 13, true, tgeEhrenmal},
  {{923.5f, -681.4f}, {1, 0}, 29, 29, false, tgeKanzlerCube},
  {{756.f, -642.f}, {0, 1}, 39, 13, false, tgeKanzlerWing},
  {{834.f, -642.f}, {0, 1}, 39, 13, false, tgeKanzlerWing},
  {{989.f, -642.f}, {0, 1}, 39, 13, false, tgeKanzlerWing},
  {{862.f, -720.5f}, {0, -1}, 39, 13, false, tgeKanzlerWing},
  {{989.f, -720.5f}, {0, -1}, 39, 13, false, tgeKanzlerWing},
  {{1254.8f, -680.f}, {0, -1}, 45, 51, true, tgeLoebeHalf},
  {{1342.f, -680.f}, {0, 1}, 45, 51, true, tgeLoebeHalf},
  {{1396.f, -680.f}, {0, -1}, 18, 51, true, tgeRiverCanopy},
  {{1530.f, -680.f}, {0, -1}, 73, 52, true, tgeLuedersHaus},
  {{1417.f, -700.f}, {0, -1}, 33, 34, true, tgeSpreeBridge},
  {{776.6f, -416.6f}, {0, 1}, 8, 8, true, tgeCarillon},
  {{632.6f, -525.f}, {0, 1}, 82, 62, true, tgeOyster},
  {{1223.f, 454.f}, {0, 1}, 15, 15, true, tgeSonyRoof},
  {{818.8f, 776.6f}, {0.9497f, 0.3130f}, 56, 52, true, tgeNationalgalerie},
  {{1391.8f, -364.5f}, {0, 1}, 1, 1, true, tgePool},
  {{1414.f, 22.f}, {1, 0}, 2, 2, true, tgePlinthStatue},
  {{1318.f, 216.f}, {0, -1}, 2, 2, true, tgePlinthStatue},
};

struct TgeTower {
  const char* name;
  int TgeState::*slot;
};
static const TgeTower tgeTowers[] = {{"Adlon Kempinski", &TgeState::adlon}, {"Philharmonie", &TgeState::philharmonie}, {"Kammermusiksaal", &TgeState::kammermusik}, {"Kollhoff-Tower", &TgeState::kollhoff}, {"Bahntower", &TgeState::bahntower}};

static void tgeTents(Mesh& m, v2 lo, v2 hi, int lod) {
  for (int id : tge.tents) {
    const Bld& b = gMap.b[id];
    v2 c = lmCentroid(b);
    if (c.x < lo.x || c.x >= hi.x || c.y < lo.y || c.y >= hi.y) continue;
    float r = 0;
    for (int i = 0; i < b.n; i++) r = std::max(r, len(b.p[i] - c));
    const bool big = r > 9;
    const float eave = big ? 4.2f : 2.6f, top = big ? 10.5f : 5.4f;
    v2 wall[2] = {{r * .92f, 0}, {r * .92f, eave}}, roof[4] = {{r, eave}, {r * .52f, lerp(eave, top, .36f)}, {r * .2f, lerp(eave, top, .72f)}, {.05f, top}};
    m.lathe({c.x, 0, c.y}, wall, 2, lod ? 8 : 16, M_FABRIC, rgb(246, 242, 232));
    m.lathe({c.x, 0, c.y}, roof, 4, lod ? 8 : 16, M_FABRIC, rgb(250, 248, 242));
    m.cyl({c.x, top - .1f, c.y}, .05f, .02f, 1.1f, 4, M_FLAT, rgb(196, 60, 50), false);
    if (!lod) mapSolid(c, {r * .8f, r * .8f}, 0, 0, top, M_FABRIC);
  }
}

// one storey band of a street front: piers and spandrels stand proud of deep-set windows
struct TgeBand {
  float y0, y1;
  int rows;
  float bay, wide, tall, deep;
  uint8_t mat;
  uint32_t wall;
  int crown;   // 0 plain, 1 sills and lintels, 2 pediments above the first row, 3 arches
};
struct TgeFacade {
  const char* name;
  float height;
  uint8_t mat;
  uint32_t wall;
  TgeBand band[3];
};
static const uint32_t tgeLime = rgb(226, 222, 220), tgeCream = rgb(246, 236, 214), tgePale = rgb(240, 232, 220);
static const TgeFacade tgeFacades[] = {
  {"Botschaft der Vereinigten Staaten", 22, M_STONE, tgeLime, {{0, 5.2f, 1, 4.4f, .56f, .62f, .5f, M_GRANITE, rgb(206, 196, 184), 0}, {5.2f, 18.6f, 3, 4.4f, .60f, .58f, .35f, M_STONE, tgeLime, 1}, {18.6f, 22, 1, 2.2f, .78f, .74f, .3f, M_STONE, tgeLime, 0}}},
  {"Axica Convention Center", 22, M_STONE, tgeLime, {{0, 5.6f, 1, 5.2f, .66f, .84f, 1.f, M_STONE, tgeLime, 0}, {5.6f, 18.2f, 3, 5.2f, .66f, .74f, 1.f, M_STONE, tgeLime, 0}, {18.2f, 22, 1, 5.2f, .66f, .52f, 1.f, M_STONE, tgeLime, 0}}},
  {"Akademie der K", 22, M_METAL, rgb(150, 160, 160), {}},
  {"Botschaft der Franz", 21, M_PLASTER, tgePale, {{0, 6.4f, 1, 4.0f, .30f, .56f, .5f, M_CONCRETE, rgb(226, 224, 220), 0}, {6.4f, 13.6f, 1, 4.0f, .44f, .84f, .6f, M_PLASTER, tgePale, 1}, {13.6f, 21, 2, 4.0f, .44f, .66f, .4f, M_PLASTER, tgePale, 1}}},
  {"Botschaft des Vereinigten K", 22, M_STONE, tgeLime, {{0, 6, 1, 3.4f, .5f, .62f, .4f, M_STONE, rgb(212, 204, 196), 0}, {6, 22, 4, 3.4f, .46f, .56f, .35f, M_STONE, tgeLime, 1}, {}}},
  {"Einlass", 3.8f, M_PANEL, rgb(226, 228, 228), {}},
  {"Ausstellung", 4.4f, M_STONE, rgb(206, 204, 200), {}},
  {"Haus Sommer", 16.5f, M_PLASTER, tgePale, {{0, 5, 1, 3.3f, .42f, .60f, .35f, M_STONE, tgeLime, 3}, {5, 13, 2, 3.3f, .40f, .62f, .3f, M_PLASTER, tgePale, 2}, {13, 16.2f, 1, 3.3f, .40f, .50f, .3f, M_PLASTER, tgePale, 0}}},
  {"Max-Liebermann-Haus", 16.5f, M_PLASTER, tgePale, {{0, 5, 1, 3.3f, .42f, .60f, .35f, M_STONE, tgeLime, 3}, {5, 13, 2, 3.3f, .40f, .62f, .3f, M_PLASTER, tgePale, 2}, {13, 16.2f, 1, 3.3f, .40f, .50f, .3f, M_PLASTER, tgePale, 0}}},
  {"Palais am Pariser", 21, M_PLASTER, rgb(236, 226, 216), {{0, 5.4f, 1, 3.4f, .52f, .7f, .4f, M_STONE, tgeLime, 3}, {5.4f, 17.4f, 3, 3.4f, .42f, .64f, .3f, M_PLASTER, rgb(236, 226, 216), 2}, {17.4f, 21, 1, 3.4f, .42f, .52f, .3f, M_PLASTER, rgb(236, 226, 216), 1}}},
  {"Adlon Kempinski", 22.6f, M_PLASTER, tgeCream, {{0, 6.2f, 1, 3.7f, .58f, .82f, .5f, M_STONE, tgeLime, 3}, {6.2f, 19.2f, 4, 3.7f, .40f, .64f, .3f, M_PLASTER, tgeCream, 2}, {19.2f, 22.6f, 1, 3.7f, .40f, .60f, .3f, M_PLASTER, tgeCream, 1}}},
};

static void tgeBandOn(const LmF& E, float w, const TgeBand& b) {
  Mesh& m = *E.m;
  const int n = std::max(1, (int)lrintf(2 * w / b.bay));
  const float bw = 2 * w / n, ww = bw * b.wide, pier = (bw - ww) * .5f, rh = (b.y1 - b.y0) / b.rows, wh = rh * b.tall, low = (rh - wh) * (b.y0 > 0 ? .5f : .25f), top = b.y1 - b.y0;
  const uint32_t c = b.wall, bar = rgb(238, 236, 230), dark = rgb(66, 62, 58);
  for (int i = 0; i <= n; i++) {
    const float x = -w + i * bw, l = i ? x - pier : -w - b.deep + .04f, r = i < n ? x + pier : w + b.deep - .04f;
    lmBox(E, (l + r) * .5f, b.y0, 0, (r - l) * .5f, top, b.deep, b.mat, c);
    if (b.crown == 3) for (float y = b.y0 + .5f; y < b.y1 - .6f; y += .62f) lmBox(E, (l + r) * .5f, y, 0, (r - l) * .5f + .04f, .53f, b.deep + .06f, b.mat, shade(c, 1.03f));
  }
  for (int k = 0; k <= b.rows; k++) {
    const float a = k ? b.y0 + (k - 1) * rh + low + wh : b.y0, q = k < b.rows ? b.y0 + k * rh + low : b.y1;
    lmBox(E, 0, a, 0, w, q - a, b.deep - .04f, b.mat, shade(c, .98f));
  }
  for (int k = 0; k < b.rows; k++)
    for (int i = 0; i < n; i++) {
      const float x = -w + (i + .5f) * bw, y = b.y0 + k * rh + low, z = .06f, h = ww * .5f;
      m.quad(E.at(x + h, y, z), E.at(x - h, y, z), E.at(x - h, y + wh, z), E.at(x + h, y + wh, z), M_WINDOW, 0xffffffff, {0, 0}, {ww, wh}, 225);
      const uint32_t f = b.deep > .45f ? dark : bar;
      lmBox(E, x, y, z, .04f, wh, .05f, M_FLAT, f);
      lmBox(E, x, y + wh * .68f, z, h, .07f, .05f, M_FLAT, f);
      for (int e = -1; e <= 1; e += 2) lmBox(E, x + e * (h - .05f), y, z, .05f, wh, .05f, M_FLAT, f);
      if (b.crown == 3) {
        lmBox(E, x, y + wh, 0, .24f, low * 2 < .7f ? .7f : low * 1.4f, b.deep + .12f, b.mat, shade(c, 1.05f));
        relief(m, E.at(x - h, y + wh * .70f, z + .08f), E.at(x + h, y + wh * .70f, z + .08f), E.at(x + h, y + wh, z + .08f), E.at(x - h, y + wh, z + .08f), RL_ARCH_FAN, f);
        continue;
      }
      if (!b.crown) continue;
      lmBox(E, x, y - .16f, b.deep, h + .22f, .16f, .14f, M_STONE, shade(tgeLime, 1.04f));
      lmBox(E, x, y + wh, b.deep, h + .16f, .20f, .08f, M_STONE, shade(tgeLime, 1.04f));
      if (b.crown == 2 && !k) {
        LmF P = E;
        P.lod = 1;
        lmPediment(P, x, y + wh + .20f, b.deep - .05f, b.deep + .30f, h + .34f, .55f, M_STONE, shade(tgeLime, .95f), M_STONE, tgeLime);
      }
    }
}

static void tgeStreetFront(Mesh& m, const Bld& b, const TgeFacade& f, int lod) {
  const TgeBand& mid = f.band[1];
  const bool plain = !mid.rows, hotel = f.mat == M_PLASTER && f.wall == tgeCream;
  const int rows = plain ? (f.height < 6 ? 1 : 5) : f.band[0].rows + mid.rows + f.band[2].rows;
  lmExtrude(m, b.p, b.n, 0, f.height, f.mat, plain ? f.wall : shade(f.wall, lod ? 1.f : .8f), M_ROOF_BITUMEN, lmWhite, plain || lod ? rows : 0, plain ? 3.f : mid.bay, lod, plain ? .92f : mid.wide, plain ? .90f : mid.tall);
  std::vector<v2> deck = hotel ? tgeInset(b, 3) : std::vector<v2>();
  for (int i = 0; i < b.n; i++) {
    const int j = (i + 1) % b.n;
    const v3 p{b.p[i].x, 0, b.p[i].y}, q{b.p[j].x, 0, b.p[j].y};
    const float L = len(q - p);
    if (L < .3f) continue;
    LmF E;
    E.m = &m;
    E.o = (p + q) * .5f;
    E.f = cross((q - p) / L, v3{0, 1, 0});
    E.yaw = yawOf(E.f);
    E.r = yawRight(E.yaw);
    E.lod = lod;
    const float w = L * .5f;
    if (hotel) {
      const v2 e = deck[j], a = deck[i];
      m.quad({p.x, 23.2f, p.z}, {q.x, 23.2f, q.z}, {e.x, 29, e.y}, {a.x, 29, a.y}, M_COPPER, lmGreen, {0, 0}, {L, 6.7f});
      const int n = lod ? 0 : (int)(L / 3.7f);
      for (int k = 0; k < n; k++) {
        const float x = -w + 2 * w * (k + .5f) / n;
        lmBox(E, x, 23.5f, -1.5f, .85f, 2.3f, 1.4f, M_PLASTER, tgePale);
        lmPediment(E, x, 25.8f, -3.f, .05f, 1.05f, .6f, M_COPPER, lmGreen, M_PLASTER, tgePale);
        m.quad(E.at(x + .6f, 23.9f, -.05f), E.at(x - .6f, 23.9f, -.05f), E.at(x - .6f, 25.5f, -.05f), E.at(x + .6f, 25.5f, -.05f), M_WINDOW, 0xffffffff, {0, 0}, {1.2f, 1.6f});
      }
    }
    const float out = plain ? .1f : f.band[2].rows ? f.band[2].deep : mid.deep;
    lmBox(E, 0, f.height - .15f, 0, w + out + .50f, .42f, out + .55f, M_STONE, tgeLime);
    lmBox(E, 0, f.height + .27f, 0, w + out + .30f, .34f, out + .34f, M_STONE, shade(tgeLime, 1.03f));
    if (plain) continue;
    lmBox(E, 0, mid.y0 - .22f, 0, w + mid.deep + .18f, .40f, mid.deep + .22f, M_STONE, shade(tgeLime, 1.02f));
    if (lod) continue;
    if (f.band[2].rows) lmBox(E, 0, f.band[2].y0 - .16f, 0, w + mid.deep + .12f, .30f, mid.deep + .15f, M_STONE, tgeLime);
    if (L < 2.4f) {
      lmBox(E, 0, 0, 0, w + mid.deep - .04f, f.height, mid.deep, f.mat, f.wall);
      continue;
    }
    for (const TgeBand& band : f.band) if (band.rows) tgeBandOn(E, w, band);
    if (hotel && L > 14) {   // iron balconies on the bel etage
      const float half = std::min(w - 2, 9.3f);
      lmBox(E, 0, 6.1f, mid.deep + .5f, half, .28f, .75f, M_STONE, tgeLime);
      tgeReliefRow(E, -half, half, 6.38f, 7.4f, mid.deep + 1.2f, RL_IRON, rgb(70, 74, 72));
    }
  }
  if (hotel) lmExtrude(m, deck.data(), (int)deck.size(), 28.6f, 29, M_COPPER, lmGreen, M_COPPER, lmGreen, 0, 3, lod);
}

static bool tgeCheckpoint(v2 c) { return c.x > 1284 && c.x < 1322 && c.y > -482 && c.y < -438; }

static int tgeFacadeOf(const Bld& b) {
  const v2 c = lmCentroid(b) - tgeO;
  if (tgeCheckpoint(c)) return 5;
  if (len(c - v2{1108, -336}) < 9) return 6;
  if (b.name < 0 || !gMap.str) return -1;
  for (int k : {0, 1, 2, 3, 4, 7, 8, 9})
    if (!strncmp(gMap.str + b.name, tgeFacades[k].name, strlen(tgeFacades[k].name))) return k;
  return -1;
}

static void tgePlatzFronts(Mesh& m, v2 lo, v2 hi, int lod) {
  for (int id : tge.fronts) {
    const Bld& b = gMap.b[id];
    v2 c = lmCentroid(b);
    if (c.x < lo.x || c.x >= hi.x || c.y < lo.y || c.y >= hi.y) continue;
    tgeStreetFront(m, b, tgeFacades[tgeFacadeOf(b)], lod);
  }
}

static void tgeFootprints(Mesh& m, v2 lo, v2 hi, int lod) {
  auto here = [&](int id) {
    if (id < 0) return false;
    v2 c = lmCentroid(gMap.b[id]);
    return c.x >= lo.x && c.x < hi.x && c.y >= lo.y && c.y < hi.y;
  };
  if (here(tge.adlon)) tgeStreetFront(m, gMap.b[tge.adlon], tgeFacades[10], lod);
  if (here(tge.philharmonie)) tgeTent(m, gMap.b[tge.philharmonie], 11, 23, 37, rgb(226, 178, 86), lod);
  if (here(tge.kammermusik)) tgeTent(m, gMap.b[tge.kammermusik], 9, 17, 28, rgb(226, 178, 86), lod);
  if (here(tge.kollhoff)) tgeKollhoff(m, gMap.b[tge.kollhoff], lod);
  if (here(tge.piano)) tgeCurtainTower(m, gMap.b[tge.piano], 79, M_BRICK_YELLOW, rgb(226, 176, 140), 3.2f, .55f, lod);
  if (here(tge.bahntower)) tgeCurtainTower(m, gMap.b[tge.bahntower], 103, M_FLAT, rgb(196, 208, 216), 1.6f, .96f, lod);
}

static LmF tgeFrame(const TgeSite& site, Mesh* m, int lod) {
  LmF F;
  F.m = m;
  F.o = {site.pos.x + tgeO.x, 0, site.pos.y + tgeO.y};
  F.yaw = yawOf({site.front.x, 0, site.front.y});
  F.r = yawRight(F.yaw);
  F.f = yawFwd(F.yaw);
  F.w = site.ownX * 2;
  F.d = site.ownZ * 2;
  F.h = 0;
  F.lod = lod;
  return F;
}

static void tgeClaimFootprints() {
  for (int id : {tge.adlon, tge.philharmonie, tge.kammermusik, tge.kollhoff, tge.piano, tge.bahntower}) {
    if (id < 0) continue;
    const Bld& host = gMap.b[id];
    for (int i = 0; i < (int)gMap.b.size(); i++) {
      v2 c = lmCentroid(gMap.b[i]);
      if (i == id || mpIn(host.p, host.n, c.x, c.y)) tge.owned[i] = 1;
    }
  }
}

void tgeInit() {
  tge = TgeState{};
  if (!tgeHere()) return;
  tgeO = gMapId == MAP_MITTE ? geo(MAP_MITTE, 52.51628, 13.3777) - geo(MAP_TIERGARTEN, 52.51628, 13.3777) : v2{0, 0};
  tge.owned.assign(gMap.b.size(), 0);
  for (int i = 0; i < (int)gMap.b.size(); i++) {
    const Bld& b = gMap.b[i];
    v2 c = lmCentroid(b) - tgeO;
    if (c.x > 1480 && c.x < 1680 && c.y > -80 && c.y < 110 && b.n == 4 && len(b.p[1] - b.p[0]) * len(b.p[2] - b.p[1]) < 4) {
      tge.stelae.push_back(i);
      tge.owned[i] = 1;
      mapNoBlock(i);
      continue;
    }
    if (c.x > 664 && c.x < 830 && c.y > -600 && c.y < -430 && b.h < 9.5f) {
      if (c.x > 760) tge.tents.push_back(i);
      tge.owned[i] = 1;
      mapNoBlock(i);
      continue;
    }
    if (c.x > 953 && c.x < 1032 && c.y > -707 && c.y < -656) {
      tge.owned[i] = 1;
      mapNoBlock(i);
      continue;
    }
    if (b.minh > 15 && len(c - v2{1223, 454}) < 70) {
      tge.owned[i] = 1;
      mapNoBlock(i);
      continue;
    }
    const char* name = b.name >= 0 && gMap.str ? gMap.str + b.name : "";
    const int facade = tgeFacadeOf(b);
    if (facade >= 5 || (facade >= 0 && c.x > 1480 && c.y > -420 && c.y < -80)) {
      tge.fronts.push_back(i);
      tge.owned[i] = 1;
    }
    for (const TgeTower& tower : tgeTowers)
      if (!strcmp(name, tower.name) && b.n > 20) tge.*tower.slot = i;
    if (len(c - v2{1348, 592}) < 14 && b.h > 78 && b.n > 20) tge.piano = i;
    for (const TgeSite& site : tgeSites) {
      LmF F = tgeFrame(site, nullptr, 0);
      v3 d = v3{c.x + tgeO.x, 0, c.y + tgeO.y} - F.o;
      if (fabsf(dot(d, F.r)) > site.ownX || fabsf(dot(d, F.f)) > site.ownZ) continue;
      tge.owned[i] = 1;
      if (site.walkIn) mapNoBlock(i);
    }
  }
  tgeClaimFootprints();
}

void tgeTile(Mesh& m, v2 lo, v2 hi, v3, int lod) {
  if (!tgeHere()) return;
  for (const TgeSite& site : tgeSites) {
    const v2 at = site.pos + tgeO;
    if (at.x < lo.x || at.x >= hi.x || at.y < lo.y || at.y >= hi.y) continue;
    LmF F = tgeFrame(site, &m, lod);
    site.build(F);
  }
  tgeFieldOfStelae(m, lo, hi, lod);
  tgeFootprints(m, lo, hi, lod);
  tgeAvenueLamps(m, lo, hi, lod);
  tgeTents(m, lo, hi, lod);
  tgePlatzFronts(m, lo, hi, lod);
}

bool tgeOwns(int bld) { return bld >= 0 && bld < (int)tge.owned.size() && tge.owned[bld]; }

bool tgeOwnsRoadside(v2 p) {
  if (!tgeHere()) return false;
  p = p - tgeO;
  auto inside = [&](float x0, float z0, float x1, float z1) { return p.x > x0 && p.x < x1 && p.y > z0 && p.y < z1; };
  const float offAxis = fabsf(p.y + 251.5f - .1148f * (1504.1f - p.x));
  if (p.x > 745 && p.x < 1470 && fabsf(offAxis - 17) < 7) return true;
  return inside(1470, -330, 1672, -205) || inside(1484, -64, 1656, 96) || inside(1240, -590, 1460, -425) || inside(1060, -352, 1165, -228);
}

void tgeStep(float) {}

void tgeDraw() {
  if (!tgeHere() || gWorld.rain > .4f || (gWorld.night > .8f && gWorld.hour < 6)) return;
  static const TgeVisitor visitors[] = {
    {1531, -246, -1.5f, 3, 12}, {1532.2f, -245.3f, -1.4f, 0, 31}, {1541, -258, -1.8f, 13, 44}, {1549, -238, 2.6f, 3, 57}, {1549.8f, -239.2f, -.6f, 3, 63}, {1536, -262, -1.2f, 0, 75},
    {1322, -500, 1.5f, 3, 18}, {1320.8f, -498.6f, 1.6f, 0, 29}, {1316, -516, 1.2f, 13, 38}, {1238, -520, 1.5f, 6, 47}, {1239.2f, -521.4f, 1.2f, 6, 52}, {1232, -494, 1.7f, 6, 66}, {1214, -508, .4f, 6, 71},
  };
  for (const TgeVisitor& who : visitors) {
    const bool sits = who.pose == 6;
    const float x = who.x + tgeO.x, z = who.z + tgeO.y;
    v3 p{x, sits ? -.31f : mapGround(x, z, .5f), z};
    if (len(p - gCam.eye) < 75 && rdVisible(p + v3{0, 1, 0}, 1.4f)) personDraw(trs(p, who.yaw, 0, 0, {1, 1, 1}), who.look, gTime + who.look, 0, who.pose);
  }
}
