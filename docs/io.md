# io

This page covers the `io` package: files that are read and written piece by piece, standard input, and standard error.

`core`'s [`Filesystem`](core/filesystem.md) reads and writes whole files. For
a file that is too large to hold, or one that is written bit by bit, `io`
opens it as a `File`, which holds one line or chunk at a time.

An entry point receives the package's three capabilities as parameters:
`files Files`, `input Input` and `errors ErrorOutput`.

## Files

```zane
package hello;

import core$;
import io$;

Int?FileError countWords(this Files, path String) mut {
	file File = this!open(path) ? e { abort e; }
	words Int(0);
	file!eachLine({
		(line);
		if(line == "END") {
			return words;
		}
		words = words + line:split(" "):size();
	}) ? e { abort e; }
	return words;
}

Unit main(console Console, files Files, fs Filesystem) {
	file File = files!create("words.txt") ? e {
		console!print("words.txt: " + String(e));
		return Unit();
	}
	file!write("one two\nthree\n") ?? Unit();
	file!write("END\nnot counted\n") ?? Unit();
	file!close() ? e {
		console!print("could not write: " + String(e));
		return Unit();
	}

	console!print(String(files!countWords("words.txt") ?? Int(0)) + " words");
	missing Int = files!countWords("nothing.txt") ? e {
		console!print("nothing.txt: " + String(e));
		resolve Int(0);
	}
	fs!remove("words.txt") ?? Unit();
	return Unit();
}
```

```output
3 words
nothing.txt: not found
```

A `File` closes itself when the scope that owns it ends. Every way out of
the scope counts, such as the `return` inside the block above, so no path
leaves a file open. A file that closes itself has nowhere to report an error,
so a program that has to know its data arrived calls `close` and handles the
abort.

A verb that takes a block and may abort, such as `eachLine`, takes the block
inside its parentheses, and the handler follows them.

| Verb | Effect |
|---|---|
| `files!open(path)` | opens a file for reading |
| `files!create(path)` | opens a file for writing and empties it, or makes it |
| `files!append(path)` | opens a file for writing after its present end, or makes it |
| `files!edit(path)` | opens an existing file for reading and writing |
| `files:size(path)` | the file's size in bytes |
| `files:modified(path)` | when the file or directory last changed, as a `Duration` since the start of 1970, which [`time`](time.md)'s `Instant.sinceEpoch` takes |
| `file!eachLine({ (line); … })` | runs the block for each line from the present place to the end, without its line break |
| `file!eachChunk(size, { (chunk); … })` | runs the block for each `size` bytes; the last chunk may be shorter |
| `file!readLine()` | the next line, as an [`Optional[String]`](core/containers.md#optional), or none at the end |
| `file!readChunk(size)` | the next `size` bytes, fewer when the end comes first, or none at the end |
| `file!readAll()` | everything from the present place to the end |
| `file!write(text)` | writes `text` |
| `file!flush()` | hands what was written to the system, where other programs see it |
| `file!close()` | closes the file and reports a write that failed; closing twice does nothing |
| `file!seek(offset)`, `file!offset()` | moves to `offset` bytes after the start; the present offset |
| `file!size()` | the file's size in bytes, with what was written so far |

Each verb aborts with `core`'s [`FileError`](core/filesystem.md). Writes wait
in a 64 KB buffer, so many small writes are fast, and an error may show at a
later `write`, `flush` or `close`. Windows does not remove or rename a file
that is open.

## Standard input and standard error

`Input` has the reading verbs of a `File`. `ErrorOutput` has `write(text)`,
and `print(text)`, which adds a line break. Both send the text at once.

```zane
package hello;

import core$;
import io$;

Unit main(console Console, input Input, errors ErrorOutput) {
	longest Int(0);
	input!eachLine({
		(line);
		if(longest < line:byteCount()) {
			longest = line:byteCount();
		}
	}) ? e {
		errors!print("cannot read the input: " + String(e)) ?? Unit();
		return Unit();
	}
	console!print("the longest line has " + String(longest) + " bytes");
	return Unit();
}
```

Without any input, it prints:

```output
the longest line has 0 bytes
```

On a terminal, compiler v0.64 shows printed text only once a line break
follows. A question such as `name? ` that waits for its answer on the same
line goes to `errors`, which shows it at once:

```zane
errors!write("name? ") ?? Unit();
name Optional[String] = input!readLine() ?? Optional(String);
```

## Source

[`lib/io/io.zn`](https://github.com/zane-lang/std/blob/main/lib/io/io.zn)
