#pragma once
// Random Pulse DJ table - spatial effects for the 26 x 73 ledmap
// RP Topeltlained, RP Kastlained (audio), RP Ussid, RP Virmalised (no audio)
#include "wled.h"
#include "esp_system.h"

#define RP_FW_VER 2
RTC_NOINIT_ATTR static uint32_t rp_magic, rp_infx, rp_mode, rp_up, rp_crashes, rp_c_fx, rp_c_mode, rp_c_up, rp_c_rr;
static uint32_t rp_boot_rr = 0;
#define RP_ENTER(n) rp_infx = (n)
#define RP_LEAVE() rp_infx = 0

namespace rpfx {

// physical layout of the 26 x 73 matrix (unfolded table, mm)
static const float VX[13] = {-301.5f,-215.5f,-129.5f,123.5f,209.5f,299.0f,381.5f,423.0f,515.5f,601.5f,843.5f,929.5f,1015.5f};
static float uTop[26], uVert[26], vRow[73];
static bool ready = false;
static const float X0 = -355.0f, XW = 1424.0f, Z0 = 43.0f, ZH = 957.0f;
static const float ASP = XW / ZH;

static void rpInit() {
  if (ready) return;
  for (int c = 0; c < 26; c++) {
    float vx = VX[c >> 1] + ((c & 1) ? 6.0f : 0.0f);
    uVert[c] = (vx - X0) / XW;
    float tx;
    if (c < 6)       tx = -(55.0f + ((5 - c) * 8 + 3.5f) * 6.383f);
    else if (c < 20) tx = 657.0f - ((19 - c) * 7 + 3.0f) * 6.452f;
    else             tx = 714.0f + 55.0f + ((c - 20) * 8 + 3.5f) * 6.383f;
    uTop[c] = (tx - X0) / XW;
  }
  for (int r = 0; r < 73; r++) {
    float z = (r < 8) ? 1000.0f : 43.0f + (72 - r) * 12.5f;
    vRow[r] = (z - Z0) / ZH;
  }
  ready = true;
}

static inline float rpU(int c, int r) { c = constrain(c, 0, 25); return (r < 8) ? uTop[c] : uVert[c]; }
static inline float rpV(int r) { r = constrain(r, 0, 72); return vRow[r]; }

static inline uint32_t palc(uint8_t idx, float e) {
  if (e <= 0.0f) return 0;
  if (e > 1.0f) e = 1.0f;
  CRGB c = ColorFromPalette(SEGPALETTE, idx, 255, LINEARBLEND);
  if (!(e > 0.0f)) return 0;
  return color_fade(RGBW32(c.r, c.g, c.b, 0), (uint8_t)(int)(e * 255.0f));
}

static inline float stepDt() {
  uint32_t now = strip.now;
  uint32_t last = SEGENV.step;
  SEGENV.step = now;
  if (last == 0 || now < last) return 0.02f;
  float dt = (now - last) / 1000.0f;
  return dt > 0.05f ? 0.05f : dt;
}

static um_data_t* audio() {
  um_data_t *um_data;
  if (!UsermodManager::getUMData(&um_data, USERMOD_ID_AUDIOREACTIVE)) um_data = simulateSound(SEGMENT.soundSim);
  return um_data;
}

struct Wave { float cx, cy, r, m, wd; uint8_t h; uint8_t on; };
#define RP_WAVES 14
struct WaveState { float t; uint32_t lastPeak; uint32_t lastHat; uint16_t k; uint8_t prevPeak; Wave w[RP_WAVES]; };

static void spawn(WaveState *s, const Wave &n) {
  int slot = 0; float maxr = -1;
  for (int i = 0; i < RP_WAVES; i++) { if (!s->w[i].on) { slot = i; maxr = -2; break; } if (s->w[i].r > maxr) { maxr = s->w[i].r; slot = i; } }
  s->w[slot] = n; s->w[slot].on = 1;
}

static bool peakEdge(WaveState *s, um_data_t *ud) {
  uint8_t pk = *(uint8_t*)ud->u_data[3];
  bool edge = pk && !s->prevPeak && (strip.now - s->lastPeak > 120);
  s->prevPeak = pk;
  if (edge) s->lastPeak = strip.now;
  return edge;
}

} // namespace rpfx

