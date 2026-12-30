// qso_xc.h - parameter-domain AMBE+2 (3600x2450) <-> AMBE (3600x2400)
// transcoder built only from this module's own codecs (no PCM).
// GPL v3 or later; see ../NOTICE.md. QSO One local addition, 2026-12-03.
//
//   qso_xc *t = qso_xc_init(QSO_XC_2450, QSO_XC_2400);   // or (QSO_XC_2400, QSO_XC_2450)
//   qso_xc_frame(t, in9, out9);                          // one 20 ms frame, 9 bytes -> 9 bytes
//   qso_xc_reset(t);                                     // stream boundary
//   qso_xc_free(t);
#ifndef QSO_XC_H
#define QSO_XC_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { QSO_XC_2400 = 0, QSO_XC_2450 = 1 } qso_xc_mode;
typedef struct qso_xc qso_xc;
qso_xc *qso_xc_init(qso_xc_mode src, qso_xc_mode dst);               // src != dst; NULL on error
int qso_xc_frame(qso_xc *t, const uint8_t in9[9], uint8_t out9[9]);  // 0 = ok
void qso_xc_reset(qso_xc *t);
void qso_xc_free(qso_xc *t);
int qso_xc_last_kind(const qso_xc *t);   // last input frame: 0 speech, 1 tone (sent as silence), 2 silence
// Diagnostics / A-B switches (read-only or default-off).
// smooth: use encode_ambe's 2400 gain smoothing (gain_state); see README_QSO_XC.md.
void qso_xc_set_smooth(qso_xc *t, int on);
int qso_xc_set_param(qso_xc *t, const char *name, float value);  // tuning scalars (qso_xc.cpp, struct Tune); -1 = unknown name
struct qso_xc_dump {
  float src_f0, tgt_f0; int src_L, tgt_L, b[9]; float k, src_gamma, tgt_gamma;
  int src_V[57], tgt_V[57]; float src_A[57], want_A[57], got_A[57]; short sa[57];  // 1-based; A = output-equivalent amplitude
};
const struct qso_xc_dump *qso_xc_last_dump(const qso_xc *t);  // valid after a speech frame
#ifdef __cplusplus
}
#endif
#endif
