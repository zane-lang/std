# encoding

This page covers the `encoding` package: hexadecimal and Base64 text, and numbers as bytes.

```zane
package hello;

import std.core$;
import std.encoding$;

Unit main(console Console) {
	console!print(toHex("Zane"));
	console!print(toBase64("Zane?>") + " " + toBase64Url("Zane?>"));
	back List[U8] = fromBase64("WmFuZQ==") ?? List(U8);
	console!print(String(back));

	bytes List[U8] = intBytes(513, 4, ByteOrder.little);
	console!print(toHex(bytes) + " " + String(intAt(bytes, 1, 4, ByteOrder.little)));
	console!print(toHex(floatBytes(Float(1.0), ByteOrder.big)));
	return Unit();
}
```

```output
5a616e65
WmFuZT8+ WmFuZT8-
Zane
01020000 513
3ff0000000000000
```

| Function | Result |
|---|---|
| `toHex(data)` | two lowercase digits for each byte |
| `fromHex(text)` | the bytes, from digits of either case |
| `toBase64(data)` | Base64 with `=` padding |
| `toBase64Url(data)` | Base64 for URLs and file names, with `-` and `_` and no padding |
| `fromBase64(text)` | the bytes, from either form |
| `intBytes(value, width, order)` | the low `width` bytes of an `Int`, 1 to 8 |
| `intAt(bytes, at, width, order)`, `unsignedAt(…)` | the signed or unsigned number in `width` bytes from position `at` |
| `floatBytes(value, order)` | the 8 bytes of a `Float`, or the 4 of an `F32` |
| `floatAt(bytes, at, order)`, `f32At(…)` | the number in those bytes |
| `floatBits(value)`, `floatFromBits(bits)` | a `Float`'s bits as an `Int` or an `F32`'s as an `I32`, and back |

`data` is a `String` or a `List[U8]`. The `order` is `ByteOrder.little`, with
the lowest byte first, or `ByteOrder.big`. `fromHex` and `fromBase64` abort
with `Unit` when the text holds anything else, line breaks included.

## Source

[`lib/encoding/encoding.zn`](https://github.com/zane-lang/std/blob/main/lib/encoding/encoding.zn)
and [`lib/encoding/binary.zn`](https://github.com/zane-lang/std/blob/main/lib/encoding/binary.zn)