// ---------------------------------------------------------------- RP Topeltlained
static uint16_t mode_rp_topelt_impl(void) {
  using namespace rpfx;
  if (!strip.isMatrix || !SEGMENT.is2D()) { SEGMENT.fill(BLACK); return FRAMETIME; }
  rpInit();
  if (!SEGENV.allocateData(sizeof(WaveState))) return FRAMETIME;
  WaveState *s = reinterpret_cast<WaveState*>(SEGENV.data);
  if (SEGENV.call == 0) memset(s, 0, sizeof(WaveState));
  float dt = stepDt();
  um_data_t *ud = audio();
  if (peakEdge(s, ud)) {
    s->k++;
    static const float CX[3] = {0.15f, 0.85f, 0.5f};
    Wave n; n.cx = CX[s->k % 3]; n.cy = 0.3f + random8() / 255.0f * 0.35f; n.r = 0; n.m = 1; n.wd = 0; n.h = (uint8_t)((s->k * 61) & 255); n.on = 1;
    spawn(s, n);
  }
  const float sp = 0.5f + SEGMENT.speed / 250.0f, wd = 0.03f + SEGMENT.intensity / 255.0f * 0.07f, wd2 = wd * wd;
  for (int i = 0; i < RP_WAVES; i++) if (s->w[i].on) { s->w[i].r += dt * sp; if (s->w[i].r >= 2.2f) s->w[i].on = 0; }
  SEGMENT.fill(BLACK);
  const int cols = SEGMENT.virtualWidth(), rows = SEGMENT.virtualHeight();
  for (int y = 0; y < rows; y++) {
    const int ar = y + SEGMENT.startY; const float v = rpV(ar);
    for (int x = 0; x < cols; x++) {
      const float u = rpU(x + SEGMENT.start, ar);
      uint32_t acc = 0;
      for (int i = 0; i < RP_WAVES; i++) {
        const Wave &w = s->w[i]; if (!w.on) continue;
        const float d = hypotf((u - w.cx) * ASP, v - w.cy) - w.r;
        if (fabsf(d) > wd * 3.0f) continue;
        const float e = expf(-(d * d) / wd2) * (1.0f - w.r / 2.2f);
        if (e > 0.02f) acc = color_add(acc, palc((uint8_t)(w.h + (int)(v * 50.0f)), e));
      }
      if (acc) SEGMENT.setPixelColorXY(x, y, acc);
    }
  }
  return FRAMETIME;
}
static uint16_t mode_rp_topelt(void) { RP_ENTER(1); uint16_t r = mode_rp_topelt_impl(); RP_LEAVE(); return r; }
static const char _data_RP_TOPELT[] PROGMEM = "RP Topeltlained@Kiirus,Laius;;!;2v;sx=150,ix=160,pal=6";

