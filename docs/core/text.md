# Text

This page covers `String`, `core`'s UTF-8 text type: literals, joining and comparing, converting, and working with its bytes.

## Strings

```zane
package hello;

import std.core$;

Unit main(console Console) {
	name String = String("Zane");
	greeting String = "Hello, " + name + "!";
	console!print(greeting);
	same Bool = name == "Zane";
	count String = String(name:byteCount());
	console!print("\%name has \%count bytes");
	console!print(String(42) + " and " + String(2.5));
	return Unit();
}
```

```output
Hello, Zane!
Zane has 4 bytes
42 and 2.5
```

| Verb | Effect |
|---|---|
| `a + b` | joins two strings; either may be a literal |
| `a == b`, `a ~= b` | compares the bytes |
| `String(v)` | the text of an `Int`, `Float`, `I32`, `F32`, `U8` or `Bool`; a `U8` is written as its number |
| `n:hex()` | the digits of an `Int`, `I32` or `U8` in base 16, lowercase: no leading zeros and a `-` before a negative number, except that a `U8` always has two digits |
| `s:byteCount()` | the length in bytes |
| `s:byteAt(i)` | the byte at position `i`, from 1, as a `U8`; a position outside the string stops the program |
| `s:parseInt()`, `s:parseFloat()` | the number written in the text, or an abort ([Numbers](numbers.md#reading-numbers-from-text)) |
| `String(bytes)` | a string of the bytes in a `List[U8]` |
| `s:hashBytes()` | a hash of the bytes, equal for equal strings within one run |

A literal passed as an argument becomes a `String`, and so does a literal
next to a `String` operand of `+` or `==`. In a literal, `\n`, `\t`, `\r` and
`\0` are escapes, `\"` is a double quote, and `\%name` inserts the value of the
`String` symbol `name`.

`\\` is a backslash, but `String` reads the escapes after the literal has been
read, so a backslash before `n`, `t`, `r`, `0` or another backslash is written
as four: `"\\\\n"` holds a backslash and an `n`, and `"\\n"` a line feed.

## Working with text

```zane
package hello;

import std.core$;

Unit main(console Console) {
	line String = String("  name=Ada; lang=Zane  "):trim();
	fields List[String] = line:split("; ");
	in(fields) {
		(field);
		at Int = field:indexOf("=");
		key String = field:slice(Int(1), at - 1);
		value String = field:slice(at + 1, field:byteCount() - at);
		console!print(key:toUpper() + " is " + value);
	}
	console!print(fields:join(" & "):replace("=", ": "));
	console!print(String(line:startsWith("name")) + " " + String(String("apple") < "banana"));
	return Unit();
}
```

```output
NAME is Ada
LANG is Zane
name: Ada & lang: Zane
true true
```

| Verb | Effect |
|---|---|
| `s:isEmpty()` | whether the string has no bytes |
| `s:slice(start, count)` | the `count` bytes from position `start`; a range outside the string stops the program |
| `s:indexOf(needle)`, `s:indexOf(needle, from)` | the first position, from 1 or from `from`, where `needle` starts, or 0 |
| `s:contains(needle)`, `s:startsWith(prefix)`, `s:endsWith(suffix)` | whether `needle` occurs in the string, starts it, ends it |
| `s:split(separator)` | the parts between occurrences of `separator`: `"a,,b":split(",")` is `a`, an empty string and `b` |
| `parts:join(separator)` | on a `List[String]`: its strings, with `separator` between each two |
| `s:replace(old, new)` | every occurrence of `old` replaced by `new` |
| `s:splitOnce(separator)` | the text before and after the first `separator`, as the fields `before` and `after`; aborts with `Unit` when there is none |
| `s:lines()` | the lines, without their line breaks (`\n` or `\r\n`) |
| `s:lastIndexOf(needle)` | the last position where `needle` starts, or 0 |
| `s:repeat(count)` | the string `count` times over |
| `s:trim()` | without the spaces, tabs and line breaks at its start and end |
| `s:trimStart()`, `s:trimEnd()` | the same, at one end |
| `s:padStart(size, fill)`, `s:padEnd(size, fill)` | with `fill` repeated before or after it until it has `size` bytes |
| `s:toUpper()`, `s:toLower()` | with each ASCII letter made upper case, lower case |
| `s:bytes()` | the bytes, as a `List[U8]` |
| `a < b` | bytewise order: the first byte that differs decides, and a string that starts the other comes first; `>`, `<=` and `>=` follow |

These count bytes, as `byteAt` does. A position or count that falls inside a
character splits it, and `toUpper`, `toLower` and `trim` change and skip
ASCII bytes only.

## Building a string

`a + b` copies both strings, so a loop that adds to one string copies it again
at every turn. A `StringBuilder` collects the pieces and joins them once:

```zane
package hello;

import std.core$;

Unit main(console Console) {
	out StringBuilder();
	loop(3) {
		(i);
		out!push(String(i));
		out!pushLine(" bottles");
	}
	console!write(String(out));
	return Unit();
}
```

```output
1 bottles
2 bottles
3 bottles
```

| Verb | Effect |
|---|---|
| `b!push(text)`, `b!push(byte)` | adds a `String`, or a `U8` |
| `b!pushLine(text)` | adds `text` and a `\n` |
| `String(b)` | the string so far |
| `b:byteCount()`, `b:isEmpty()`, `b!clear()` | its size; whether it is empty; empties it |

## Bytes

A `String` is a sequence of bytes holding UTF-8. Positions count bytes from
1, so a character outside ASCII takes several positions:

```zane
package hello;

import std.core$;

Unit main(console Console) {
	word String = String("héllo");
	console!print(String(word:byteCount()));
	console!print(String(word:byteAt(Int(1))) + " is " + word:byteAt(Int(2)):hex());

	bytes List[U8] = List(U8);
	loop(word:byteCount()) {
		(i);
		b U8 = word:byteAt(i);
		ascii Bool = if(b < 128) {
			bytes!push(b);
		}
	}
	console!print(String(bytes));
	return Unit();
}
```

```output
6
104 is c3
hllo
```

## Code points

Unicode gives each character a number, its code point. These verbs read a
string's UTF-8 as code points:

```zane
package hello;

import std.core$;

Unit main(console Console) {
	word String("héllo €");
	console!print(String(word:byteCount()) + " " + String(word:codePointCount()));
	console!print(String(word:codePoints()[2]) + " " + String.fromCodePoints([128512]));
	console!print(String(word:slice(1, 2):isUtf8()));
	return Unit();
}
```

```output
10 7
233 😀
false
```

| Verb | Result |
|---|---|
| `s:isUtf8()` | whether the bytes are valid UTF-8 |
| `s:codePoints()` | the code points, as a `List[Int]`; each byte that is not valid UTF-8 gives U+FFFD, 65533 |
| `s:codePointCount()` | how many there are |
| `String.fromCodePoints(points)` | the string of these code points |

## Searching for bytes

A `ByteSet` is a set of bytes, made from an `ArrayRef[Bool, 256]` of flags
(byte `b`'s flag at position `b + 1`) by `flags:byteSet()`. `s:findAny(from, count,
set)` searches the `count` positions starting at `from`, and returns the first
position whose byte is in `set`, or 0 when there is none.
`s:findPair(from, count, first, gap, second)` returns the first position whose
byte is in `first` and whose byte `gap` positions later is in `second`. Both
functions test many bytes at a time.

```zane
package hello;

import std.core$;

Unit main(console Console) {
	flags ArrayRef[Bool, 256] = ArrayRef.fill(256, Bool(i Int) => i == 45);
	commas ByteSet = flags:byteSet();
	line String = String("name,age,city");
	first Int = line:findAny(Int(1), line:byteCount(), commas);
	console!print(String(first));
	return Unit();
}
```

```output
5
```

## Source

[`lib/core/primitives.zn`](https://github.com/zane-lang/std/blob/main/lib/core/primitives.zn),
[`lib/core/text.zn`](https://github.com/zane-lang/std/blob/main/lib/core/text.zn),
[`lib/core/builder.zn`](https://github.com/zane-lang/std/blob/main/lib/core/builder.zn)
and [`lib/core/utf8.zn`](https://github.com/zane-lang/std/blob/main/lib/core/utf8.zn)
