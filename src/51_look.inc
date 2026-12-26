Look gLook{{0, 2, 2, 2, 1, 1, 3, 0, 5, 2, 0, 0, 4, 0, 2, 4}};

enum PersonPose {
  PERSON_WALK, PERSON_SKATE, PERSON_CYCLE, PERSON_IDLE, PERSON_CROUCH, PERSON_AIR, PERSON_SIT, PERSON_DANCE,
  PERSON_ACCORDION, PERSON_GIVE, PERSON_DRINK, PERSON_UMBRELLA, PERSON_PHONE, PERSON_WAVE,
  PERSON_KITE_FLYING, PERSON_KITE_LANDBOARD, PERSON_PARAGLIDE_SEAT, PERSON_WINDSKATE, PERSON_LAND_YACHT,
  PERSON_ROLLER_SKATE, PERSON_FRISBEE_THROW, PERSON_POSE_COUNT
};

const LookSlot& lookSlot(int slot) {
  static const LookSlot slots[LS_COUNT] = {
    {"Build", 2, false}, {"Skin", 8, true}, {"Hair", 10, false}, {"Hair colour", 10, true},
    {"Face", 6, false}, {"Top", 8, false}, {"Top colour", 12, true}, {"Trousers", 6, false},
    {"Trouser colour", 12, true}, {"Shoes", 5, false}, {"Shoe colour", 12, true}, {"Headwear", 7, false},
    {"Headwear colour", 12, true}, {"Eyewear", 4, false}, {"Bag", 5, false}, {"Bag colour", 12, true}};
  return slots[std::clamp(slot, 0, LS_COUNT - 1)];
}

struct NamedColour { const char* name; uint32_t rgb; };

static const NamedColour lookSkin[8] = {
  {"Porcelain", rgb(238, 200, 180)}, {"Fair", rgb(228, 184, 158)}, {"Light", rgb(214, 166, 136)}, {"Olive", rgb(196, 148, 112)},
  {"Tan", rgb(174, 122, 88)}, {"Bronze", rgb(142, 94, 66)}, {"Brown", rgb(108, 70, 50)}, {"Deep", rgb(76, 49, 38)}};

static const NamedColour lookHair[10] = {
  {"Black", rgb(28, 24, 23)}, {"Espresso", rgb(48, 34, 27)}, {"Brown", rgb(76, 52, 36)}, {"Chestnut", rgb(104, 64, 40)},
  {"Dark blond", rgb(138, 106, 70)}, {"Blond", rgb(190, 154, 104)}, {"Copper", rgb(150, 78, 42)}, {"Grey", rgb(140, 138, 134)},
  {"Silver", rgb(204, 202, 196)}, {"Faded teal", rgb(72, 118, 120)}};

static const NamedColour lookDye[12] = {
  {"Ink", rgb(38, 40, 46)}, {"Graphite", rgb(82, 84, 88)}, {"Off-white", rgb(226, 220, 206)}, {"Sage", rgb(128, 138, 120)},
  {"Olive", rgb(86, 86, 64)}, {"Indigo", rgb(62, 67, 82)}, {"Sky", rgb(144, 164, 180)}, {"Sand", rgb(188, 166, 130)},
  {"Rust", rgb(162, 84, 50)}, {"Ochre", rgb(196, 148, 62)}, {"Burgundy", rgb(108, 44, 52)}, {"Dusty rose", rgb(190, 130, 126)}};

static const NamedColour& lookNamedColour(int slot, int v) {
  int i = std::clamp(v, 0, lookSlot(slot).count - 1);
  return slot == LS_SKIN ? lookSkin[i] : slot == LS_HAIRCOL ? lookHair[i] : lookDye[i];
}

uint32_t lookColour(int slot, int v) { return lookSlot(slot).colour ? lookNamedColour(slot, v).rgb : rgb(255, 255, 255); }