// ---------------------------------------------------------------- RP Kastlained
static uint16_t mode_rp_kast_impl(void) {
  using namespace rpfx;
  if (!strip.isMatrix || !SEGMENT.is2D()) { SEGMENT.fill(BLACK); return FRAMETIME; }
  rpInit();
  if (!SEGENV.allocateData(sizeof(WaveState))) return FRAMETIME;
  WaveState *s = reinterpret_cast<WaveState*>(SEGENV.data);
  if (SEGENV.call == 0) memset(s, 0, sizeof(WaveState));
  float dt = stepDt();
  um_data_t *ud = audio();
  uint8_t *fft = (uint8_t*)ud->u_data[2];
  if (peakEdge(s, ud)) { Wave n; n.cx = 0.5f; n.cy = 0.5f; n.r = 0; n.m = 1.0f; n.wd = 0.05f; n.h = random8(); n.on = 1; spawn(s, n); }
  if (fft[14] > 140 && strip.now - s->lastHat > 120) { s->lastHat = strip.now; Wave n; n.cx = 0.5f; n.cy = 0.5f; n.r = 0; n.m = 0.45f; n.wd = 0.015f; n.h = 200; n.on = 1; spawn(s, n); }
  const float sp = 0.45f + SEGMENT.speed / 300.0f, zk = 1.0f + SEGMENT.intensity / 255.0f;
  for (int i = 0; i < RP_WAVES; i++) if (s->w[i].on) { s->w[i].r += dt * sp; if (s->w[i].r >= 1.6f) s->w[i].on = 0; }
  SEGMENT.fill(BLACK);
  const int cols = SEGMENT.virtualWidth(), rows = SEGMENT.virtualHeight();
  for (int y = 0; y < rows; y++) {
    const int ar = y + SEGMENT.startY; const float dz = fabsf(rpV(ar) - 0.5f) * zk;
    for (int x = 0; x < cols; x++) {
      const float dx = fabsf(rpU(x + SEGMENT.start, ar) - 0.5f) * ASP;
      const float q = dx > dz ? dx : dz;
      uint32_t acc = 0;
      for (int i = 0; i < RP_WAVES; i++) {
        const Wave &w = s->w[i]; if (!w.on) continue;
        const float d = q - w.r;
        if (fabsf(d) > w.wd * 3.0f) continue;
        const float e = expf(-(d * d) / (w.wd * w.wd)) * w.m * (1.0f - w.r / 1.6f);
        if (e > 0.02f) acc = color_add(acc, palc((uint8_t)(w.h + (int)(q * 120.0f)), e));
      }
      if (acc) SEGMENT.setPixelColorXY(x, y, acc);
    }
  }
  return FRAMETIME;
}
static uint16_t mode_rp_kast(void) { RP_ENTER(2); uint16_t r = mode_rp_kast_impl(); RP_LEAVE(); return r; }
static const char _data_RP_KAST[] PROGMEM = "RP Kastlained@Kiirus,Korgus;;!;2v;sx=150,ix=120,pal=56";

// ---------------------------------------------------------------- RP Ussid
struct RPSnake { float t; };
static uint16_t mode_rp_ussid_impl(void) {
  using namespace rpfx;
  if (!strip.isMatrix || !SEGMENT.is2D()) { SEGMENT.fill(BLACK); return FRAMETIME; }
  rpInit();
  if (!SEGENV.allocateData(sizeof(RPSnake))) return FRAMETIME;
  RPSnake *s = reinterpret_cast<RPSnake*>(SEGENV.data);
  if (SEGENV.call == 0) { s->t = 0; SEGMENT.fill(BLACK); }
  float dt = stepDt();
  s->t += dt * (0.35f + SEGMENT.speed / 170.0f);
  const float T = s->t;
  SEGMENT.fadeToBlackBy(22);
  const int k = 3 + SEGMENT.intensity / 64;
  const int cols = SEGMENT.virtualWidth(), rows = SEGMENT.virtualHeight();
  for (int i = 0; i < k; i++) {
    const float ph = i * 2.1f;
    const float hx = 0.5f + 0.46f * sinf(T * (0.9f + i * 0.23f) + ph);
    const float hz = 0.5f + 0.42f * sinf(T * (1.3f + i * 0.17f) + ph * 1.7f);
    const uint8_t hue = (uint8_t)((int)(i * 70 + T * 10.0f) & 255);
    for (int y = 0; y < rows; y++) {
      const int ar = y + SEGMENT.startY; const float dz = rpV(ar) - hz;
      if (fabsf(dz) > 0.08f) continue;
      for (int x = 0; x < cols; x++) {
        const float dx = (rpU(x + SEGMENT.start, ar) - hx) * ASP;
        const float d = dx * dx + dz * dz;
        if (d > 0.006f) continue;
        const float e = expf(-d / 0.0012f);
        if (e > 0.03f) SEGMENT.addPixelColorXY(x, y, palc(hue, e * 0.8f));
      }
    }
  }
  return FRAMETIME;
}
static uint16_t mode_rp_ussid(void) { RP_ENTER(3); uint16_t r = mode_rp_ussid_impl(); RP_LEAVE(); return r; }
static const char _data_RP_USSID[] PROGMEM = "RP Ussid@Kiirus,Ussid;;!;2;sx=150,ix=200,pal=6";

