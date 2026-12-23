# What `std` should hold

This is the conclusion of the research in [`candidates.md`](candidates.md),
whose numbers appear in the `#` columns. The prototypes ran on compiler v0.64.

An entry is in the set when programs of many kinds need it, or when packages
have to agree on it, and when its design is settled enough to keep for years.
Everything else is better as a package of its own.

## Status

Sections 1 to 3 are in `std` since December 2026. The rest of this page stays
as it was written. The result differs from it in these points:

- `File`, standard input and standard error are in a package of their own,
  `io`, instead of `core`. They need C code, which would otherwise be linked
  into every program. The size and modification time of a file are there too.
- `encoding` and `time` have a small C file each, for the bits of a `Float` and
  for the clock.
- `parseFloat` now reads exponents, since it could not read back `1e2`, which
  `String` writes for 100.
- Appending to a string in a loop is still slow. Each append takes a new
  block of the exact size, which only the compiler can change.

## 1. Fix first

These are problems in what `std` already offers.

| # | Problem | Fix |
|---|---|---|
| 8 | `sort` compiles only for lists of integers, though the specification accepts every `Ordered` type. A `List[String]` cannot be sorted | make `sort` follow the specification, and add `sortWith(before)`, a stable sort by a comparison |
| 34 | `s = s + part` in a loop is far slower than linear: 6,000 appends take 0.54 s, and `join` takes 0.6 ms | add a `StringBuilder`; check whether the compiler can append in place |
| 1 | a file can only be read whole: 226 MB at the peak for a 57 MB file, against 12 MB when streamed | add `File`, below |
| 12 | `String(Float(100.0))` is `1e2` | add number formatting, below |

## 2. Add to `core`

| # | Addition | Content |
|---|---|---|
| 1 | `File` | `open`, `create`, `eachLine`, `eachChunk`, `write`, `flush`, `seek`, `close`. A handle that closes itself, with its buffer inside it. `close` reports an error, and closing twice does nothing |
| 4, 3, 2 | Standard input, standard error, `write` without a newline | standard input has the same reading verbs as `File` |
| 34 | `StringBuilder` | `push` a string or a byte, then `text` |
| 7 | `Set[K Key]` | `add`, `has`, `remove`, `size`, union, intersection, difference, and `in` |
| 35 | `Optional[T]` | a field that may hold nothing. Verbs keep aborting instead of returning one |
| 12, 13 | Number text | fixed decimals, padding, `parseInt` in a base |
| 15 | String verbs | `lines`, `splitOnce`, `lastIndexOf`, `trimStart`, `trimEnd` |
| 14 | UTF-8 | validate, count and iterate code points. Case tables and normalization stay out |
| 9 | `Duration` | `+`, `-`, `<`, `==`, minutes, hours, and text |
| 16 | File details | size and modification time |

## 3. New packages in `std`

| # | Package | Content | Built with |
|---|---|---|---|
| 21 | `path` | join, parent, file name, extension, normalize | Zane |
| 11 | `random` | a seeded generator with `below`, `shuffled` and `pick`; secure bytes from the system as a capability | Zane, and a C shim for the system bytes |
| 5 | `env` | environment variables, the current directory | C shim |
| 10 | `time` | wall-clock time, dates in UTC and fixed offsets, ISO 8601 text | Zane, and a C shim for the clock |
| 26, 30 | `encoding` | hexadecimal, Base64, integers and floats to and from bytes | Zane |
| 22 | `json` | a `Json` value, a parser that reports the position of an error, a printer | Zane |
| 25 | `hash` | SHA-256 | Zane |
| 23 | `process` | run a program, pass its input, read its output and status | C shim |

## 4. Later, once a question is answered

| # | Entry | Question |
|---|---|---|
| 19 | `net`: TCP and UDP sockets | how a worker waits on a socket. The only event source is a timer, so the runtime needs one for sockets first |
| 17 | `Reader` and `Writer` kinds | wait for a second type beside `File`. Until then, keep the verb names the same |
| 29 | Command-line flags | the design is open, so it starts as a package |
| 24 | Logging | needs standard error and `time` first |
| 32 | Signals | probably an event source too |
| 27, 28 | URLs and HTTP | need `net`; start HTTP as a package |
| 20 | A direct `String` slice | only if a benchmark of a real program shows the cost |

## 5. Leave out

- **Packages of their own:** TLS and other cryptography, compression, archives,
  SQLite, large integers, templates, CSV, YAML, TOML, XML, images and time zone
  tables. Each is large, changes on its own schedule, or brings vendored C with
  a license.
- **Not needed:** file embedding, which `comptime` already does, and locks,
  contexts and error wrappers, which the language replaces.
- **Not possible as a library:** exit statuses other than `0` and `1`, which
  need a change to `packages.md` §6.3; and cleanup of a temporary directory by
  a block verb, which a `return` skips.

## 6. What needs the compiler or the specification

| Entry | Change |
|---|---|
| `sort` on every `Ordered` type | the `sort` intrinsic, or a sort in Zane inside `core` |
| `File`, standard input, standard error, file details | new intrinsics on the compiler's capabilities |
| `net`, signals | new event sources in the runtime |
| Exit statuses | the specification |

Everything else can be written today.

## 7. Order of work

1. `sort`, `StringBuilder`, number text, `Set`, string verbs and `Duration`.
   None of these waits for a compiler change: a merge sort in Zane sorted a
   million integers in 0.16 s.
2. `File`, standard input and standard error, starting with a proposal to the
   specification.
3. `path`, `env`, `random`, `time`.
4. `encoding`, `hash`, `json`, `process`.
5. Sockets, once the runtime has an event source for them.

## 8. What changed during the research

| Earlier view | Final view | Reason |
|---|---|---|
| Open files are the first item | sorting and string building come first | both are basic, broken or slow today, and need no compiler change |
| `Reader` and `Writer` kinds are a foundation to settle early | later | only a verb's subject is writable, so a generic copy between two streams needs a type that holds both, and one implementation is not enough to judge the design |
| CSV belongs in `std` | a package | only two of the eight programs import it |
| A temporary directory can clean up through a block | leave it out | a `return` in the block skips the cleanup, which a prototype confirmed |
| Exit statuses are a `std` feature | a specification change | the specification fixes them |
| Sockets need only a C shim for each system | also a runtime change | the shim builds for all three systems, but a worker cannot wait on a socket without holding a thread |
| `String.slice` needs an intrinsic | only if measured | slicing 57 MB took 42 ms |

## Limits of this research

- The timings are single runs on one Linux machine. The Windows and macOS
  builds linked, but did not run.
- The import counts come from eight Go developer and server tools. Games, audio
  and numeric programs may need a different set.
- No complete program was written on the proposed APIs. Writing a `grep` and a
  word counter on them is the next check.
