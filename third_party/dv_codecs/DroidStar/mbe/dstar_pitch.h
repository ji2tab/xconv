/*
 * QSO One local addition (2026-10-06; listed in ../../../../NOTICE.md). GPL v3 or later.
 * Modified for this repository: comments and identifiers.
 *
 * AMBE (3600x2400) constants used by the encoder, its internal decoder model
 * (mbevocoder.cpp) and the decoder (ambe3600x2400.c). AMBE+2 keeps AmbeW0table / 0.65.
 *
 * 1. Pitch scale: f0 = 2^(-DSTAR_F0_C0 - DSTAR_F0_C1 (b0 + 0.5))  (cycles per sample).
 * 2. Spectral prediction: DSTAR_SPEC_PRED x the previous frame's log amplitudes.
 */
#ifndef QSO_DSTAR_PITCH_H
#define QSO_DSTAR_PITCH_H
#define DSTAR_F0_C0 4.24734f
#define DSTAR_F0_C1 0.021762f
#define DSTAR_SPEC_PRED 0.8f
/* Encoder loudness (log2 units subtracted from the coded gain) and gain smoothing. */
#define DSTAR_GAIN_ADJUST 1.8f
#define DSTAR_GAIN_SMOOTH 0.55f
/* Decoder output gain (dB). */
#define DSTAR_OUT_GAIN_DB 5.4f
/* 3. Harmonic count L for each pitch code: L = max(9, floor(0.46288 / f0)).
 * No include on purpose: <math.h> here would change math overloads in the C++ user. */
static inline int DSTAR_L(int b0) {
    b0 = b0 < 0 ? 0 : (b0 > 119 ? 119 : b0);
    int l = (int) __builtin_floorf(0.46288f / __builtin_powf(2.0f, -DSTAR_F0_C0 - DSTAR_F0_C1 * ((float) b0 + 0.5f)));
    return l < 9 ? 9 : l;
}
/* 4. Decoder level per harmonic class and pitch, applied after the enhancement. */
#define DSTAR_DEC_VOICED_DB 0.0f
#define DSTAR_DEC_UNVOICED_DB (-4.5f)
#define DSTAR_DEC_PITCH_DB_PER_OCT 1.0f
#define DSTAR_DEC_PITCH_REF_HZ 125.0f
#endif
