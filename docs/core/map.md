# Maps

This page covers `Map` and `MapRef`, `core`'s maps from keys to values,
and the `hash` a key declares.

A `Map[K, V]` holds entries, each a key of type `K` and its value of type
`V`. Finding a key takes about the same time however many entries the map
holds, as long as different keys mostly have different hashes (see Keys
below); keys that share a hash are compared one by one. `Map(K, V)` makes an empty one.

```zane
package hello;

import core$;

Unit main() {
	console Console(@program$console);
	counts Map[String, Int] = Map(String, Int);
	words List[String] = String("to be or not to be"):split(" ");
	in(words) {
		(word);
		counts!set(word, counts:getOr(word, Int(0)) + 1);
	}
	console!print(String(counts:size()) + " distinct words, \"be\" " + String(counts["be"]) + " times");
	counts["or"] = Int(10);

	loop(counts:size()) {
		(i);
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
4 distinct words, "be" 2 times
to 2
be 2
or 10
not 1
no more "to"
```

| Verb | Effect |
|---|---|
| `Map(K, V)` | an empty map from `K` to `V` |
| `Map({ k1, v1; k2, v2; })` | a map of a map literal's entries; a key written twice keeps the value written last |
| `Map({ "a", 1; "b", 2; }, K, V)` | the same, from a literal whose keys convert to `K` and whose values convert to `V`, so bare literals need no wrapping |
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

The entries keep the order they were added in, except that `remove` moves the
last entry into the removed entry's place. A `Map` is a value, like a `List`:
copying a map copies its entries, and a value type may hold a `Map` as a
field.

## Keys

A key's type satisfies `Key`: it satisfies `Equal`, which the compiler
provides for every type whose package declares `==` over two of its values,
and also declares `Int hash(this Key)`.
`Map` is declared `Map[K Key, V Type]`.
`core` declares `hash` on
`Int`, `I32`, `U8`, `Bool` and `String`. A type of your own hashes its fields
with `combineHash`, whose result depends on the order of its two arguments:

```zane
package hello;

import core$;

type Point = struct {
	x Int;
	y Int;
}
Point(x Int, y Int) => init{ x; y; }
Bool ==(left Point, right Point) => left.x == right.x and left.y == right.y;
Int hash(this Point) => combineHash(this.x:hash(), this.y:hash());

Unit main() {
	console Console(@program$console);
	names Map[Point, String] = Map(Point, String);
	names!set(Point(Int(0), Int(0)), "origin");
	names!set(Point(Int(1), Int(2)), "home");
	console!print(names[Point(Int(1), Int(2))]);
	console!print(String(names:has(Point(Int(2), Int(1)))));
	return Unit();
}
```

```output
home
false
```

Equal keys must have equal hashes; two different keys may share one. A key's
`hash` and `==` must give the same answers for as long as the key is in the
map: the map keeps each key's hash from when it went in, so a key whose
`hash` reads an object through an `&` field may no longer be found once
that object changes. The map scrambles a hash's bits itself, so a plain
count is a good hash. A `Float` has
no `hash`, because `0.0` and `-0.0` are equal but differ in their bits and a
NaN equals nothing, so a map with `Float` keys is a compile-time error that
names the missing `hash`.

## Maps of owners

A `MapRef[K, ^V]` holds owners of a reference type, as a `ListRef[^V]` does;
the owners move in with `set` and out with `remove`. A `MapRef[K, V]` of plain
values works the same way. A
`MapRef` is itself a reference type, with one owner, never copied.

```zane
package hello;

import core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main() {
	console Console(@program$console);
	jars ^MapRef[String, ^Jar] = MapRef({ String("red"), Jar(Int(1)); String("blue"), Jar(Int(2)); });
	jars["red"].beans = jars["red"].beans + 10;
	jars!set("green", Jar(Int(3)));
	blue ^Jar = jars!remove("blue") ?? Jar(Int(0));
	console!print(String(jars["red"].beans) + " " + String(blue.beans) + " " + String(jars:size()));
	return Unit();
}
```

```output
11 2 2
```

A `MapRef` has the verbs of a `Map` except `get`, `getOr`, `valueAt` and
`values`, which would copy a value out; `m[key]` reaches the value in place
instead. `MapRef(K, ^V)` makes an empty one, and `MapRef({ … }, K, ^V)`
converts a literal's keys and values as `Map({ … }, K, V)` does. Its values
move as the map grows, so nothing may keep an `&` to one.

## Maps of references

A `MapRef[K, &V]` holds references, as a `ListRef[&V]` does: each value refers
to an owner kept elsewhere, which must outlive the map. `MapRef(K, &V)` makes
an empty one and `set` fills it, and `MapRef.refs({ … })` makes one from a map
literal, referring to the owners it names, which stay where they are. A `!`
call through `m[key]` writes the owner the reference refers to.

```zane
package hello;

import core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }
Unit add(this Jar, count Int) mut {
	this.beans = this.beans + count;
	return Unit();
}

Unit main() {
	console Console(@program$console);
	red Jar(Int(1));
	blue Jar(Int(2));
	shelf ^MapRef[String, &Jar] = MapRef(String, &Jar);
	shelf!set("red", red);
	shelf!set("blue", blue);
	shelf["red"]!add(Int(10));
	shelf!set("red", blue);
	console!print(String(red.beans) + " " + String(shelf["red"].beans) + " " + shelf:keyAt(Int(1)));
	return Unit();
}
```

```output
11 2 red
```

`remove` hands the reference back and `clear` drops them all; the owners stay.
Setting a key the map holds replaces its reference in place, so the entries
keep their order.

## In the spec

[Generics](https://github.com/zane-lang/spec/blob/main/spec/generics.md): the
map literal and the intrinsics that read its entries, which `Map({ … })` and
`MapRef({ … })` are built on.

## Source

[`lib/core/map.zn`](https://github.com/zane-lang/std/blob/main/lib/core/map.zn)
and
[`lib/core/hash.zn`](https://github.com/zane-lang/std/blob/main/lib/core/hash.zn)
