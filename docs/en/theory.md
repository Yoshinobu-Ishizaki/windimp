# Theory: how `calcimp` computes the input impedance

[日本語](../ja/theory.md) · [Docs index](../../README.md#documentation)

This page documents the equations that are actually implemented in
`src/zmensur.c` and `src/calcimp.c`.  Math is written in LaTeX
(`$...$` inline, `$$...$$` display); it renders on GitHub and in
markdown-preview-enhanced (VS Code).

## 1. Model

The bore of a wind instrument is approximated by a chain of short
**cylindrical or conical segments** (a *mensur*, see
[file formats](file-formats.md)).  Segment $j$ has length $L_j$, input-side
diameter $d_{1}$ (`df`) and output-side diameter $d_{2}$ (`db`).  The first
segment is at the mouthpiece (input) end, the last row of the file is the
open (or closed) end.

Plane waves are assumed in every segment, with time dependence $e^{i\omega t}$,
$\omega = 2\pi f$.  Pressure $p$ and volume velocity $u$ at the two ends of a
segment are related by a transmission matrix:

$$
\begin{pmatrix} p_\text{in} \\ u_\text{in} \end{pmatrix}
=
\begin{pmatrix} m_{11} & m_{12} \\ m_{21} & m_{22} \end{pmatrix}
\begin{pmatrix} p_\text{out} \\ u_\text{out} \end{pmatrix}
$$

## 2. Air constants (temperature $T$ in °C)

`calcimp -t T` (default $T = 24$ °C):

$$
c_0 = 331.45\sqrt{1 + \frac{T}{273.16}}\ \text{m/s},\qquad
\rho = 1.2929\,\frac{273.16}{273.16 + T}\ \text{kg/m}^3,
$$

$$
\mu = \bigl(18.2 + 0.0456\,(T - 25)\bigr)\times 10^{-6}\ \text{Pa·s},\qquad
\nu = \frac{\mu}{\rho},\qquad
Z_0 = \rho c_0 .
$$

Specific heat ratio $\gamma = 1.4$ and Prandtl number $\mathrm{Pr} = 0.72$ are
constants.

## 3. Wall friction and thermal loss (`-D wall`, default)

For a segment of mean diameter $d = (d_1 + d_2)/2$ the attenuation constant is

$$
\alpha = \left(1 + \frac{\gamma - 1}{\sqrt{\mathrm{Pr}}}\right)
\frac{\sqrt{2\omega\nu}}{c_0\, d},
$$

and the complex wave number is

$$
k = \sqrt{k_0\bigl(k_0 + 2(1 - i)\,\alpha\bigr)},\qquad k_0 = \frac{\omega}{c_0}.
$$

The real part of $k$ gives the reduced phase velocity, the imaginary part the
loss.  With `-D none` the loss is switched off, $k = k_0$.

## 4. Transmission matrices

Let $x = kL$, $S = \pi d^2/4$.

**Cylinder** ($d_1 = d_2$):

$$
\mathbf{M}_\text{cyl} =
\begin{pmatrix}
\cos x & \dfrac{i Z_0}{S}\sin x \\[2mm]
\dfrac{i S}{Z_0}\sin x & \cos x
\end{pmatrix}
$$

**Cone** ($d_1 \ne d_2$), with $r_1 = d_1/2$, $r_2 = d_2/2$, $\Delta = r_2 - r_1$:

$$
\begin{aligned}
m_{11} &= \frac{r_2\, x\cos x - \Delta\sin x}{r_1\, x}, &
m_{12} &= \frac{i Z_0 \sin x}{\pi r_1 r_2},\\[1mm]
m_{21} &= \frac{-i\pi\bigl[\Delta^2 x\cos x - (\Delta^2 + x^2 r_1 r_2)\sin x\bigr]}{k^2 L^2 Z_0}, &
m_{22} &= \frac{r_1\, x\cos x + \Delta\sin x}{r_2\, x}.
\end{aligned}
$$

This is the exact solution of Webster's horn equation for a conical horn,

$$
\frac{1}{S(x)}\frac{d}{dx}\!\left(S(x)\frac{dp}{dx}\right) + k^2 p = 0,
\qquad S \propto x^2 ,
$$

and it reduces to $\mathbf{M}_\text{cyl}$ for $\Delta \to 0$.

## 5. Radiation impedance at the open end

With $a$ the radius of the last diameter, $S = \pi a^2$, $k = \omega/c_0$ (real)
and $J_1$, $\mathbf{H}_1$ the Bessel and Struve functions of order 1:

$$
Z_\text{baffle} = \frac{Z_0}{S}\left[\,1 - \frac{J_1(2ka)}{ka} + i\,\frac{\mathbf{H}_1(2ka)}{ka}\right]
$$

is the radiation impedance of a piston in an infinite baffle (`-R buffle`).
The default `-R pipe` approximates an unflanged pipe by scaling the real part
by 0.5 and the imaginary part by 0.7:

$$
Z_r = \frac{Z_0}{S}\left[\,0.5\left(1 - \frac{J_1(2ka)}{ka}\right) + 0.7\, i\,\frac{\mathbf{H}_1(2ka)}{ka}\right].
$$

`-R none` sets $Z_r = 0$ (a simple open end).  A closed end ($d_f \le 0$ in the
terminator row) imposes $u = 0$.

## 6. Input impedance

Starting at the last cell with $Z_o = Z_r$, the impedance is propagated toward
the mouthpiece, segment by segment:

$$
Z_\text{in} = \frac{p_\text{in}}{u_\text{in}}
= \frac{m_{11} Z_o + m_{12}}{m_{21} Z_o + m_{22}} .
$$

`calcimp` writes the **acoustic impedance density** (impedance times the
cross-section $S_1 = \pi d_{f,1}^2/4$ of the first segment, unit Pa·s/m):

$$
Z_\text{out}(f) = S_1\, Z_\text{in}(f),\qquad
\text{mag} = 10\log_{10}\bigl(\operatorname{Re}^2 Z_\text{out} + \operatorname{Im}^2 Z_\text{out}\bigr)
= 20\log_{10}|Z_\text{out}|\ \text{dB}.
$$

The file has 0 Hz in its first row (the value is defined as 0) and goes up to
`-m` Hz (default 2000) in steps of `-s` Hz (default 2.5), i.e. 801 rows.

**Transfer ratio (`-O`).**  Instead of the impedance, `calcimp -O` writes the
complex pressure ratio between the open end and the input,
$p_\text{end}/p_\text{in}$.  Since the system is linear, the (arbitrary)
pressure $p_\text{end} = 0.02$ Pa that is used to start the recursion cancels.

## 7. Branches (tone holes, add-on tubes, valves)

The [extended mensur format](zmensur.md) adds side branches; the second column
of a branch line is a number $s \in [0, 1]$.  For a tone hole it is the opening
ratio.  For add-on tubes and splits it is the share of the flow that takes
the side path: when $s > 0.5$ the side tube is first promoted to the main path
and the former main path becomes the side branch with share $1 - s$
(`rejoint_men`), so the main path always carries the larger share.
`zmen2men`, `men2xy`, `menlen` and `menvol` see this main path.

In `do_calc_imp` the load $Z_o$ at the end of a segment is then a combination of
the next cell's impedance $Z_2$ and the branch:

* **Tone hole** (line starting with `-`): the side tube is evaluated with its
  end diameter scaled by the opening ratio $s$ (0 = closed, 1 = fully open)
  giving $Z_1$, and the two are in parallel:
  $\;Z_o = \dfrac{Z_1 Z_2}{Z_1 + Z_2}$.
* **Add-on tube** (line starting with `+`, share $0 < s \le 0.5$ after the
  promotion above): the added tube is a loop whose impedance follows from its
  own transmission matrix,
  $\;Z_1 = \dfrac{m_{12}}{m_{12}m_{21} - (1 - m_{11})(1 - m_{22})}$,
  scaled by the area share ($Z_1/s$ and $Z_2/(1-s)$), and again combined in
  parallel.  With $s = 1$ the tube is simply inserted into the main path.
* **Split / valve bypass** (`>` … `<`): the stretch between `>` and `<` and the
  bypass are two parallel two-ports with shares $1 - s$ and $s$; see
  `do_calc_imp` for the closed formula.

## 8. Pressure distribution (`calcspd`)

For a given frequency the input impedance is computed first (section 6), which
stores $Z_\text{in}$ of every cell.  Then the sound pressure at the **input**
(mouthpiece) end is fixed to $p = 0.02$ Pa (60 dB SPL, i.e.
$20\,\mu\text{Pa}\times 10^{60/20}$) and the state is carried cell by cell
toward the open end with the inverse of the transmission matrix:

$$
u_\text{in} = \frac{p_\text{in}}{Z_\text{in}},\qquad
p_\text{out} = \frac{m_{22}\,p_\text{in} - m_{12}\,u_\text{in}}{m_{11}m_{22} - m_{12}m_{21}}
$$

and $p_\text{in}$ of the next cell is the $p_\text{out}$ of this one.  The
output is $20\log_{10}|p|$ in dB re 1 Pa, so the first row (position 0, the
input end) always reads $20\log_{10} 0.02 = -33.98$ dB (see
`calcspd -f 440 dansa.men`).  Long cells are first divided into pieces of
`-p` mm (default 1 mm).

## 9. Derived quantities

* **Admittance** (`imp2adm`): $Y = 1/Z$.
* **Auto-correlation** (`imp2corr`): the sum
  $$C(m) = \sum_j \tilde Z(j)\,\tilde Z(m - j),\qquad \tilde Z(-j) = \overline{Z(j)},$$
  evaluated directly along the frequency-bin index $j$ ($O(N^2)$); with `-a` the
  admittance $Y = 1/Z$ is used instead of $Z$.  Output columns are
  `freq,real,imag,mag`.
* **Impulse response** (`imp2impls`): the one-sided spectrum is multiplied by a
  smooth band-edge taper $g(\xi) = 1 - e^{-(5.12\,\xi)^2}$ with
  $\xi = (i - N)/N$ ($i$ the bin number, $N$ the number of bins) and
  inverse-transformed to a real signal
  $h(t_n) = \Delta f \sum_k Z_k e^{i 2\pi f_k t_n}$ (the sum over both
  sides of the spectrum, $\Delta f$ the frequency step), a discrete form of
  $h(t) = \int Z(f) e^{i 2\pi f t} df$; `-d` first multiplies by
  $i\omega$ to obtain the derivative.  The taper smears the spike at
  $t = 0$ (the frequency-independent resistance) over a few samples on both
  sides, and the inverse transform is periodic, so the part before $t = 0$
  lands at the end of the response.  A response is causal: the sum of the
  last 8 samples is added to $h(0)$ and they are set to 0, which keeps the
  area and so the impedance at low frequencies (up to 1.7.1 that part stayed
  and echoed a sharp transient in `blow` once per response length, 0.4 s).
  `impls2imp` performs the forward
  transform, multiplies by the time step $\Delta t$ and divides by the same
  taper, so that the round trip gives back the impedance (apart from the part moved to
  $h(0)$: at 44100 Hz below 0.02 % of the largest $|Z|$ up to 2 kHz, at 4000 Hz 1-5 %).  (Up to 1.3.1 the
  factor $\Delta f$ was missing in `imp2impls`, and `impls2imp` returned twice
  the impedance.)
* **Driver's response** (`imp2drsp`): for each frequency $f_i$ the mean of the
  impedance level over its harmonics,
  $$
  D(f_i) = \frac{1}{N_i}\sum_{n=1}^{N_i} 20\log_{10}\bigl|Z(n f_i)\bigr| ,
  $$
  where $n f_i$ runs up to the end of the file (`-L` averages $|Z|$ linearly
  instead of in dB).
* **Peaks** (`imppeak`): local maxima of the level curve are refined by a
  4th-order polynomial fit over $2w+1$ points (`-f w`, default 3).  The base
  pitch is estimated from the 4th, 6th and 8th peak, rounded to the nearest
  equal-tempered note (A = 440 Hz); `HEIKINRITU` is the equal-tempered
  frequency of the $n$-th partial of that pitch and
  $$
  \text{CENT} = 1200\log_2\frac{f_\text{peak}}{f_\text{equal-tempered}} .
  $$
