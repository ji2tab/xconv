// qso_xc_test.cpp - invariants of the parameter-domain transcoder. GPL v3 or later; see ../NOTICE.md.
// usage: qso_xc_test <a2450.ambe> <a2400.ambe>   (9-byte frames, an "AMBE" header is skipped)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include "qso_xc.h"
#include "qso_hooks.h"
typedef std::vector<uint8_t> Buf;
static Buf load(const char *p) {
  FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); }
  Buf b; uint8_t t[4096]; size_t n;
  while ((n = fread(t, 1, sizeof t, f)) > 0) b.insert(b.end(), t, t + n);
  fclose(f);
  if (b.size() > 4 && !memcmp(b.data(), "AMBE", 4)) b.erase(b.begin(), b.begin() + 4);
  return b;
}
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static Buf run(qso_xc *t, const Buf &in) { Buf o; uint8_t x[9]; for (size_t i = 0; i + 9 <= in.size(); i += 9) { qso_xc_frame(t, &in[i], x); o.insert(o.end(), x, x + 9); } return o; }

// receiver model in step: an independent mbelib decode of the emitted speech frames gives the same gamma / L
static void sync(const char *name, qso_xc_mode s, qso_xc_mode d, const Buf &in) {
  qso_xc *t = qso_xc_init(s, d);
  mbe_parms cur, prev, dum; mbe_initMbeParms(&cur, &prev, &dum);
  long n = 0, sp = 0; double worst = 0;
  for (size_t i = 0; i + 9 <= in.size(); i += 9, n++) {
    uint8_t x[9]; qso_xc_frame(t, &in[i], x);
    char a[49]; int e = qso_unpack(x, d == QSO_XC_2400, a);
    CHECK(e == 0, "%s frame %ld: emitted frame has %d FEC errors", name, n, e);
    int bad = d == QSO_XC_2400 ? mbe_decodeAmbe2400Parms(a, &cur, &prev) : mbe_decodeAmbe2450Parms(a, &cur, &prev);
    if (bad) { mbe_initMbeParms(&cur, &prev, &dum); continue; }
    if (d == QSO_XC_2400) {  // the transcoder's 2400 receiver: gamma = 2 Dg, no memory
      float g = 2.0f * (cur.gamma - 0.5f * prev.gamma), dg = g - cur.gamma; cur.gamma = g;
      for (int l = 1; l <= cur.L; l++) { cur.log2Ml[l] += dg; cur.Ml[l] *= expf(0.693f * dg); }
    }
    mbe_moveMbeParms(&cur, &prev);
    if (qso_xc_last_kind(t) != 0) continue;
    sp++;
    const qso_xc_dump *q = qso_xc_last_dump(t);
    double er = fabs(q->tgt_gamma - cur.gamma); if (er > worst) worst = er;
    CHECK(q->tgt_L == cur.L, "%s frame %ld: L %d vs %d", name, n, q->tgt_L, cur.L);
    for (int l = 1; l <= cur.L; l++) CHECK(q->tgt_V[l] == cur.Vl[l], "%s frame %ld: Vl[%d]", name, n, l);
  }
  CHECK(worst < 1e-3, "%s: gamma drift %g", name, worst);
  printf("%s: %ld frames (%ld speech), receiver model in step (worst gamma diff %.2g)\n", name, n, sp, worst);
  qso_xc_free(t);
}
int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "usage: qso_xc_test a2450.ambe a2400.ambe\n"); return 2; }
  Buf m = load(argv[1]), s = load(argv[2]);
  CHECK(!qso_xc_init(QSO_XC_2450, QSO_XC_2450), "src == dst accepted");
  sync("2450->2400", QSO_XC_2450, QSO_XC_2400, m); sync("2400->2450", QSO_XC_2400, QSO_XC_2450, s);
  for (int k = 0; k < 2; k++) {
    qso_xc_mode a = k ? QSO_XC_2400 : QSO_XC_2450, b = k ? QSO_XC_2450 : QSO_XC_2400; const Buf &in = k ? s : m;
    qso_xc *t = qso_xc_init(a, b); Buf o1 = run(t, in); qso_xc_reset(t); Buf o2 = run(t, in);
    CHECK(o1 == o2, "dir %d: output after reset differs", k); qso_xc_free(t);
    // two instances interleaved do not disturb each other
    qso_xc *p = qso_xc_init(a, b), *q = qso_xc_init(b, a); Buf o3; uint8_t x[9], y[9]; const Buf &oth = k ? m : s;
    for (size_t i = 0; i + 9 <= in.size(); i += 9) { qso_xc_frame(p, &in[i], x); o3.insert(o3.end(), x, x + 9); qso_xc_frame(q, &oth[i % (oth.size() / 9 * 9)], y); }
    CHECK(o3 == o1, "dir %d: interleaved instances differ", k); qso_xc_free(p); qso_xc_free(q);
    // garbage never crashes; output is always FEC-clean
    qso_xc *g = qso_xc_init(a, b); srand(1); int kinds[3] = {0, 0, 0};
    for (int i = 0; i < 20000; i++) { for (int j = 0; j < 9; j++) x[j] = rand(); qso_xc_frame(g, x, y); char c[49]; CHECK(qso_unpack(y, b == QSO_XC_2400, c) == 0, "garbage %d", i); kinds[qso_xc_last_kind(g)]++; }
    printf("garbage dir %d: 20000 frames, speech/tone/silence %d/%d/%d\n", k, kinds[0], kinds[1], kinds[2]); qso_xc_free(g);
  }
  printf(fails ? "%d FAILURES\n" : "ALL PASS\n", fails); return fails != 0;
}
