# Standard library candidates: running notes

This is the working list from the research into what `std` should hold. Each
step of the research appends a section, and earlier sections stay as they were
written, so an entry may be contradicted by a later one. The conclusions are in
[`final-set.md`](final-set.md).

Each candidate has a number, which later sections refer to.

## Step 1: what `std` has, and the gaps next to it

Source: `lib/` at compiler v0.64.

`std` has the number types, `String`, `Array`, `List`, `Map` and their
reference forms, control flow, `Console.print`, whole-file `Filesystem`
operations, `Arguments`, the monotonic `Clock`, `Threads`, `Duration`,
`WorkerPool`, `math` and `regex`.

| # | Candidate | Why it looks missing |
|---|---|---|
| 1 | Open files: a `File` read and written in pieces | `Filesystem.read` holds about twice the file's size at its peak, and `readLines` holds the text and every line |
| 2 | `Console` without a newline | `print` always adds one |
| 3 | Standard error | errors and output cannot be separated |
| 4 | Standard input | a program cannot read from a terminal or a pipe |
| 5 | Environment variables | no capability reaches them |
| 6 | Exit status | `main` can only end normally or abort |
| 7 | `Set` | `Map` exists, a set of keys does not |
| 8 | Sorting by a comparison function | `sort` needs `<` on the element, and `sortBy` sorts only a `List[I32]` of indices |
| 9 | `Duration` arithmetic, comparison and text | it has three constructors and `nanoseconds` |
| 10 | Wall-clock time | `Clock` is monotonic only |
| 11 | Random numbers | none, seeded or from the system |
| 12 | Number formatting: padding, fixed decimals | `String(Float)` gives the shortest text only |
| 13 | Parsing an integer in another base | `hex` writes one, nothing reads one |
| 14 | Unicode: iterating characters, validating UTF-8 | every string verb works on bytes |
| 15 | `lastIndexOf`, `splitOnce`, `lines`, one-sided trims | common string verbs that `text.zn` lacks |
| 16 | File size and modification time | `Filesystem` gives only the kind of a path |

## Step 2: what the language allows

Source: the specification, `effects.md`, `functions.md`, `control-flow.md`,
`concurrency.md`, `packages.md` and `ffi.md`.

These rules limit the shape of a library verb:

- **Only the subject is writable** (`effects.md` §4.1). A function cannot
  write two of its arguments, so `copy(reader, writer)` cannot exist, and
  neither can `list!shuffle(random)`, since the call would have to advance
  `random`.
- **A lambda captures nothing** (`functions.md` §7.4). A comparison function
  works for sorting; a filter that needs a local variable does not.
- **There is no unbounded loop** (`control-flow.md` §3.7, §4.1). A program
  cannot write "read until the end", so a stream needs a verb that runs a
  block once for each piece.
- **A block is transparent to `return` and `abort`** (`control-flow.md` §2.3).
  A verb that cleans up after its block is skipped by a `return` in the block.
  Only a handle's free function always runs (`ffi.md` §4.2).
- **An outside handle is written only where its capability is writable**, or
  through `this` of a `mut` method (`effects.md` §3). A worker pool's element
  may own one (`concurrency.md` §6.4).
- **The exit status is `0` or `1`** for a program that ends normally or aborts
  (`packages.md` §6.3).

New candidates and changes:

| # | Entry |
|---|---|
| 1 | `File` is a handle and closes itself. Reading is a `!` call, since it moves the position. It needs `eachLine` and `eachChunk` verbs that take a block |
| 4 | Standard input takes the same verbs as `File` |
| 6 | Not a library matter: another status needs a change to `packages.md` §6.3 |
| 11 | `random!shuffled(list)` gives a new list, since `random` has to be the subject |
| 17 | Kinds for streams, `Reader` and `Writer`, met by `File`, the console and later a socket; a copy between two of them needs a type that holds both |
| 18 | A temporary directory that removes itself: possible only as a handle |

## Step 3: prototypes on compiler v0.64

Each design below was built as a small program with `zanec --optimize` on
Linux x86-64. Times are single runs in a cloud container, so small
differences between them are noise.

| # | What was built | Result |
|---|---|---|
| 1 | `File` as a C handle, with an `eachLine` verb over a bounded `loop` that returns at the end of the file | works, and the file closes itself. Over a 57 MB file of 1.5 million lines: 0.06 s and a 12 MB peak, against 0.48 s and 226 MB for `readLines` |
| 7 | `Set[K Key]` around `Map[K, Unit]` | works in a few lines |
| 8 | `sort` on a `List[String]`, a `List[Float]` and a struct with `<` | **does not compile**: the intrinsic takes integers only. The specification (`generics.md` §8.6) accepts every `Ordered` type |
| 8 | a stable merge sort in Zane that takes a comparison lambda | works on any type; one million `Int`s in 0.16 s |
| 11 | a generator whose `shuffled` method returns a new list | works |
| 17 | `kind Writer` with one `write` requirement, met by a buffer and by a screen | works, and a verb over `Writer` accepts both |
| 18 | a verb that prints after running its block, with a `return` in the block | the code after the block is skipped, as step 2 predicted |
| 19 | a socket and a system random source in C, with `ws2_32` and `bcrypt` rows | builds for Linux, Windows and macOS from Linux; run on Linux only |

