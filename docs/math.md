# math

This page covers the `math` package: square roots, powers, trigonometry, rounding, and bit operations over `core`'s numbers.

`math` declares functions, not methods, so you call them as
`math$sqrt(x)` after `import math;`, or as `sqrt(x)` after `import math$;`.

```zane
package hello;

import core$;
import math;

Unit main() {
	console Console(@program$console);
	console!print(String(math$sqrt(Float(2.0))));
	console!print(String(math$pow(Float(2.0), Float(10.0))));
	console!print(String(math$hypot(Float(3.0), Float(4.0))));
	console!print(String(math$floor(Float(2.7))) + " " + String(math$ceil(Float(2.1))));
	console!print(String(math$abs(~Int(5))) + " " + String(math$max(Int(3), Int(9))));
	console!print(String(math$bitAnd(Int(12), Int(10))) + " " + String(math$shiftLeft(Int(1), Int(8))));
	console!print(String(math$popCount(Int(255))));
	return Unit();
}
```

```output
1.4142135623730951
1024
5
2 3
5 9
8 256
8
```

## `Float` and `F32`

The functions in this table are exact: correctly rounded, and the same on
every system and at compile time as at run time.

| Function | Result |
|---|---|
| `sqrt(x)` | the square root; NaN below zero |
| `abs(x)` | the magnitude |
| `floor(x)`, `ceil(x)` | rounded down, up |
| `trunc(x)` | rounded toward zero |
| `roundEven(x)` | rounded to the nearest integer, a tie going to the even integer |
| `fma(a, b, c)` | `a * b + c`, rounded once |
| `copySign(magnitude, sign)` | `magnitude` with the sign of `sign` |
| `min(a, b)`, `max(a, b)` | the lesser, the greater; NaN when either is NaN |

The functions in this table are approximate: the platform's C math library
computes them, so the last bits of a result may differ between systems:

| Function | Result |
|---|---|
| `cbrt(x)` | the cube root |
| `sin(x)`, `cos(x)`, `tan(x)` | the sine, cosine and tangent of an angle in radians |
| `asin(x)`, `acos(x)`, `atan(x)` | the arcsine, arccosine and arctangent, in radians |
| `atan2(y, x)` | the angle of the point (x, y), from -π to π |
| `exp(x)`, `log(x)` | e to the power `x`; the natural logarithm |
| `pow(base, exponent)` | `base` to the power `exponent` |
| `hypot(x, y)` | `sqrt(x * x + y * y)`, without overflow or underflow in between |

## `Int` and `I32`

| Function | Result |
|---|---|
| `abs(x)` | the magnitude; for the most negative value, that same value |
| `min(a, b)`, `max(a, b)` | the lesser, the greater |
| `rem(a, b)` | the remainder of `a / b`, which rounds toward zero: it has the sign of `a`, so `rem(~7, 2)` is -1 (`Int` only) |
| `mod(a, b)` | the remainder that has the sign of `b`, or is 0: `mod(~7, 2)` is 1, as a clock counts round (`Int` only) |
| `bitAnd(a, b)`, `bitOr(a, b)`, `bitXor(a, b)` | each bit set in both, in either, in exactly one |
| `bitNot(x)` | every bit flipped |
| `shiftLeft(x, n)` | the bits moved `n` places up, zeros filling in |
| `shiftRight(x, n)` | the bits moved `n` places down, copies of the sign bit filling in |
| `shiftRightLogical(x, n)` | the bits moved `n` places down, zeros filling in |
| `rotateLeft(x, n)`, `rotateRight(x, n)` | the bits moved `n` places, the bits shifted out filling in at the other end |
| `popCount(x)` | the number of set bits |
| `leadingZeros(x)`, `trailingZeros(x)` | the number of zero bits above the highest set bit, or below the lowest set bit; the full width when `x` is zero |

Shift and rotate counts are taken modulo the width, 64 for `Int` and 32 for
`I32`. A `b` of 0 makes `rem` and `mod` return `a`, since dividing by 0
gives 0.

## In the spec

[Math](https://github.com/zane-lang/spec/blob/main/spec/math.md): the
`@math$` intrinsics, and which functions are exact.

## Source

[`lib/math/math.zn`](https://github.com/zane-lang/std/blob/main/lib/math/math.zn)
