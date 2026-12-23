# process

This page covers the `process` package: running another program and collecting its output.

An entry point receives the capability to run programs as a parameter,
`processes Processes`.

```zane
package hello;

import core$;
import process$;

Unit main(console Console, processes Processes) {
	sorting Command = Command("sort", List(["-r"], String));
	sorting.input = String("a\nc\nb\n");
	sorted Result = processes!run(sorting) ? e {
		console!print("sort: " + String(e));
		return Unit();
	}
	console!write(sorted.output);

	listing Result = processes!run("ls", List(["no such file"], String)) ? e {
		return Unit();
	}
	console!print(String(listing:succeeded()) + " " + String(listing.errors:isEmpty()));

	missing Result = processes!run("no-such-program", List(String)) ? e {
		console!print(String(e));
		return Unit();
	}
	return Unit();
}
```

```output
c
b
a
false false
not found
```

| Verb | Effect |
|---|---|
| `processes!run(program, arguments)` | runs a program, waits for its end and returns its `Result` |
| `processes!run(command)` | runs a `Command`, which also holds the `input` text and the `directory` to run in |
| `result.status` | the exit status; 128 and the signal's number when a signal ended the program |
| `result.output`, `result.errors` | all the program wrote to its standard output and standard error |
| `result:succeeded()` | whether the status is 0 |

`run` aborts with a [`FileError`](core/filesystem.md): `notFound` or `denied`
when the program did not start, and `failed` for any other reason. After
`failed` the program may have run, for example when its output was too large for
the memory. A program that runs and fails gives its status.

`run` returns once the program has ended and its output is closed. A program
that leaves another one running with that output open is waited for until the
other closes it.

No shell reads the arguments, so spaces and quotes in them are safe, and `*`
or `|` have no meaning. On Windows, `run` refuses `.bat` and `.cmd` files,
because the interpreter that runs them could take an argument for a command.
Give an absolute path for a program outside the system's path when `directory`
is set.

## Source

[`lib/process/process.zn`](https://github.com/zane-lang/std/blob/main/lib/process/process.zn)
