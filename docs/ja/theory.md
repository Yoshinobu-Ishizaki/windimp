# 理論: calcimp による入力インピーダンスの計算

[English](../en/theory.md) · [ドキュメント索引](../../README.ja.md#ドキュメント)

本書は `src/zmensur.c` と `src/calcimp.c` に実装されている式をそのまま記述する。
数式は LaTeX で書く(行内は `$...$`、別行は `$$...$$`)。
GitHub と VS Code の Markdown Preview Enhanced で表示できる。

## 1. モデル

管楽器の管内を、短い円筒または円錐の列(メンズール、[ファイル形式](file-formats.md)を参照)で近似する。
第 $j$ 区間の長さを $L_j$、入力側の直径を $d_{1}$(`df`)、出力側の直径を $d_{2}$(`db`)とする。
先頭の区間がマウスピース(入力)側で、ファイルの最終行が開口端または閉端である。

各区間は平面波で扱い、時間依存を $e^{i\omega t}$($\omega = 2\pi f$)とする。
区間両端の音圧 $p$ と体積速度 $u$ は伝達行列で結ばれる。

$$
\begin{pmatrix} p_\text{in} \\ u_\text{in} \end{pmatrix}
=
\begin{pmatrix} m_{11} & m_{12} \\ m_{21} & m_{22} \end{pmatrix}
\begin{pmatrix} p_\text{out} \\ u_\text{out} \end{pmatrix}
$$

## 2. 空気の定数(温度 $T$ は摂氏)

`calcimp -t T`(既定は $T = 24$ ℃)で次の値を使う。

$$
c_0 = 331.45\sqrt{1 + \frac{T}{273.16}}\ \text{m/s},\qquad
\rho = 1.2929\,\frac{273.16}{273.16 + T}\ \text{kg/m}^3,
$$

$$
\mu = \bigl(18.2 + 0.0456\,(T - 25)\bigr)\times 10^{-6}\ \text{Pa·s},\qquad
\nu = \frac{\mu}{\rho},\qquad
Z_0 = \rho c_0 .
$$

比熱比 $\gamma = 1.4$ とプラントル数 $\mathrm{Pr} = 0.72$ は定数である。

## 3. 管壁摩擦と熱損失(`-D wall`、既定)

平均直径 $d = (d_1 + d_2)/2$ の区間の減衰定数は次の式になる。

$$
\alpha = \left(1 + \frac{\gamma - 1}{\sqrt{\mathrm{Pr}}}\right)
\frac{\sqrt{2\omega\nu}}{c_0\, d}
$$

複素波数は次の式で与える。

$$
k = \sqrt{k_0\bigl(k_0 + 2(1 - i)\,\alpha\bigr)},\qquad k_0 = \frac{\omega}{c_0}
$$

$k$ の実部が位相速度の低下を、虚部が損失を表す。
`-D none` では損失を無視して $k = k_0$ とする。

## 4. 伝達行列

$x = kL$、$S = \pi d^2/4$ とおく。

**円筒**($d_1 = d_2$):

$$
\mathbf{M}_\text{cyl} =
\begin{pmatrix}
\cos x & \dfrac{i Z_0}{S}\sin x \\[2mm]
\dfrac{i S}{Z_0}\sin x & \cos x
\end{pmatrix}
$$

**円錐**($d_1 \ne d_2$): $r_1 = d_1/2$、$r_2 = d_2/2$、$\Delta = r_2 - r_1$ として次の式を使う。

$$
\begin{aligned}
m_{11} &= \frac{r_2\, x\cos x - \Delta\sin x}{r_1\, x}, &
m_{12} &= \frac{i Z_0 \sin x}{\pi r_1 r_2},\\[1mm]
m_{21} &= \frac{-i\pi\bigl[\Delta^2 x\cos x - (\Delta^2 + x^2 r_1 r_2)\sin x\bigr]}{k^2 L^2 Z_0}, &
m_{22} &= \frac{r_1\, x\cos x + \Delta\sin x}{r_2\, x}
\end{aligned}
$$

これは円錐ホーンに対するウェブスターのホーン方程式の厳密解である。

$$
\frac{1}{S(x)}\frac{d}{dx}\!\left(S(x)\frac{dp}{dx}\right) + k^2 p = 0,
\qquad S \propto x^2
$$

$\Delta \to 0$ で $\mathbf{M}_\text{cyl}$ に一致する。

## 5. 開口端の放射インピーダンス

最終直径の半径を $a$、$S = \pi a^2$、$k = \omega/c_0$(実数)とし、
$J_1$ と $\mathbf{H}_1$ をそれぞれ 1 次のベッセル関数とストルーブ関数とする。

$$
Z_\text{baffle} = \frac{Z_0}{S}\left[\,1 - \frac{J_1(2ka)}{ka} + i\,\frac{\mathbf{H}_1(2ka)}{ka}\right]
$$

は無限バッフル中のピストンの放射インピーダンスである(`-R buffle`)。
既定の `-R pipe` はフランジなしの管を近似し、実部を 0.5 倍、虚部を 0.7 倍する。

$$
Z_r = \frac{Z_0}{S}\left[\,0.5\left(1 - \frac{J_1(2ka)}{ka}\right) + 0.7\, i\,\frac{\mathbf{H}_1(2ka)}{ka}\right]
$$

`-R none` は $Z_r = 0$(単純な開口端)とする。
終端行の $d_f \le 0$ は閉端で、$u = 0$ を課す。

## 6. 入力インピーダンス

最終セルで $Z_o = Z_r$ とおき、マウスピース側へ区間ごとに伝播する。

$$
Z_\text{in} = \frac{p_\text{in}}{u_\text{in}}
= \frac{m_{11} Z_o + m_{12}}{m_{21} Z_o + m_{22}}
$$

`calcimp` が出力するのは**音響インピーダンス密度**である。
第 1 区間の断面積 $S_1 = \pi d_{f,1}^2/4$ を掛けた値で、単位は Pa·s/m になる。

$$
Z_\text{out}(f) = S_1\, Z_\text{in}(f),\qquad
\text{mag} = 10\log_{10}\bigl(\operatorname{Re}^2 Z_\text{out} + \operatorname{Im}^2 Z_\text{out}\bigr)
= 20\log_{10}|Z_\text{out}|\ \text{dB}
$$

ファイルの先頭行は 0 Hz(値は 0 と定義)で、`-m` Hz(既定 2000)まで
`-s` Hz(既定 2.5)刻みに並ぶ。行数は 801 になる。

**伝達比(`-O`)**: `calcimp -O` はインピーダンスの代わりに、開口端と入力端の複素音圧比 $p_\text{end}/p_\text{in}$ を出力する。
系は線形なので、再帰の出発点に使う任意の音圧 $p_\text{end} = 0.02$ Pa は結果に影響しない。

## 7. 分岐(音孔、追加管、バルブ)

[拡張メンズール](zmensur.md)は側枝を追加する。分岐行の 2 列目は $s \in [0, 1]$ の数値である。
音孔では開口率を表す。
追加管と分岐では、側枝側を通る流れの割合を表す。
$s > 0.5$ のとき側枝をまず本管に昇格し、元の本管を割合 $1 - s$ の側枝にする(`rejoint_men`)。
このため本管は常に大きい割合を担う。
`zmen2men`、`men2xy`、`menlen`、`menvol` はこの本管を扱う。

`do_calc_imp` では、区間端の負荷 $Z_o$ を、次セルのインピーダンス $Z_2$ と分岐の組み合わせとして計算する。

* **音孔**(`-` で始まる行): 側管は終端直径を開口率 $s$ 倍(0 で閉、1 で全開)して評価し、$Z_1$ を得る。
  両者は並列になる。
  $\;Z_o = \dfrac{Z_1 Z_2}{Z_1 + Z_2}$
* **追加管**(`+` で始まる行、上の昇格後の割合が $0 < s \le 0.5$): 追加管はループであり、そのインピーダンスは自身の伝達行列から決まる。
  $\;Z_1 = \dfrac{m_{12}}{m_{12}m_{21} - (1 - m_{11})(1 - m_{22})}$
  断面積の割合で補正($Z_1/s$ と $Z_2/(1-s)$)し、同様に並列で合成する。
  $s = 1$ のときは本管にそのまま挿入される。
* **分岐とバルブ迂回**(`>` … `<`): `>` と `<` の間の本管と迂回管は、割合 $1 - s$ と $s$ の並列二端子対になる。
  閉じた式は `do_calc_imp` を参照すること。

## 8. 音圧分布(`calcspd`)

周波数ごとに、まず入力インピーダンス(6 節)を計算し、各セルの $Z_\text{in}$ を保存する。
次に**入力**(マウスピース)端の音圧を $p = 0.02$ Pa に固定する。
これは 60 dB SPL、すなわち $20\,\mu\text{Pa}\times 10^{60/20}$ である。
状態は伝達行列の逆行列を使って、開口端へセルごとに伝える。

$$
u_\text{in} = \frac{p_\text{in}}{Z_\text{in}},\qquad
p_\text{out} = \frac{m_{22}\,p_\text{in} - m_{12}\,u_\text{in}}{m_{11}m_{22} - m_{12}m_{21}}
$$

次のセルの $p_\text{in}$ は、このセルの $p_\text{out}$ である。
出力は $20\log_{10}|p|$(dB re 1 Pa)である。
先頭行(位置 0、入力端)は常に $20\log_{10} 0.02 = -33.98$ dB になる(`calcspd -f 440 dansa.men` を参照)。
長いセルは `-p` mm(既定 1 mm)の小片にあらかじめ分割する。

## 9. 派生する量

* **アドミッタンス**(`imp2adm`): $Y = 1/Z$
* **自己相関**(`imp2corr`): 周波数ビン番号 $j$ に沿った次の和を直接計算する($O(N^2)$)。
  $$C(m) = \sum_j \tilde Z(j)\,\tilde Z(m - j),\qquad \tilde Z(-j) = \overline{Z(j)}$$
  `-a` では $Z$ の代わりにアドミッタンス $Y = 1/Z$ を使う。
  出力の列は `freq,real,imag,mag` である。
* **インパルス応答**(`imp2impls`): 片側スペクトルに帯域端のなめらかな窓
  $g(\xi) = 1 - e^{-(5.12\,\xi)^2}$($\xi = (i - N)/N$、$i$ はビン番号、$N$ はビン数)を掛け、
  逆変換して実数信号 $h(t_n) = \Delta f \sum_k Z_k e^{i 2\pi f_k t_n}$(和はスペクトルの両側、$\Delta f$ は周波数刻み)を得る。
  これは $h(t) = \int Z(f) e^{i 2\pi f t} df$ を離散化したものである。
  `-d` は先に $i\omega$ を掛けて微分を求める。
  窓は $t = 0$ のスパイク(周波数によらない抵抗分)を前後数サンプルににじませ、逆変換は周期的なので、$t < 0$ の側が応答の末尾に回り込む。
  応答は因果的なので、末尾 8 サンプルの和を $h(0)$ に足して末尾を 0 にする(面積、つまり低い周波数のインピーダンスは変わらない)。
  1.7.1 までは末尾に残っていて、`blow` で急な立ち上がりが応答の長さ(0.4 秒)ごとにエコーになっていた。
  `impls2imp` は順変換を行って時間刻み $\Delta t$ を掛け、同じ窓で割るので、往復すると元のインピーダンスに戻る(末尾を $h(0)$ へ移した分だけずれ、44100 Hz では 2 kHz まで最大の $|Z|$ の 0.02 % 以下、4000 Hz では 1〜5 %)。
  (1.3.1 までは `imp2impls` に $\Delta f$ が掛かっておらず、`impls2imp` は 2 倍のインピーダンスを返していた。)
* **ドライバーズレスポンス**(`imp2drsp`): 各周波数 $f_i$ について、その倍音におけるインピーダンスレベルの平均を求める。
  $$
  D(f_i) = \frac{1}{N_i}\sum_{n=1}^{N_i} 20\log_{10}\bigl|Z(n f_i)\bigr|
  $$
  $n f_i$ はファイルの終端まで動く(`-L` は dB ではなく $|Z|$ を線形平均する)。
* **ピーク**(`imppeak`): レベル曲線の極大を、$2w+1$ 点の 4 次多項式で近似して精密化する(`-f w`、既定 3)。
  基本ピッチは 4、6、8 番目のピークから推定し、最も近い平均律の音(A = 440 Hz)にそろえる。
  `HEIKINRITU` はその音の第 $n$ 倍音の平均律周波数である。
  $$
  \text{CENT} = 1200\log_2\frac{f_\text{peak}}{f_\text{equal-tempered}}
  $$
