# Check sources

Minimal reproductions for the items in [../ccw_bugfix.md](../ccw_bugfix.md).
The first three digits of each file name match the item number.

They use nothing but the bare compiler and C runtime.

## Running them

```
build.bat                 use the %WATCOM% environment
build.bat C:\WATCOM       use the Open Watcom installed there
```

Builds and runs everything, then shows how many passed and how many failed.
Intermediate files, executables and compiler output go to `out\`
(safe to delete).

To compare two builds, run it twice with each location and compare
the output.

## Reading the results

Each source states what holds when the behaviour follows the standard.

- `ok: ...` … the item works correctly
- `BROKEN: ...` … the bug is reproduced (the expected and actual values are shown)
- Compile or link errors … for 004, 008, 009, 010, 011, 013, 014, 015,
  016, 017, 018, 019, 020, 022, 023, 026, 027, 030, 031,
  the build succeeding is itself the check

Some need particular options (`build.bat` passes them).

| # | Option | Why |
| --- | --- | --- |
| 003 | `-ox` | needs constant folding and inlining |
| 005 | `-fpi` | to exercise the x87 comparison code |
| 007 | `-fpc` | to exercise the comparison code that does not use an 8087 |
| 020, 025, 030 | `-xs` | needs exception handling |
| 025b | `-xst` | needs exception handling |

Only 001 uses the resource compiler (`wrc`): a `STRINGTABLE` containing
Japanese text is compiled with `-zku8` and bound into the executable.
With an unfixed compiler this check program may terminate abnormally
(the system's resource parsing runs off the end of the broken string table).

024 is a fix to the compiler's own debug configuration, so it has no
check source.
