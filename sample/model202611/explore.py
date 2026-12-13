"""Explore the results of evaluate.sh: plots and the sounds.

    uv run --with marimo --with numpy --with matplotlib marimo edit explore.py

Run `sh evaluate.sh` first (results in ./out).
"""
import marimo

app = marimo.App(width="medium")


@app.cell
def _():
    import csv
    import glob
    import importlib.util
    import os

    import marimo as mo
    import matplotlib.pyplot as plt
    import numpy as np
    from matplotlib import font_manager

    # a Japanese font for the labels, when one is installed
    for _f in ("Noto Sans CJK JP", "IPAexGothic", "Hiragino Sans", "Yu Gothic", "MS Gothic"):
        if any(_f == e.name for e in font_manager.fontManager.ttflist):
            plt.rcParams["font.family"] = _f
            break

    HERE = os.path.dirname(os.path.abspath(__file__))
    OUT = os.path.join(HERE, "out")
    _spec = importlib.util.spec_from_file_location("sweep_summary", os.path.join(HERE, "sweep_summary.py"))
    ss = importlib.util.module_from_spec(_spec)
    _spec.loader.exec_module(ss)
    names = sorted(os.path.basename(p)[3:-4] for p in glob.glob(os.path.join(OUT, "ls_*.csv")))
    return OUT, csv, mo, names, np, os, plt, ss


@app.cell
def _(mo, names):
    mo.stop(not names, mo.md("`out/` が空です。先に `sh evaluate.sh` を実行してください。"))
    pick = mo.ui.dropdown(names, value=names[0], label="楽器")
    part = mo.ui.slider(3, 11, value=6, label="倍音 n")
    mo.hstack([pick, part])
    return part, pick


@app.cell
def _(OUT, csv, os):
    def read_csv(path, comment=False):
        """Rows of a CSV; with comment=True only the '# ' summary lines."""
        with open(path) as f:
            lines = [l[2:] if comment else l for l in f
                     if (l.startswith("# ") if comment else not l.startswith("#"))]
        return list(csv.DictReader(lines))

    def num(v):
        return float(v) if v not in ("", None) else float("nan")

    def path(*p):
        return os.path.join(OUT, *p)
    return num, path, read_csv


@app.cell
def _(mo, names, num, path, plt, read_csv):
    # lipstab and sweep summaries for all instruments
    _fig, _ax = plt.subplots(2, 2, figsize=(11, 7))
    for _nm in names:
        _ls = read_csv(path(f"ls_{_nm}.csv"), comment=True)
        _sw = read_csv(path(f"sweep_{_nm}.csv"))
        _lab = _nm.replace("model202611_Bb_", "")
        _ax[0, 0].plot([int(r["n"]) for r in _ls], [num(r["Pth_min"]) for r in _ls], "o-", label=_lab)
        _ax[0, 1].plot([int(r["n"]) for r in _ls], [num(r["width"]) for r in _ls], "o-", label=_lab)
        _ax[1, 0].plot([int(r["n"]) for r in _sw], [num(r["P_up_leave"]) - num(r["P_on"]) for r in _sw], "o-", label=_lab)
        _ax[1, 1].plot([int(r["n"]) for r in _sw], [num(r["hyst"]) for r in _sw], "o-", label=_lab)
    for _a, _t in zip(_ax.flat, ["lipstab: 最小しきい圧 Pth_min [Pa]", "lipstab: 音程可動幅 width [cent]",
                                 "クレッシェンドで保てる圧力幅 P_up_leave − P_on [Pa]", "P_on − P_off(8 秒の往復での遅れ)[Pa]"]):
        _a.set_title(_t)
        _a.set_xlabel("倍音 n")
        _a.grid(alpha=0.3)
    _ax[0, 0].legend()
    plt.tight_layout()
    mo.vstack([mo.md("## 吹込管の形(s)ごとの比較"), _fig])
    return


@app.cell
def _(mo, np, num, path, pick, plt, read_csv):
    # blow -M map of the chosen instrument
    _rows = read_csv(path(f"map_{pick.value}.csv"))
    _Ps = sorted({num(r["P"]) for r in _rows})
    _fig, _axs = plt.subplots(1, 2, figsize=(11, 4))
    for _P in _Ps:
        _r = [r for r in _rows if num(r["P"]) == _P and r["f"]]
        _axs[0].plot([num(r["flip"]) for r in _r], [num(r["f"]) for r in _r], ".", label=f"{_P:.0f} Pa")
        _axs[1].plot([num(r["flip"]) for r in _r], [num(r["gain"]) for r in _r], ".", label=f"{_P:.0f} Pa")
    _axs[0].set_title("blow -M: 鳴った音の周波数")
    _axs[0].set_xlabel("唇の周波数 flip [Hz]")
    _axs[0].set_ylabel("f [Hz]")
    _axs[1].set_title("blow -M: gain = prms/P")
    _axs[1].set_xlabel("唇の周波数 flip [Hz]")
    for _a in _axs:
        _a.grid(alpha=0.3)
    _axs[0].legend(fontsize=8)
    plt.tight_layout()
    mo.vstack([mo.md(f"## 吹奏マップ: {pick.value}"), _fig])
    return


