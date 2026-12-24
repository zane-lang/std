# path

This page covers the `path` package: joining, splitting and tidying the text of file paths.

A path is a `String` with `/` between its parts on every system, as
[`Filesystem`](core/filesystem.md) and [`io`](io.md) take it. These functions
work on the text alone and never look at a file.

```zane
package hello;

import std.core$;
import std.path;

Unit main(console Console) {
	file String = path$join("notes/2026", "../todo.tar.gz");
	console!print(file);
	console!print(path$parent(file) + " " + path$name(file));
	console!print(path$stem(file) + " " + path$extension(file));
	console!print(path$normalize("a//b/./c/../d/"));
	return Unit();
}
```

```output
notes/todo.tar.gz
notes todo.tar.gz
todo.tar .gz
a/b/d
```

| Function | Result |
|---|---|
| `join(base, child)` | `child` inside `base`, normalized; an absolute `child` stands alone |
| `normalize(path)` | the shortest path to the same place, without `.` parts, doubled `/` or a trailing `/`, and with each `..` applied; an empty path is `.`; the `//` that starts a network share stays |
| `parent(path)` | the path without its last part; `.` for a single part, and a root for itself |
| `name(path)` | the last part; empty for a root |
| `stem(path)`, `extension(path)` | the last part before its last `.`, and from that `.` on; a name such as `.profile` has no extension |
| `isAbsolute(path)` | whether the path starts with `/`, a Windows drive such as `C:/`, or a network share such as `//server/share` |

A path that starts with `//` and two names is a Windows network share on every
system, since these functions see only the text. Its root is `//server/share`,
which `..` and `parent` never leave.

`normalize` and `join` do not follow symbolic links, so a `..` after a link
may lead to another place than the system's own reading of the path. A
program that must keep a path inside a directory cannot rely on the text
alone.

## Source

[`lib/path/path.zn`](https://github.com/zane-lang/std/blob/main/lib/path/path.zn)
