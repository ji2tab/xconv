// qso_xc.cpp - see qso_xc.h. GPL v3 or later; see ../NOTICE.md.
//
// 1. source 9 bytes -> FEC -> mbe_parms (mbelib's own decoder, no synthesis; same
//    repeat / mute / reset rules as mbe_processAmbe24x0Dataf)
// 2. mbe_parms -> IMBE_PARAM on the target's own pitch / harmonic grid
// 3. encode_ambe() -> b[] -> the existing packing + Golay stages
// The mapping (nearest pitch code, log interpolation of the output-equivalent amplitude,
// V/UV by nearest harmonic then the energy-weighted nearest codebook row) is the one of
// the author's own reference implementation.
#include "qso_xc.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "qso_hooks.h"
#include "dstar_pitch.h"

namespace {

// Standard silence frames of the two systems.
const uint8_t kSil2400[9] = {0x9e, 0x8d, 0x32, 0x88, 0x26, 0x1a, 0x3f, 0x61, 0xe8};
const uint8_t kSil2450[9] = {0xb9, 0xe8, 0x81, 0x52, 0x61, 0x73, 0x00, 0x2a, 0x6b};
const float kTwoPi = 6.283185307179586f;

float tgt_f0(int mode, int b0) {
  return mode == QSO_XC_2400 ? powf(2.0f, -DSTAR_F0_C0 - DSTAR_F0_C1 * ((float)b0 + 0.5f)) : qso_w0_table()[b0];
}
int tgt_L(int mode, int b0) { return mode == QSO_XC_2400 ? DSTAR_L(b0) : (int)qso_L_table()[b0]; }

// Scalars (defaults, then overridable through qso_xc_set_param for tuning runs).
struct Tune {
  // 2400 receivers: gamma = scale * Dg[b2] + pred * prev gamma with scale = 2 (1 - pred), which keeps the
  // steady state of the module's own 0.5 recursion (2 Dg). 2450: the same rule; 0.5 = the standard recursion.
  float pred[2];       // [QSO_XC_2400], [QSO_XC_2450]
  float smooth[2];     // per target mode: gain smoothing weight, 0 = off
  // output level of 2450 amplitudes relative to 2400 ones (dB)
  float lvl, uv, tiltv, tiltu, pit;  // constant, unvoiced, dB/kHz voiced / unvoiced (re 1 kHz), dB/octave of pitch (re 125 Hz)
  float lock_scale;    // 1 = scale 2(1-pred), 0 = scale 1 (diagnostic only)
};
// Default values.
const Tune kDefault = {{0.0f, 0.5f}, {0.0f, 0.0f}, 3.65f, -2.0f, -1.0f, 0.0f, 3.5f, 1.0f};
float gscale(const Tune &u, int mode) { return u.lock_scale != 0 ? 2.0f * (1.0f - u.pred[mode]) : 1.0f; }

// Gain in dB from mbe_parms.Ml to the output amplitude, at harmonic frequency fh (Hz). 2400: the decoder's
// own class / pitch levels and output gain (2400 pitch header). 2450: the scalars above. The 0.2046/sqrt(w0)
// unvoiced factor is already inside Ml.
float out_gain_db(const Tune &u, int mode, int v, float f0, float fh) {
  float oct = log2f(f0 * 8000.0f / DSTAR_DEC_PITCH_REF_HZ);
  if (mode == QSO_XC_2450) return u.lvl + u.pit * oct + (v ? u.tiltv : u.tiltu) * (fh / 1000.0f - 1.0f) + (v ? 0 : u.uv);
  return DSTAR_OUT_GAIN_DB + (v ? DSTAR_DEC_VOICED_DB : DSTAR_DEC_UNVOICED_DB) + DSTAR_DEC_PITCH_DB_PER_OCT * oct;
}
float out_gain_l2(const Tune &u, int mode, int v, float f0, int l) { return out_gain_db(u, mode, v, f0, l * f0 * 8000.0f) / 6.0205999f; }

struct Stream { mbe_parms cur, prev, dummy; void init() { mbe_initMbeParms(&cur, &prev, &dummy); } };

enum Kind { kSpeech = 0, kTone = 1, kSilence = 2 };

// One frame -> mbe_parms in s.cur (state advanced exactly as the module's decoder does, synthesis skipped).
Kind decode_params(const Tune &u, Stream &s, int mode, const uint8_t *in9) {
  char d[49];
  int errs = qso_unpack(in9, mode == QSO_XC_2400, d), bad;
  bool six = d[0] && d[1] && d[2] && d[3] && d[4] && d[5];
  if (six) {  // tone frame: not converted, sent on as silence (never handed to mbelib: its tone branch prints)
    s.init();
    return kTone;
  }
  bad = mode == QSO_XC_2400 ? mbe_decodeAmbe2400Parms(d, &s.cur, &s.prev) : mbe_decodeAmbe2450Parms(d, &s.cur, &s.prev);
  if (!bad) {
    // mbelib's 0.5 recursion -> the configured one. gamma only moves the mean of log2Ml (the prediction's own
    // mean is removed), so a common shift is exact.
    float g = gscale(u, mode) * (s.cur.gamma - 0.5f * s.prev.gamma) + u.pred[mode] * s.prev.gamma, dg = g - s.cur.gamma;
    if (dg != 0) {
      float m = expf(0.693f * dg);
      s.cur.gamma = g;
      for (int l = 1; l <= s.cur.L; l++) { s.cur.log2Ml[l] += dg; s.cur.Ml[l] *= m; }
    }
  }
  if (bad) { s.init(); return kSilence; }  // erasure: the module's decoder plays silence and resets
  if (errs > 3) {
    mbe_useLastMbeParms(&s.cur, &s.prev);
    if (++s.cur.repeat > 3) { s.init(); return kSilence; }
  } else {
    s.cur.repeat = 0;
  }
  bool sil = false;
  if (mode == QSO_XC_2450) {
    int b0 = (d[0] << 6) | (d[1] << 5) | (d[2] << 4) | (d[3] << 3) | (d[37] << 2) | (d[38] << 1) | d[39];
    sil = b0 == 124 || b0 == 125;
  } else {
    sil = !memcmp(in9, kSil2400, 9);
  }
  mbe_moveMbeParms(&s.cur, &s.prev);
  return sil ? kSilence : kSpeech;
}

}  // namespace