const char* lookOption(int slot, int v) {
  static const char* const body[] = {"Broad", "Slender"};
  static const char* const hair[] = {"Bald", "Buzz cut", "Short", "Curly", "Afro", "Bob", "Long", "Ponytail", "Bun", "Braids"};
  static const char* const face[] = {"Clean", "Freckles", "Stubble", "Moustache", "Short beard", "Full beard"};
  static const char* const top[] = {"T-shirt", "Hoodie", "Shirt", "Denim jacket", "Rain jacket", "Knit jumper", "Tank top", "Puffer"};
  static const char* const legs[] = {"Jeans", "Chinos", "Cargo trousers", "Joggers", "Shorts", "Leggings"};
  static const char* const shoes[] = {"Sneakers", "High-tops", "Skate shoes", "Boots", "Runners"};
  static const char* const hat[] = {"None", "Beanie", "Cap", "Bucket hat", "Helmet", "Headband", "Headphones"};
  static const char* const eyewear[] = {"None", "Glasses", "Round glasses", "Sunglasses"};
  static const char* const bag[] = {"None", "Tote", "Backpack", "Messenger", "Fanny pack"};
  const LookSlot& s = lookSlot(slot);
  if (s.colour) return lookNamedColour(slot, v).name;
  int i = std::clamp(v, 0, s.count - 1);
  switch (slot) {
    case LS_BODY: return body[i];
    case LS_HAIR: return hair[i];
    case LS_FACE: return face[i];
    case LS_TOP: return top[i];
    case LS_LEGS: return legs[i];
    case LS_SHOES: return shoes[i];
    case LS_HAT: return hat[i];
    case LS_EYEWEAR: return eyewear[i];
    default: return bag[i];
  }
}

template <int N> static uint8_t lookPick(Rng& r, const uint8_t (&choices)[N]) { return choices[r.i(N)]; }

Look lookRandom(uint32_t seed) {
  Rng r{hash2((int)seed, 4711)};
  for (int i = 0; i < 4; i++) r.f();
  Look k{};
  k.v[LS_BODY] = r.f() < .5f;
  k.v[LS_SKIN] = lookPick(r, {0, 1, 1, 1, 2, 2, 2, 3, 3, 4, 5, 6, 7});
  bool slender = k.v[LS_BODY], dark = k.v[LS_SKIN] >= 5;
  k.v[LS_HAIR] = slender ? (dark ? lookPick(r, {3, 4, 5, 8, 9, 9}) : lookPick(r, {2, 3, 5, 5, 6, 6, 7, 7, 8, 9}))
                         : (dark ? lookPick(r, {0, 1, 1, 2, 4, 9}) : lookPick(r, {0, 1, 2, 2, 2, 2, 3, 3, 8}));
  k.v[LS_HAIRCOL] = dark ? lookPick(r, {0, 0, 0, 1}) : k.v[LS_SKIN] >= 3 ? lookPick(r, {0, 0, 1, 1, 2, 7}) : lookPick(r, {1, 2, 2, 3, 4, 4, 5, 5, 6, 7, 8, 9});
  k.v[LS_FACE] = slender ? lookPick(r, {0, 0, 0, 0, 1}) : lookPick(r, {0, 0, 1, 2, 2, 3, 4, 4, 5});
  k.v[LS_TOP] = lookPick(r, {0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6});
  k.v[LS_TOPCOL] = k.v[LS_TOP] == 3 ? lookPick(r, {5, 5, 6, 0}) : (uint8_t)r.i(12);
  k.v[LS_LEGS] = slender ? lookPick(r, {0, 0, 0, 1, 1, 2, 3, 4, 5, 5}) : lookPick(r, {0, 0, 0, 1, 1, 2, 2, 3, 4});
  k.v[LS_LEGSCOL] = k.v[LS_LEGS] == 0 ? lookPick(r, {5, 5, 0, 1, 6}) : k.v[LS_LEGS] == 5 ? lookPick(r, {0, 0, 1, 10}) : lookPick(r, {0, 1, 4, 7, 7, 3});
  k.v[LS_SHOES] = (uint8_t)r.i(5);
  k.v[LS_SHOESCOL] = k.v[LS_SHOES] == 3 ? lookPick(r, {0, 0, 8, 1}) : lookPick(r, {0, 2, 2, 2, 1, 3, 10});
  k.v[LS_HAT] = lookPick(r, {0, 0, 0, 0, 0, 0, 1, 1, 2, 3, 5, 6, 6});
  k.v[LS_HATCOL] = (uint8_t)r.i(12);
  k.v[LS_EYEWEAR] = lookPick(r, {0, 0, 0, 0, 1, 2, 3});
  k.v[LS_BAG] = lookPick(r, {0, 0, 1, 1, 2, 2, 3, 4});
  k.v[LS_BAGCOL] = lookPick(r, {0, 0, 2, 4, 7, 8, 9});
  return k;
}

