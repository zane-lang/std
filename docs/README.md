# Library

These pages document `std`, Zane's standard library, package by package.

The language itself provides only machine-level building blocks, the
compiler's intrinsics. `Int`, `String`, `List`, `if`, loops and printing are
declared in `std`, in ordinary Zane source you can read.

1. [core](core/README.md): numbers, text, containers, maps, control flow, the console, the filesystem, worker pools
2. [math](math.md): square roots, powers, trigonometry, rounding, bit operations
3. [regex](regex.md): regular expressions with groups, searched in linear time
4. [io](io.md): files read and written piece by piece, standard input and standard error
5. [path](path.md): joining, splitting and tidying file paths
6. [json](json.md): reading and writing JSON
7. [time](time.md): the date and time, calendar days, ISO 8601 text
8. [random](random.md): random numbers from a seed, and secure random bytes
9. [encoding](encoding.md): hexadecimal, Base64, and numbers as bytes
10. [hash](hash.md): SHA-256
11. [env](env.md): environment variables and the working directory
12. [process](process.md): running other programs, and the memory the program uses
13. [gpu](gpu.md): running a function on the graphics card, for each element of a list

## Using it

Add it to a project:

```sh
zane add https://github.com/zane-lang/std
```

Then import its packages in each file that uses them:

```zane
package hello;

import std.core$;
import std.math;

Unit main(console Console) {
	root Float = math$sqrt(Float(2.0));
	big Bool = if(Float(1.4) < root) {
		console!print("sqrt(2) is more than 1.4");
	}
	return Unit();
}
```

```output
sqrt(2) is more than 1.4
```

These pages describe `std` on compiler v0.83, the version it pins, and every
example on them prints the output shown when built with that compiler. To
learn the language itself, start with the
[Learn pages](https://github.com/zane-lang/docs/blob/main/docs/README.md).
