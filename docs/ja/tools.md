# ツール一覧

[English](../en/tools.md) · [ドキュメント索引](../../README.ja.md#ドキュメント)

すべてのツールはコマンドラインプログラムである。
`PROGRAM -h` で使い方(日本語)、`PROGRAM -v` でバージョンを表示する。
`console` ブロック内の `$ ` で始まる行は `make check` が実行する([テスト](testing.md)を参照)。
各コマンドは [`sample/`](../../sample/) のコピーの中で実行され、出力が `tests/expected/` と比較される。
出力は先頭の数行だけを示す。

| 分類 | ツール |
|------|--------|
| [音響計算](#音響計算) | `calcimp` `calcspd` `imppeak` `imp2drsp` `imp2adm` `imp2corr` `imp2impls` `impls2imp` `resppeak` `blow` `lipstab` `sfft` `formant` |
| [メンズール関連](#メンズール関連) | `menlen` `menvol` `men2xy` `xy2men` `reversemen` `zmen2men` `righthand` |
| [XY データ関連](#xy-データ関連) | `reslice` `intrplte` `smoothing` `xysort` |

## 音響計算

### `calcimp` — 入力インピーダンス

```text
calcimp [-m maxfreq] [-s step | -n count] [-t temp] [-O]
        [-R pipe|buffle|none] [-D wall|none] [-o out | -o -] file.men
```

[メンズール](file-formats.md#men--メンズール管の形状)(通常または[拡張](zmensur.md))を読み、入力インピーダンスを `file.imp` に出力する(入力名の拡張子を置き換えた名前)。
理論は[理論](theory.md)を参照すること。

| オプション | 意味 |
|------------|------|
| `-m f` | 最高周波数。既定は 2000 Hz |
| `-s df` | 周波数刻み。既定は 2.5 Hz |
| `-n N` | 分割数(`-s` より優先。刻み = 最高周波数 / N) |
| `-t T` | 温度(℃)。既定は 24 |
| `-O` | インピーダンスの代わりに、開口端と入力端の音圧比を出力する |
| `-R` | 放射モデル。`pipe`(既定、フランジなし)、`buffle`(無限フランジ)、`none` |
| `-D` | `wall`(既定)は管壁損失を含め、`none` は含めない |
| `-o f` | 出力ファイル。`-` は標準出力 |
| `-V` | 詳細表示 |

```console
$ calcimp dansa.men
$ calcimp -O dansa.men
```

```text
freq,imp.real,imp.imag,mag
0.000000,0.0000000000E+00,0.0000000000E+00,0.0000000000E+00
2.500000,2.0032400420E+00,1.5910469949E+01,2.4101967034E+01
```

### `calcspd` — 音圧分布

```text
calcspd [-t temp] [-p step] [-s] [-m] (-f freq | -r file.res) [-o out] file.men
```

1 つまたは複数の周波数について、管に沿った音圧レベルを求める。
`-p` はメンズールをこの長さ(mm、既定 1)の小片に分割する。
`-s` は径段差の行を追加する(`men2xy -s` に合わせるため)。
`-m` はメンズールを XY 列として一緒に出力する。
`-r file.res` は [`imppeak`](#imppeak--インピーダンスのピーク) の結果から周波数を読む。
`-f` か `-r` のどちらかが必須である。

```console
$ calcspd -f 440 dansa.men
$ calcspd -t 20 -p 2 -f 440 dansa.men
$ calcspd -s -f 440 dansa.men
```

```text
SPD created from dansa.men
% 1FRQ(440.000000),
-33.979400,
-33.937393,
```

### `imppeak` — インピーダンスのピーク

```text
imppeak [-f points] [-n] [-d] [-o out.res] file.imp
```

`.imp` ファイルの共振ピークを探し、多項式で近似して精密化し(`-f` は片側の点数で既定 3、`-n` は近似なし)、[`.res` 表](file-formats.md#res--ピーク表imppeak)を出力する(既定は入力名の拡張子を `.res` にした名前)。
`-d` では、ドライバーズレスポンス([`imp2drsp`](#インピーダンスのその他のツール)をローパスフィルタしたもの)のピークを探す。

```console
$ imppeak -o peak.res test.imp
$ imppeak -d -o peak_d.res test.imp
$ imppeak -n -o peak_n.res test.imp
```

```text
peaks of test.imp
%No,NOTE,HEIKINRITU,FRQ,CENT,dB
1,Eb,155.563492,83.066620,-1086.195323,77.472913
2,Eb,311.126984,253.253643,-356.304603,72.921141
```

### インピーダンスのその他のツール

いずれも `.imp` 形式を読み、標準出力に書く。

| ツール | 目的 |
|--------|------|
| `imp2drsp [-L] [-H] file.imp` | ドライバーズレスポンス。倍音のレベル平均([理論](theory.md#9-派生する量))。`-L` は線形平均、`-H` は下の倍音を使う |
| `imp2adm file.imp` | アドミッタンス $Y = 1/Z$ |
| `imp2corr [-a] file.imp` | スペクトルの自己相関。`-a` はアドミッタンスの自己相関 |
| `imp2impls [-d] [-f] file.imp` | 逆 FFT によるインパルス応答。`-d` はその微分、`-f` は FRARSIS の `.frsp` ファイルの 33 行のヘッダを飛ばす |
| `impls2imp file` | インパルス応答からインピーダンスに戻す |

```console
$ imp2drsp test.imp
$ imp2adm test.imp
$ imp2corr test.imp
$ imp2impls test.imp
$ imp2impls -d test.imp
$ impls2imp test_impls.csv
```

```text
time,response
0.0000000000E+00,5.4347630577E+05
2.5000000000E-04,1.0365405603E+05
```

### `resppeak` — ARSIS の `.resp` ファイルのピーク

```text
resppeak [-n] [-f points] [-o out] file.resp
```

旧 ARSIS 測定システムの応答ファイルのピークを探す(テーブルデータの近似はしない)。
`.resp` のサンプルがないため、*回帰テストの対象外*である。

### `blow` — 演奏音の合成

```text
blow [options] impulse.csv
```

[`imp2impls`](#インピーダンスのその他のツール)のインパルス応答を唇のモデルと畳み込み、結果を 16 bit の WAV ファイルに書く(既定は入力名に `.wav` を付けた名前)。
`blow` は唇を共振する振動子としてモデル化する。
`-Y` でそのバネが非線形になり、`-P` は呼気圧(Pa)、`-H/-D/-W` は唇の寸法、`-C` はカップ直径、`-n` は粘性を指定する。
そのほか `-Q`、`-s/-p`(開始と終了の唇周波数)、`-a`(アタック時間)、`-t`(時間)、`-S`(振幅限界の係数)、`-A`(バネの角度)、`-g`(唇の静止時の開き、mm。`-A` で分ける)、`-F`/`-T`(目標周波数と許容セント)、`-N`(畳み込み点数。既定はインパルス応答の全長)がある。
`-o` で出力ファイル名を指定する。全オプションは `blow -h` で表示される。

音のサンプリング周波数はインパルス応答のものと同じで、`calcimp` で計算した**最高周波数の 2 倍**になる。
`calcimp` の既定の範囲(0 から 2000 Hz)では 4000 Hz になり、聴くには低すぎる。8000 Hz 未満のときは警告を表示する。
試聴用には、インピーダンスを 22050 Hz(44100 Hz になる)または 24000 Hz(48000 Hz になる)まで計算する。

```sh
calcimp -m 22050 samplehorn.men               # samplehorn.imp(0 から 22050 Hz)
imp2impls samplehorn.imp > horn_impls.csv     # インパルス応答(dt = 1/44100 s)
blow -t 1 -o horn.wav horn_impls.csv          # 44100 Hz で 1 秒の音
```

数 kHz を超えると、ベルの太い部分では `calcimp` の平面波のモデルの精度が下がるので、高い倍音は目安と考えること。

`-s`(と `-p`)で指定するのは**唇の共振周波数**で、出したい音の高さではない。
`blow` の唇は 2 方向に動き、`-s` のバネの強さを `-A` で分け合う(前後 $k\cos A$、上下 $k\sin A$)。
質量は共通なので、それぞれの共振は $f_s\sqrt{\cos A}$ と $f_s\sqrt{\sin A}$ になる。

* 前後方向(外向き): 呼気圧 $P$ とマウスピースの音圧 $p$ の差で唇が開く($W H (P-p)$)。バネは静止時の開き $g\cos A$ に引き戻す。このような弁は自分の共振より**高い**周波数で鳴る。
* 上下方向(シャッター): アパチュアを通る噴流の圧力はベルヌーイの式により $P - \rho v^2/2 = p$ で、唇の口腔側には $P$ がかかる。そのため $-W D (P-p)$ の力が働き、差圧(噴流の速さ)が大きいほど唇は閉じる向きに押される。バネは静止時の開き $g\sin A$ に引き戻す。この動きは自分の共振より**低い**周波数で鳴る。

静止時の開き `-g`(既定 0.5 mm)は1つの開口で、バネの角度で前後 $g\cos A$ と上下 $g\sin A$ に分ける。`-A 0` は文献の静止開口 $g$ をもつ1自由度・外向きの唇、`-A 90` はシャッターだけになる。
1.7.1 までは `-g` は上下方向だけの開き(前後方向は静止時に閉じていた)だったので、それで計算したこの下の数値と[評価](evaluation.md)の数値は、この版から変わる。

既定(`-A 45 -g 0.5`)では、低音域で閉じる力が静止時の開きを上回るので、前後方向の動きが主になる。
共鳴の高さで鳴らすには、唇をそれより 20〜25 % ほど低く設定する(ホルンの 235 Hz の共鳴は、唇を 176〜188 Hz にするとおよそ ±50 セント以内で鳴る)。
高音域では唇はシャッターとして働くので、角度を大きくし、唇を出したい音より高く設定する。
たとえば Bb 管の 8 倍音(469.8 Hz)は、`-A 70 -g 1.5 -s 560`〜`600` や `-A 75 -g 1 -s 600` でおよそ ±20 セント以内で鳴る。
組み合わせによっては(`-g` が大きい、`-A` が 90 に近い)、1〜1.5 kHz の不自然な高い発振になる。
`-s` から `-p` へゆっくり変化させると、どの唇の周波数がどの共鳴に引き込まれるかが分かる。`-p` を省くと唇の周波数は `-s` のまま
変わらない(1.6.0 までは `-p` の既定値が 440 Hz で、唇の周波数が 440 Hz へ動いていた)。

`-F f` は目標の周波数に合わせて唇のパラメータを選ぶ。
`-A` 45/60/70/75、`-g` 0.5/1/1.5 mm、唇の周波数 `f` の 0.6〜1.4 倍で短い試し吹きをし、目標に近い候補から順に本番の長さで音を作り、`-T` セント(既定 30)以内で安定した最初のものを採る。
コマンドラインで `-A` や `-g` を指定すると、その値に固定して探す。
選んだパラメータと音の周波数を表示する。鳴らなければファイルを作らず終了コード 1 で終わる(唇のモデルかパラメータではその音が出せないということ)。
44100 Hz では 1 回の探索は数秒で終わる。たとえば `blow -F 469.8 -t 1 horn.csv` は Bb 管の 8 倍音に `-A 60 -g 1.5 -s 549.7`(−2 セント)を選んだ。

`-R P2` は口腔内圧を、`-t` の前半で `-P` から `P2` まで直線的に上げ、後半で下げる(クレッシェンドとデクレッシェンド。
このとき `-a` は使わない)。この掃引で音のダイナミックレンジや倍音の切り替わり(上へ移る圧と戻る圧)を調べる方法は[発音のしやすさの評価](evaluation.md)を参照すること。

`-K file` は口腔内圧を `t,P` の行のファイルから取る(行の間は直線、最後の行の後は一定。`-P`、`-R`、`-a` より優先)。
`-L f` は鳴っている音の高さを `f` に保つ(耳で聞いて合わせる奏者にあたる)。20 ms ごとに直近 40 ms の音の高さを測り、
唇の周波数(`-s` が初期値)を 1 回に 2 % までの範囲で直す。鳴っていないときや 150 セント以上離れている(別の倍音)ときは直さない。
負の `-L` は測るだけで直さない。`-j g|Q|H` は唇の周波数(`-j s`、既定)の代わりにそのパラメータを直す。
`-l log` は測るたびに `t,P,flip,f,cents,prms,par` を書く(`par` は `-j` のパラメータの値)。

```sh
printf '0,1150\n3,1150\n43,4000\n' > ramp.csv
blow -A 60 -g 1 -K ramp.csv -s 387.8 -L 341.8 -l hold.csv -t 43 -o hold.wav horn.csv
```

`-M P1,P2,...` は音の代わりに吹奏マップを書く。口腔内圧ごとに、唇の周波数を `-s` から `-p`
まで `-c` セント刻み(既定 10)で変えて `-t` 秒ずつ計算する(定常になるには 1〜1.5 秒必要)。
各点で `P,flip,f,n,cents,prms,gain` を 1 行出力する。後半が定常に鳴ったときの周波数(鳴らなければ
空)、インパルス応答から求めた最も近い共鳴の番号、そこからのずれ(セント)、後半の音圧の実効値、
`gain = prms/P`(口腔内圧をどれだけ音にするか、鳴りやすさ)である。最後に圧力と共鳴ごとの要約を
`#` で始まる行で出力する。`count` はその共鳴で鳴った唇周波数の数(`lip_width` = count × 刻み、
唇で鳴らせる範囲)、`cents_lo`〜`cents_hi`(`width`)は唇周波数が途切れない最も長い区間での音の
高さの範囲(その圧力で音程を動かせる幅)、最後の 2 つは gain の最大と平均である。44100 Hz では
1 点(44100 Hz で 1.5 秒の音)に 0.06 秒ほどかかる。どこを調べるかは `lipstab` で見当を付けるとよい。

```sh
calcimp -m 22050 samplehorn.men && imp2impls samplehorn.imp > horn.csv
blow -M 1500 -A 60 -g 1 -s 231 -p 320 -c 300 -t 1 horn.csv
```

```console
$ blow -t 0.05 -o out.wav test_impls.csv
$ blow -t 0.05 test_impls.csv
```

### `lipstab` — 共鳴ごとの鳴りやすさ(線形安定性)

`lipstab` は `blow` の唇モデルを口腔内圧 P の静止状態のまわりで線形化し、入力インピーダンスの
共鳴ごとに、小さな振動が成長し始める条件を求める。ループ利得 Z·Y/Cs(Y は唇の小信号の流量
アドミタンス)が位相 0 で 1 になる条件である。各共鳴は隣の共鳴との中点の間だけで探すので、
どの共鳴が勝つかに関係なく、共鳴ごとにしきい値が求まる。`blow` の探索が数分かかるのに対し、
数秒で終わる。

唇の周波数を `-s` から `-p` まで `-c` セント刻みで変え、唇の周波数と共鳴の組ごとに
`flip,n,fres,Pth,fosc,cents,win` を 1 行出力する。しきい圧(Pa)、しきい値での音の周波数、
共鳴からのずれ(セント)、その共鳴のしきい圧が最も低ければ 1 である。最後に共鳴ごとの要約を
`#` で始まる行で出力する。

| 列 | 意味 |
|---|---|
| `Pth_min`、`flip_at_min` | 最も低いしきい圧と、そのときの唇の周波数。低いほど鳴らしやすい。口腔内圧がこれを越えるとその共鳴が鳴りうる |
| `cents_lo`、`cents_hi`、`width` | この共鳴のしきい圧がすべての共鳴の中で最も低い(この共鳴が勝つ)唇周波数での音の高さの範囲(共鳴からのセント)。音程を動かせる幅 |
| `sensitivity` | その範囲での d(log fosc)/d(log flip)。音の高さが唇にどれだけ追従するか |
| `lip_width` | その唇周波数の範囲の幅(セント)。唇をどれだけ正確に合わせる必要があるか |

しきい圧が `-P`(既定 3000 Pa)を越える共鳴は除く。Bb 管(`-A 60 -g 1`)で `blow -M` と比べると、
しきい圧はその圧力で鳴る共鳴を正しく示す(5 倍音は 601 Pa、7 倍音は 934 Pa、9 倍音は 1322 Pa、
10 倍音は 1733 Pa から。`blow -M` ではそれぞれ 700、1000、1500、2000 Pa で鳴り始めた)。範囲の
上端はおよそ 20 セント以内で一致する。下端は中音域の共鳴では合う(6 倍音で −84 セント、`blow -M`
では −62〜−74 セント)が、低い共鳴では低すぎる。圧力が高いと `blow` はより高い共鳴に移るが、
線形解析ではそれが分からないためである。

唇のオプション `-H -D -W -C -n -Q -A -g` と既定値は `blow` と同じ。`-r rate` を指定すると、
そのサンプリング周波数での `blow` の時間刻み(後退差分の唇の運動方程式と 1 サンプルの遅れ)を
使う。44100 Hz ではしきい圧が 1 割ほど高くなる。`-r 44100` では、しきい圧と周波数が `blow` と
数 % で一致する(Bb 管の 5 倍音で 623.6 Pa、284 Hz。唇の周波数を固定した `blow` は
610〜640 Pa の間で 291 Hz で鳴り始める)。`fosc` はしきい値での周波数で、それより高い圧力では
音の高さが動き、別の共鳴に移ることもある。

```console
$ lipstab -A 60 -g 1 -s 150 -p 600 -c 20 samplehorn.imp
```

### `sfft`、`formant`、`wavread` — 音声ファイルの解析

```text
sfft    [-V] [-c channel] [-n frame] [-o out.csv] file.wav
formant [-c channel] -f freq [-m maxfreq] [-r] [-o out.csv] file.wav
wavread file.wav
```

* `sfft`: 短時間 FFT。`-n` サンプル(既定 2048)のフレームごとに 1 列で、レベル(dB)を `NAME_sfft0.csv`(`0` はチャンネル)に書く。
* `formant`: ハニング窓つきの FFT で、基本周波数 `-f` の倍音ピークを探し、`NAME_fmnt0.csv` に書く。
* `wavread`: サンプルを `index,value` の形で出力する。

入力は WAV でも AIFF でもよい(16 bit PCM。[ファイル形式](file-formats.md#音声ファイル)を参照)。形式は中身から判別する。
`NAME` は入力名から拡張子を除いたものである。

```console
$ wavread tone.wav
$ sfft tone.wav
$ formant -f 440 -m 1500 tone.wav
$ wavread tone.aiff
```

```text
No.,frq,dB
1,440.429688,-27.552772
2,879.882812,-33.220648
O.A.,,-26.510798
```

`sample/tone.wav`(同じサンプルの `tone.aiff` もある)は 2 つの倍音を持つ 440 Hz の音である。[サンプルデータ](samples.md)を参照すること。

## メンズール関連

| ツール | 目的 |
|--------|------|
| `menlen file.men` | 全長(mm) |
| `menvol [-t thickness] file.men` | 殻の体積(mm³)。板厚は法線方向のオフセットで、既定 0.5 mm |
| `men2xy [-n] [-s] [-p step] file.men` | メンズール → XY(距離、直径)。`-s` は径段差を加え、`-p` は長い要素を分割する |
| `xy2men [-n] [file.xy]` | XY → メンズール(ファイルなしなら標準入力) |
| `reversemen [-n] file.men` | 向きを反転する |
| `zmen2men file` | [拡張メンズール](zmensur.md)を通常のメンズールに展開する |
| `righthand [-n] [-L length] file.xy` / `-r` | ベルに入れた手の補正を加える(XY データはベル側からマウスピース側へ並べる。`-L` は手の挿入深さで既定 220 mm)。`-r` は代わりに手のモデル `x,section,diameter` を出力する |

```console
$ menlen dansa.men
$ menvol dansa.men
$ men2xy dansa.men
$ men2xy -s dansa.men
$ xy2men test.xy
$ xy2men -n test.xy
$ reversemen dansa.men
$ zmen2men dansa.men
$ righthand -r
```

```text
dansa test
0.000000,10.000000,
5.000000,12.000000,here is a comment
15.000000,10.000000,
```

## XY データ関連

| ツール | 目的 |
|--------|------|
| `reslice (-p pitch \| -x xfile) [-n] file.xy` | 一定の刻み(線形補間)、または `xfile` の x 値で切り直す |
| `intrplte [-p pitch \| -x xfile] [-d 1\|2] [-n] [file.xy]` | GSL の補間による同様の処理。`-d` は 1 階または 2 階の微分を出力する |
| `smoothing [-n pts] file.xy` | FFT による平滑化。帯域幅は 2·pts+1(既定 pts = 10) |
| `xysort file.xy` | 最初の点から近い順に並べ替える |

```console
$ reslice -p 5 test.xy
$ reslice -x test.xy test.xy
$ intrplte test.xy
$ smoothing -n 3 test.xy
$ smoothing test.xy
$ xysort test.xy
```

## ビルドされるがインストールされないプログラム

`make` は開発と実験に使う小さなプログラムもビルドする。
`testcdiv`、`specfun_test`、`funcptr`、`wnlr`、`radimp`、`test_imp`、`wavread`、`notetest`、`polyfittest` である。
これらはサポート対象のツールではない。
