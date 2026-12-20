# The calculator face

Picked up off a desk, this has to behave like the calculator it looks like.
Nothing on the normal screens mentions another mode, and the hidden mode leaves
no trace when it closes.

## What the keys do in normal use

| Key | Behaviour |
|---|---|
| digits, `.` | append to the expression |
| `+ - × ÷ ^` | operators, standard precedence |
| `( )` | grouping |
| `√` | square root |
| `sin cos tan` | in the current angle unit |
| `log ln` | base 10 and natural |
| `%` | percent, as a value: `200×10%` is 20 |
| `=` | evaluate |
| `AC` | clear everything |
| `DEL` | backspace |
| `MODE` | cycles DEG → RAD → GRA. The indicator on the left of the display follows |

The status row keeps the reference device's indicators (mode marks, SCI, `i`,
signal, battery) and the display keeps its conventions: a 10-digit mantissa,
trailing zeros trimmed, and scientific notation once the magnitude reaches
`1E+10` or drops below `1E-9`.

## The hidden mode

There is no key, icon or hint for it anywhere.

- **Enter:** type the PIN on the keypad and press `=`. The digits appear as
  ordinary input while you type, because they are ordinary input: nothing on
  screen says a code is being entered. A wrong code is just a number, and `=`
  evaluates it like any other.
- **Default PIN:** `123456`.
- **Change it:** over serial, `pin=246810` (digits only, up to 9). Stored in
  NVS, so it survives a reflash and never appears on the LCD. `show` reports
  how many digits it has, never the digits themselves.
- **Leave:** `AC` from any hidden screen. Everything the mode held — prompt,
  answer, page, expression — is cleared before the calculator face comes back,
  so handing the device to someone shows a calculator that was just cleared.
- **Settings** (provider, model, key, OTA) are only reachable from inside the
  hidden mode, with a long press of `MODE`.

## Accuracy

`tests/test_corpus.cpp` is the accuracy contract: **75 known values**, run in CI
on every push. It covers

- precedence and associativity (`2^3^2` = 512, `-2^2` = -4, `10-2-3` = 5)
- all four operations, decimals, negatives
- powers and roots, including fractional and negative exponents
- `sin cos tan` in DEG, RAD and GRA, and `asin acos atan` in DEG
- `log` and `ln`
- percent
- the display: 10 significant digits (`1/3` = `0.3333333333`, `22/7` =
  `3.142857143`), trailing-zero trimming, and the exact point where it switches
  to scientific notation (`9999999999+1` = `1E+10`, `2^64` = `1.844674407E+19`)
- errors that must not be silent: division by zero, `sqrt(-1)`, `ln(-1)`,
  `log(0)`, `asin(2)`, overflow at `1e308*10`, and five malformed expressions

A wrong result fails the build. `tests/test_core.cpp` adds 78 assertions on the
portable layer, and the fuzz target runs 20,000 random key sequences under
AddressSanitizer with the hidden mode being unlocked along the way.

## Gaps, stated plainly

These are on the keypad of a real fx-991EX and not implemented yet:

| Missing | Why it matters | Note |
|---|---|---|
| `STO` / `RCL`, `M+` / `M-` | memory is on the user's list | the M register exists in the app and shows the `M` indicator; the keys are not wired |
| fractions (`a b/c`) | standard on the device | needs a rational type in the evaluator |
| `x²`, `x³`, `x⁻¹`, `x!` | one-key operations | all expressible today as `^2`, `^3`, `^-1`; factorial is missing |
| constants `π` and `e` | two-key operations | `pi` is accepted when typed, but no key emits it |
| `sinh cosh tanh` and inverses | second page of the trig keys | not implemented |
| `Abs`, `Ran#`, `Rnd` | secondary functions | not implemented |
| a 6×8 donor keymap | the current rig is 4×4 plus five buttons | `docs/hardware.md`; `KEY TEST` prints row/col so the map can be measured |
