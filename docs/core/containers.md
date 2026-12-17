# Containers

This page covers `core`'s four containers: `List`, `Array`, `ListRef` and `ArrayRef`.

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
lambda once per position, counted from 1; and the two reference containers
take a literal of owners with `.roaming` and a literal of references with
`.refs`:

| Built with | `List` | `Array` | `ListRef` | `ArrayRef` |
|---|---|---|---|---|
| element type, empty | `List(Int)` | | `ListRef(Int)`, `ListRef(^Jar)`, `ListRef(&Jar)` | |
| array literal, copied | `List([a, b])` | `Array([a, b])` | `ListRef([a, b])` | `ArrayRef([a, b])` |
| literal of bare literals, element type passed | `List([1, 2], Int)` | `Array([1, 2], Int)` | `ListRef([1, 2], Int)` | `ArrayRef([1, 2], Int)` |
| `fill` | `List.fill(Int(3), make)` | `Array.fill(3, make)` | `ListRef.fill(Int(3), make)` | `ArrayRef.fill(3, make)` |
| literal of owners, moved in | | | `ListRef.roaming([x, y])` | `ArrayRef.roaming([x, y])` |
| literal of references | | | `ListRef.refs([x, y])` | `ArrayRef.refs([x, y])` |

A literal of bare literals, such as `[1, 2]`, would fix the element type to
the literals' concept type, `@concepts$Int`, which no container can store.
Its constructor therefore takes the element type after it, and each element
converts to that type through its implicit constructor. A map literal of
bare literals works the same way: `Map({ "a", 1; }, String, Int)` (see
[Map](map.md)).

A list's `fill` takes its count as an `Int`, since a list's size is known
only when the program runs; an array's takes a number written in the
source, since the size is part of the array's type. `List(n, value)` also
makes `n` copies of one value.

## `List`

```zane
package hello;

import core$;

Unit main() {
	console Console(@program$console);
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
| `l!sort()` | sorts the elements in place, ascending, for lists of an `Ordered` type; today `Int`, `I32` or `U8` |
| `l!sortBy(keys)` | for a `List[I32]` of positions in the list `keys`, of an `Ordered` type such as `Int`, counted from 1: sorts the positions by the key at each, ascending, keeping positions with equal keys in order |
| `l:sameRange(start, other, otherStart, count)` | whether two ranges hold the same elements, for lists of an `Equal` type; today integers, `U8` or `Bool` |
| `l:hashRange(start, count)` | a hash of a range, for lists of a `Key` type; today integers |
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
| `l:map(f)` | a new list of what the lambda `f` returns for each element, in order |
| `l:filter(f)` | a new list of the elements for which `f` returns `true` |
| `l:any(f)`, `l:all(f)` | whether `f` returns `true` for some element, for every element |

`appendRange`, `appendOwn` and `copyRange` are for elements that own no
memory of their own, such as numbers.

A `List` is a value, so copying a list copies its elements, and a value type
may hold a `List` as a field.

```zane
package hello;

import core$;

Unit main() {
	console Console(@program$console);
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

`map`, `filter`, `any` and `all` take a lambda, which sees only the element
it is given: a lambda captures nothing from the code around it.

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

import core$;

Unit main() {
	console Console(@program$console);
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
each element, walk the positions with `loop(l:size())`.

## `Array`

An `Array` has a length that is part of its type, and is made from a literal
in `[ ]`:

```zane
package hello;

import core$;

Unit main() {
	console Console(@program$console);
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

import core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main() {
	console Console(@program$console);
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

import core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main() {
	console Console(@program$console);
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

import core$;

Unit main() {
	console Console(@program$console);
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

import core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main() {
	console Console(@program$console);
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

import core$;

type Jar = #struct {
	beans Int;
}
Jar(beans Int) => init{ beans; }

Unit main() {
	console Console(@program$console);
	squares ArrayRef[Int, 4] = ArrayRef.fill(4, Int(i Int) => i * i);
	jars ArrayRef[^Jar, 3] = ArrayRef.fill(3, ^Jar(i Int) => Jar(i * 10));
	console!print(String(squares[Int(4)]) + " " + String(jars[Int(3)].beans));
	return Unit();
}
```

```output
16 30
```

## Source

[`lib/core/containers.zn`](https://github.com/zane-lang/std/blob/main/lib/core/containers.zn)
