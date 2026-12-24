# Filesystem

This page covers `Filesystem`, which reads and writes the program's files
and directories, and `FileError`, which says why an operation failed.

The filesystem is a capability of its own, beside the console, the
arguments, the clock and the thread pool. An entry point receives it as a
parameter: `main(fs Filesystem)` wraps the language's
`@capabilities$Filesystem` in a `Filesystem`, as `console Console` wraps the
console. Only an entry point receives the capability, so other code reads or
writes a file only when it is given the `Filesystem` or the
`@capabilities$Filesystem` it wraps.

```zane
package hello;

import std.core$;

Unit main(console Console, fs Filesystem) {
	fs!makeDirectory("notes") ? e {
		console!print("notes: " + String(e));
		resolve Unit();
	}
	fs!write("notes/todo.txt", "buy milk\n") ?? Unit();
	fs!append("notes/todo.txt", "write docs\n") ?? Unit();

	lines List[String] = fs:readLines("notes/todo.txt") ?? List(String);
	in(lines) {
		(line);
		console!print("- " + line);
	}
	names List[String] = fs:list("notes") ?? List(String);
	console!print(names:join(", "));

	text String = fs:read("notes/done.txt") ? e {
		console!print("done.txt: " + String(e));
		resolve String("");
	}
	fs!remove("notes/todo.txt") ?? Unit();
	fs!removeDirectory("notes") ?? Unit();
	console!print(String(fs:exists("notes")));
	return Unit();
}
```

```output
- buy milk
- write docs
todo.txt
done.txt: not found
false
```

| Verb | Effect |
|---|---|
| `fs Filesystem`, a parameter of `main` | the program's files |
| `fs:read(path)` | the bytes of the file, as a `String` |
| `fs:readLines(path)` | the file's lines, without their line breaks (`\n` or `\r\n`) |
| `fs!write(path, text)` | makes the file hold `text`, making it when it does not exist |
| `fs!append(path, text)` | adds `text` at the file's end, making it when it does not exist |
| `fs:exists(path)`, `fs:isFile(path)`, `fs:isDirectory(path)` | whether a file or a directory is at `path`; whether a file is; whether a directory is |
| `fs!remove(path)` | removes the file |
| `fs!makeDirectory(path)` | makes an empty directory; the directory it is in must exist |
| `fs!removeDirectory(path)` | removes the directory, which must be empty |
| `fs:list(path)` | the names in the directory, without `.` and `..`, in bytewise order |
| `fs!rename(from, to)` | moves a file or directory, replacing a file at `to` |

A path is relative to the directory the program was started in, unless it is
absolute, and uses `/` between its parts on every system. Every verb except
`exists`, `isFile` and `isDirectory` aborts with a `FileError` when it fails:

| `FileError` | `String(e)` | Meaning |
|---|---|---|
| `notFound` | `not found` | nothing is at the path, or the directory it is in is missing |
| `denied` | `permission denied` | the system refused |
| `exists` | `already exists` | a file or a directory is already at the path |
| `wrongKind` | `wrong kind` | a directory where a file was named, or a file where a directory was |
| `notEmpty` | `not empty` | the directory still holds entries |
| `failed` | `failed` | any other failure |

These verbs hold a whole file in memory. [`io`](../io.md) reads and writes a
file piece by piece, and gives its size and when it changed.

Reading needs only a `Filesystem` the code can read; writing, removing,
making and renaming are `mut` calls. A `comptime` call reads the files of
the machine that builds the program, and one that can write a file is a
compile-time error.

## In the spec

[Effects](https://github.com/zane-lang/spec/blob/main/spec/effects.md): the
`@capabilities$Filesystem` capability and its operations.

## Source

[`lib/core/filesystem.zn`](https://github.com/zane-lang/std/blob/main/lib/core/filesystem.zn)