// ---------------------------------------------------------------- RP Virmalised
static uint16_t mode_rp_virmalised_impl(void) {
  using namespace rpfx;
  if (!strip.isMatrix || !SEGMENT.is2D()) { SEGMENT.fill(BLACK); return FRAMETIME; }
  rpInit();
  if (!SEGENV.allocateData(sizeof(float))) return FRAMETIME;
  float *t = reinterpret_cast<float*>(SEGENV.data);
  if (SEGENV.call == 0) *t = 0;
  float dt = stepDt();
  *t += dt * (0.2f + SEGMENT.speed / 180.0f);
  const float T = *t, w = 0.06f + SEGMENT.intensity / 255.0f * 0.18f, w2 = w * w;
  const int cols = SEGMENT.virtualWidth(), rows = SEGMENT.virtualHeight();
  for (int x = 0; x < cols; x++) {
    for (int y = 0; y < rows; y++) {
      const int ar = y + SEGMENT.startY;
      const float X = (rpU(x + SEGMENT.start, ar) - 0.5f) * ASP, v = rpV(ar);
      const float c = 0.58f + 0.22f * sinf(X * 1.6f + T * 0.5f) + 0.09f * sinf(X * 4.3f - T * 0.9f);
      const float d = v - c;
      const float ray = 0.5f + 0.5f * sinf(X * 11.0f + T * 2.3f + sinf(X * 3.0f - T));
      float e = expf(-(d * d) / w2) * (0.35f + 0.65f * ray);
      if (d < 0.0f && d > -0.35f) e += expf(d * 6.0f) * 0.25f * ray;
      SEGMENT.setPixelColorXY(x, y, palc((uint8_t)(((int)(v * 170.0f + X * 30.0f + T * 10.0f) + 1024) & 255), e));
    }
  }
  return FRAMETIME;
}
static uint16_t mode_rp_virmalised(void) { RP_ENTER(4); uint16_t r = mode_rp_virmalised_impl(); RP_LEAVE(); return r; }
static const char _data_RP_VIRMALISED[] PROGMEM = "RP Virmalised@Kiirus,Laius;;!;2;sx=110,ix=120,pal=45";

class RPEffectsUsermod : public Usermod {
    uint32_t lastRec = 0;
  public:
    void setup() override {
      rp_boot_rr = (uint32_t)esp_reset_reason();
      if (rp_magic != 0x52503031) { rp_magic = 0x52503031; rp_crashes = 0; rp_c_fx = 0; rp_c_mode = 0; rp_c_up = 0; rp_c_rr = 0; rp_infx = 0; rp_mode = 0; rp_up = 0; }
      const uint32_t rr = rp_boot_rr;
      if (rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT || rr == ESP_RST_BROWNOUT) {
        rp_crashes++; rp_c_rr = rr; rp_c_fx = rp_infx; rp_c_mode = rp_mode; rp_c_up = rp_up;
      }
      rp_infx = 0; rp_up = 0;
      strip.addEffect(255, &mode_rp_topelt, _data_RP_TOPELT);
      strip.addEffect(255, &mode_rp_kast, _data_RP_KAST);
      strip.addEffect(255, &mode_rp_ussid, _data_RP_USSID);
      strip.addEffect(255, &mode_rp_virmalised, _data_RP_VIRMALISED);
    }
    void loop() override {
      if (millis() - lastRec < 500) return;
      lastRec = millis();
      rp_mode = strip.getMainSegment().mode;
      rp_up = millis() / 1000;
    }
    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray a = user.createNestedArray(F("RP diag"));
      char buf[96];
      snprintf(buf, sizeof(buf), "v%d boot%u kr%u fx%u m%u t%us r%u heap%u", RP_FW_VER, (unsigned)rp_boot_rr, (unsigned)rp_crashes, (unsigned)rp_c_fx, (unsigned)rp_c_mode, (unsigned)rp_c_up, (unsigned)rp_c_rr, (unsigned)ESP.getMinFreeHeap());
      a.add(buf);
    }
    uint16_t getId() override { return USERMOD_ID_UNSPECIFIED; }
};
