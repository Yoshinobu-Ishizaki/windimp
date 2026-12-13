# サンプルデータ

[English](../en/samples.md) · [ドキュメント索引](../../README.ja.md#ドキュメント)

[`sample/`](../../sample/) には、ツールの入力データといくつかの結果ファイルがある。
回帰テストは、テストごとにこのディレクトリを一時的な場所へコピーして使う。
このため `make check` がオリジナルを変更することはない。

`calcimp` などのプログラムは、入力と同じ場所に出力を書く(`dansa.men` → `dansa.imp`)。
同名のファイルがあれば**上書き**される。
試すときは、先にサンプルをコピーすること。

```sh
cp -r sample /tmp/work && cd /tmp/work
calcimp dansa.men
```

## メンズールファイル

| ファイル | 内容 |
|----------|------|
| `test.men` | 直径 10 mm、長さ 1000 mm の円筒で終端は開口。最も単純な管 |
| `dansa_closed.men` | `dansa.men` の奥の端を閉端(終端行 `0,0,0`)にしたもの |
| `dansa.men` | 直径 10 mm と 12 mm の区間が交互に並び(径段差とコメント欄を含む)、最後に直径 12 mm の 1 m の直管が続く管。`men2xy -s` の例 |
| `samplehorn.men` | 架空の金管楽器の管(全長 2649 mm、74 区間。球面のマウスピースカップ、円錐のリードパイプ、円筒、テーパー、直径 300 mm のベッセルホーン形ベル)。[`tests/gen_sample_horn.py`](../../tests/gen_sample_horn.py) が数式から生成したもので、実在の楽器の管ではない。古いデータファイルにならい、コメント欄は Shift-JIS、改行は CR のみにしてある。パーサは両方を扱える |
| `zmensur_sample.men` | 変数、追加管、音孔、バルブ迂回を含む[拡張形式](zmensur.md)の例 |
| `zmensur_numbers.men` | 数値欄の変数、空白、明示的な `+` 符号、指数の例 |

## インピーダンス、ピーク、音圧分布

| ファイル | 内容 |
|----------|------|
| `test.imp` | `calcimp test.men` の結果。現在のプログラムの出力と同一 |
| `test.res` | `test.imp` に対する `imppeak` の結果 |
| `test.res.org` | 古い `imppeak` の結果(ヘッダが異なる) |
| `test.spd` | `test.res` のピークでの音圧分布(`calcspd -m -r`)。旧版の出力で、ヘッダとレベルの正規化が現在のプログラムと異なる |
| `dansa.imp`、`dansa.res` | **閉端**の `dansa_closed.men` に対する結果(奥の端が開口の `dansa.men` ではない)。`calcimp dansa_closed.men` は `dansa.imp` を $3\times10^{-6}$ dB 以内で再現し、`imppeak` は `dansa.res` と同じピークを与える |
| `samplehorn.imp`、`.res`、`.spd` | 架空の管に対する `calcimp`、`imppeak`、`calcspd -m -r samplehorn.res samplehorn.men > samplehorn.spd` の出力 |
| `test_impls.csv` | `imp2impls test.imp` の結果。`impls2imp`、`blow` の入力 |
| `fittest.csv` | $x = -3 \ldots 3$ での $y = -(x-0.5)^2$。多項式によるピーク近似のデータで、最大は $x = 0.5$ |

回帰テストは**入力**(`*.men`、`*.xy`、`test.imp` など)を使い、比較する結果はすべて再生成する。

## model202611

`sample/model202611/` には [horn_design](https://github.com/Yoshinobu-Ishizaki/horn_design) の Bb 管 model202611(右手補正あり)と、
[発音のしやすさの評価](evaluation.md)のスクリプトがある。`mouthpipe_variants.py`(吹込管の形を変えたメンズール)、`evaluate.sh`
(lipstab、blow -M、blow -R)、`sweep_summary.py`、marimo ノートブック `explore.py` である。結果は `out/` に出る(リポジトリには入れない)。

## XY データ

| ファイル | 内容 |
|----------|------|
| `test.xy` | 小さな管の形状を表す 3 点(x = 位置、y = 直径) |

## 音声

| ファイル | 内容 |
|----------|------|
| `tone.wav`、`tone.aiff` | 同じ音を WAV と AIFF で保存したもの。16 bit、モノラル、8000 Hz、4096 フレーム。440 Hz の正弦波と、その 2 倍音、3 倍音(振幅は 1、1/2、1/4)。[`tests/gen_tone.py`](../../tests/gen_tone.py)(標準ライブラリのみの Python、結果は決定的)で生成した |

```sh
uv run python -I tests/gen_tone.py sample/tone.aiff sample/tone.wav
uv run python -I tests/gen_sample_horn.py sample/samplehorn.men
```

`formant -f 440 -m 1500 tone.wav` は 440.4 Hz と 879.9 Hz の倍音を検出する(FFT のビン幅は 3.9 Hz)。
