# Control flow

This page covers `core`'s branching, loops and workers, which are ordinary functions that take a block.

| Verb | Effect |
|---|---|
| `if(condition) { … }` | runs the block when `condition` holds, and returns a `Bool` that records whether the block ran |
| `chain!elif(condition) { … }` | on the `Bool` an `if` returned: runs the block when no earlier branch ran and `condition` holds |
| `chain:else() { … }` | runs the block when no branch of the chain ran |
| `guard(condition)` | ends the block it is called in when `condition` holds |
| `guard(condition) { … }` | when `condition` holds, runs the block and then ends the block it is called in |
| `do() { … }` | runs the block once |
| `loop(count) { (i); … }` | runs the block `count` times and passes each run its number, `1` through `count`, as an `Int` |
| `loop(start, end) { (i); … }` | runs the block once for each `Int` from `start` through `end`, both included, and passes it |
| `in(values) { (x); … }` | runs the block once for each element of a `List`, `Array`, `ArrayRef` or `ListRef`, first to last, and passes the element ([Containers](containers.md#going-through-a-container)) |
| `s!work(step)` | calls `step` on `s` until `step` returns `false` |
| `s!register(source, step)` | works like `work`, and calls `step` again only once the `EventSource` `source` is ready |
| `s!setInterval(every, step)` | `register` on a timer: calls `step` each time the `Duration` `every` has passed since the timer was last ready |

```zane
package hello;

import std.core$;

type Countdown = struct {
	left Int;
}
Countdown(left Int) => init{ left; }

Unit main(console Console) {
	n Int(15);
	fizz Bool = if(n / 15 * 15 == n) {
		console!print("FizzBuzz");
	}
	fizz!elif(n / 3 * 3 == n) {
		console!print("Fizz");
	}
	fizz:else() {
		console!print(String(n));
	}

	loop(Int(4)) {
		(i);
		guard(i == 2);
		guard(i == 3) {
			console!print("skip 3");
		}
		console!print("pass " + String(i));
	}

	c Countdown(Int(3));
	c!setInterval(Duration.milliseconds(1), Bool(this Countdown) mut {
		this.left = this.left - 1;
		return 0 < this.left;
	});
	console!print("countdown at " + String(c.left));
	return Unit();
}
```

```output
FizzBuzz
pass 1
skip 3
pass 4
countdown at 0
```

A block names the value its verb passes with a binder, `(i);`, written as the
block's first statement. The binder is read-only and ends with each run, and
its identifier may not reuse one already in scope, so nested loops name their
binders apart. A block without a binder ignores the value: `if`, `elif`,
`else`, `guard` and `do` pass nothing useful, and their blocks write no
binder.

A `guard`'s block runs only when the guard ends the run, so it can record
or report why before the code that follows is skipped.

A step is a lambda that takes the subject as `this` and is `mut`, so it can
change the subject. `work`, `register` and `setInterval` take no block, so
they may be started with `spawn` to run in the background.

`register` waits for its event source between steps. The wait holds back
only the caller of `register`: every other spawned call and every
worker pool's worker keeps running meanwhile. `EventSource.every(interval)` makes a timer, which is
ready each time `interval` has passed since it was last ready; a step
slower than the interval runs again once, not once for each tick it
missed. [Worker pools](workers.md) take the same event sources. To run many workers at once, each on an element of
its own, use a [worker pool](workers.md).

## `Duration`

A `Duration` is a span of time, a whole number of nanoseconds:
`Duration.hours(n)`, `minutes`, `seconds`, `milliseconds`, `microseconds` and
`nanoseconds` each make one from an `Int`.

```zane
package hello;

import std.core$;

Unit main(console Console) {
	lap Duration = Duration.minutes(1) + Duration.milliseconds(2500);
	console!print(String(lap) + " " + String(lap * 3) + " " + String(lap / 2));
	console!print(String(lap:seconds()) + " " + String(lap:toSeconds()));
	console!print(String(Duration.seconds(90) < lap));
	return Unit();
}
```

```output
1m2.5s 3m7.5s 31.25s
62 62.5
false
```

| Verb | Result |
|---|---|
| `a + b`, `a - b`, `~a`, `a * n`, `a / n` | sums, differences, and multiples by an `Int` |
| `a < b`, `a == b` | whether it is shorter; whether it is as long |
| `d:hours()`, `d:minutes()`, `d:seconds()`, `d:milliseconds()`, `d:microseconds()`, `d:nanoseconds()` | the whole number of that unit, rounded toward zero |
| `d:toSeconds()` | the seconds with their fraction, as a `Float` |
| `String(d)` | the text, such as `1h2m3.5s` or `250ms` |

The Learn pages explain [how these verbs work](https://github.com/zane-lang/docs/blob/main/docs/tour/control-flow.md),
and the spec gives [the rules](https://github.com/zane-lang/spec/blob/main/spec/control-flow.md#3-branching-and-repetition).

## Source

[`lib/core/controlflow.zn`](https://github.com/zane-lang/std/blob/main/lib/core/controlflow.zn)
and [`lib/core/duration.zn`](https://github.com/zane-lang/std/blob/main/lib/core/duration.zn)
