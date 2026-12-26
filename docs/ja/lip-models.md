# 唇モデルの比較: windimp と1自由度・外向きの唇

`blow` と `lipstab` の唇モデルが、文献でよく使われる1自由度・外向き(outward striking)の唇とどう違うか、windimp をそれに近づける設定、それぞれの設定で `lipstab` が出す値をまとめる。英語のページ [lip models](../en/lip-models.md) も同じ内容。

## 1. 二つのモデル

| | windimp(`blow`、`lipstab`) | 1自由度・外向きの唇(Petiot ら) |
|---|---|---|
| 動き | 前後 $x$(外向き、$+W H (P-p)$)と上下 $y$(シャッター、$-W D (P-p)$)。質量は共通、ばねは $k\cos A$ と $k\sin A$ | 開き $h$ だけ: $\ddot h + \frac{\omega_l}{Q_l}\dot h + \omega_l^2 (h-h_0) = (P_m - p)/\mu_l$ |
| 静止時の開き | `-g` を角度で分ける: 前後 $g\cos A$、上下 $g\sin A$ | $h_0$ |
| 質量とばね | $m = nQ/(2\pi f_s)$、$k = nQ\,2\pi f_s$($n$ と $Q$ が一定なので $m \propto 1/f_s$、$k \propto f_s$) | 面密度 $\mu_l$ が一定($k \propto f_l^2$) |
| 流量 | $u = W\sqrt{x^2+y^2}\sqrt{2\lvert P-p\rvert/\rho}$(インピーダンスと合わせてカップ断面積で割る) | $u = b\,h\sqrt{2(P_m-p)/\rho}$、$h < 0$ で $u = 0$ |
| 共鳴体 | `calcimp` と `imp2impls` によるインパルス応答 | 実測した入力インピーダンス(モード分解) |
| しきい圧 | `lipstab`: 線形化したループ利得 $Z Y / C_s = 1$ を、共鳴ごとに唇周波数を変えて求める | regime ごとの線形安定性解析(Velut ら) |

`-A 0` では上下のばねがなくなり、windimp の唇は $h_0 = g$ の1自由度・外向きの唇になる。
面密度は $\mu = m/(W H)$ なので、$\mu$ を一定にするには唇周波数ごとに $n = \mu W H\,2\pi f_s / Q$ とする。

## 2. `samplehorn.imp` でのしきい圧と音程

`lipstab` を `-P 10000`(最後の列は 30000 まで)、唇周波数 50〜1200 Hz を 10 セント刻み、ほかは既定値($W = 10$ mm、$H = 5$ mm、$Q = 10$、$n = 0.01$、$g = 0.5$ mm)で回した。
Pth は `Pth_min`(Pa)、「セント」は `cents_lo`(その共鳴が勝つ唇周波数での、しきい値での最も低い音の高さ。共鳴からのセント)。
`cents_hi` は多くの共鳴で探索範囲の端になるので載せていない。

最後の列は Petiot らに近い設定で、`-A 0 -g 0.5 -Q 5` とし、唇周波数ごとに $\mu = 1.3$ kg/m² になる $n$ を与えた(唇周波数ごとに `lipstab` を1回。4章)。

| n | fres (Hz) | `-A 45` Pth | セント | `-A 0` Pth | セント | 1自由度 μ = 1.3、Q = 5: Pth | セント |
|---|---|---|---|---|---|---|---|
| 3 | 195.0 | 441 | +43 | 335 | +42 | 700 | +65 |
| 4 | 242.5 | 508 | +49 | 369 | +48 | 910 | +70 |
| 5 | 310.0 | 680 | +49 | 506 | +47 | 1647 | +68 |
| 6 | 385.0 | 1028 | +36 | 858 | +34 | 4258 | +44 |
| 7 | 442.5 | 1425 | +38 | 1306 | +37 | 11649 | +39 |
| 8 | 500.0 | 1316 | +41 | 1087 | +41 | 6839 | +49 |
| 9 | 570.0 | 1554 | +38 | 1313 | +38 | 9982 | +38 |
| 10 | 632.5 | 2096 | +34 | 1948 | +34 | 28047 | – |
| 11 | 690.0 | 1873 | +37 | 1579 | +37 | 14440 | +37 |
| 12 | 755.0 | 1770 | +40 | 1380 | +40 | 11479 | +38 |
| 13 | 820.0 | 1903 | +31 | 1478 | +31 | 13228 | +37 |
| 14 | 877.5 | 1853 | +34 | 1368 | +34 | 12176 | +30 |

![共鳴ごとのしきい圧と、しきい値での音程](../images/lip_models.png)

しきい圧は対数目盛。1自由度の線は第10共鳴で音程がない(その共鳴が最も低いしきい圧になる唇周波数がない)。

- 三つともしきい値では共鳴より高く鳴り、外向きの弁の性質どおり。`-A 45` と `-A 0` の音程はほぼ同じで、シャッター成分はしきい圧を 8〜38 % 上げる。
- 面密度を一定にすると、ばねが $f^2$ で硬くなり、しきい圧は共鳴が上がるほど急に高くなる(第7共鳴から 10 kPa を超える)。windimp の $m \propto 1/f$ では高音域も 2 kPa ほどに収まる。どちらが実際の唇に近いかは、ここでは決めていない。
- windimp 1.7.1 までは `-g` が上下方向だけの開きで、前後方向は静止時に閉じていたので、`-A 0` のしきい圧は数 Pa だった。

## 3. 論文と比べられること

モデルは論文と同じ形にできる(1章)が、楽器は同じにできない。
論文は Bb トランペットの実測インピーダンス(11 モードで近似)を使っていて、それは公開されていない。
`calcimp` で計算したトランペットのボアを使えば、regime ごとの並び方(音程 EFP、しきい圧の桁)は比べられるが、数値そのものは比べられない。
数値まで合わせるには、そのインピーダンスかモードのパラメータが要る。

## 4. 再現の手順

`sample/lipmodels/lip_models.py` で三つの設定をまとめて回し、`sample/lipmodels/out/lip_models.csv` と上の図を書き出せる(matplotlib が要る。`BIN` は `lipstab` のあるディレクトリで、既定は PATH)。手で回すなら次のとおり。

```sh
lipstab -P 10000 -s 50 -p 1200 -c 10 -f 1000 samplehorn.imp        # -A 45
lipstab -A 0 -P 10000 -s 50 -p 1200 -c 10 -f 1000 samplehorn.imp   # -A 0
# 面密度一定の1自由度: 唇周波数ごとに1回
for f in $(python3 -c "print(' '.join(f'{50*2**(i/120):.6f}' for i in range(551)))"); do
  n=$(python3 -c "import math; print(1.3*0.010*0.005*2*math.pi*$f/5)")
  lipstab -A 0 -g 0.5 -Q 5 -n $n -P 30000 -s $f -p $f -f 1000 samplehorn.imp | tail -n +2 | grep -v '^#'
done
```

ループの各行は `flip,n,fres,Pth,fosc,cents,win`。Pth は共鳴ごとの `Pth` の最小値、セントは `win` = 1 の行の `cents` の最小値。

## 参考文献

- J.-F. Petiot, M. Roatta, V. Fréour, K. Arimoto, "Contribution of machine learning and physics-based sound simulations for the characterization of brass instruments", Forum Acusticum 2023.
- J.-F. Petiot, V. Fréour, K. Arimoto, "Numerical design of a trumpet leadpipe: from the numerical model to the evaluation of the hardware prototype", Forum Acusticum 2025.
