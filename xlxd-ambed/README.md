# XLX 2.7.x + QSO One 用導入スクリプト

[English](README.en.md)

```text
【ご利用の前に】

本ソフトウェアは、アマチュア無線におけるデジタル音声符号化方式の
研究・実験のためだけに公開している研究用ソフトウェアです。
実運用や商用を目的としたものではありません。

1. 研究目的
   本ソフトウェアは研究・実験の用に供するものです。
   それ以外の目的での利用を、作者は想定も推奨もしていません。

2. 特許その他の権利（重要）
   AMBE 系の音声符号化方式には、第三者が保有する特許その他の権利が
   存在する可能性があります。作者は、本ソフトウェアの利用について
   いかなる権利の許諾も与えておらず、権利を侵害しないことの保証もしません。

   本ソフトウェアを導入・利用するにあたり、
   ・関係する特許その他の権利の有無と内容を調査すること
   ・必要な許諾を権利者から取得すること
   ・利用する国・地域の法令に適合させること
   は、すべて利用者の責任です。

   利用者による導入・利用に起因して、第三者から権利侵害の主張、請求、
   訴訟その他の紛争が生じた場合、利用者が自己の責任と費用で対応するものとし、
   作者は一切の責任を負いません。

3. 自己責任
   導入および利用の結果は、すべて利用者ご自身の責任となります。
   本ソフトウェアの利用により生じたいかなる損害・障害についても、
   作者は責任を負いません。

4. 無保証
   本ソフトウェアは現状のまま提供され、動作・音質・互換性について
   いかなる保証もありません（GPL-3.0 第15条・第16条）。

5. 運用上の影響
   導入すると、接続している他局および相互接続先にも変換された音声が流れます。
   相互接続先の運用者への事前連絡と、異常時の即時停止は、利用者の責任で行ってください。

6. サポート
   個別の導入支援・動作保証は行いません。

上記すべてを読んで理解し、特許その他の権利に関する責任を含めて
自己の責任で導入・利用することを承諾する場合のみ、先へ進んでください。
```

```text
[Before you use this software]

This software is research software, published solely for research and
experiments on digital voice coding in amateur radio.
It is not intended for operational or commercial use.

1. Research purpose
   This software is provided for research and experiments.
   The author neither intends nor recommends its use for any other purpose.

2. Patents and other rights (important)
   Patents and other rights held by third parties may exist in AMBE-family
   voice coding. The author grants no licence under any such right for the use
   of this software, and does not warrant that its use infringes no rights.

   When you install or use this software, you alone are responsible for
   - investigating whether relevant patents and other rights exist, and what they cover
   - obtaining any necessary licence from the right holders
   - complying with the laws and regulations of the country or region of use

   If a third party raises a claim of infringement, a demand, a lawsuit or any
   other dispute arising from your installation or use, you will handle it at
   your own responsibility and expense, and the author accepts no liability
   whatsoever.

3. At your own risk
   All consequences of installing and using this software are your own
   responsibility. The author is not liable for any damage or fault arising
   from the use of this software.

4. No warranty
   This software is provided as is, with no warranty of any kind regarding
   operation, audio quality or compatibility (GPL-3.0 sections 15 and 16).

5. Effect on operation
   Once installed, converted audio also reaches the other stations connected to
   you and your interconnected peers. Notifying the operators of those peers in
   advance, and stopping immediately if something goes wrong, is your
   responsibility.

6. Support
   No individual installation support or guarantee of operation is given.

Proceed only if you have read and understood all of the above, and accept that
you install and use this software at your own responsibility, including
responsibility regarding patents and other rights.
```

## これは何か

このスクリプトは **XLX 2.7.x + QSO One 用**です。稼働中の xlxd 2.7.x の隣で、専用ハードウェアなしの ambed を動かします。変換には本リポジトリの `qso_xc`(QSO One の vocoder 由来)を使い、PCM を経由せず 9 バイトのフレームを 9 バイトのフレームに変換します。AMBE+2(2450) ⇔ AMBE(2400) の両方向です。