Changes:

- **8 moves to the top.** Sorting strings is basic, and it fails today.
- **19 is new:** sockets are possible through the C interface. Waiting for one
  is a separate question, since the only event source is a timer
  (`concurrency.md` §6.3).
- **20 is new:** a direct `String` slice. Slicing the 57 MB text takes 42 ms, so
  this is a speed improvement and not a gap.

## Step 4: what other standard libraries hold

Sources: the package lists of Go, Rust and Python from their repositories, and
the imports of eight Go programs (fzf, the GitHub CLI, Caddy, Hugo, lazygit,
restic, age and the Go tools), leaving out tests. All eight are developer or
server tools, so numeric, graphics and game code is not represented.

| Programs of 8 | Go packages |
|---|---|
| 8 | `fmt`, `strings`, `os`, `errors`, `time`, `io`, `path/filepath`, `bytes`, `strconv`, `slices`, `sync`, `encoding/json`, `sort`, `regexp`, `runtime`, `sync/atomic`, `unicode`, `syscall`, `bufio`, `math`, `unicode/utf8`, `cmp` |
| 7 | `context`, `log`, `os/exec`, `net`, `maps`, `crypto/sha256`, `encoding/hex` |
| 6 | `net/http`, `net/url`, `flag`, `embed`, `encoding/base64`, `encoding/binary`, `crypto/rand`, `os/signal`, `math/rand/v2` |
| 4 or 5 | `text/template`, `compress/gzip`, `crypto/tls`, `math/big`, `archive/zip` |
| 3 | `html/template`, `text/tabwriter` |

Signs of the cost of adding too much:

- Go marks `net/smtp`, `log/syslog` and `text/tabwriter` as frozen, and ships
  second versions of `math/rand` and `encoding/json` beside the originals.
- Python's PEP 594 lists modules to remove, and names the cost of maintaining
  them as a reason.
- Rust has no JSON, regular expressions, calendar or stable random numbers in
  its standard library, and leaves them to packages.

New candidates:

| # | Candidate | Note |
|---|---|---|
| 21 | `Path`: join, parent, file name, extension | 8 of 8 programs |
| 22 | JSON | 8 of 8 |
| 23 | Running other programs | 7 of 8 |
| 24 | Logging | 7 of 8 |
| 25 | SHA-256 | 7 of 8 |
| 26 | Hexadecimal and Base64 text | 7 and 6 of 8 |
| 27 | URLs | 6 of 8 |
| 28 | HTTP | 6 of 8 |
| 29 | Command-line flags | 6 of 8 |
| 30 | Integers and floats to and from bytes | 6 of 8 |
| 31 | Embedding a file in the program | 6 of 8 |
| 32 | Signals such as Ctrl-C | 6 of 8 |
| 33 | Compression, TLS, templates, large integers, archives | 3 to 5 of 8 |

`sync`, `context` and `errors` have no counterpart to add: worker pools, aborts
and the effect rules cover them.

## Step 5: a second round of prototypes

| # | What was built | Result |
|---|---|---|
| 34 | building a string with `s = s + "0123456789"` in a loop | **far slower than linear**: 2,000 appends take 35 ms, 4,000 take 194 ms and 6,000 take 537 ms. `join` on a list of 6,000 parts takes 0.6 ms |
| 35 | `Optional[T]`, a variant with `some` and `none`, as a field | works; `none` needs an alias such as `MaybeInt`, since nothing in the call gives `T` |
| 22 | a `Json` variant holding lists and maps of itself, and a printer | works, all as plain values |
| 31 | reading a file inside a `comptime` call | works today: the built program holds the text, with the file gone |
| 1 | four pool workers, each owning an open file | works, and all four files close |
| 12 | `String(Float(100.0))` | gives `1e2`, so readable output needs a formatting verb |

Changes:

- **34 is new and near the top.** `+` in a loop is the obvious way to build text, and it is slow.
- **31 is done**, by the language.
- **12 moves up**, since even `100.0` prints as `1e2`.

## Step 6: where each piece can live

- A build links the C of every package it reaches (`ffi.md` §2.4), and nearly
  every program reaches `core`. C code therefore stays out of `core` and goes in
  packages of its own.
- An open `File` belongs to the capability that made it (`ffi.md` §4.1). The
  compiler supplies `Filesystem`, so `File`, standard input and standard error
  need new intrinsics rather than a C package. The alternative is a second
  filesystem capability beside the first.
- The environment, the wall clock, system randomness and processes have no
  capability yet, so a C package can supply each.
- Vendored C brings its license with it, and `std` asks nothing of the programs
  that use it. None of the entries kept for `std` needs vendored C.
