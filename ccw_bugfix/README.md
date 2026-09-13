# Open Watcom bugs found while building ccwrap

ccwrap is a project that adds newer C++ standard library features,
mainly for the Watcom and VC C++03 compilers.
At present the work is done entirely by AI (Claude Code).

https://github.com/tenk-a/ccwrap.git

For the Watcom C/C++ errors that turned up along the way,
I had Claude Code debug the Watcom compiler itself (as of 2026-08-??),
and it looks like a number of them could be fixed.

Sending these fixes upstream would take more understanding than I have,
and I don't have the time to learn the compiler internals in detail,
so for now these are unofficial fixes, only tried in the ccwrap environment.

Some of them might have been better left unfixed for compatibility.
Some things, such as the value of __cplusplus, were deliberately left alone.

For the bugs and fixes, see
[ccw_bugfix.md](ccw_bugfix.md) and
[ccw_bugs.md](ccw_bugs.md).