void lookSave() { plSave("look.bin", &gLook, sizeof gLook); }

void lookLoad() {
  std::vector<uint8_t> bytes;
  if (!plLoad("look.bin", bytes) || bytes.size() != sizeof(Look)) return;
  for (int s = 0; s < LS_COUNT; s++)
    if (bytes[s] >= lookSlot(s).count) return;
  memcpy(&gLook, bytes.data(), sizeof(Look));
}

v3 lookSpot() {
  v3 p = gPl.mode == MD_VEHICLE ? gPl.p + yawRight(gPl.yaw) * 2.4f : gPl.p;
  p.y = mapGround(p.x, p.z, p.y + .5f);
  return p;
}

void lookCam(float, float orbit, float zoom) {
  float z = smoothstep(0, 1, zoom), focus = lerp(.93f, 1.59f, z) * (gLook.v[LS_BODY] == 1 ? .945f : 1), distance = lerp(3.9f, 1.05f, z), aspect = (float)gW / std::max(1, gH);
  gCam.fov = .55f;
  v3 back = yawFwd(gPl.yaw + orbit), centre = lookSpot() + v3{0, focus, 0}, right = cross(v3{0, 1, 0}, back);
  v3 shift = right * (distance * tanf(gCam.fov * .5f) * aspect * .30f);
  gCam.eye = centre + back * distance + v3{0, lerp(.22f, .03f, z), 0} + shift;
  gCam.at = centre + shift;
}

static v3 pyHip(const PyJ& J, int s) { return mulP(J.m[PP_PELVIS], {s ? .088f : -.088f, -.02f, 0}); }

static void pyHands(PyJ& J, v3 left, v3 right) {
  pyArmIK(J, 0, left, {-.8f, -1, .3f});
  pyArmIK(J, 1, right, {.8f, -1, .3f});
}

