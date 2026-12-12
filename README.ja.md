# windimp

[English](README.md)

windimp は、**管楽器の音響**を計算するコマンドラインプログラム集である。
管の形状(メンズール)から入力インピーダンスと音圧分布を計算し、共振のピークを求める。
インピーダンス曲線をインパルス応答や演奏音に変換する。
Linux、Windows(MSYS2/MinGW-w64)、macOS で使える。

windimp は、作者の以前のツール集 *kanutils* の音響計算部分を引き継いだものである。
プログラム名(`calcimp`、`imppeak` など)は変えていないので、既存のスクリプトはそのまま動く。
kanutils の CAD と 3 次元の作図ツール(`law`、`wrap`、`wappen`、`dxf2rtx`、`r3drot` など)は windimp に含まない。

```console
$ calcimp dansa.men
$ imppeak -o peak.res test.imp
$ calcimp samplehorn.men
```

* **音響計算**: `calcimp`(入力インピーダンス、分岐、音孔、バルブ)、`calcspd`、`imppeak`、`imp2drsp`、`imp2impls`、`blow`、`sfft` など
* **メンズール関連**: `menlen`、`menvol`、`men2xy`、`xy2men`、`reversemen` など
* **XY データ関連**: `reslice`、`intrplte`、`smoothing`、`xysort`

## ドキュメント

English: [`docs/en`](docs/en/) · 日本語: [`docs/ja`](docs/ja/)

| 項目 | English | 日本語 |
|------|---------|--------|
| ツール一覧 | [tools](docs/en/tools.md) | [ツール一覧](docs/ja/tools.md) |
| ファイル形式(`.men`、`.xy`、`.imp`、`.res`、`.spd` など) | [file formats](docs/en/file-formats.md) | [ファイル形式](docs/ja/file-formats.md) |
| 拡張メンズール(変数、音孔、バルブ) | [zmensur](docs/en/zmensur.md) | [拡張メンズール](docs/ja/zmensur.md) |
| 理論と数式 | [theory](docs/en/theory.md) | [理論](docs/ja/theory.md) |
| サンプルデータ | [samples](docs/en/samples.md) | [サンプルデータ](docs/ja/samples.md) |
| 回帰テスト | [testing](docs/en/testing.md) | [テスト](docs/ja/testing.md) |

文書は LaTeX の数式(`$...$`)を使う。GitHub と VS Code の拡張機能 *Markdown Preview Enhanced* で表示できる。

## ビルドとインストール

必要なもの: C コンパイラ、GNU autotools、および次のライブラリ。

