# env

This page covers the `env` package: the program's environment variables and its working directory.

An entry point receives them as one capability, `environment Environment`.

```zane
package hello;

import std.core$;
import std.env$;

Unit main(console Console, environment Environment) {
	editor String = environment:get("ZANE_EXAMPLE_EDITOR") ?? String("vi");
	console!print("editor: " + editor);
	here String = environment:currentDirectory() ?? String("");
	console!print(String(here:isEmpty()));
	return Unit();
}
```

```output
editor: vi
false
```

| Verb | Result |
|---|---|
| `environment:get(name)` | the variable's value; aborts with `Unit` when it is not set |
| `environment:has(name)` | whether the variable is set |
| `environment:all()` | every variable, as a `Map[String, String]` |
| `environment:currentDirectory()` | the directory that relative paths start from; aborts with `Unit` when it was removed |

There is no verb that sets a variable. A program that runs another one hands
it what it needs through [`process`](process.md)'s arguments and input.

## Source

[`lib/env/env.zn`](https://github.com/zane-lang/std/blob/main/lib/env/env.zn)
