# random

This page covers the `random` package: random numbers that repeat from a seed, and secure random bytes from the system.

```zane
package hello;

import std.core$;
import std.random$;

Unit main(console Console) {
	random Random = Random.seeded(7);
	rolls List[String] = List(String);
	loop(5) {
		rolls!push(String(random!between(1, 6)));
	}
	console!print(rolls:join(" "));
	names List[String] = List(["Ada", "Bo", "Cy", "Di"], String);
	console!print(random!shuffled(names):join(" "));
	console!print(random!pick(names) ?? String("nobody"));
	return Unit();
}
```

```output
4 2 4 3 5
Ada Di Cy Bo
Bo
```

A `Random` is a value: its verbs advance it, so they are `!` calls, and a copy
repeats the original's numbers. The same seed gives the same numbers on every
system.

| Verb | Result |
|---|---|
| `Random.seeded(seed)` | a generator that starts from any `Int` |
| `r!next()` | any `Int` |
| `r!between(least, most)` | a number from `least` through `most` |
| `r!upTo(count)` | a number from 1 through `count` |
| `r!float()` | a `Float` from 0.0 up to but not including 1.0 |
| `r!bool()` | `true` or `false` |
| `r!pick(values)` | an element of a list; aborts with `Unit` when the list is empty |
| `r!shuffled(values)` | the elements of a list in a random order |

## Seeds and secrets

`Entropy` is the system's secure source, which an entry point receives as a
parameter. Its `seed` starts a `Random` that differs from run to run.
A `Random`'s next numbers can be worked out from earlier ones, so passwords,
keys and tokens take their bytes from `Entropy`:

```zane
package hello;

import std.core$;
import std.encoding$;
import std.random$;

Unit main(console Console, entropy Entropy) {
	random Random = Random.seeded(entropy!seed());
	roll Int = random!between(1, 6);
	token String = toHex(entropy!bytes(16));
	console!print(String(token:byteCount()) + " digits");
	return Unit();
}
```

```output
32 digits
```

| Verb | Result |
|---|---|
| `entropy!bytes(count)` | `count` secure random bytes, as a `List[U8]` |
| `entropy!seed()` | a seed for `Random.seeded` |

## Source

[`lib/random/random.zn`](https://github.com/zane-lang/std/blob/main/lib/random/random.zn)
and [`lib/random/entropy.zn`](https://github.com/zane-lang/std/blob/main/lib/random/entropy.zn)