- 2400 側: AMBE(2400) で接続する局
- 2450 側: AMBE+2(2450) で接続する局

導入先で、xlxd のコミット `5428e41` と xconv のコミット `5cd4ccb` を取得し、`patch/` のパッチを当ててビルドします。ビルド済みバイナリは配布しません。xlxd 本体、`xlxd.ini`、`xlxd.service` は変更せず、xlxd は再起動しません。

## 前提条件

- systemd と journald を使う Linux。root(sudo)で実行します
- xlxd 2.7.x が `xlxd.service` として稼働し、`xlxd /path/xlxd.ini` の形で起動され、ログが journal に出ていること
- `xlxd.ini` が `TRANSCODER_HOST=127.0.0.1`(`TRANSCODER_PORT` は指定するなら 10100)
- 127.0.0.1:10100/UDP が空いていて、ほかの ambed が動いていないこと
- `git`、`g++`、`gcc`、`make`(Debian 系: `apt install git g++ make`)
- `/var/tmp` の空き 300 MB 以上
- ビルド用のメモリ。空きメモリと空き swap の合計が 300 MB 未満だと、警告を出して続行するか確認します。**300 MB は暫定の目安で、実測に基づく下限ではありません**。端末がない場合、続行には `--allow-low-memory` が必要です。ビルド中に合計が 60 MB を下回ると、稼働中の xlxd を守るため中止します(この値も暫定です)
- github.com へ接続できること

## 導入手順

ダウンロードし、内容を確認してから実行します。

```sh
# 1. ダウンロード
git clone https://github.com/ji2tab/xconv
cd xconv/xlxd-ambed

# 2. 内容確認
less README.md install.sh common.sh ambed.ini ambed-xconv.service
less patch/xlxd-5428e41-ambed-xconv.patch

# 3. 実行
sudo ./install.sh
```

`install.sh` は最初に注意事項を表示し、`yes` と入力した場合だけ続行します。それ以外は何も変更せずに終了します(終了コード 1)。端末のない環境では `--accept-notice` を付けないと中断します。承諾した日時は `/var/log/xlxd-ambed-install.log` に残ります。

導入直後は両方向の変換が有効で、自動起動は無効です。送信がないことを確認してから起動します。

## 操作

| コマンド(すべて sudo) | 内容 |
|---|---|
| `./enable-autostart.sh` | 起動時に ambed も起動する |
| `./disable-autostart.sh` | 自動起動をやめる(稼働中の ambed は止めない) |
| `./disable-dstar.sh` | 片方向に戻す。AMBE(2400) 入力には無音を返し、AMBE+2(2450) → AMBE(2400) だけ変換する |
| `./enable-dstar.sh` | 両方向にする(既定) |
| `./stop.sh` | ambed を停止し、xlxd が変換なしに戻ったことを確認する |
| `./uninstall.sh` | サービスと導入ファイルを削除する |

`stop.sh`、`uninstall.sh`、`enable-dstar.sh`、`disable-dstar.sh` は、送信中だと中断します。`--force` を付けると確認を省きます。確認は xlxd のログによるため、確認の直後に始まる送信は防げません。

## 戻し方

1. 片方向だけ戻す: `sudo ./disable-dstar.sh`
2. すぐ止める: `sudo ./stop.sh`(異常音が続いている場合は `--force`)。自動起動を有効にしていると、再起動で ambed は戻ります。止め続けるには `sudo ./disable-autostart.sh`
3. 取り除く: `sudo ./uninstall.sh`。承諾の記録(ログ)だけが残ります

## 仕様と制限

### 同時送信の上限

