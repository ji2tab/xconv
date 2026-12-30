# Installer for XLX 2.7.x + QSO One

[日本語](README.md)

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

## What this is

These scripts are **for XLX 2.7.x + QSO One**. They run an ambed without dedicated hardware next to a running xlxd 2.7.x. Conversion uses `qso_xc` from this repository (derived from the QSO One vocoder): 9-byte frames in, 9-byte frames out, with no PCM in between, in both directions between AMBE+2(2450) and AMBE(2400).

- 2400 side: stations using AMBE(2400)
- 2450 side: stations using AMBE+2(2450)

On the target machine the installer fetches xlxd at commit `5428e41` and xconv at commit `5cd4ccb`, applies the patch in `patch/`, and builds. No binaries are distributed. xlxd, `xlxd.ini` and `xlxd.service` are not changed, and xlxd is not restarted.

## Requirements

- Linux with systemd and journald; run with root (sudo)
- xlxd 2.7.x running as `xlxd.service`, started as `xlxd /path/xlxd.ini`, logging to the journal
- `TRANSCODER_HOST=127.0.0.1` in `xlxd.ini` (`TRANSCODER_PORT`, if set, 10100)
- 127.0.0.1:10100/UDP free and no other ambed running
- `git`, `g++`, `gcc`, `make` (Debian family: `apt install git g++ make`)
- 300 MB free in `/var/tmp`
- Memory for the build. With less than 300 MB of available memory plus free swap the installer warns and asks whether to continue. **300 MB is a provisional guide, not a measured minimum.** Without a terminal, continuing needs `--allow-low-memory`. The build is stopped if the total falls below 60 MB, to protect the running xlxd (also provisional)
- Access to github.com

## Installation

Download, read, then run.

```sh
# 1. download
git clone https://github.com/ji2tab/xconv
cd xconv/xlxd-ambed

# 2. read
less README.en.md install.sh common.sh ambed.ini ambed-xconv.service
less patch/xlxd-5428e41-ambed-xconv.patch

# 3. run
sudo ./install.sh
```

`install.sh` first shows the notice and continues only if you type `yes`. Otherwise it exits with status 1 without changing anything. Without a terminal it aborts unless `--accept-notice` is given. The date of acceptance is recorded in `/var/log/xlxd-ambed-install.log`.

After installation both directions are enabled and start at boot is off. The service is started only when nothing is on air. Script messages are mainly in Japanese with short English text.

## Operation

| Command (all with sudo) | Effect |
|---|---|
| `./enable-autostart.sh` | start ambed at boot |
| `./disable-autostart.sh` | do not start at boot (the running ambed is not stopped) |
| `./disable-dstar.sh` | one direction only: AMBE(2400) input is answered with silence, AMBE+2(2450) → AMBE(2400) is converted |
| `./enable-dstar.sh` | both directions (default) |
| `./stop.sh` | stop ambed and confirm that xlxd is back to working without conversion |
| `./uninstall.sh` | remove the service and the installed files |

`stop.sh`, `uninstall.sh`, `enable-dstar.sh` and `disable-dstar.sh` abort while something is on air; `--force` skips the check. The check reads the xlxd log, so it cannot prevent a transmission that starts right after it.

## Going back

1. One direction only: `sudo ./disable-dstar.sh`
2. Stop now: `sudo ./stop.sh` (`--force` if a fault is being transmitted continuously). If start at boot is enabled, ambed returns after a reboot; also run `sudo ./disable-autostart.sh`
3. Remove: `sudo ./uninstall.sh`. Only the acceptance log remains

## Behaviour and limits

### Simultaneous transmissions

- The limit is **`XCONV_CHANNELS` for both directions together** (default 6, range 1-16). One transmission uses one.
- A transmission that starts beyond the limit is **not rejected; it is relayed without conversion**. Stations of the same format hear it, and stations of the other format receive all-zero frames for the whole transmission, even if a channel becomes free meanwhile.
- Transmissions already being converted are not affected. A channel is free again when its transmission ends.
- To change it, edit `/ambed-xc/ambed.ini` and run `sudo systemctl restart ambed-xconv` while nothing is on air.
- More than 6 simultaneous transmissions were not tried. Exceeding the limit was tested with the limit lowered to 1 and 2.

### Audio and operation

- Conversion towards 2400 is experimental. Audio quality and level are not guaranteed. Adjust the level with `XCONV_DMR_TO_DSTAR_DB` and `XCONV_DSTAR_TO_DMR_DB` in `ambed.ini` (dB, + is louder).
- **Tones are not converted; they become silence.** Stations of the other format hear nothing during tone frames. Stations of the same format receive them unchanged.
- M17 and P25 are not converted; their fields carry silence.
- Conversion delays the start of audio by about 0.2 s (measured in containers).
- A transmission already on air when ambed starts is not converted; the next one is.
- If ambed stops during a transmission, stations of the other format hear nothing of the rest of it, even if ambed is started again.
- A transmission starting within about 30 s after ambed stops begins about 1 s late.
- ambed listens on 127.0.0.1 only.

### Known limit: overlapping transmissions can lose a little audio

With conversion active, while xlxd finishes a transmission it **stops receiving on the same connection protocol for about 0.2-0.3 s**. Packets of other transmissions that arrived meanwhile are then processed in a burst, and what overflows xlxd's jitter buffer is discarded. The gap is heard by **stations of the same format as well as the other format**.

- Reproduced with: three 2400-side transmissions on different modules, started 1 s apart (8 s each), ending first then second. About 40-60 ms (2-3 frames) of the third is lost
- Not seen with: two overlapping transmissions, three ending at the same time, the two that end first being on the 2450 side (a different protocol) and the remaining one on the 2400 side, or ambed stopped
- The count appears as `drops` in the `ambed stats` line of the xlxd log
- This is behaviour of xlxd; the patch and settings in this folder cannot avoid it. Other numbers of overlaps and other lengths were not covered

### Interconnected peers

Transmissions of stations connected to you are sent to your peers including the converted audio. There is no setting to withhold converted audio from peers only.

## What has been checked

| Item | State |
|---|---|
| x86_64, Debian 13 container, xlxd 2.7.2 (5428e41) | install, both directions, stop, removal |
| armhf (cross-built, run under qemu), same | same steps |
| Real radios | reception in both directions confirmed in one environment; quality and level not measured |
| Build time and memory on a Raspberry Pi Zero 2 W class machine | **not measured** |
| Installation on real Raspberry Pi hardware with these scripts | **not checked** |
| xlxd 2.7.0 / 2.7.1, aarch64, other distributions | not checked |

For the container tests xlxd was built to read its ID databases from local files. For reference only: on x86_64 the build took under a minute and the compiler used about 135 MB at most. These are not figures for small machines.

## Licence

The scripts and the patch in this folder are GPL v3 or later ([`LICENSE`](../LICENSE) of the repository). The patch modifies xlxd (GPL v3). For the components of the converter and the mbelib patent notice, read the repository's [`NOTICE.md`](../NOTICE.md).