* [GSL](http://www.gnu.org/software/gsl/) 1.11 以上
* [FFTW3](http://www.fftw.org/)
* [GLib 2](http://www.gtk.org/) 2.12 以上

### Ubuntu / Debian

```sh
sudo apt update
sudo apt install -y build-essential automake autoconf pkg-config \
     libglib2.0-dev libgsl-dev libfftw3-dev python3

cd src
aclocal && autoheader && automake --add-missing && autoconf
./configure
make
make check          # 任意: 回帰テストを実行する
sudo make install   # /usr/local/bin にインストールする
```

`./configure --help` でオプションを確認できる。

| オプション | 効果 |
|------------|------|
| `--enable-sjis` | 実行時の出力を Shift-JIS にする(Windows のコンソール用)。ソースは UTF-8 |
| `CFLAGS=...` | コンパイラのフラグ(既定は `-g -O2`。`-Wall` は常に付く) |

### Windows(MSYS2 + MinGW-w64)

<https://www.msys2.org/> からインストーラをダウンロードしてインストールし、*MSYS2 UCRT64* のターミナルを起動して次を実行する。

```sh
pacman -Syuu
pacman -S mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-autotools \
          mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-glib2 \
          mingw-w64-ucrt-x86_64-gsl mingw-w64-ucrt-x86_64-fftw \
          mingw-w64-ucrt-x86_64-python
```

(`python` は `make check` にだけ必要である。)

そのあとは上の Ubuntu の手順に従う。
最後に `make bin` を実行すると、実行ファイルが `src/windimp_bin` にコピーされる。これを適当な場所に移動して使う。

> ビルド関連ファイルの最近の整理のあと、Windows でのビルドは**再確認していない**。
> ビルドとテストは Linux の GCC でのみ行った。

### macOS

Xcode Command Line Tools(C コンパイラ)と、[Homebrew](https://brew.sh/) でライブラリを入れ、Linux と同じ手順でビルドする。

```sh
xcode-select --install
brew install automake autoconf pkg-config glib gsl fftw

cd src
aclocal && autoheader && automake --add-missing && autoconf
./configure --prefix="$HOME/.local"   # 既定の /usr/local に入れる場合は sudo make install
make
make check
make install
```

> windimp は macOS でまだビルドしていない。
> 前身の kanutils 1.7 は 2025 年 10 月に macOS でビルドできたが、そのときは cephes-lib のためにリンカの回避策が必要だった。
> 今は cephes-lib を使わないので、プラットフォーム固有の設定はいらない。
> Apple Silicon では `long double` が `double` と同じ精度なので、ストルーブ関数 $H_1$ の精度は $10^{-11}$ ではなく $10^{-9}$ 程度になる(`src/specfun.c` を参照)。`make check` はこれを見込んでいる。

### Docker

```sh
docker build -t windimp .
docker run -it windimp
```

イメージは、ソースツリーから windimp をビルドする(プライベートリポジトリへのアクセスやトークンは不要)。
`make check` を実行し、プログラムを `/usr/local/bin` にインストールする。

Windows で Docker を使うには WSL2 が必要である。
手順は次のとおり。

1. コントロールパネルの「Windows の機能の有効化または無効化」で、「Linux 用 Windows サブシステム」と「仮想マシン プラットフォーム」を有効にする(再起動が必要)。
2. コマンドプロンプトで `wsl --install -d ubuntu` を実行し、適当なユーザー名とパスワードを設定する。
3. `wsl -u <username>` でログインし、<https://docs.docker.com/engine/install/ubuntu/> の説明のとおり Docker をインストールする。
4. `sudo service docker start` で起動し、`sudo usermod -aG docker <username>` で `<username>` が Docker を使えるようにする。

Docker が起動しない場合は、iptables を旧版に切り替える。

```sh
sudo update-alternatives --set iptables /usr/sbin/iptables-legacy
sudo update-alternatives --set ip6tables /usr/sbin/ip6tables-legacy
```

## 試してみる

```sh
cp -r sample /tmp/work && cd /tmp/work
calcimp dansa.men            # dansa.imp を作る(801 行、0 から 2000 Hz)
imppeak dansa.imp            # 共振ピークの dansa.res を作る
calcspd -f 440 dansa.men     # 440 Hz での管に沿った音圧

# 演奏音: 44100 Hz の音にするため、インピーダンスを 22050 Hz まで計算する
calcimp -m 22050 samplehorn.men
imp2impls samplehorn.imp > horn_impls.csv
blow -t 1 -o horn.wav horn_impls.csv
```

## リポジトリの構成

| パス | 内容 |
|------|------|
| `src/` | C のソース、`configure.ac`、`Makefile.am` |
| `sample/` | 入力データと結果の例。[サンプルデータ](docs/ja/samples.md)を参照 |
| `tests/` | 回帰テスト(`make check`)。[テスト](docs/ja/testing.md)を参照 |
| `docs/` | ドキュメント(英語と日本語) |
| `Dockerfile` | コンテナのビルド |

## バージョン

* windimp 1.6.0(2026-12-14): `blow -F f` は目標周波数 `f` で安定して鳴る唇のパラメータ(`-A`、`-g`、`-s`)を探す(`-T` セント以内、既定 30)。見つからなければ終了コード 1 で終わる
* windimp 1.5.0(2026-12-13): `blow` の唇の上下方向(シャッター)の動きを、噴流のベルヌーイ圧による力 $-WD(P-p)$ と静止時の開き(新しいオプション `-g`、既定 0.5 mm)で計算するようにした。高音域も共鳴の高さで鳴る(Bb 管の 8 倍音でおよそ ±20 セント以内)
* windimp 1.4.0(2026-12-13): `imp2impls` が正しい大きさのインパルス応答を出力するようにした(`calcimp` の周波数刻みの分だけ小さく、`blow` などの合成プログラムで管の効きが弱くなっていた)。`impls2imp` は元のインピーダンスを返す(2 倍になっていた)。合成プログラムは既定でインパルス応答の全長を畳み込む(`-N`/`-n` の既定 2048 は 44100 Hz では 46 ms 分しかなく、短い応答では範囲外を読んでいた)。`-s` は唇の周波数で、出したい音より 20〜25 % ほど低くすることを文書に書いた
* windimp 1.3.1(2026-12-13): 同じ位置から 2 つの分岐が出る管で、長さ 0 の区間が管を短絡していた不具合を修正した(`calcimp` のインピーダンスの誤り、`calcspd` の `-inf`/`nan`)。区間の分割が積和演算(FMA)の有無で変わらないようにした。エラー終了は Windows でも 255 を返す。Linux・macOS・Windows(MSYS2 UCRT64)で CI を行う
* windimp 1.3.0(2026-12-12): 合成プログラムは、サンプリング周波数が 8000 Hz 未満のとき警告を表示する。サンプリング周波数は `calcimp` の最高周波数の 2 倍になること(44100 Hz には `calcimp -m 22050`)を文書に書いた
* windimp 1.2.0(2026-12-12): 音声の出力を AIFF から WAV に変えた(`blow`、`sblow` など)。`sfft`、`formant`、`wavread`(旧 `aiffread`)は WAV と AIFF の両方を読む。Apple の著作権表示がある `aiff.c` をなくし、すべてのソースが MIT ライセンスになった。音声ファイルをバイナリモードで開くようにした(Windows で必要)
* windimp 1.1.0(2026-12-12): cephes-lib を不要にした(`./configure && make` だけでビルドできる。1次のストルーブ関数 H1 は `specfun.c` で計算し、1次のベッセル関数 J1 は GSL を使う)。`blow` が最初のステップで未初期化の圧力を読んでいた問題と、AIFF 出力で正側に振り切れたときの値の誤りを修正した
* windimp 1.0.0(2026-12-12): windimp としての最初の公開。kanutils 1.8.0 をもとに、CAD と 3 次元のツールを削除し、サンプルデータを架空の管だけにした

それ以前の版の名前は kanutils だった。

* 1.8.0(2026-10-10): バグ修正(未初期化メモリ、範囲外アクセス、無限ループ)、回帰テスト、英語と日本語のドキュメント、`mensur.c` の `zmensur.c` への統合
* 1.7.0(2025-10-21): FFTW3 対応と Windows でのコンパイル修正
* 1.6.2(2013-09-19): メンズール分割の新方式

詳細は [src/ChangeLog](src/ChangeLog) を参照すること。

## ライセンス

MIT ライセンス([LICENSE](LICENSE))、Copyright (c) 1998-2026 Yoshinobu Ishizaki。

GPL のライブラリ GSL と FFTW3 をリンクしたバイナリは、GPL で配布する必要がある。
詳細は [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) を参照すること。