- 上限は **2 方向を合わせて `XCONV_CHANNELS` 本**(既定 6、1〜16)です。1 つの送信が 1 本を使います。
- 上限を超えて始まった送信は**拒否されず、変換なしで中継されます**。同じ方式の局には聞こえますが、相手方式の局には、その送信の間ずっと全ゼロのフレームが届きます。途中でチャンネルが空いても、その送信は変換されません。
- すでに変換中の送信には影響しません。送信が終わればチャンネルは空きます。
- 変更するときは `/ambed-xc/ambed.ini` を編集し、送信がないときに `sudo systemctl restart ambed-xconv` を実行します。
- 6 本を超える同時送信は試していません。上限の超過は、上限を 1 と 2 に下げて確認しました。

### 音と動作

- 2400 側への変換は実験的です。音質と音量は保証しません。音量は `ambed.ini` の `XCONV_DMR_TO_DSTAR_DB`、`XCONV_DSTAR_TO_DMR_DB`(dB、+ で大きく)で調整できます。
- **トーンは変換されず、無音になります。** 相手方式の局には、トーンのフレームの間は何も聞こえません。同じ方式の局にはそのまま届きます。
- M17 と P25 は変換しません。該当する欄には無音が入ります。
- 変換すると、音声の出始めが約 0.2 秒遅くなります(コンテナでの測定値)。
- 送信中に ambed を起動しても、その送信は変換されません。次の送信から変換されます。
- 送信中に ambed を停止すると、相手方式の局には、その送信の残りが聞こえません。起動し直しても戻りません。
- ambed の停止後、約 30 秒以内に始まる送信は、開始が約 1 秒遅れます。
- ambed は 127.0.0.1 だけで待ち受けます。

### 既知の制限: 送信が重なると音が一部欠けることがある

変換が有効だと、xlxd は送信の終了処理の間、**同じ接続プロトコルの受信処理を約 0.2〜0.3 秒止めます**。その間に届いた別の送信のパケットがまとめて処理され、xlxd の遅延吸収バッファからあふれた分が捨てられます。欠けは**同じ方式の局にも、相手方式の局にも**出ます。

- 再現した条件: 2400 側の 3 送信を別々のモジュールで 1 秒ずつずらして開始し(各 8 秒)、1 本目、2 本目の順に終了させる。3 本目で約 40〜60 ms(2〜3 フレーム)が欠ける
- 欠けなかった条件: 重なる送信が 2 本の場合、3 本が同時に終了する場合、先に終わる 2 本が 2450 側(別の接続プロトコル)で、残りが 2400 側の場合、ambed を止めた場合
- xlxd のログの `ambed stats` の行に `drops` として数が出ます
- これは xlxd 側の動作で、このフォルダのパッチや設定では回避できません。3 本を超える重なりや、ほかの長さの組み合わせは網羅していません

### 相互接続

自局に接続している局の送信は、変換された音声を含めて相互接続先へ送られます。相互接続先にだけ変換音声を送らない設定はありません。

## 確認した範囲

| 項目 | 状況 |
|---|---|
| x86_64、Debian 13 のコンテナ、xlxd 2.7.2(5428e41) | 導入、両方向の変換、停止、削除を確認 |
| armhf(クロスビルド、qemu で実行)、同上 | 同じ手順を確認 |
| 実際の無線機 | 1 つの環境で両方向の受信を確認。音質と音量の測定はしていない |
| Raspberry Pi Zero 2 W 級でのビルド時間とメモリ | **未計測** |
| このスクリプトによる Raspberry Pi 実機への導入 | **未確認** |
| xlxd 2.7.0 / 2.7.1、aarch64、ほかのディストリビューション | 未確認 |

コンテナでの試験では、xlxd の ID データベースをローカルファイルに切り替えてビルドしました。参考として、x86_64 でのビルドは 1 分以内、コンパイラの最大使用メモリは約 135 MB でした。小型の機器の値ではありません。

## ライセンス

このフォルダのスクリプトとパッチは GPL v3 以降です(リポジトリの [`LICENSE`](../LICENSE))。パッチは xlxd(GPL v3)への変更です。変換部の構成部品と、mbelib の特許に関する注意は、リポジトリの [`NOTICE.md`](../NOTICE.md) を読んでください。
