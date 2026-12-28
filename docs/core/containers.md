# Containers

This page covers `core`'s four containers: `List`, `Array`, `ListRef` and `ArrayRef`, and the values `Set` and `Optional`.

| Type | Size | Holds | Copied with the container |
|---|---|---|---|
| `List[T]` | grows and shrinks | values | yes: a `List` is a value |
| `Array[T, n]` | fixed at `n` | values | yes |
| `ListRef[T]` | grows and shrinks | values copied in (`ListRef[Int]`), owners of a reference type moved in and out (`ListRef[^Jar]`), or references (`ListRef[&Jar]`) | no: it is a reference type |
| `ArrayRef[T, n]` | fixed at `n` | values, owners (`ArrayRef[^Jar, n]`) or references (`ArrayRef[&Jar, n]`), which stay in place | no: it is a reference type |

Positions count from 1, so a container of `n` elements has positions `1` to
`n`. Reading or writing a position outside that range stops the program with
`index out of range`.

Every container is built the same ways, as far as its being a value or a
reference type allows. A list starts empty from its element type; any
container takes an array literal, copying each element in; `fill` calls a
lambda once per position, counted from 1; [`map`](#map-and-each) calls one on
each element of another container; and the two reference containers
take a literal of owners with `.roaming` and a literal of references with
`.refs`:

| Built with | `List` | `Array` | `ListRef` | `ArrayRef` |
|---|---|---|---|---|
| element type, empty | `List(Int)` | | `ListRef(Int)`, `ListRef(^Jar)`, `ListRef(&Jar)` | |
| array literal, copied | `List([a, b])`, or `[a, b]` as an argument | `Array([a, b])` | `ListRef([a, b])` | `ArrayRef([a, b])` |
| literal of bare literals, element type passed | `List([1, 2], Int)`, or `[1, 2]` as an argument | `Array([1, 2], Int)` | `ListRef([1, 2], Int)` | `ArrayRef([1, 2], Int)` |
| `fill` | `List.fill(Int(3), make)` | `Array.fill(3, make)` | `ListRef.fill(Int(3), make)` | `ArrayRef.fill(3, make)` |
| literal of owners, moved in | | | `ListRef.roaming([x, y])` | `ArrayRef.roaming([x, y])` |
| literal of references | | | `ListRef.refs([x, y])` | `ArrayRef.refs([x, y])` |

A literal of bare literals, such as `[1, 2]`, would fix the element type to
the literals' concept type, `@concepts$Int`, which no container can store.
Its constructor therefore takes the element type after it, and each element
converts to that type through its implicit constructor. A map literal of
bare literals works the same way: `Map({ "a", 1; }, String, Int)` (see
[Map](map.md)).

`List` alone has a shorter form. An argument for a parameter of type
`List[T]` may be the array literal itself, which `core` converts to a list
implicitly:

```zane
package hello;

import std.core$;

Int total(values List[Int]) {
	sum Int(0);
	in(values) {
		(value);
		sum = sum + value;
	}
	return sum;
}

Unit main(console Console) {
	apples Int(4);
	console!print(String(total([1, 2, 3])));
	console!print(String(total([apples, apples * 2])));
	return Unit();
}
```

```output
6
12
```

The conversion takes elements that already have the type `T`, and bare
literals for a `List` of `String`, `Int`, `Float` or `Bool`. For another
element type, a program names it: `List([1, 2], U8)`. The conversion does not
apply where `T` is a type parameter of the called verb, as in
`in(values List[T Type])`, nor to the literal in `names = ["Ada"]`, because
an assignment converts nothing.

A list's `fill` takes its count as an `Int`, since a list's size is known
only when the program runs; an array's takes a number written in the
source, since the size is part of the array's type. `List(n, value)` also
makes `n` copies of one value.

## `List`

```zane
package hello;

import std.core$;

Unit main(console Console) {
	squares List[Int] = List(Int);
	loop(Int(5)) {
		(i);
		squares!push(i * i);
	}
	console!print(String(squares:size()) + " " + String(squares[Int(5)]));
	squares[Int(1)] = Int(100);

	gone Int = squares!remove(Int(2));
	console!print(String(gone) + " " + String(squares[Int(2)]));

	zeros List[Int] = List(Int(3), Int(0));
	copy List[Int] = zeros;
	copy!push(Int(7));
	console!print(String(zeros:size()) + " " + String(copy:size()));
	return Unit();
}
```

```output
5 25
4 9
3 4
```

| Verb | Effect |
|---|---|
| `List(T)` | an empty list of `T` |
| `List(n, value)` | `n` copies of `value`, made in one block |
| `List([a, b, …])`, `List(array)` | a list of the elements of an array literal or an `Array`, in order |
| `l:size()` | the number of elements |
| `l[i]` | the element at `i`, which may be assigned |
| `l!push(value)` | adds `value` at the end |
| `l!remove(i)` | takes out the element at `i` and returns it, shifting the later elements down |
| `l!swapRemove(i)` | takes out the element at `i` and moves the last element into its place: faster, but the order changes |
| `l!appendRange(from, start, count)` | copies `count` elements of `from`, from `start`, onto the end |
| `l!appendOwn(start, count)` | copies `count` elements of the list itself, from `start`, onto the end |
| `l!copyRange(at, from, start, count)` | copies `count` elements of `from`, from `start`, over the list's own elements, starting at `at` |
| `l!sort()` | sorts the elements in place, ascending, for lists of an `Ordered` type: numbers, `String`, and any type with a `<` |
| `l!sortWith(before)` | sorts the elements in place by the lambda `before(a, b)`, which gives whether `a` goes before `b`; elements that go before neither way keep their order |
| `l!sortBy(keys)` | for a `List[I32]` of positions in the list `keys`, of an `Ordered` type, counted from 1: sorts the positions by the key at each, ascending, keeping positions with equal keys in order |
| `l:sameRange(start, other, otherStart, count)` | whether two ranges hold equal elements, by the `==` of the element type, for lists of an `Equal` type |
| `l:hashRange(start, count)` | a hash of a range, made from the `hash` of each element, for lists of a `Key` type; ranges that `sameRange` finds equal have the same hash |
| `l:isEmpty()` | whether the list has no elements |
| `l:first()`, `l:last()` | the first and the last element; on an empty list they stop the program |
| `l!pop()` | takes out the last element and returns it |
| `l!insert(i, value)` | puts `value` at `i`, shifting the elements from `i` on up; `i` may be one past the end |
| `l!clear()` | takes out every element |
| `l:indexOf(value)` | the first position holding `value`, or 0, for lists of an `Equal` type |
| `l:contains(value)` | whether some element is `value`, for lists of an `Equal` type |
| `l:slice(start, count)` | a new list of `count` elements from `start`; a range outside the list stops the program |
| `l:reversed()` | a new list of the elements in reverse order |
| `a + b` | a new list of `a`'s elements, then `b`'s |
| `l:map(make)`, `l!each(step)` | a new list of the results of the lambda `make`, called on each element; a change to each element in place: see [`map` and `each`](#map-and-each) |
| `l:filter(f)` | a new list of the elements for which `f` returns `true` |
| `l:any(f)`, `l:all(f)` | whether `f` returns `true` for some element, for every element |

`appendRange`, `appendOwn` and `copyRange` are for elements that own no
memory of their own, such as numbers.

A `List` is a value, so copying a list copies its elements, and a value type
may hold a `List` as a field.

```zane
package hello;

import std.core$;

Unit main(console Console) {
	scores List[Int] = List([Int(7), Int(3), Int(9), Int(4)]);
	high List[Int] = scores:filter(Bool(s Int) => 5 < s);
	console!print(String(high:size()) + " high, the first " + String(high:first()));
	labels List[String] = scores:map(String(s Int) => "#" + String(s));
	console!print(labels:join(" "));
	scores!insert(Int(1), Int(10));
	console!print(String(scores:indexOf(Int(9))) + " " + String(scores:contains(Int(8))));
	console!print(scores:slice(Int(2), Int(3)):reversed():map(String(s Int) => String(s)):join(","));
	return Unit();
}
```

```output
2 high, the first 7
#7 #3 #9 #4
4 false
9,3,7
```

`filter`, `any` and `all` take a lambda, which sees only the element
it is given: a lambda captures nothing from the code around it. The lambda
of `map` and `each` can be given more.

A list of a type of your own sorts once the type has a `<`, or by a comparison
passed to `sortWith`:

```zane
package hello;

import std.core$;

type Player = struct {
	name String;
	score Int;
}
Player(name String, score Int) => init{ name; score; }

Unit main(console Console) {
	players List[Player] = List([Player("Ada", 3), Player("Bo", 9), Player("Cy", 3)]);
	players!sortWith(Bool(a Player, b Player) => b.score < a.score);
	console!print(players:map(String(p Player) => p.name):join(" "));
	words List[String] = List(["pear", "fig", "apple"], String);
	words!sort();
	console!print(words:join(" "));
	return Unit();
}
```

```output
Bo Ada Cy
apple fig pear
```

## Going through a container

`in(values) { (x); … }` runs its block once for each element of a `List`, an
`Array`, an `ArrayRef` or a `ListRef`, first to last, and passes the element
to the block's binder `x`. The binder borrows each element, so the call copies
none, and an element of an `&` type reaches the binder as that reference. A
block that needs each element's position walks the positions with
`loop(values:size()) { (i); … }` and reads `values[i]`, which also lines up
lists that are read side by side:

```zane
package hello;

import std.core$;

Unit main(console Console) {
	prices List[Int] = List([Int(12), Int(5), Int(30)]);
	names List[String] = List([String("tea"), String("bun"), String("pie")]);
	total Int(0);
	in(prices) {
		(price);
		total = total + price;
	}
	console!print("total " + String(total));

	loop(prices:size()) {
		(i);
		guard(prices[i] < 10);
		console!print(names[i] + " " + String(prices[i]));
	}

	in(Array([String("Mon"), String("Tue")])) {
		(day);
		console!print(day);
	}
	return Unit();
}
```

```output
total 47
tea 12
pie 30
Mon
Tue
```

The block runs as part of the calling function, so `return` in it returns
from that function, and a `guard` in it skips to the next element. The call
borrows the container, so the block reads it but does not write it; to write
each element, call [`each`](#map-and-each) or walk the positions with
`loop(l:size())`.

## `map` and `each`

`values:map(make)` returns a new container of the results of the lambda `make`,
called on each element, and `values!each(step)` calls the lambda `step` on
each element to change it in place. Every container has both, and both visit
the elements from first to last.

A lambda captures nothing, so whatever it needs besides the element is
passed to it. `make` and `step` may take the element's position, and a
**state**, which the call passes before the lambda. The lambda takes them in
the order element, position, state:

| Call | `make` takes | `step` takes |
|---|---|---|
| `values:map(make)`, `values!each(step)` | `(x T)` | `(this T) mut` |
| the same | `(x T, i Int)` | `(this T, i Int) mut` |
| `values:map(state, make)`, `values!each(state, step)` | `(x T, state S)` | `(this T, state S) mut` |
| the same | `(x T, i Int, state S)` | `(this T, i Int, state S) mut` |

```zane
package hello;

import std.core$;

Unit main(console Console) {
	prices Array[Int, 3] = Array([Int(10), Int(20), Int(40)]);
	doubled Array[Int, 3] = prices:map(Int(p Int) => p * 2);
	shares Array[String, 3] = prices:map(prices, String(p Int, i Int, all Array[Int, 3]) =>
		String(i) + ": " + String(p) + " of " + String(all[1] + all[2] + all[3]));
	in(shares) {
		(share);
		console!print(share);
	}
	doubled!each(Int(5), Unit(this Int, more Int) mut {
		this = this + more;
		return Unit();
	});
	console!print(String(doubled[1]) + " " + String(doubled[2]) + " " + String(doubled[3]));
	return Unit();
}
```

```output
1: 10 of 70
2: 20 of 70
3: 40 of 70
25 45 85
```

The state may be of any type. The call borrows it, so no element copies it,
and the lambda reads it but does not change it. A lambda that needs several
values takes a `struct` of them. The state of a `map` may be the container
itself, as above, because `map` changes nothing. The state of an `each` may
not, because each step would read elements that earlier steps had changed;
the compiler rejects the call.

`map` keeps the length, so an `Array[T, n]` gives an `Array[R, n]`. On an
`ArrayRef` or a `ListRef`, `make` may also return an owner, which moves into
the new container. `make` never returns a reference, so a container of
references is built with `.refs` or `push`:

```zane
package hello;

import std.core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main(console Console) {
	jars ArrayRef[^Jar, 3] = ArrayRef.fill(3, ^Jar(i Int) => Jar(i * 10));
	bigger ArrayRef[^Jar, 3] = jars:map(Int(1), ^Jar(jar Jar, more Int) => Jar(jar.beans + more));
	bigger!each(Unit(this Jar, i Int) mut {
		this.beans = this.beans * i;
		return Unit();
	});
	counts ArrayRef[Int, 3] = bigger:map(Int(jar Jar) => jar.beans);
	console!print(String(counts[1]) + " " + String(counts[2]) + " " + String(counts[3]));
	return Unit();
}
```

```output
11 42 93
```

## `Array`

An `Array` has a length that is part of its type, and is made from a literal
in `[ ]`:

```zane
package hello;

import std.core$;

Unit main(console Console) {
	days Array[String, 3] = Array([String("Mon"), String("Tue"), String("Wed")]);
	days[Int(3)] = String("Thu");
	loop(days:size()) {
		(i);
		console!print(days[i]);
	}
	return Unit();
}
```

```output
Mon
Tue
Thu
```

## `ListRef`

Owners of a reference type (a `#struct`) go in a `ListRef[^T]`. A `ListRef` moves
its elements as it grows, so nothing may refer to an element: elements are
moved in, and `remove` and `swapRemove` move an element out, as a `^T`.
`ListRef(^Jar)` makes an empty one.

```zane
package hello;

import std.core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main(console Console) {
	jars ListRef[^Jar] = ListRef(^Jar);
	jars!push(Jar(Int(1)));
	jars!push(Jar(Int(2)));
	jars[Int(2)].beans = Int(20);
	taken ^Jar = jars!remove(Int(1));
	console!print(String(taken.beans) + " " + String(jars[Int(1)].beans));
	return Unit();
}
```

```output
1 20
```

A `ListRef[&T]` holds references instead: `push` takes each one from an owner
that stays where it is, or copies a reference, and `remove` and `swapRemove`
hand the reference back. Each owner must outlive the list, so an owner
declared in a block inside the list's block cannot go in.

```zane
package hello;

import std.core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main(console Console) {
	small Jar(Int(1));
	large Jar(Int(9));
	picked ListRef[&Jar] = ListRef(&Jar);
	picked!push(large);
	picked!push(small);
	first &Jar = picked!remove(Int(1));
	console!print(String(first.beans) + " " + String(picked[Int(1)].beans));
	return Unit();
}
```

```output
9 1
```

## `ArrayRef`

An `ArrayRef` is a fixed-size container that is itself a reference type: it
has one owner, is never copied, and its elements stay where they are.
`ArrayRef(values)` builds an `ArrayRef` from an array literal by borrowing and
copying each element, so the elements of an `ArrayRef` built this way are
values such as numbers:

```zane
package hello;

import std.core$;

Unit main(console Console) {
	cells ArrayRef[Int, 3] = ArrayRef([Int(4), Int(5), Int(6)]);
	cells[Int(3)] = Int(60);
	console!print(String(cells[Int(1)] + cells[Int(3)]) + " in " + String(cells:size()) + " cells");
	return Unit();
}
```

```output
64 in 3 cells
```

`ArrayRef.roaming(values)` takes each element instead: an owner of a
reference type is moved in, and a value is copied, so a literal of owners
makes an `ArrayRef[^T, n]`. The elements stay where they are, so code changes
them in place:

```zane
package hello;

import std.core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main(console Console) {
	spare ^Jar = Jar(Int(2));
	jars ArrayRef[^Jar, 2] = ArrayRef.roaming([Jar(Int(1)), spare]);
	jars[Int(2)].beans = jars[Int(2)].beans * 10;
	console!print(String(jars[Int(1)].beans) + " " + String(jars[Int(2)].beans));
	return Unit();
}
```

```output
1 20
```

`ArrayRef.refs(values)` holds a reference to each element. Each element of
the literal is a settled owner, from which the call takes a new reference, or
an existing `&` value, which the call copies. The result is an
`ArrayRef[&T, n]`. A read through it reaches the owner, and a `mut` method
called through it changes the owner:

```zane
package hello;

import std.core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }
Unit add(this Jar, count Int) mut {
	this.beans = this.beans + count;
	return Unit();
}

Unit main(console Console) {
	red Jar(Int(3));
	blue Jar(Int(4));
	picks ArrayRef[&Jar, 2] = ArrayRef.refs([red, blue]);
	picks[Int(2)]!add(Int(40));
	console!print(String(picks[Int(1)].beans) + " " + String(blue.beans));
	return Unit();
}
```

```output
3 44
```

`ArrayRef.fill(n, make)` makes its `n` elements by calling the lambda `make`
once per position, in order, with the position counted from 1 as an `Int`.
The element type is the type the lambda returns, so `make` may return values
or owners moved in:

```zane
package hello;

import std.core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main(console Console) {
	squares ArrayRef[Int, 4] = ArrayRef.fill(4, Int(i Int) => i * i);
	jars ArrayRef[^Jar, 3] = ArrayRef.fill(3, ^Jar(i Int) => Jar(i * 10));
	console!print(String(squares[Int(4)]) + " " + String(jars[Int(3)].beans));
	return Unit();
}
```

```output
16 30
```

## `Set`

A `Set[K]` holds each of its elements once, for elements that can be
[map keys](map.md#keys). It is a value, and finds an element without searching
the others:

```zane
package hello;

import std.core$;

Unit main(console Console) {
	seen Set[String] = Set(String);
	in(String("to be or not to be"):split(" ")) {
		(word);
		seen!add(word);
	}
	console!print(String(seen:size()) + " " + String(seen:has("not")));
	console!print(seen:keys():join(" "));
	short Set[String] = Set(["to", "of", "be"], String);
	console!print(seen:intersection(short):keys():join(" "));
	return Unit();
}
```

```output
4 true
to be or not
to be
```

| Verb | Effect |
|---|---|
| `Set(K)`, `Set([a, b])`, `Set(list)` | an empty set; a set of the elements given |
| `s!add(value)`, `s!addAll(other)` | adds an element, or those of another set |
| `s!remove(value)` | takes the element out, if it is there |
| `s!clear()` | takes out every element |
| `s:has(value)`, `s:size()`, `s:isEmpty()` | whether it is there; the number of elements; whether there is none |
| `s:union(t)`, `s:intersection(t)`, `s:difference(t)` | the elements in either, in both, in `s` alone |
| `s:isSubsetOf(t)`, `s == t` | whether `t` has every element of `s`; whether both hold the same, in any order |
| `s:keys()`, `in(s) { (value); … }` | the elements as a list; each element in turn |

The elements keep the order they were added in until a removal moves the last
element into the gap.

## `Optional`

An `Optional[T]` is a value that may be missing, for a field or a list element.
A verb that may fail aborts instead ([errors](https://github.com/zane-lang/spec/blob/main/spec/error-handling.md)).

```zane
package hello;

import std.core$;

type Person = struct {
	name String;
	phone Optional[String];
}
Person(name String, phone Optional[String]) => init{ name; phone; }

Unit main(console Console) {
	people List[Person] = List([Person("Ada", Optional.some(String("555"))), Person("Bo", Optional(String))]);
	in(people) {
		(person);
		console!print(person.name + ": " + person.phone:getOr("no phone"));
	}
	return Unit();
}
```

```output
Ada: 555
Bo: no phone
```

| Verb | Result |
|---|---|
| `Optional.some(value)`, `Optional(T)` | with a value; without one |
| `o:isSome()`, `o:isNone()` | whether it has a value, or none |
| `o:get()` | the value; aborts with `Unit` when there is none |
| `o:getOr(other)` | the value, or `other` |
| `a == b` | whether both have equal values, or none, for an `Equal` type |

## Source

[`lib/core/containers.zn`](https://github.com/zane-lang/std/blob/main/lib/core/containers.zn),
[`lib/core/sorting.zn`](https://github.com/zane-lang/std/blob/main/lib/core/sorting.zn),
[`lib/core/set.zn`](https://github.com/zane-lang/std/blob/main/lib/core/set.zn)
and [`lib/core/optional.zn`](https://github.com/zane-lang/std/blob/main/lib/core/optional.zn)
