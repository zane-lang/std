# std

The standard library of the [Zane](https://github.com/zane-lang/zane)
programming language, written in Zane.

The language itself provides only machine-level building blocks (the
`@primitives$`, `@operators$` and `@controlflow$` intrinsics). Everything you
normally write programs with, such as `Int`, `String`, `List`, `if` and loops,
is declared in this repository, in ordinary Zane source you can read.

This repository holds these library packages:

- **`core`** ([`lib/core/`](lib/core/)): the types and verbs almost every
  program uses.
- **`math`** ([`lib/math/`](lib/math/)): math functions over `core`'s `Int`
  and `Float`, and over the narrow `I32` and `F32`.
- **`regex`** ([`lib/regex/`](lib/regex/)): regular expressions over a
  string's bytes, with groups and anchors, searched in linear time.
  [`docs/regex.md`](docs/regex.md) describes its syntax and verbs.

- **`io`** ([`lib/io/`](lib/io/)): files read and written piece by piece,
  standard input and standard error.
- **`path`** ([`lib/path/`](lib/path/)): the text of file paths.
- **`json`** ([`lib/json/`](lib/json/)): reading and writing JSON.
- **`time`** ([`lib/time/`](lib/time/)): the date and time, calendar days and
  ISO 8601 text.
- **`random`** ([`lib/random/`](lib/random/)): random numbers from a seed, and
  secure random bytes.
- **`encoding`** ([`lib/encoding/`](lib/encoding/)): hexadecimal, Base64, and
  numbers as bytes.
- **`hash`** ([`lib/hash/`](lib/hash/)): SHA-256.
- **`env`** ([`lib/env/`](lib/env/)): environment variables and the working
  directory.
- **`process`** ([`lib/process/`](lib/process/)): running other programs, and the
  memory the program uses.
- **`gpu`** ([`lib/gpu/`](lib/gpu/)): running a function on the graphics card,
  once for each element of a list.

`io`, `time`, `random`, `encoding`, `env`, `process` and `gpu` hold small C
files of this repository's own, which reach the system through Zane's C
interface.
A program links only the C of the packages it imports, directly or through
another package, so the others add nothing to its size.

The documentation pages for these packages are in [`docs/`](docs/README.md),
and the Zane website publishes them as its Library section.

## Starting a project

These commands create a project that depends on `std`. The first holds a
program in `bin/hello/`, and the second a library in `lib/geometry/` with a
test package:

```sh
zane new https://github.com/zane-lang/std hello --template app
zane new https://github.com/zane-lang/std geometry --template lib
```

If the compiler of the new project is not installed, `zane new` prints the
command that installs it. `zane run` in `hello` prints `hello world`, and `zane test` in `geometry` runs
the test. [`templates/`](templates/) holds the two templates.

## Using it in an existing project

Add it to a project with the [`zane`](https://github.com/zane-lang/zane)
command:

```sh
zane add https://github.com/zane-lang/std
```

A release of `std` comes with prebuilt objects for Linux and macOS on x86-64 and
ARM64, and for Windows on x86-64. `zane` links them into a project that pins the
same compiler as the release, and compiles `std` from source for a project that
pins another one. A build for any other target needs `std`'s `from` set to
`source`, which `zane add` does with `--from-source`.

Then import its packages. `import std.core$;` makes `core`'s names usable without a
prefix; `import std.math;` keeps the `math$` prefix:

```zane
package hello;

import std.core$;
import std.math;

Unit main(console Console) {
	root Float = math$sqrt(Float(2.0));
	big Bool = if(Float(1.4) < root) {
		console!print("sqrt(2) is more than 1.4");
	}
	return Unit();
}
```

## Contents

| File | What it declares |
|---|---|
| [`primitives.zn`](lib/core/primitives.zn) | `Unit`, `Bool`, `Int`, `Float`, `String`, and the narrow scalars `I32` and `F32` (compact storage; `Int` and `Float` stay the defaults), with their operators and conversions |
| [`controlflow.zn`](lib/core/controlflow.zn) | `if`, `elif`, `else`, `guard` (with or without a block), `do`, `loop`, which passes a counter to its block, and `in`, which passes each element of a container |
| [`containers.zn`](lib/core/containers.zn) | `Array` and `List` (values; `List(n, value)` makes `n` copies of `value` in one block), `ArrayRef` and `ListRef` (for owners that must stay in place, and for references), each built from a literal, by `fill` or by `map`, and the reference containers with `.roaming` or `.refs` too; a list's `insert`, `pop`, `indexOf`, `contains`, `slice`, `reversed`, `filter`, `any` and `all` |
| [`elements.zn`](lib/core/elements.zn) | `map`, which makes a container of a lambda's results, one per element, and `each`, which writes each element in place, on all four containers |
| [`sorting.zn`](lib/core/sorting.zn) | `Ordered`, and a list's `sort`, `sortWith` and `sortBy` |
| [`set.zn`](lib/core/set.zn) | `Set[K Key]`, which holds each element once |
| [`optional.zn`](lib/core/optional.zn) | `Optional[T]`, a value that may be missing |
| [`map.zn`](lib/core/map.zn) | `Map[K Key, V]`, a hash map from keys to values that keeps the entries in the order they were added until a removal moves the last entry into the gap, and `MapRef[K, ^V]` for owners; both read a map literal |
| [`kinds.zn`](lib/core/kinds.zn) | `Either` and `Equal`, `core`'s names for the compiler's `@kinds$Either` and `@kinds$Equal` |
| [`hash.zn`](lib/core/hash.zn) | `hash` on `Int`, `I32`, `U8`, `Bool` and `String`, `Key`, which every map key satisfies, and `combineHash` for a type that hashes its fields |
| [`text.zn`](lib/core/text.zn) | `String`'s `split`, `indexOf`, `contains`, `startsWith`, `endsWith`, `slice`, `replace`, `trim`, `lines`, `splitOnce`, `padStart`, `padEnd`, `toUpper`, `toLower` and `repeat`; `List[String]`'s `join`; and bytewise `<` |
| [`builder.zn`](lib/core/builder.zn) | `StringBuilder`, which joins many pieces into one string |
| [`numbertext.zn`](lib/core/numbertext.zn) | `fixed`, `inBase` and `parseInt` in a base |
| [`utf8.zn`](lib/core/utf8.zn) | `isUtf8`, `codePoints`, `codePointCount` and `String.fromCodePoints` |
| [`duration.zn`](lib/core/duration.zn) | `Duration`, its units, arithmetic and text |
| [`filesystem.zn`](lib/core/filesystem.zn) | `Filesystem`, which reads and writes files and directories, and `FileError` |
| [`console.zn`](lib/core/console.zn) | `Console`, which prints |
| [`runtime.zn`](lib/core/runtime.zn) | `Arguments`, the program's command-line arguments; `Clock`, its monotonic clock; and `Threads`, its thread count |
| [`workers.zn`](lib/core/workers.zn) | `WorkerPool`, which runs many workers at once with a shared state its funnel writes, `finish`, which ends a pool and returns that state, and `EventSource`, a timer a worker waits on |
| [`math.zn`](lib/math/math.zn) | `sqrt`, `pow`, `sin` and the other trigonometric functions, `floor`/`ceil`/`trunc`, `min`/`max`, `rem`/`mod`, bit operations on `Int` and `I32`; the float functions also over `F32` |
| [`regex/`](lib/regex/) | `compile`, which makes a `Regex`, and its `find`, `findAll`, `count`, `isMatch` and `captures`; `Match` and `Captures` |

A program receives its console, arguments, clock, thread pool and filesystem
as parameters of `main`, five separate capabilities. A parameter of type
`Console`, `Arguments`, `Clock`, `Threads` or `Filesystem` receives the
language's `@capabilities$` capability already wrapped. Code that `main` does
not pass them to cannot print, read the arguments or the clock, resize the
thread pool, or touch a file.

The [specification](https://github.com/zane-lang/spec) states the rules these
packages follow:
[`control-flow.md`](https://github.com/zane-lang/spec/blob/main/spec/control-flow.md)
for the control flow, [`generics.md`](https://github.com/zane-lang/spec/blob/main/spec/generics.md)
for the containers, [`math.md`](https://github.com/zane-lang/spec/blob/main/spec/math.md)
for `math`, and [`effects.md`](https://github.com/zane-lang/spec/blob/main/spec/effects.md)
for the console, arguments, clock, threads and filesystem.

## Testing

Each package has a test package in [`test/`](test/) that imports it the way a
user does and prints `yes` for every check that holds. The test packages are
also the largest collection of working Zane code, and a good place to see how
each verb is used.

```sh
zane test
```

A check that fails prints `no` and the run carries on. At the end, a test
program with a failed check aborts `main` with a message naming the failed
checks by number, so it ends with status 1 and `zane test` reports the
package as failed.

`zane test` uses the compiler pinned in `zane.coda`. When no release archive of
that version exists for your platform, point `ZANE_COMPILER` at a newer
`zanec`.

`zane.coda` pins the compiler version `core` is built with, and
`zane-lock.coda` pins that compiler's exact commit. A change that needs a newer
compiler updates both files together, to a compiler that has a release tag.

## Releasing

Open **Actions → Release minor → Run workflow** and choose `main`. The workflow
works out the next tag, such as `v0.28` after `v0.27`, and runs `zane test` on
Linux, macOS and Windows, and packs the objects. It then adds a commit with their
checksums, in `zane-artifacts.coda`, to `main`, and publishes the release with
that commit tagged. **Release major** does the same for the next major, once
you type its tag, such as `v1.0`, to confirm.
[`project-releases.md`](https://github.com/zane-lang/zane/blob/main/docs/project-releases.md)
describes each step and the recovery from a failed run. A tag made by hand has no
prebuilt objects, and `zane add` refuses it without `--from-source`.

## License

`core` is under the MIT No Attribution license (MIT-0); see
[`LICENSE`](LICENSE). Its code is compiled into every Zane program, and
MIT-0 asks nothing of those programs, not even a copyright notice.

[`lib/gpu/vendor/webgpu.h`](lib/gpu/vendor/webgpu.h) is a copy of WebGPU's C
header, under the [BSD 3-Clause license](lib/gpu/vendor/LICENSE). It declares
types and functions and defines none, so it adds no code to a program.
A program that imports `gpu` also contains wgpu-native, under the
[MIT](lib/gpu/vendor/wgpu-native-LICENSE.MIT.txt) or the
[Apache 2.0](lib/gpu/vendor/wgpu-native-LICENSE.APACHE.txt) license, at the
user's choice.
