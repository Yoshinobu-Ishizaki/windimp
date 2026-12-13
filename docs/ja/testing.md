# テスト

[English](../en/testing.md) · [ドキュメント索引](../../README.ja.md#ドキュメント)

回帰テストは、[`sample/`](../../sample/) のデータに対してプログラムを実行し、結果を保存済みの基準ファイル(ゴールデンファイル)と比較する。

```sh
cd src
make check                  # ビルドしたうえで、以下をすべて実行する
../tests/run_tests.sh       # テストだけを ../src に対して実行する
SRC=/path/to/bindir ../tests/run_tests.sh   # 別のビルドをテストする
```

`run_tests.sh` には `python3` が必要である(`uv` があればそれを使う)。ほかのパッケージは要らない。

## テストの書き方

`tests/cases.tsv` に 1 行 1 テストで、タブ区切りで書く。

```text
name <TAB> command <TAB> files [<TAB> rel_tol <TAB> abs_tol]
calcimp_dansa	calcimp dansa.men	dansa.imp
```

* **command**: プログラム名と引数。`sample/` の新しいコピーの中で実行される(`$SRC` はバイナリのディレクトリで、`&& "$SRC/other" ...` のように別のプログラムも呼べる)。
* **files**: 標準出力と終了ステータスに加えて比較する、コマンドが作るファイル(なければ `-`)。コマンドの実行前に削除される。
* **rel_tol、abs_tol**: 任意の数値許容誤差(既定は相対 $10^{-9}$、絶対 $10^{-12}$)。

期待結果は `tests/expected/NAME/`(`stdout`、`rc`、指定したファイル)に保存する。
`tests/compare.py` がフィールド単位で比較する。数値は許容誤差内で一致し、それ以外は完全に一致する必要がある。

`tests/check_doc_examples.py`(`run_tests.sh` が呼ぶ)は、ドキュメントの ` ```console ` ブロックにある `$ command` 行が、いずれかのテストのコマンドに一致することも確認する。
このため、ドキュメントの例が古くなることはない。

## テストの追加と変更

1. `tests/cases.tsv` に行を追加する。新しい入力ファイルは `sample/` に置く。
2. `UPDATE=1 tests/run_tests.sh` で基準ファイルを生成する(期待ファイルを**すべて**書き換えるため、`git status` で意図したファイルだけが変わったことを確認する)。
3. `tests/run_tests.sh` を 2 回実行し、毎回同じ結果になることを確認する。

差を理解しないまま、失敗するテストを通すために基準ファイルを再生成してはならない。
数値が変わったなら、それはバグ修正(コミットメッセージに理由を書く)か、リグレッションのどちらかである。

## 開発中に使う強力な確認

* **AddressSanitizer と UBSan**

  ```sh
  cp -r src /tmp/asan && make -C /tmp/asan/src clean
  make -C /tmp/asan/src CFLAGS="-O1 -g -fsanitize=address,undefined" \
       LDFLAGS="-fsanitize=address,undefined"
  ASAN_OPTIONS=detect_leaks=0 SRC=/tmp/asan/src tests/run_tests.sh
  ```

* **未初期化メモリ**(ASan では検出できない): `-ftrivial-auto-var-init=pattern` でビルドし、`MALLOC_PERTURB_=165`(90 と 255 も試す)を付けて実行する。
  基準ファイルとの差は、未初期化メモリを読んでいる証拠である。

この方法で実際のバグが複数見つかった。[ChangeLog](../../src/ChangeLog) を参照すること。

## 継続的インテグレーション

GitHub Actions([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml))が、PR のたび(と手動実行のとき)に Linux、macOS(Apple Silicon)、Windows(MSYS2 UCRT64)でビルドし、`make check` を実行する。

## テストされないもの

* `resppeak`(ARSIS の `.resp` ファイルが必要)
* 開発用にだけビルドされるプログラム([ツール一覧](tools.md)を参照)
* 一部(`menlen /dev/null`)を除くエラー経路
* FFT を使うツール(`sfft`、`formant`、`impls2imp`)の数値結果。FFTW が CPU によって丸めを変える可能性があるため、緩い許容誤差で比較している。

## Docker

[`Dockerfile`](../../Dockerfile) は、ソースツリーから windimp をビルドし、イメージの作成中に `make check` を実行する。
`docker build` が成功すれば、コンテナ内ですべてのテストが通ったことになる。
