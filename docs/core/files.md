# Files

This page covers `Files`, which reads and writes the program's files and
directories, and `FileError`, which says why an operation failed.

A program receives its files as the capability `@program$files` and wraps
them in a `Files`, as it wraps its console. Only the program's own package
can name `@program$files`, so other code reads or writes a file only when it
is given the `Files`.

```zane
package hello;

import core$;

Unit main() {
	console Console(@program$console);
	files Files(@program$files);
	files!makeDirectory("notes") ?? Unit();
	files!write("notes/todo.txt", "buy milk\n") ?? Unit();
	files!append("notes/todo.txt", "write docs\n") ?? Unit();

	lines List<String> = files:readLines("notes/todo.txt") ?? List(String);
	line String("");
	line!in(lines) {
		console!print("- " + line);
	}
	names List<String> = files:list("notes") ?? List(String);
	console!print(names:join(", "));

	text String = files:read("notes/done.txt") ? e {
		console!print("done.txt: " + String(e));
		resolve String("");
	}
	files!remove("notes/todo.txt") ?? Unit();
	files!removeDirectory("notes") ?? Unit();
	console!print(String(files:exists("notes")));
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
| `Files(@program$files)` | the program's files |
| `f:read(path)` | the bytes of the file, as a `String` |
| `f:readLines(path)` | the file's lines, without their line breaks (`\n` or `\r\n`) |
| `f!write(path, text)` | makes the file hold `text`, making it when it does not exist |
| `f!append(path, text)` | adds `text` at the file's end, making it when it does not exist |
| `f:exists(path)`, `f:isFile(path)`, `f:isDirectory(path)` | whether a file or a directory is at `path`; whether a file is; whether a directory is |
| `f!remove(path)` | removes the file |
| `f!makeDirectory(path)` | makes an empty directory; the directory it is in must exist |
| `f!removeDirectory(path)` | removes the directory, which must be empty |
| `f:list(path)` | the names in the directory, without `.` and `..`, in bytewise order |
| `f!rename(from, to)` | moves a file or directory, replacing a file at `to` |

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

Reading needs only a `Files` the code can read; writing, removing, making and
renaming are `mut` calls. A comptime call (one the compiler would run while
compiling) never writes a file: the compiler runs it when the program runs
instead.

## In the spec

[Effects](https://github.com/zane-lang/spec/blob/main/spec/effects.md): the
`@program$files` capability and its operations.

## Source

[`lib/core/files.zn`](https://github.com/zane-lang/std/blob/main/lib/core/files.zn)
