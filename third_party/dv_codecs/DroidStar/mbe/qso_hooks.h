/*
 * QSO One local addition (2026-12-03; listed in ../../../../NOTICE.md). GPL v3 or later.
 * Read-only / PCM-free entry points into mbevocoder.cpp for the parameter-domain
 * transcoder (src/qso_xc.cpp). None of them changes the normal encode / decode paths.
 */
#ifndef QSO_HOOKS_H
#define QSO_HOOKS_H
#include <cstdint>
#include "mbevocoder.h"
void encode_ambe(const IMBE_PARAM *imbe_param, int b[], mbe_parms *cur_mp, mbe_parms *prev_mp, bool dstar,
                 float gain_adjust, float *gain_state, bool vuv_per_harm, float gain_pred, float gain_scale, float gain_smooth);
void qso_pack_2400x1200_bits(const uint8_t pbuf[48], uint8_t *ambe);	// ORs: zero ambe first
void qso_pack_2400x1200(const int b[9], uint8_t *ambe);			// ORs: zero ambe first
void qso_bits_2450(const int b[9], uint8_t *ambe7);			// ORs: zero ambe7 first
void qso_fec_2450x1150(const uint8_t *ambe7, uint8_t *ambe9);
int qso_unpack(const uint8_t *d, bool dstar, char ambe_d[49]);		// returns corrected-error count
const float *qso_w0_table();
const float *qso_L_table();
const int (*qso_vuv_dmr())[8];
const int (*qso_vuv_dstar())[8];
const short *qso_b0_lookup(int *n);
#endif
