# Maps

This page covers `Map`, `core`'s map from keys to values.

A `Map<K, V>` holds entries, each a key of type `K` and its value of type
`V`, and finds the entry of a key in the same time however many entries it
holds. `Map(K, V)` makes an empty one.

```zane
package hello;

import core$;

Unit main() {
	console Console(@program$console);
	counts Map<String, Int> = Map(String, Int);
	words List<String> = String("to be or not to be"):split(" ");
	word String("");
	word!in(words) {
		counts!set(word, counts:getOr(word, Int(0)) + 1);
	}
	console!print(String(counts:size()) + " words, \"be\" " + String(counts["be"]) + " times");
	counts["or"] = Int(10);

	i Int(0);
	i!over(counts:keys()) {
		console!print(counts:keyAt(i) + " " + String(counts:valueAt(i)));
	}

	gone Int = counts!remove("to") ?? Int(0);
	missing Int = counts:get("to") ? e {
		console!print("no more \"to\"");
		resolve Int(0);
	}
	return Unit();
}
```

```output
4 words, "be" 2 times
to 2
be 2
or 10
not 1
no more "to"
```

| Verb | Effect |
|---|---|
| `Map(K, V)` | an empty map from `K` to `V` |
| `m:size()`, `m:isEmpty()` | the number of entries; whether there are none |
| `m:has(key)` | whether the map holds `key` |
| `m[key]` | the value of `key`, which may be assigned; a key the map does not hold stops the program |
| `m:get(key)` | the value of `key`, or an abort when the map does not hold it |
| `m:getOr(key, fallback)` | the value of `key`, or `fallback` |
| `m!set(key, value)` | makes `value` the value of `key`, adding the entry when the map does not hold the key |
| `m!remove(key)` | takes the entry of `key` out and returns its value, or aborts when the map does not hold the key |
| `m!clear()` | takes every entry out |
| `m:position(key)` | the position of `key` among the entries, from 1, or 0 |
| `m:keyAt(i)`, `m:valueAt(i)` | the key and the value of the entry at position `i` |
| `m:keys()`, `m:values()` | the keys and the values, as lists, in the entries' order |

A key is an `Int`, `I32`, `U8`, `Bool` or `String`, or a struct whose one
field is one of them. A map of any other key type, such as `Float`, is a
compile-time error.

The entries keep the order they were added in, except that `remove` moves the
last entry into the removed entry's place. A `Map` is a value, like a `List`:
copying a map copies its entries, and a value type may hold a `Map` as a
field.

## In the spec

[Generics](https://github.com/zane-lang/spec/blob/main/spec/generics.md): the
`@primitives$HashIndex` a `Map` is built on.

## Source

[`lib/core/map.zn`](https://github.com/zane-lang/std/blob/main/lib/core/map.zn)