@app.cell
def _(mo, os, part, path, pick, plt, ss):
    # one crescendo-decrescendo: plot and sound
    _wav = path(f"tri_{pick.value}_{part.value}.wav")
    mo.stop(not os.path.exists(_wav), mo.md(f"`{os.path.basename(_wav)}` がありません。"))
    _rows, _T = ss.windows(path(f"{pick.value}.imp"), _wav, 100, 4000, 8000)
    _t = [r[0] for r in _rows]
    _fig, _ax = plt.subplots(3, 1, figsize=(11, 7), sharex=True)
    _ax[0].plot(_t, [r[1] for r in _rows])
    _ax[0].set_ylabel("口腔内圧 P [Pa]")
    _ax[1].plot(_t, [r[2] if r[2] else None for r in _rows], ".")
    _ax[1].axhline(part.value, color="gray", lw=0.5)
    _ax[1].set_ylim(part.value - 1.5, part.value + 1.5)  # the target and its neighbours
    _ax[1].set_yticks([part.value - 1, part.value, part.value + 1])
    _ax[1].set_ylabel("共鳴の番号 n")
    _ax[2].plot(_t, [20 * __import__("math").log10(max(r[4], 2e-5) / 2e-5) for r in _rows])
    _ax[2].set_ylabel("音圧 [dB]")
    _ax[2].set_xlabel("時間 [s]")
    for _a in _ax:
        _a.grid(alpha=0.3)
    plt.tight_layout()
    mo.vstack([mo.md(f"## クレッシェンド → デクレッシェンド: {pick.value}、第{part.value}倍音の唇\n"
                     "100 → 4000 → 100 Pa を 8 秒で。マウスピース内の音圧(ベルからの放射音ではない)。"),
               mo.audio(_wav), _fig])
    return


@app.cell
def _(mo, names, os, part, path, plt, ss):
    # apparent loop of the chosen partial in the 8 s sweep (not hysteresis): pitch against mouth pressure,
    # rising (solid) until the sound leaves the partial, falling (dashed)
    # until it stops, for every mouthpipe shape
    import math as _m
    _fig, _ax = plt.subplots(1, 2, figsize=(12, 5))
    for _k, _nm in enumerate(names):
        _wav = path(f"tri_{_nm}_{part.value}.wav")
        if not os.path.exists(_wav):
            continue
        _rows, _T = ss.windows(path(f"{_nm}.imp"), _wav, 100, 4000, 8000)
        _st = [r[2] for r in _rows]
        _ok = [i + 2 < len(_st) and _st[i] == _st[i + 1] == _st[i + 2] == part.value or
               (i >= 2 and _st[i] == _st[i - 1] == _st[i - 2] == part.value)
               for i in range(len(_st))]
        _up, _dn, _left = [], [], False
        for _i, _r in enumerate(_rows):
            if _r[0] < _T / 2:
                if _ok[_i] and not _left:
                    _up.append(_r)
                elif _up and _st[_i] != part.value:
                    _left = True
            elif _ok[_i]:
                _dn.append(_r)
        _lab = _nm.replace("model202611_Bb_", "")
        _c = f"C{_k}"
        _res = ss.resonances(path(f"{_nm}.imp"))[part.value - 1]
        _ax[0].plot([r[1] for r in _up], [r[3] for r in _up], "-", color=_c, label=f"{_lab} 上げ")
        _ax[0].plot([r[1] for r in _dn], [r[3] for r in _dn], "--", color=_c, label=f"{_lab} 下げ")
        _ax[1].plot([r[1] for r in _up], [_res * 2 ** (r[3] / 1200) for r in _up], "-", color=_c, label=_lab)
        _ax[1].plot([r[1] for r in _dn], [_res * 2 ** (r[3] / 1200) for r in _dn], "--", color=_c)
    _ax[0].set_ylabel(f"第{part.value}共鳴からのずれ [cent]")
    _ax[1].set_ylabel("音の周波数 [Hz]")
    for _a in _ax:
        _a.set_xlabel("口腔内圧 P [Pa]")
        _a.grid(alpha=0.3)
    _ax[0].legend(fontsize=7, ncol=2)
    plt.tight_layout()
    mo.vstack([mo.md(f"## 第{part.value}倍音の 8 秒の往復での見かけのループ(ヒステリシスではない。実線: 圧を上げる、破線: 下げる)\n"
                     "上げるときは別の倍音に移る直前まで、下げるときは鳴らなくなるまで。唇の周波数は一定で、どの楽器でも同じ(`out/lip_ref.csv`)。"), _fig])
    return


@app.cell
def _(mo, os, path):
    # playable.py: playable range and the pitch of f' against the equal-tempered note
    _png = path("playable.png")
    mo.stop(not os.path.exists(_png), mo.md("`playable.py` を実行すると、発音可能範囲の図がここに出ます。"))
    mo.vstack([mo.md("## 発音可能範囲(playable.py)\n縦軸の音の高さは a′ = 442 Hz の平均律からのセント。"), mo.image(_png)])
    return


if __name__ == "__main__":
    app.run()
