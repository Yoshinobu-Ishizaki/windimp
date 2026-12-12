"""Generate sample/samplehorn.men: a made-up brass bore (about 2.65 m).

The bore is built from simple formulas only (it is not the measured or designed
bore of any real instrument):

  mouthpiece  cup (spherical cap), throat, conical backbore
  leadpipe    cone 8.0 -> 11.0 mm
  cylinder    11.0 mm (valve section and tuning slide)
  taper       cone 11.0 -> 24.0 mm
  bell        Bessel horn  d(x) = 2 B (x0 - x)^-eps, ending at 300 mm

As in many old data files, the comment column is Shift-JIS and the lines end
with CR only, so that the sample also exercises those parser paths.

usage: uv run python -I tests/gen_sample_horn.py sample/samplehorn.men
Only the standard library is used; the output is fully deterministic.
"""
import math
import sys

rows = []  # (df, db, length, comment)


def seg(df, db, r, comment):
    rows.append((df, db, r, comment))


def cone(d0, d1, length, n, comment):
    for i in range(n):
        a = d0 + (d1 - d0) * i / n
        b = d0 + (d1 - d0) * (i + 1) / n
        seg(a, b, length / n, comment)


def main(path):
    # mouthpiece: spherical cup of radius 8.5 mm (rim diameter 17 mm),
    # 9 mm deep, into a 4.0 mm throat
    rc, depth, throat = 8.5, 9.0, 4.0
    n = 12
    zs = [depth * i / n for i in range(n + 1)]

    def cup_d(z):  # diameter of the cup at depth z (sphere centred at z = 0)
        return max(2.0 * math.sqrt(max(rc * rc - z * z, 0.0)), throat)
    for i in range(n):
        seg(cup_d(zs[i]), cup_d(zs[i + 1]), zs[i + 1] - zs[i], "マウスピース")
    seg(throat, throat, 6.0, "マウスピース")
    cone(throat, 8.0, 60.0, 6, "マウスピース")

    cone(8.0, 11.0, 520.0, 8, "リードパイプ")
    seg(11.0, 11.0, 1250.0, "円筒部")
    cone(11.0, 24.0, 300.0, 6, "テーパー")

    # Bessel bell: d = 2 B s^-eps, s = distance to the virtual apex beyond
    # the bell rim; rim diameter 300 mm at s = s_end
    eps, d_end, s_end = 0.75, 300.0, 18.0
    big_b = d_end / 2.0 * s_end ** eps
    s_start = (big_b / 12.0) ** (1.0 / eps)   # where d = 24 mm
    m = 40
    # finer steps towards the rim: s on a geometric grid
    ss = [s_start * (s_end / s_start) ** (i / m) for i in range(m + 1)]
    ds = [2.0 * big_b * s ** -eps for s in ss]
    for i in range(m):
        seg(ds[i], ds[i + 1], ss[i] - ss[i + 1], "ベル")

    lines = ["sample horn (made-up bore, see tests/gen_sample_horn.py)"]
    lines += ["%.4f,%.4f,%.4f,%s" % r for r in rows]
    lines.append("%.4f,0,0," % rows[-1][1])
    data = "\r".join(lines) + "\r"
    with open(path, "wb") as f:
        f.write(data.encode("shift_jis"))
    total = sum(r[2] for r in rows)
    print("%d rows, %.1f mm" % (len(rows), total), file=sys.stderr)


if __name__ == "__main__":
    main(sys.argv[1])
