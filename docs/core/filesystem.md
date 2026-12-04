# Filesystem

This page covers `Filesystem`, which reads and writes the program's files
and directories, and `FileError`, which says why an operation failed.

The filesystem is a capability of its own, beside the console and the
runtime. A program receives it as `@program$filesystem` and wraps it in a
`Filesystem`, as it wraps its console. Only the program's own package can
name `@program$filesystem`, so other code reads or writes a file only when
it is given the `Filesystem`.

```zane
package hello;

import core$;

Unit main() {
	console Console(@program$console);
	fs Filesystem(@program$filesystem);
	fs!makeDirectory("notes") ? e {
		console!print("notes: " + String(e));
		resolve Unit();
	}
	fs!write("notes/todo.txt", "buy milk\n") ?? Unit();
	fs!append("notes/todo.txt", "write docs\n") ?? Unit();

	lines List<String> = fs:readLines("notes/todo.txt") ?? List(String);
	line String("");
	line!in(lines) {
		console!print("- " + line);
	}
	names List<String> = fs:list("notes") ?? List(String);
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
| `Filesystem(@program$filesystem)` | the program's files |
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

Reading needs only a `Filesystem` the code can read; writing, removing,
making and renaming are `mut` calls. A `comptime` call reads the files of
the machine that builds the program, and one that can write a file is a
compile-time error.

## In the spec

[Effects](https://github.com/zane-lang/spec/blob/main/spec/effects.md): the
`@program$filesystem` capability and its operations.

## Source

[`lib/core/filesystem.zn`](https://github.com/zane-lang/std/blob/main/lib/core/filesystem.zn)
