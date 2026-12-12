# Extended mensur format (zmensur)

[日本語](../ja/zmensur.md) · [Docs index](../../README.md#documentation)

The extended format is a superset of the plain [`.men` format](file-formats.md#men--mensur-bore-profile).
Every plain file is a valid extended file.  All tools that read a mensur use
this one parser (`read_mensur()` in `src/zmensur.c`).  On top of the plain
format it adds

* comments everywhere,
* variables,
* tone holes (including drain holes),
* add-on tubes and valve bypasses (branches).

## Line types

| line | meaning |
|------|---------|
| first line | title / file comment (never parsed) |
| `% ...` | comment; `%` also starts a comment in the middle of any line |
| `name=value,` | define a variable (mm).  `name` may then be written instead of a number in any numeric field |
| `df,db,r[,comment]` | a segment (mm) |
| `d,0,0` | end of a (sub-)mensur: `d` is the end diameter, `0,0,0` is a closed end |
| `+name,s` | insert the sub-mensur `name` (an add-on tube).  `s = 0`: ignored, `0 < s ≤ 0.5`: parallel branch, `s > 0.5`: becomes the main path |
| `-name,s` | tone hole `name`; `s` is the opening ratio (1 open, 0 closed, in between partly open) |
| `>name,s` | start of a bypass (valve); `s` is the share of the bypass, 0.5 < `s` ≤ 1 makes the bypass the main path |
| `<name,s` | join point where the bypass `name` re-enters the main path |
| `$name` | start of the definition of sub-mensur `name`; it ends with its own `d,0,0` row |

Numeric fields accept optional white space, a sign (`+20`), decimals and
exponents (`1e1`).

For a tone hole the terminator row of its sub-mensur is multiplied by the
opening ratio: with `-th1,0.8` and `4,0,0` the tone hole is terminated with
a diameter of $0.8 \times 4 = 3.2$ mm.

## Example

`sample/zmensur_sample.men` (the Japanese comments of the original are kept
in the file; they are translated here):

```text
zmensur sample % the first line is the file comment
% from % to the end of a line is a comment
sl1=20,
sl2=15,
% one variable per line
10,10,10,zmen test% df,db,r,comment as in the plain format
10,12,15,taper
+add3,1
% a line starting with + inserts a sub-mensur defined later.
% The 2nd column is the share: 0 = not inserted, 1 = inserted into the main
% path, 0 < s < 0.5 = a parallel branch.
15,15,20,
-th1,0.8
% a line starting with - is a tone hole defined later:
% 1 = fully open, 0 = closed, in between = partly open
>valve1,1
15,15,20,
<valve1,1
% > and < connect a sub-mensur defined later at this point
% (a valve bypass); > is the start of the bypass, < its end
15,15,30,
15,0,0,
% 2nd and 3rd column 0 end the mensur

$add3
15,15,200,
15,0,0,
% each sub-mensur ends like the main one
$th1
4,4,8,
4,0,0,
% for a tone hole the end diameter is multiplied by the ratio given above
$valve1
15,15,100,
15,15,20,
15,15,100,
15,0,0
%end
```

(The original text of this page in the old `DOC/zmensur.md` (since removed) wrote `<valve,1`, which does not name an
existing sub-mensur; the sample uses `<valve1,1`.)

Resolve the branches into a plain mensur with `zmen2men`:

```console
$ zmen2men zmensur_sample.men
```

```text
zmensur sample % 1行目はファイルコメントとして扱われる
10.000000,10.000000,10.000000,zmen test%従来のmensur形式同様df
10.000000,12.000000,15.000000,taper
15.000000,15.000000,200.000000,
15.000000,15.000000,20.000000,
15.000000,15.000000,0.000000,automaticaly added for new branch valve1
15.000000,15.000000,100.000000,
15.000000,15.000000,20.000000,
15.000000,15.000000,100.000000,
15.000000,15.000000,30.000000,
15.000000,0.000000,0.000000,
```

* `+add3,1` (share 1) inserted the 200 mm tube into the main path;
* the valve share is 1, so the bypass `valve1` (100 + 20 + 100 mm) replaced the
  20 mm stretch between `>` and `<`;
* a zero-length cell is added automatically when two branches start on the
  same cell (the program prints a notice on stderr).

The tone hole `th1` does not change the main path; it only acts in the
acoustic computation.

```console
$ menlen zmensur_sample.men
$ calcimp zmensur_sample.men
$ calcspd -f 440 zmensur_sample.men
```

`calcimp` and `calcspd` take all branches into account (see
[theory](theory.md#7-branches-tone-holes-add-on-tubes-valves)).  The geometry
tools (`men2xy`, `menlen`, `menvol`) see only the main
path that remains after the promotion rule above.

Numeric fields, variables and spacing are exercised by
`sample/zmensur_numbers.men`:

```console
$ zmen2men zmensur_numbers.men
```

## Errors

* An empty file or a file with only a title line prints
  `no mensur data found in FILE` and exits with status 255.
* An undefined variable prints `cant find variable "name"` and is replaced by 0.
* A reference to a sub-mensur that is not defined (for example `<valve,1` when
  only `$valve1` exists) prints a "not found" message and
  `Caution! Cannot find joining point.` and exits with status 255.
