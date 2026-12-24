# hash

This page covers the `hash` package: SHA-256.

```zane
package hello;

import std.core$;
import std.encoding$;
import std.hash$;

Unit main(console Console) {
	console!print(toHex(sha256("Zane")));
	hasher Sha256();
	hasher!push("Za");
	hasher!push("ne");
	console!print(toHex(hasher:digest()));
	return Unit();
}
```

```output
29b829a9d6305beb66b482d1b8527dd8454fd5068251181760a138b036e73d96
29b829a9d6305beb66b482d1b8527dd8454fd5068251181760a138b036e73d96
```

| Verb | Result |
|---|---|
| `sha256(data)` | the 32 bytes of the hash of a `String` or a `List[U8]` |
| `Sha256()` | a hash of data that arrives in pieces |
| `h!push(data)` | adds a piece |
| `h:digest()` | the hash of the pieces so far, as 32 bytes |

[`encoding`](encoding.md)'s `toHex` gives the usual text of a hash. SHA-256
shows whether data changed. It is no way to store passwords, since
its speed lets a thief of the hashes test billions of guesses. `core`'s `hash`, for
[map keys](core/map.md#keys), is another function: it is faster, and its
results differ from run to run.

## Source

[`lib/hash/sha256.zn`](https://github.com/zane-lang/std/blob/main/lib/hash/sha256.zn)
