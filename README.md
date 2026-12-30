# qso_xc — AMBE+2 ⇔ AMBE（3600×2450 ⇔ 3600×2400）パラメータ領域トランスコーダ

GPL の vocoder（greyfoxsolid/vocoder, DroidStar 経由）から、AMBE+2 ⇔ AMBE パラメータ領域トランスコーダに必要な部分だけを抜き出したもの。

PCM を経由せず、9 バイトのフレームを 9 バイトのフレームに変換する。**このモジュール(QSO One の vocoder、GPL v3 以降)の中だけで完結**し、外部のライブラリやバイナリを使わない。

```c
qso_xc *t = qso_xc_init(QSO_XC_2450, QSO_XC_2400);   // または (QSO_XC_2400, QSO_XC_2450)
qso_xc_frame(t, in9, out9);                          // 20 ms: 9 バイト → 9 バイト
qso_xc_reset(t);                                     // ストリームの境界
qso_xc_free(t);
```
関数の形は参照実装と同じ。CLI は `qso_xcframe <2450to2400|2400to2450> in.ambe out.ambe [-nosmooth] [-dump N] [名前=値 ...]`。ビルドは `./build_qso_xc.sh`(g++/gcc だけ)。テストは `test/qso_xc_test.cpp`。

## XLX(xlxd 2.7.x)で使う

稼働中の xlxd 2.7.x にこの変換を組み込むスクリプトは [`xlxd-ambed/`](xlxd-ambed/README.md)([English](xlxd-ambed/README.en.md))にある。導入前に、冒頭の注意事項を読むこと。

## 仕組み
1. **源**: FEC → `mbe_decodeAmbe2400Parms`(AMBE(2400))/ `mbe_decodeAmbe2450Parms`(AMBE+2(2450))。合成はしない。繰り返し・ミュート・リセットの規則は通常の復号と同じ。
2. **橋渡し**(参照実装と同じ考え方): f0 は変換先の最も近いピッチ符号(範囲外は端に固定)、L はその符号の倍音数。振幅は「復号器の出力に等価な振幅」で対数補間。V/UV は最も近い倍音から写し、エネルギー重みで最も近い符号帳の行を選ぶ。
3. **符号化**: `sa = Ml·2^k`、`gain_adjust = k` で `encode_ambe()` に渡す(k はフレームごとに 16 ビットの範囲に合わせる。`Ml = sa·2^-gain_adjust` なので厳密に打ち消す)。`cur_mp` / `prev_mp` / `gain_state` はストリームごとに保持。パックと Golay は既存の段をそのまま使う。
4. 特殊フレーム: **トーンは変換せず、相手方式の無音フレームにする**。無音 → 相手方式の無音フレーム、消失・ミュート → 無音。

既存コードへの変更は `mbevocoder.cpp` のパック段の関数化、`encode_ambe` と dequantizer の既定引数(既定では動作不変)、読み出し用の関数だけ。通常の復号・符号化は上流ツリーで確認済み。

## 知っておくべきこと
- **2400 側(QSO One 側)は experimental**。実際の無線機での受信は、**1 つの環境で両方向(2450 側・2400 側)を確認した**。ほかの機種や環境は未確認で、音質と音量は確認していない。
- **ゲイン**: 2400 側は `gamma = 2·Dg[b2]`(予測係数 0、倍率 `2(1-a)`)、2450 側は 0.5 再帰。通常の符号化・復号は従来どおり 0.5 のまま(`encode_ambe` の既定引数)。この 2400 側の設定は、**QSO One 自身の 2400 復号器(0.5 再帰)とは一致しない**。`gain_state` の平滑化は両方向オフ。
- **方式間の定数**(AMBE+2(2450) 振幅の AMBE(2400) に対する相対、`Tune`): レベル +3.65 dB、無声 −2 dB、有声の傾き −1 dB/kHz、ピッチ +3.5 dB/oct。
- `mbelib` には特許に関する注意がある(`NOTICE.md`)。AMBE 系の方式には、第三者の特許その他の権利が存在する可能性がある。ビルドと利用は利用者の責任で。