struct qso_xc {
  int src, dst, kind, smooth;
  Tune u;
  Stream in, enc;        // enc: the encoder's model of the receiver (cur_mp / prev_mp)
  float gain_state;      // encode_ambe's 2400 gain smoothing state, kept in "k = 0" units
  IMBE_PARAM ip;
  qso_xc_dump dump;
};

static void emit_special(qso_xc *t, Kind kind, uint8_t out[9]) {
  memcpy(out, t->dst == QSO_XC_2450 ? kSil2450 : kSil2400, 9);
  // keep the receiver model in step: it decodes the frame just emitted (after a tone it starts over)
  if (kind == kTone) t->enc.init(); else decode_params(t->u, t->enc, t->dst, out);
  t->gain_state = -99.0f;
}

static void emit_speech(qso_xc *t, uint8_t out[9]) {
  const mbe_parms &s = t->in.cur;
  IMBE_PARAM &ip = t->ip;
  qso_xc_dump &D = t->dump;
  const bool ds = t->dst == QSO_XC_2400;
  const float f0s = s.w0 / kTwoPi;
  const int Ls = s.L;
  memset(&ip, 0, sizeof ip);
  memset(&D, 0, sizeof D);

  // pitch: nearest code of the target (clamps at the ends of its range); L follows
  int b0 = 0;
  float be = 1e9f;
  for (int i = 0; i < 120; i++) {
    float e = fabsf(log2f(tgt_f0(t->dst, i)) - log2f(f0s));
    if (e < be) { be = e; b0 = i; }
  }
  const float f0t = tgt_f0(t->dst, b0);
  const int Lt = tgt_L(t->dst, b0);

  // amplitudes: source output-equivalent log2 amplitude, interpolated in frequency (ends held, as the reference implementation)
  float ls[58], lt[58];
  for (int l = 1; l <= Ls; l++) {
    // log2Ml, not log2f(Ml): mbelib's exp(0.693 x) and the unvoiced factor
    float a = s.log2Ml[l] * (0.693f / 0.6931471805599453f);
    if (!s.Vl[l]) a += log2f(0.2046f / sqrtf(s.w0));
    ls[l] = a + out_gain_l2(t->u, t->src, s.Vl[l], f0s, l);
    D.src_A[l] = exp2f(ls[l]); D.src_V[l] = s.Vl[l];
  }
  float lmax = -1e9f;
  int Vdes[58];
  for (int l = 1; l <= Lt; l++) {
    float x = (float)l * f0t / f0s;
    int k = (int)x;
    lt[l] = x <= 1 ? ls[1] : (k >= Ls ? ls[Ls] : ls[k] + (x - k) * (ls[k + 1] - ls[k]));
    if (lt[l] > lmax) lmax = lt[l];
    int kn = (int)lrintf(x);
    if (kn < 1) kn = 1;
    if (kn > Ls) kn = Ls;
    Vdes[l] = s.Vl[kn];
    D.want_A[l] = exp2f(lt[l]);
  }
  // V/UV: the target's codebook row nearest to Vdes (energy weighted); handing encode_ambe that row's own
  // pattern makes its search return it and codes each amplitude with the V/UV the receiver will use
  const int (*vt)[8] = ds ? qso_vuv_dstar() : qso_vuv_dmr();
  // rows 17+ of the 2450 table repeat row 16 (encode_ambe searches 17): same search range here
  int row = 0;
  float verr = 1e30f;
  for (int n = 0; n < (ds ? 16 : 17); n++) {
    float e = 0;
    for (int l = 1; l <= Lt; l++)
      if (vt[n][(int)((float)l * 16.0f * f0t)] != Vdes[l]) e += exp2f(2 * (lt[l] - lmax));
    if (e < verr) { verr = e; row = n; }
  }
  // target mbe amplitude = output amplitude / target decoder gain; scaled by 2^k into the 16-bit sa[]
  float lm[58], mmax = -1e9f;
  for (int l = 1; l <= Lt; l++) {
    int v = vt[row][(int)((float)l * 16.0f * f0t)];
    ip.v_uv_dsn[l - 1] = v;
    lm[l] = lt[l] - out_gain_l2(t->u, t->dst, v, f0t, l);
    if (lm[l] > mmax) mmax = lm[l];
    D.tgt_V[l] = v;
  }
  const float k = floorf(14.0f - mmax);  // max sa in (8192, 16384]
  for (int l = 1; l <= Lt; l++) {
    float a = lrintf(exp2f(lm[l] + k));
    ip.sa[l - 1] = (short)(a < 1 ? 1 : a);
    D.sa[l] = ip.sa[l - 1];
  }
  ip.num_harms = Lt;
  if (ds) {
    ip.ref_pitch = (short)lrintf(256.0f / f0t);
  } else {  // centre of the b0_lookup cells of this code: encode_ambe returns exactly b0, L agrees at once
    int n, lo = -1, hi = -1;
    const short *bl = qso_b0_lookup(&n);
    for (int i = 0; i < n; i++) if (bl[i] == b0) { if (lo < 0) lo = i; hi = i; }
    ip.ref_pitch = (short)((((lo + hi) / 2) + 159) << 5);
  }
  ip.fund_freq = 0;

  int b[9];
  const float pred = t->u.pred[t->dst], scale = gscale(t->u, t->dst), sm = t->smooth ? t->u.smooth[t->dst] : 0;
  float gs = t->gain_state > -98.0f ? t->gain_state + k : -99.0f;
  encode_ambe(&ip, b, &t->enc.cur, &t->enc.prev, ds, k, sm > 0 ? &gs : nullptr, true, pred, scale, sm);
  if (sm > 0) t->gain_state = gs - k;

  memset(out, 0, 9);
  if (ds) {
    qso_pack_2400x1200(b, out);
  } else {
    uint8_t a7[9] = {0};
    qso_bits_2450(b, a7);
    qso_fec_2450x1150(a7, out);
  }

  const mbe_parms &r = t->enc.prev;  // what the receiver model decoded
  D.src_f0 = f0s; D.tgt_f0 = r.w0 / kTwoPi; D.src_L = Ls; D.tgt_L = Lt; D.k = k;
  D.src_gamma = s.gamma; D.tgt_gamma = r.gamma;
  memcpy(D.b, b, sizeof b);
  for (int l = 1; l <= r.L; l++) D.got_A[l] = r.Ml[l] * exp2f(out_gain_l2(t->u, t->dst, r.Vl[l], D.tgt_f0, l));
}

