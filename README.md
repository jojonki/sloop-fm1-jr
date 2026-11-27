<p align="center"><img src="assets/kids/readme/acid.gif" alt="ROBO BEAT: the ACID song playing" width="360"></p>

<h1 align="center">ROBO BEAT</h1>

<p align="center"><b>M-VAVE FM-1 を、5歳から遊べるグルーヴボックスにするファームウェア</b><br>
<i>A groovebox firmware for small kids on the M-VAVE FM-1 — a robot that dances to what you play.</i></p>

<p align="center">
<a href="KIDS.md">使い方（KIDS.md）</a> ·
<a href="#インストール">インストール</a> ·
<a href="#元に戻す">元に戻す</a> ·
<a href="#english">English</a>
</p>

---

ROBO BEAT は、[SLOOP](https://github.com/isod89/sloop-fm1)（isod89 さんの FM-1 用グルーヴボックスファームウェア）をもとにした、子ども向けの改変版です。
SLOOP の音源・シーケンサー・エフェクトはそのままに、画面と操作を作り直しました。

- **ボタン1つに仕事1つ。** メニューも長い設定画面もありません。
- **画面の真ん中にロボット。** 鳴っている音に合わせて頭・手・足が動き、トラックの色で光ります。
- **ループが見える。** 4つのトラックが4重のリングになって、いま鳴っているマスが光ります。
- **どの鍵盤を押しても外れない。** ぜんぶ C メジャーに合わせてあります。

## 画面

| | | |
|:-:|:-:|:-:|
| <img src="assets/kids/readme/acid-glo.png" width="240"><br>**ACID ソング**（GLO 長押し） | <img src="assets/kids/readme/step-drums.png" width="240"><br>**ステップ入力**（SEQ）：ドラム | <img src="assets/kids/readme/step-star.png" width="240"><br>**ステップ入力**：メロディ（ドレミ） |
| <img src="assets/kids/readme/fx-three.png" width="240"><br>**へんしん**（EDIT＋鍵盤）：エフェクト3つまで同時 | <img src="assets/kids/readme/solo.png" width="240"><br>**ソロ**（SAVE 長押し） | <img src="assets/kids/readme/count.png" width="240"><br>**録音**：画面で 4・3・2・1 |
| <img src="assets/kids/readme/dance-robot.png" width="240"><br>**ダンス**（HOME 長押し） | <img src="assets/kids/readme/mute.png" width="240"><br>**ミュート**（SAVE）：トラックがねる | <img src="assets/kids/readme/sound.png" width="240"><br>**音えらび**（PRESETS） |

## できること

| ボタン | なにがおきる |
|---|---|
| **けんばん** | えらんだトラックが鳴る（ドラムは白鍵16個が16種類の太鼓） |
| **FX / SEL / ENV / LFO** | トラックをえらぶ：🔵ピアノ・🟢ベース・🟡ほし・🟠ドラム |
| **PRESETS** | 音をかえる（トラックごとに8音） |
| **SELECT** | テンポ（60〜180） |
| **KNOB 1〜4** | 各トラックの音量（ノブの色＝トラックの色） |
| **PLAY** | スタート／ストップ |
| **REC** | 録音（止まっていれば 4・3・2・1 のあと）。2秒長押しでそのトラックを消す |
| **SEQ** | ステップ入力：黒鍵で音をえらび、白鍵で16マスに置く |
| **EDIT ＋ 鍵盤** | へんしん：27種のエフェクト。3つまで重ねられて、ロボットも変身 |
| **GLO** | おまかせループ（ドラム7種・メロディ3種）。1秒長押しで **ACID ソング** |
| **ARP** | キラキラ（アルペジオ） |
| **SAVE** | ミュート。長押しでソロ |
| **HOME** | やりなおし（アンドゥ）。長押しでロボットのダンス |
| **OCT− / OCT+** | 音の高さ |

くわしい説明（画面の見方、へんしんの一覧、ステップ入力など）は **[KIDS.md](KIDS.md)** にあります。

## インストール

> カスタムファームウェアのインストールは自己責任です。保証はありません。

いまのところ、配布用のビルド済みファイル（`.fwsc`）はありません。自分でビルドしてインストールします。
（SLOOP のブラウザインストーラーで入るのは本家の SLOOP で、ROBO BEAT ではありません）

1. **ビルドの準備**：JieLi のツールチェーン、AC79 SDK の3ファイル、Python 3 ＋ Pillow（macOS は Docker も）。手順は [BUILDING.md](BUILDING.md) のとおりです。
2. **ビルド**
   ```sh
   bash ./build.sh                 # build/felucca.fwsc ができる
   ```
3. **インストール**：FM-1 を USB のデータケーブルで直接つないで
   ```sh
   pip install mido python-rtmidi
   python3 tools/fm1_install.py build/felucca.fwsc
   ```
   FM-1 が再起動して、ロボットが出たら完了です。

## 元に戻す

- **SLOOP に戻す**：[SLOOP のインストーラー](https://isod89.github.io/sloop-fm1/)（Chrome / Edge）でインストールします。
- **公式ファームウェアに戻す**：M-VAVE の **M-UPGRADE** と公式の `FM-1.fwsc`（V16）を使います。くわしくは [SLOOP-README.md の Going back](SLOOP-README.md#going-back) を見てください。
- **起動しなくなったら**：OCT− を押したまま電源を入れると *SLOOP USB RESCUE* になるので、もう一度インストールします。

## 開発

```sh
bash tests/run_tests.sh             # SLOOP のホストテスト一式（実機なし）
cc -UFELUCCA_KIDS -DFELUCCA_KIDS=1 -O2 -w -Ibuild/gen -Ifirmware/src -Ifirmware/hal \
   -o build/host/kids_test tests/kids_test.c -lm && build/host/kids_test build/host   # ROBO BEAT のテストと画面
```

- 子ども向けの画面と操作は `firmware/src/ui_kids.c` にまとまっています。
- `FELUCCA_KIDS`（既定は 1）でオン。`-DFELUCCA_KIDS=0` でビルドすると、元の SLOOP と同じになります。
- 本家の説明書は [SLOOP-README.md](SLOOP-README.md)、[SLOOP.md](SLOOP.md)、[GUIDE.md](GUIDE.md) にそのまま残しています。

### SLOOP からの変更点

2026年11月から jojonki が変更しています（GPL-3.0 第5条の告知）。

- 子ども向けの画面と操作（`firmware/src/ui_kids.c`）：ロボット、4重リングのループ表示、全画面のステップ入力、エフェクト3つ同時（へんしん）、ミュートとソロ、おまかせのビートとメロディ、ACID ソング
- 録音は画面のカウントのみ（クリック音なし）
- 上のための小さな変更：`seq.c`、`punch.c`、`fx.c`、`core.h`（`FELUCCA_KIDS` / "ROBO BEAT" の印つき）
- テスト：`tests/kids_test.c`
- 表示名は「ROBO BEAT 0.1」。本家 SLOOP の公式リリースではありません。ROBO BEAT の不具合はこのリポジトリへお願いします。

## ライセンスとクレジット

- コードは **GPL-3.0-only** です（[LICENSE](LICENSE)）。素材のライセンスは [LICENSING.md](LICENSING.md) を見てください。
- **[SLOOP](https://github.com/isod89/sloop-fm1)**：isod89。ROBO BEAT の音とシーケンサーはすべて SLOOP のものです。
- **[Felucca](https://github.com/hugelton/Felucca)**：Leo Kuroshita（@kurogedelic）/ Hügelton Instruments。SLOOP のもとになったファームウェアです。
- SLOOP に貢献したみなさん（[SLOOP-README.md の Credits](SLOOP-README.md#credits-and-thanks)）。
- M-VAVE と FM-1 はそれぞれの所有者の商標です。ROBO BEAT は M-VAVE とも SLOOP とも公式な関係はありません。

---

## English

**ROBO BEAT** is a kids' firmware for the M-VAVE FM-1, a modified version of [SLOOP](https://github.com/isod89/sloop-fm1) 2.8.5 by isod89 (itself based on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita / Hügelton Instruments). It keeps SLOOP's sound engines, sequencer and effects and replaces the screen and controls: one button per job, four tracks (piano, bass, star, drums) as four rings around a robot that dances to the music, a full-screen step grid, up to three punch-in effects at once, mute and solo, ready-made beats and tunes, and an ACID song (GLO held). Every key plays in C major.

Build with `bash ./build.sh` ([BUILDING.md](BUILDING.md)) and install with `python3 tools/fm1_install.py build/felucca.fwsc`. The manual ([KIDS.md](KIDS.md)) is in Japanese. Code: GPL-3.0-only. Not an official SLOOP release, not affiliated with M-VAVE. Install at your own risk.
