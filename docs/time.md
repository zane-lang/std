# time

This page covers the `time` package: the present date and time, calendar days, and ISO 8601 text.

```zane
package hello;

import std.core$;
import std.time$;

Unit main(console Console, clock WallClock) {
	now Instant = clock:now();
	later Bool = now < clock:now() + Duration.hours(1);

	launch DateTime = parseDateTime("2026-12-22T16:05:09+01:00") ? e {
		console!print("no such time");
		return Unit();
	}
	console!print(String(launch:instant()));
	console!print(String(launch:instant() + Duration.hours(48)));
	console!print(launch.date:weekday():name());

	day Date = Date(2028, 2, 28);
	console!print(String(day:addDays(2)) + " " + String(day:daysUntil(Date(2029, 1, 1))));
	return Unit();
}
```

```output
2026-12-22T15:05:09Z
2026-12-24T15:05:09Z
Tuesday
2028-03-01 308
```

An `Instant` is a moment, the same all over the world. A `Date` is a calendar
day, and a `DateTime` a date and a time of day at an offset from UTC.
To measure how long a step of the program takes, use `core`'s
[`Clock`](core/console.md), which never jumps. The lengths of time are `core`'s
[`Duration`](core/control-flow.md#duration).

| Verb | Result |
|---|---|
| `clock WallClock`, a parameter of `main` | the system's clock |
| `clock:now()` | the present `Instant` |
| `i + duration`, `i:since(earlier)` | a later moment; the `Duration` between two |
| `i:utc()`, `i:at(minutes)` | the `DateTime` in UTC; at an offset, such as `120` for `+02:00` |
| `i:sinceEpoch()`, `Instant.sinceEpoch(duration)` | the time since the start of 1970, and the moment for it |
| `DateTime(date, hour, minute, second)` | a time in UTC |
| `t:instant()` | the moment a `DateTime` names |
| `t.date`, `t.hour`, `t.minute`, `t.second`, `t.nanosecond`, `t.offsetMinutes` | its parts |
| `Date(year, month, day)` | a day; a month or day out of range carries over, so `Date(2024, 2, 30)` is March 1 |
| `d:year()`, `d:month()`, `d:day()`, `d:weekday()`, `d:dayOfYear()` | its parts |
| `d:addDays(n)`, `d:daysUntil(other)` | another day; the days between two |
| `isLeapYear(year)`, `daysInMonth(year, month)` | facts of the calendar |
| `String(i)`, `String(t)`, `String(d)` | the ISO 8601 text |
| `parseDateTime(text)`, `parseDate(text)` | the value the text names; aborts with `Unit` for any other text or a day that does not exist |

An `Instant` counts nanoseconds in an `Int`, so it reaches from the year 1677
to 2262. A `Date` has no such limit. The package knows offsets but no time
zones by name, such as `Europe/Vienna`.

## Source

[`lib/time/time.zn`](https://github.com/zane-lang/std/blob/main/lib/time/time.zn),
[`lib/time/calendar.zn`](https://github.com/zane-lang/std/blob/main/lib/time/calendar.zn)
and [`lib/time/clock.zn`](https://github.com/zane-lang/std/blob/main/lib/time/clock.zn)