extern "C" {
qso_xc *qso_xc_init(qso_xc_mode src, qso_xc_mode dst) {
  if (src == dst || (src != QSO_XC_2450 && src != QSO_XC_2400) || (dst != QSO_XC_2450 && dst != QSO_XC_2400)) return nullptr;
  qso_xc *t = (qso_xc *)calloc(1, sizeof(qso_xc));
  if (!t) return nullptr;
  t->src = src; t->dst = dst; t->smooth = 1; t->u = kDefault;
  qso_xc_reset(t);
  return t;
}
void qso_xc_reset(qso_xc *t) { t->in.init(); t->enc.init(); t->gain_state = -99.0f; t->kind = kSilence; }
void qso_xc_free(qso_xc *t) { free(t); }
void qso_xc_set_smooth(qso_xc *t, int on) { t->smooth = on; }
int qso_xc_set_param(qso_xc *t, const char *name, float v) {
  Tune &u = t->u;
  struct { const char *n; float *p; } tab[] = {
      {"pred_2400", &u.pred[0]}, {"pred_2450", &u.pred[1]}, {"smooth_2400", &u.smooth[0]}, {"smooth_2450", &u.smooth[1]},
      {"lvl", &u.lvl}, {"uv", &u.uv}, {"tiltv", &u.tiltv}, {"tiltu", &u.tiltu}, {"pit", &u.pit}, {"lock", &u.lock_scale}};
  for (auto &e : tab) if (!strcmp(e.n, name)) { *e.p = v; return 0; }
  return -1;
}
int qso_xc_last_kind(const qso_xc *t) { return t->kind; }
const qso_xc_dump *qso_xc_last_dump(const qso_xc *t) { return &t->dump; }
int qso_xc_frame(qso_xc *t, const uint8_t in9[9], uint8_t out9[9]) {
  Kind k = decode_params(t->u, t->in, t->src, in9);
  t->kind = k;
  if (k == kSpeech) emit_speech(t, out9); else emit_special(t, k, out9);
  return 0;
}
}