static void pySportPose(PyJ& J, int pose, float ph, float amount) {
  float sway = sinf(ph), slow = sinf(gTime * 1.3f), a = saturate(amount), rest[2] = {.1f, .1f}, wide[2] = {.2f, .2f}, bent[2] = {.4f, .4f};
  J.grip = true;
  switch (pose) {
    case PERSON_KITE_FLYING: {
      m4 P = translate({0, .885f, .06f + .05f * a}) * rotX(.10f + .16f * a);
      pyUpper(J, P, .10f * sway, .04f, 0, .08f * sway, .26f, rest, wide, bent);
      pyHands(J, {-.20f, 1.42f + .08f * sway, -.36f}, {.20f, 1.42f - .08f * sway, -.36f});
      pyLegIK(J, 0, pyHip(J, 0), {-.15f, .08f, -.24f}, {-.2f, 0, -1}, -.15f, 0);
      pyLegIK(J, 1, pyHip(J, 1), {.16f, .08f, .13f}, {.3f, 0, -1}, .45f, 0);
      return;
    }
    case PERSON_KITE_LANDBOARD: {
      float back = .22f + .42f * a;
      m4 P = translate({-.10f - .34f * a, .80f - .10f * a + .012f * sway, 0}) * rotZ(-back) * rotY(.55f);
      pyUpper(J, P, .25f, .05f, back * .35f, .35f, .02f, rest, wide, bent);
      v3 bar = mulP(J.m[PP_TORSO], {.04f, .42f + .02f * slow, -.46f}), along = norm(mulD(J.m[PP_TORSO], {1, .12f * sway, 0}));
      pyHands(J, bar - along * .17f, bar + along * .17f);
      pyLegIK(J, 0, pyHip(J, 0), {0, .20f, -.33f}, {.8f, .1f, -.8f}, .95f, 0);
      pyLegIK(J, 1, pyHip(J, 1), {0, .20f, .33f}, {.8f, .1f, .5f}, 1.75f, 0);
      return;
    }
    case PERSON_PARAGLIDE_SEAT: {
      m4 P = translate({0, .62f, .12f}) * rotX(.34f);
      pyUpper(J, P, .05f * sway, -.12f, 0, .15f * slow, -.02f, rest, wide, bent);
      pyHands(J, {-.31f, 1.36f - .30f * a * std::max(0.f, sway), -.02f}, {.31f, 1.36f - .30f * a * std::max(0.f, -sway), -.02f});
      for (int s = 0; s < 2; s++) pyLegIK(J, s, pyHip(J, s), {s ? .11f : -.11f, .30f + .015f * slow * (s ? 1 : -1), -.58f}, {s ? .1f : -.1f, 1, -.5f}, 0, .15f);
      return;
    }
    case PERSON_WINDSKATE: {
      float lean = .10f + .22f * a;
      m4 P = translate({-.08f - .12f * a, .86f + .01f * sway, 0}) * rotZ(-lean) * rotY(.75f);
      pyUpper(J, P, .1f, .02f, lean * .4f, .4f, .02f, rest, wide, bent);
      v3 boom = mulP(J.m[PP_TORSO], {.06f, .56f + .02f * slow, -.42f}), along = norm(mulD(J.m[PP_TORSO], {1, .25f, 0}));
      pyHands(J, boom - along * .24f, boom + along * .20f);
      pyLegIK(J, 0, pyHip(J, 0), {0, .19f, -.27f}, {.8f, 0, -.7f}, 1.0f, 0);
      pyLegIK(J, 1, pyHip(J, 1), {0, .19f, .27f}, {.8f, 0, .3f}, 1.65f, 0);
      return;
    }
    case PERSON_LAND_YACHT: {
      m4 P = translate({0, .36f, .30f}) * rotX(.72f);
      pyUpper(J, P, 0, -.10f, 0, .12f * slow, -.42f, rest, wide, bent);
      pyHands(J, {-.16f, .62f, -.16f}, {.16f, .62f + .03f * sway, -.16f});
      for (int s = 0; s < 2; s++) pyLegIK(J, s, pyHip(J, s), {s ? .15f : -.15f, .36f, -.50f}, {s ? .15f : -.15f, 1, -.2f}, 0, .35f);
      return;
    }
    case PERSON_ROLLER_SKATE: {
      J.grip = false;
      float low = .06f + .10f * a, drive = lerp(.35f, 1, a);
      m4 P = translate({.07f * sway * drive, .945f - low, .06f}) * rotY(-.10f * sway) * rotX(-.30f - .22f * a) * rotZ(-.06f * sway);
      float swing[2] = {.25f - .75f * sway * drive, .25f + .75f * sway * drive}, out[2] = {.30f, .30f}, elbow[2] = {.75f, .75f};
      pyUpper(J, P, .20f * sway, -.10f, .05f * sway, -.05f * sway, .42f, swing, out, elbow);
      for (int s = 0; s < 2; s++) {
        float d = s ? 1.f : -1.f, push = std::max(0.f, -d * sway) * drive, lift = std::max(0.f, -d * cosf(ph)) * push;
        pyLegIK(J, s, pyHip(J, s), {d * (.09f + .24f * push), .18f + .16f * lift, -.06f + .34f * push}, {d * .15f, 0, -1}, d * (.10f + .45f * push), -.25f * push);
      }
      return;
    }
    default: {
      J.grip = false;
      float wind = smoothstep(0, .45f, a) * (1 - smoothstep(.45f, .70f, a)), release = smoothstep(.45f, .72f, a) * (1 - .6f * smoothstep(.85f, 1, a));
      m4 P = translate({0, .88f, -.05f * release}) * rotY(-.55f * wind + .30f * release) * rotX(-.10f);
      pyUpper(J, P, -.55f * wind + .35f * release, -.05f, 0, .8f * wind - .4f * release, .08f, rest, wide, bent);
      v3 hold = lerp(v3{.20f, 1.05f, -.30f}, v3{-.36f, 1.12f, -.16f}, wind);
      pyArmIK(J, 1, lerp(hold, v3{.34f, 1.32f, -.52f}, release), {.8f, -.6f, .2f});
      pyArmIK(J, 0, {-.30f, 1.0f, .02f}, {-.8f, -1, .4f});
      pyLegIK(J, 0, pyHip(J, 0), {-.13f, .08f, .16f}, {-.2f, 0, -1}, -.35f, 0);
      pyLegIK(J, 1, pyHip(J, 1), {.13f, .08f, -.24f}, {.1f, 0, -1}, .05f, 0);
    }
  }
}

void playerPose(const m4& root, int pose, float phase, float amount) {
  PyJ joints;
  PyX x;
  pyInitMeshes();
  pyHY = pyHP = 0;
  pyPose(joints, std::clamp(pose, 0, PERSON_POSE_COUNT - 1), phase, amount, x);
  pyDrawMe(root, joints);
}
