# NOTICE

xconv is GPL v3 or later (`LICENSE`). ISC and GPL v2-or-later code below is combined
into it under GPL v3 or later; the ISC text is in `LICENSE_ISC.txt`.

## (a) Attribution

| Component | Files | Origin | License |
|---|---|---|---|
| **mbelib** 1.3.0 | `third_party/dv_codecs/DroidStar/mbe/ambe3600x2400*`, `ambe3600x2450*`, `ecc*`, `mbelib*` | github.com/szechyjs/mbelib (`9a04ed5`), Copyright (C) 2010 mbelib Author (GPG key 0xEA5EFE2C), via DroidStar `c6a4c54` | ISC |
| **OP25 AMBE encoder** | `encode_ambe()`, `b0_lookup[]`, `m_list` / `d_list` / `b_lengths` in `DroidStar/mbe/mbevocoder.cpp` | OP25 `ambe_encoder.cc` / `p25p2_vf.cc`, Copyright 2016 Max H. Parke KA1RBI, via DroidStar `c6a4c54` | GPL v3 or later |
| **MMDVMHost AMBE FEC tables** | `PRNG_TABLE`, `A_TABLE`, `B_TABLE`, `C_TABLE` in `DroidStar/mbe/vocoder_tables.h` | MMDVMHost `AMBEFEC.cpp`, Copyright (C) 2010-2025 Jonathan Naylor G4KLX, (C) 2016 Mathias Weyland HB9FRV | GPL v2 or later |
| **DSD de-interleave tables** | `dW` / `dX`, `rW`..`rZ` in `DroidStar/mbe/mbevocoder.cpp` | DSD, Copyright (C) 2010 DSD Author | ISC |
| **IMBE vocoder** | `third_party/dv_codecs/DroidStar/imbe_vocoder/` | Pavel Yazev, Version 1.0 (c) 2009, via OP25 and DroidStar `c6a4c54`; `basic_op.h`, `basicop2.cc`, `typedef*.h` derive from the ETSI / ITU-T fixed-point basic-operator reference code | GPL v3 or later |
| **DroidStar** | `MBEVocoder` class, `mbevocoder*.h`, `mbelib_parms.h`, `imbe_vocoder/encode.cc` / `decode.cc` packing | github.com/nostar/DroidStar `c6a4c54`, Doug McLain AD8DP | GPL v3 or later (several files carry an ISC notice) |
| **Test frames** | `test/refframes/dstar_en_US_ircddbgateway.ambe` (ircDDBGateway `Data/en_US.ambe`), `test/refframes/dmr_en_US_dmrgateway.ambe` (DMRGateway `Audio/en_US.ambe`) | Voice prompts by Jonathan Naylor G4KLX, copied unmodified from his public repositories | GPL v2 or later |

This tree is a subset of the GPL vocoder module github.com/greyfoxsolid/vocoder
(QSO One), cut down to what the transcoder needs.

## (b) mbelib patent notice

From mbelib's upstream `README.md`, word for word:

```
PATENT NOTICE

    This source code is provided for educational purposes only.  It is
    a written description of how certain voice encoding/decoding
    algorythims could be implemented.  Executable objects compiled or 
    derived from this package may be covered by one or more patents.
    Readers are strongly advised to check for any patent restrictions or 
    licencing requirements before compiling or using this source code.
```

Third parties may hold patents and other rights in AMBE-family voice coding. Building
and using this code is the user's responsibility.

## (c) QSO One local changes

New files (GPL v3 or later):

- `DroidStar/mbe/dstar_pitch.h`: AMBE (3600x2400) pitch scale, harmonic count per pitch
  code and decoder level constants.
- `DroidStar/mbe/qso_hooks.h`: read-only, PCM-free entry points into `mbevocoder.cpp`
  (unpack, pack / FEC stages, voicing-decision and pitch table readers).
- `src/qso_xc.{cpp,h}`, `src/qso_xcframe.cpp`, `test/qso_xc_test.cpp`, `build_qso_xc.sh`:
  the parameter-domain transcoder (this module), its CLI, test and build script.

Further changes (2026-12): tone frames are no longer converted (they become silence),
the harmonic-count table of `dstar_pitch.h` is computed from its formula, and comments
and one local variable name were edited.

Changes to upstream files (marked "QSO One local change" in the source):

- `DroidStar/mbe/mbevocoder.cpp`:
  - pack-stage refactoring: the packing / FEC code of `encode_2400x1200`,
    `encode_2450x1150` and `encode_2450` moved into functions (same bits), plus read
    hooks (`qso_unpack()`, table readers);
  - `encode_ambe()` / `mbe_dequantizeAmbeParms()` default-argument additions
    (`vuv_per_harm`, `gain_pred`, `gain_scale`, `gain_smooth`; defaults = former behaviour);
  - 3600x2400 encoder fixes: loudness index coded relative to the previous frame
    (loudness fix), pitch code chosen on the decoder's pitch scale (pitch fix), `b8`
    top-bit fix, top-band fade above the analysis band, gain smoothing;
  - `~MBEVocoder()` frees the parameter block the constructor allocates (leak fix).
- `DroidStar/mbe/mbevocoder.h`, `DroidStar/mbe/ambe3600x2400.c`: the 3600x2400 pitch
  scale, harmonic count and decoder level constants of `dstar_pitch.h` used in
  the decoder.
