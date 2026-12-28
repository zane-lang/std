# gpu

This page covers the `gpu` package: running a Zane function on the graphics card, once for every element of a list or every position of a count.

A lambda that runs on the GPU is called a **kernel**. The compiler translates it
while it builds the program, so a kernel is ordinary Zane, and it can call the
same verbs as the rest of the program.

An entry point receives the GPU as a parameter, `gpu Gpu`.

```zane
package hello;

import std.core$;
import std.gpu$;

type Star = struct { place Int; mass Int; }
Star(place Int, mass Int) => init{ place; mass; }

/// How strongly all the stars pull on one of them.
Int pull(star Star, all List[Star]) {
	sum Int = Int(0);
	loop(all:size()) {
		(i);
		away Int = all[i].place - star.place;
		if(away ~= 0) { sum = sum + all[i].mass / (away * away); }
	}
	return sum;
}

Unit?@primitives$String main(console Console, gpu Gpu) {
	gpu!start() ? why { abort @primitives$String(why); }

	stars List[Star] = List([Star(1, 100), Star(2, 400), Star(4, 900)]);
	pulls List[Int] = gpu!map(stars, stars, Int(star Star, all List[Star]) => pull(star, all));
	in(pulls) { (strength); console!print(String(strength)); }

	squares List[Int] = gpu!fill(4, Int(i Int) => i * i);
	console!print(String(squares[4]));
	return Unit();
}
```

```output
500
325
111
16
```

## The library it needs

The package drives the GPU through
[wgpu-native](https://github.com/gfx-rs/wgpu-native), which uses Vulkan on
Linux, Metal on macOS and Direct3D 12 or Vulkan on Windows. Building a program
does not need the library. Running one does: `start` opens the library, and
aborts with the reason when the machine has no copy.

Take version 29 of the library, for the system the program runs on, from the
[releases of wgpu-native](https://github.com/gfx-rs/wgpu-native/releases).
`start` refuses any other major version. It looks in these places, in this order:

1. the path in the environment variable `ZANE_GPU_LIBRARY`, and nowhere else
   when the variable is set;
2. the directory of the program;
3. the places where the system keeps its libraries.

| System | File name |
|---|---|
| Linux | `libwgpu_native.so` |
| macOS | `libwgpu_native.dylib` |
| Windows | `wgpu_native.dll` |

To give a program to someone else, put the library beside it.

The GPU must have 64-bit integers, because an `Int` has 64 bits. When the
machine has several GPUs, `start` opens one that does, and it aborts when none
does. A kernel that computes with `Float` also needs 64-bit
floats, which Metal and Direct3D 12 do not offer through this library. `F32`
works on every GPU.

## Verbs

| Verb | Result |
|---|---|
| `gpu!start()` | opens the GPU; aborts with the reason when that fails |
| `gpu:name()` | the name of the GPU |
| `gpu!fill(count, make)` | the list of `make(i)` for each position `i` from 1 through `count` |
| `gpu!fill(count, state, make)` | the same, of `make(i, state)` |
| `gpu!map(values, make)` | the list of `make(element)` for each element of a list |
| `gpu!map(values, state, make)` | the same, of `make(element, state)` |

The `make` of a `map` can also take the element's position, after the element:
`make(element, i)` or `make(element, i, state)`.

The calls of one `map` or `fill` run at the same time and in no order. An index
out of range in a kernel stops the program, as it does elsewhere.

### Keeping values on the GPU

Each `map` and `fill` above copies its arguments to the GPU and the results
back. When several kernels work on the same data, a `Buffer` keeps the data on
the GPU between them:

```zane
near Buffer[List[Star]] = gpu!upload(stars);
masses Buffer[List[Int]] = gpu!map(near, Int(star Star) => star.mass);
doubled Buffer[List[Int]] = gpu!map(masses, Int(mass Int) => mass * 2);
result List[Int] = gpu!read(doubled);
```

| Verb | Result |
|---|---|
| `gpu!upload(value)` | a `Buffer` that holds a copy of the value |
| `gpu!read(buffer)` | the value in a buffer, once every kernel before it has ended |
| `gpu!map(buffer, …)`, `gpu!fill(count, buffer, …)` | a new `Buffer` with the results; a state is a buffer too, and `fill` takes up to three |
| `gpu!fillBuffer(count, make)` | `fill` without a state, whose results stay on the GPU |

A `map` or `fill` that gives a `Buffer` does not wait for its kernel. When that
kernel reads an index out of range, the program stops at the next
`gpu!read`, and a program that reads nothing back does not stop.

## Limits of a kernel

A kernel can take and return numbers, `Bool`s, enums, and structs, variants and
arrays of these, of any package. An argument can also be a list of such values,
or a struct that holds several lists.

The build fails, and names the reason, when a kernel

- makes a list or a string, or reads a string;
- calls itself, directly or through another verb;
- calls C code, or uses a capability such as `Console`;
- is a function value that the program chooses while it runs.

The program stops when one argument or one list of results takes 4 GiB
(2^32 bytes) or more.

A GPU rounds floats in its own way, so a float result may differ slightly from
the CPU's and between two GPUs. Results of `Int` and `Bool` are the CPU's.

Copying takes time. A kernel is worth it when each element needs much work, or
when there are many of them.

## Source

[`lib/gpu/gpu.zn`](https://github.com/zane-lang/std/blob/main/lib/gpu/gpu.zn)
