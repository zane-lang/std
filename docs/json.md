# json

This page covers the `json` package: reading, building and writing JSON.

```zane
package hello;

import std.core$;
import std.json$;

Unit main(console Console) {
	value Json = parse("{\"name\": \"Ada\", \"scores\": [3, 4.5]}") ? e {
		console!print(String(e));
		return Unit();
	}
	name Json = value:get("name") ?? Json.null(Unit());
	console!print(name.text ?? String("no name"));
	scores Json = value:get("scores") ?? Json.null(Unit());
	in(scores.list ?? List(Json)) {
		(score);
		console!print(String(score:toFloat() ?? Float(0.0)));
	}

	reply Map[String, Json] = Map(String, Json);
	reply!set("ok", Json.bool(Bool(true)));
	reply!set("name", name);
	console!print(String(Json.object(reply)));
	console!print(Json.object(reply):pretty("  "));

	broken Json = parse("[1,\n 2") ? e {
		console!print(String(e));
		return Unit();
	}
	return Unit();
}
```

```output
Ada
3
4.5
{"ok":true,"name":"Ada"}
{
  "ok": true,
  "name": "Ada"
}
line 2, column 3: expected `,` or `]`
```

A `Json` is a variant with these cases:

| Case | Payload | JSON |
|---|---|---|
| `null` | `Unit` | `null` |
| `bool` | `Bool` | `true`, `false` |
| `integer` | `Int` | a number without a point or an exponent that fits an `Int` |
| `number` | `Float` | any other number |
| `text` | `String` | a string |
| `list` | `List[Json]` | an array |
| `object` | `Map[String, Json]` | an object, its members in order |

`Json.text("a")` makes a case, `value.text` reads it or aborts, and `match`
goes through all of them.

| Verb | Result |
|---|---|
| `parse(text)` | the value; aborts with a `JsonError`, which has a `message`, a `line` and a `column`; `String(error)` gives all three |
| `v:get(key)` | an object's member; aborts with `Unit` when it is missing or `v` is no object |
| `v:at(position)` | a list's element, from 1; aborts with `Unit` when it is missing or `v` is no list |
| `v:toFloat()` | either case of number, as a `Float` |
| `v:isNull()` | whether the value is `null` |
| `String(v)` | the JSON on one line |
| `v:pretty(indent)` | the JSON over several lines, each level set in by `indent` |

`parse` holds to the standard, RFC 8259: comments and trailing commas are
errors. Lists and objects may nest 500 deep. When an object repeats a key, its
last value counts. JSON has no infinity or NaN, so writing them gives `null`.

## Source

[`lib/json/json.zn`](https://github.com/zane-lang/std/blob/main/lib/json/json.zn)
and [`lib/json/parse.zn`](https://github.com/zane-lang/std/blob/main/lib/json/parse.zn)
