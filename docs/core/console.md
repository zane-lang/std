# Console, arguments, clock and threads

This page covers `Console`, which prints, `Arguments`, which provides the
program's command-line arguments, `Clock`, which reads a monotonic clock, and
`Threads`, which sets the size of the program's thread pool.

Each wraps a capability the language gives only to an entry point, such as
`main`: `@capabilities$Console`, `@capabilities$Arguments`,
`@capabilities$Clock` and `@capabilities$Threads`. `main` receives each one it
needs as a parameter, and a parameter of a wrapper's type, such as
`console Console`, receives the capability already wrapped. Other code prints,
reads the arguments or the clock, or resizes the thread pool only when it is
given the capability or its wrapper.

```zane
package hello;

import core$;

Unit main(console Console, arguments Arguments, clock Clock, threads Threads) {
	start Int = clock:monotonicNanoseconds();
	console!print("Hello");
	args List[String] = arguments:arguments();
	console!print(String(args:size()) + " arguments");
	threads!setThreads(Int(4)) ? e {
		console!print("could not resize the thread pool");
		resolve Unit();
	}
	if(clock:since(start):nanoseconds() >= 0) {
		console!print("the clock never goes back");
	}
	return Unit();
}
```

```output
Hello
0 arguments
the clock never goes back
```

| Verb | Effect |
|---|---|
| `console Console`, a parameter of `main` | the program's console |
| `console!print(text)` | writes `text` and a newline to standard output |
| `console!write(text)` | writes `text` alone; on a terminal it shows once a newline follows |
| `arguments Arguments`, a parameter of `main` | the program's arguments |
| `arguments:arguments()` | the command-line arguments, without the program's name, as a `List[String]` |
| `clock Clock`, a parameter of `main` | the program's monotonic clock |
| `clock:monotonicNanoseconds()` | the clock's reading in nanoseconds, as an `Int`; a program uses only the difference of two readings |
| `clock:since(start)` | the `Duration` from the reading `start` to now |
| `threads Threads`, a parameter of `main` | the program's thread pool |
| `threads!setThreads(count)` | sets the thread pool's size to `count` threads; aborts with `Unit` when `count` is below one |
| `threads!setThreadsAuto()` | sets the thread pool's size to the number of threads the hardware runs at once |

Each capability has one instance, so two parameters of one entry point cannot
both receive it. Code that needs the capability itself, such as a worker
pool's state holding an `&` to the console ([worker pools](workers.md)),
takes the parameter as `console @capabilities$Console` and wraps it with
`Console(console)` where it prints.

## `Unit` and `Bool`

`Unit` is the type with one value, `Unit()`, returned by functions that have
nothing else to return. A `Bool` is `true` or `false`, made with `Bool(true)`
or `Bool(false)`, and has the operators `and`, `or`, `~` (not), `==` and `~=`.
`String(b)` returns the text `"true"` or `"false"`:

```zane
package hello;

import core$;

Unit main(console Console) {
	small Bool = Int(1) < Int(2);
	console!print("1 < 2 is " + String(small) + ", and its opposite " + String(~small));
	return Unit();
}
```

```output
1 < 2 is true, and its opposite false
```

## Source

[`lib/core/console.zn`](https://github.com/zane-lang/std/blob/main/lib/core/console.zn),
[`lib/core/runtime.zn`](https://github.com/zane-lang/std/blob/main/lib/core/runtime.zn)
and [`lib/core/primitives.zn`](https://github.com/zane-lang/std/blob/main/lib/core/primitives.zn)
