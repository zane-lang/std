# core

The `core` package declares the types and control flow almost every Zane program uses, written in Zane over the compiler's intrinsics.

Import it with `import std.core$;`, which makes its names usable without a
prefix.

1. [Numbers](numbers.md): `Int`, `Float`, `I32`, `F32`, `U8`, their operators and conversions
2. [Text](text.md): `String`, its bytes, and splitting, searching, trimming and building it
3. [Containers](containers.md): `List`, `Array`, `ListRef`, `ArrayRef`, `Set`, `Optional`, and going through them
4. [Maps](map.md): `Map` and `MapRef`, from keys to values, and `hash`
5. [Control flow](control-flow.md): `if`, `elif`, `else`, `guard`, `do`, `loop`, `in`, workers and `Duration`
6. [Console, arguments, clock and threads](console.md): `Console`, `Arguments`, `Clock`, `Threads`, `Unit` and `Bool`
7. [Filesystem](filesystem.md): `Filesystem`, which reads and writes files and directories
8. [Worker pools](workers.md): `WorkerPool`, `finish` and `EventSource`
