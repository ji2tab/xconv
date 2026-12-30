// qso_xcframe <2450to2400|2400to2450> in.ambe out.ambe [-nosmooth] [-dump N]
// 9-byte-frame files; a leading "AMBE" header is skipped. GPL v3 or later; see ../NOTICE.md.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "qso_xc.h"
int main(int argc, char **argv) {
  bool to2400 = argc > 1 && !strcmp(argv[1], "2450to2400");
  if (argc < 4 || (!to2400 && strcmp(argv[1], "2400to2450"))) {
    fprintf(stderr, "usage: %s <2450to2400|2400to2450> in.ambe out.ambe [-nosmooth] [-dump N] [name=value ...]\n", argv[0]);
    return 2;
  }
  int smooth = 1; long dump = -1;
  for (int i = 4; i < argc; i++) {
    if (!strcmp(argv[i], "-nosmooth")) smooth = 0;
    else if (!strcmp(argv[i], "-dump") && i + 1 < argc) dump = atol(argv[++i]);
  }
  FILE *fi = fopen(argv[2], "rb"), *fo = fopen(argv[3], "wb");
  if (!fi || !fo) { perror("open"); return 1; }
  char h[4];
  if (fread(h, 1, 4, fi) != 4 || memcmp(h, "AMBE", 4)) rewind(fi);
  qso_xc *t = to2400 ? qso_xc_init(QSO_XC_2450, QSO_XC_2400) : qso_xc_init(QSO_XC_2400, QSO_XC_2450);
  if (!t) return 1;
  qso_xc_set_smooth(t, smooth);
  for (int i = 4; i < argc; i++)
    if (char *e = strchr(argv[i], '=')) { *e = 0; if (qso_xc_set_param(t, argv[i], (float)atof(e + 1))) { fprintf(stderr, "unknown parameter %s\n", argv[i]); return 2; } }
  uint8_t in[9], out[9]; long n = 0;
  while (fread(in, 1, 9, fi) == 9) {
    qso_xc_frame(t, in, out);
    fwrite(out, 1, 9, fo);
    if (n == dump && qso_xc_last_kind(t) == 0) {
      const qso_xc_dump *d = qso_xc_last_dump(t);
      printf("frame %ld  src f0 %.2f Hz L %d gamma %.3f | tgt f0 %.2f Hz L %d gamma %.3f | k %.0f | b", n, d->src_f0 * 8000, d->src_L,
             d->src_gamma, d->tgt_f0 * 8000, d->tgt_L, d->tgt_gamma, d->k);
      for (int i = 0; i < 9; i++) printf(" %d", d->b[i]);
      printf("\n  l   srcHz  srcA dB V |  tgtHz  want dB   sa    V  got dB  err dB\n");
      int L = d->src_L > d->tgt_L ? d->src_L : d->tgt_L;
      for (int l = 1; l <= L; l++) {
        printf("%3d ", l);
        if (l <= d->src_L) printf("%7.0f %7.1f %d |", l * d->src_f0 * 8000, 20 * log10(d->src_A[l]), d->src_V[l]); else printf("%18s|", "");
        if (l <= d->tgt_L) printf("%7.0f %7.1f %6d %d %7.1f %+6.1f", l * d->tgt_f0 * 8000, 20 * log10(d->want_A[l]), d->sa[l], d->tgt_V[l], 20 * log10(d->got_A[l]), 20 * log10(d->got_A[l] / d->want_A[l]));
        printf("\n");
      }
    }
    n++;
  }
  fclose(fo); fclose(fi); qso_xc_free(t);
  fprintf(stderr, "%ld frames %s\n", n, argv[1]);
  return 0;
}
