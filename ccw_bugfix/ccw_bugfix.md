# Open Watcom v2 fix notes

This is a summary of the bugs I ran into while using Open Watcom v2, and how each was fixed.
Items are numbered in the order the fixes went in (commit order), and match the check sources under `test/`.

- The target is Open Watcom v2 (master) as of 2026-08-31.
- The files listed under "Check" are in `test/`.

---

## Contents

### Tools

| # | Description |
| --- | --- |
| 001 | String resources containing non-ASCII text get the wrong length |

### Code generation and constant folding (wcc386 / wpp386)

| # | Description |
| --- | --- |
| 002 | A zero test on a 64-bit value ignores the upper 32 bits |
| 003 | Folded 64-bit add/sub/mul that wraps around becomes 0 |
| 004 | Subnormal literals are rejected as too small |
| 005 | Comparisons with NaN come out "equal" (x87) |
| 006 | -0.0 turns into +0.0 |
| 007 | Zero comparisons without an 8087 (-fpc) look at the sign bit |
| 027 | Overflow in a constant expression is an error |

### Headers

| # | Description |
| --- | --- |
| 008 | fenv.h is empty in the default C mode |

### C++ compiler (wpp386)

| # | Description |
| --- | --- |
| 009 | ~T(0) is taken as a destructor call |
| 010 | The empty braced initializer A a = {}; is a syntax error |
| 011 | Functions with 64-bit non-type template arguments cannot be linked |
| 012 | The temporary created by static_cast is never destroyed |
| 013 | Passing a template parameter straight to another template breaks it |
| 014 | Partial specializations on 64-bit non-type arguments are not selected |
| 015 | typename cannot be used in a default template argument |
| 016 | A class-type temporary cannot appear in sizeof at class scope |
| 017 | Redeclaring an extern "C" function is rejected as a linkage mismatch |
| 018 | Non-type template arguments with unbound values are instantiated too early |
| 019 | Overloads that differ only in const / volatile are ambiguous |
| 020 | A file that only catches by reference cannot be linked |
| 021 | Operators in the right operand's namespace are not found |
| 022 | A constructor written only inside sizeof is referenced |
| 023 | Friend templates defined inside a class cannot be used |
| 024 | The compiler's own debug build does not compile |
| 025 | Arrays of objects with destructors corrupt the stack under -xs |
| 026 | Expressions like int(X<a,b>::value) - 7 are syntax errors |
| 028 | Value-initialization with T() does not zero the object |
| 029 | A class template's static member is initialized twice |
| 030 | Placement operator delete cannot be declared |
| 031 | Omitting a default argument makes a plain function and a template ambiguous |

### C library

| # | Description |
| --- | --- |
| 032 | What wctob() and mbsrtowcs() return |
| 033 | mbrtowc() does not remember a partial multibyte character |
| 034 | The C locale's lconv members are not CHAR_MAX |
| 035 | scanf cannot read hexadecimal floats or wide scansets |
| 036 | printf drops the sign of -0.0 |
| 037 | strtod's endptr when nothing is converted |
| 038 | remainder() differs from the C99 definition |
| 039 | rint() does not round 0.5 to even |
| 040 | Math function errors do not show up in errno |

---

## 001. String resources containing non-ASCII text get the wrong length

**Affects**: `wrc` (resource compiler)

**Symptom**
When a `STRINGTABLE` containing Japanese text is compiled with `wrc -zku8` or similar,
the resulting `RT_STRING` block is corrupt. The string data is converted to UTF-16 before
it is written, but the length stored in front of it was still the byte count before conversion.

With ASCII only the two agree, so nobody notices, but as soon as a single multibyte character
appears, every following string in that block is shifted. A program that reads such a resource
with `LoadString` either gets garbage strings or crashes with an access violation while the
system parses the resource. This was the reason nt386 tools such as `wlink` crashed
in a Japanese environment.

**Fix**
The multibyte branch already recomputed the length from the converted size,
so the UTF-16 branch now does the same.

**Check**: `test/001_wres_unicode_string.rc` + `test/001_wres_unicode_string.c`

---

## 002. A zero test on a 64-bit value ignores the upper 32 bits

**Affects**: Code generator (C / C++)

**Symptom**
A zero test on a constant-folded 64-bit value was decided by looking only at the lower 32 bits.
As a result, a value whose set bits are all in the upper half is treated as "zero".

```c
unsigned long long v = (unsigned long long)1 << 40;
unsigned long long m = 0xffffffff00000000ULL;

(v & m) == 0     /* gives 1 (should be 0) */
(v & m) != 0     /* gives 0 (should be 1) */
!(v & m)         /* gives 1 */
if( v & m )      /* not taken */
```

Comparisons with non-zero constants (`(v & m) == 0x0000010000000000ULL`) and `> 0`
were correct, so this is limited to zero tests. It shows up without optimization (`-od`).

**Fix**
The test now looks at the whole 64-bit value (the same way as the other folds
in the same file).

**Check**: `test/002_i64_bittest_zero.c`

---

## 003. Folded 64-bit add/sub/mul that wraps around becomes 0

**Affects**: Code generator (C / C++)

**Symptom**
Constant folding of `+` `-` `*` between 64-bit integers went through an arbitrary-precision decimal
representation and then converted back to 64 bits, so a result outside the 64-bit range
collapsed to 0.

```c
/* inside a small inlined function, when both operands are constants */
(unsigned long long)(-128) + (unsigned long long)(-1)
/* should be 0xffffffffffffff7f; becomes 0 */
```

It happens only when the mathematical result exceeds 2^64 (that is, when it wraps around).
32-bit folding always wrapped correctly.

**Fix**
Folding for integer types is now done with 64-bit integer arithmetic and wraps modulo 2^64,
just like the 32-bit case. Floating-point types are unchanged.

**Check**: `test/003_i64_fold_wrap.c`

---

## 004. Subnormal literals are rejected as too small

**Affects**: C++ compiler (wpp386)

**Symptom**
Writing the smallest value representable in `float` / `double` (a subnormal number) as a constant
was rejected in C++.

```cpp
static const double dbl_true_min = 4.9406564584124654e-324;  /* E173 */
static const float  flt_true_min = 1.40129846e-45f;          /* E173 */
```

```
Error! E173: floating-point constant too small to represent
```

The range check compared against the smallest normalized value. The C compiler does not
use this check and always accepted these constants.

**Fix**
The lower bound of the check was lowered to half the smallest subnormal number (below which the value
really does round to 0). The overflow check is unchanged.

**Check**: `test/004_subnormal_literal.cpp`

---

## 005. Comparisons with NaN come out "equal" (x87)

**Affects**: Code generator (`-fpi` / `-fpi87`, C / C++)

**Symptom**
The result of the x87 compare instruction was mapped directly onto unsigned conditional jumps
without considering the unordered case, so a comparison where one side is NaN was judged "equal".

```c
nan != nan   /* gives 0 (should be 1) */
nan == 0.0   /* gives 1 (should be 0) */
nan <  0.0   /* gives 1 (should be 0) */
nan <= 0.0   /* gives 1 (should be 0) */
```

`>` and `>=` always correctly came out false.

**Fix**
The number of times a floating-point condition has been negated is now kept as an attribute of the
instruction, so the original relation is known. Based on that, `==` `!=` `<` `<=` now mask the status
word directly and exclude the unordered case (or include it for the negated forms). `>` `>=` are
unchanged. The optimization that reuses flags between different floating-point comparisons
has also been disabled.

`-fpc` (the model that does not use the 8087) keeps its previous behavior.

**Check**: `test/005_nan_compare.c`

---

## 006. -0.0 turns into +0.0

**Affects**: Constant representation (cfloat) — C / C++

**Symptom**
The compiler's internal decimal constant representation used the sign field as a three-valued
field where "0 means the value is zero", so it could not keep the sign of a zero. As a result,
every negative zero determined at compile time became +0.0.

```c
double a = -0.0;               /* sign bit is not set */
double b = -(0.0);
double c = 0.0 * -1.0;
double d = -1e-320 * 1e-320;   /* the result of underflow too */
```

Negative zeros created at run time (for example by negating a `volatile` zero) were correct, so only
the compile-time path is affected. In C++ it shows up for both static and automatic variables;
in C it depends on how the code is written.

**Fix**
A separate flag meaning "this is a negative zero" was added (the meaning of the sign field, and so the
meaning of the zero test, is unchanged). It is recorded when a value collapses to zero, flipped by
negation, set on zero results of add/sub/mul/div according to IEEE 754, and preserved through conversion
to the target format and through a round trip via precompiled headers. In addition, the code generator
no longer merges negative zero into the shared +0.0 constant, and static variables initialized with
negative zero are no longer placed in bss.

**Check**: `test/006_negative_zero.c`

---

## 007. Zero comparisons without an 8087 (-fpc) look at the sign bit

**Affects**: Code generator (`-fpc`, C / C++)

**Symptom**
When the 8087 is not used, comparisons of a `float` / `double` with the constant 0 are replaced by
integer comparisons. The sign bit was not masked out there, so `==` `!=` (and truth tests that use them)
gave wrong answers for these values:

- negative zero ... judged not equal to 0
- very small subnormal `double` values (with the upper 32 bits all 0)
  ... judged equal to 0 (because only the upper half of a `double` was examined)

**Fix**
The equality test was changed to "test the magnitude part of the high word + compare the rest"
(the same form already used for integer comparisons).

`<` `<=` `>` `>=` are not covered by this fix and remain a single comparison as before.
Be careful when applying relational operators to these values under `-fpc`.

**Check**: `test/007_zero_compare_fpc.c`

---

## 008. fenv.h is empty in the default C mode

**Affects**: Headers (`h/fenv.h`)

**Symptom**
The whole contents of `<fenv.h>` were wrapped in `__STDC_VERSION__ >= 199901L`.
The default for `wcc386` is `199409L`, so the include succeeds without any error or warning,
yet not a single `fenv_t`, `FE_*` or function is defined.

```c
#include <fenv.h>
fenv_t env;                      /* E1011: Symbol 'fenv_t' has not been declared */
feclearexcept( FE_ALL_EXCEPT );
```

It worked with `-za99`, but `<stdint.h>` `<inttypes.h>` `<stdbool.h>` were always usable
unconditionally, and `<cfenv>` worked in C++, so `<fenv.h>` was the one left behind.

**Fix**
The guard was removed (`math.h` still has the same guard, disabled, with the comment
"Always enable C99 stuff").

**Check**: `test/008_fenv_header.c`

---

## 009. ~T(0) is taken as a destructor call

**Affects**: C++ compiler (wpp386)

**Symptom**
A `~` in front of a type name was always treated as a destructor name,
so the common idiom for making "all bits set" did not compile.

```cpp
typedef unsigned long size_type;
static const size_type npos = ~size_type( 0 );
```

```
Error! E538: destructor can be invoked only with '.' or '->'
```

The standard resolves this ambiguity in favor of the unary complement operator
(a destructor name only has meaning after `.` `->` or inside a declarator).

**Fix**
A rule accepting `~ type-name ( ... )` as a unary expression was added; it reads on through `(`
and builds `~(T(args))`. `~T` in member access and in declarators is unchanged, and
explicit destructor calls (`obj.~C()`, `p->~C()`) and destructor definitions are not affected.

**Check**: `test/009_tilde_functional_cast.cpp`

---

## 010. The empty braced initializer A a = {}; is a syntax error

**Affects**: C++ compiler (wpp386)

**Symptom**
Initializing an aggregate with an empty initializer list was not accepted
by the grammar.

```cpp
struct A { int e[4]; };
A a = {};         /* Error! E121: syntax error */
A b = {1,2,3,4};  /* this one compiles */
```

This means the most straightforward way to zero an aggregate without writing out the element count
could not be used.

**Fix**
The empty case was added to the grammar. The logic that "fills the remaining members with zero when there
are fewer initializers than members" already existed and works for nested aggregates, arrays, and both
static and automatic objects, so the fix just connects to it.

**Check**: `test/010_empty_braces.cpp`

---

## 011. Functions with 64-bit non-type template arguments cannot be linked

**Affects**: C++ compiler (wpp386) — name mangling

**Symptom**
When embedding a non-type template argument in a name, for 64-bit constants only, the low bits of an
internal heap pointer were used instead of the value. The pointer value differs for each compilation
unit, so the same `rat64<1,1>` produced a different name in each file.

As a result, functions that take or return such a type cannot be linked. Even though the definition
is there, you get:

```
Error! E2028: int takes_rat64( rat64<1496409592,1496409560> ) is an undefined reference
```

32-bit arguments were fine, so the bug was rarely hit and its cause was hard
to track down.

**Fix**
The actual 64-bit value is now encoded. The base-32 digits and the sign delimiter are the same as for
32 bits, so the mangled names of values that fit in 32 bits do not change (compatibility with existing
object files is preserved).

**Check**: `test/011_mangle64_targ.cpp` + `test/011_mangle64_targ_b.cpp`
(the check is whether the two files link)

---

## 012. The temporary created by static_cast is never destroyed

**Affects**: C++ compiler (wpp386)

**Symptom**
A `static_cast` to a class type creates a temporary with a converting constructor, but the
destructor for that temporary was not registered. Written inside a loop, it leaks one object
per iteration.

```cpp
for( int i = 0; i < n; ++i )
    push_back( static_cast<T>( v ) );   /* leaks one each time */
```

The equivalent `T(v)` and C-style casts destroyed it correctly, so this is limited to
the `static_cast` form.

**Fix**
`static_cast` now also goes through the finishing step that the other casts go through (the stage that
registers the temporary's destructor).

**Check**: `test/012_static_cast_temp.cpp`

---

## 013. Passing a template parameter straight to another template breaks it

**Affects**: C++ compiler (wpp386)

**Symptom**
When a non-type template parameter was written directly as an argument to another template,
its value was collapsed into an `int` constant. So

- passing an enumeration parameter turns it into `int`, which cannot be converted back:

  ```
  Error! E139: enumeration variable is not assigned a constant from its enumeration
  ```

- passing a 64-bit parameter passes the value of an internal pointer

— it breaks in these two ways. The latter surfaces as "going through a `typedef` that
names the class itself gives a garbage value".

```cpp
template <long long N, long long D>
struct rat {
    static const long long num = N;
    typedef rat<N, D> type;
};

rat<2,4>::num          /* 2 — correct */
rat<2,4>::type::num    /* garbage value */
```

Turning it into an expression such as `N + 0` worked around it, because in that case it was folded
through a different path.

**Fix**
It now uses the existing function that builds a node from a constant symbol. That function carries
both the 64-bit value and the symbol's own type.

**Check**: `test/013_forward_const_targ.cpp`

---

## 014. Partial specializations on 64-bit non-type arguments are not selected

**Affects**: C++ compiler (wpp386)

**Symptom**
When selecting a partial specialization of a class template, the integer bound on the pattern side was
compared with the actual argument using only the lower 32 bits. With 64-bit arguments the "newly bound
value" side is an internal pointer, so the comparison never matches and the specialization is not selected.

```cpp
typedef long long ll;
template <ll A, ll B> struct gcd_       { static const ll value = gcd_<B, A % B>::value; };
template <ll A>       struct gcd_<A, 0> { static const ll value = A; };

gcd_<12, 8>::value    /* the base case gcd_<A,0> is not selected and it falls into A % 0 */
```

```
Error! E129: division by zero in a constant expression
```

Parameters of 32 bits or less worked correctly.

**Fix**
The symbol's constant value is now extracted and compared as 64 bits.

**Check**: `test/014_nontype_targ_width.cpp`

---

## 015. typename cannot be used in a default template argument

**Affects**: C++ compiler (wpp386)

**Symptom**
The condition for accepting `typename` was "the current scope is the template declaration scope itself".
While a default template argument is being parsed, the current scope is one nested inside it,
so it was rejected.

```cpp
template <class It, class Hash = my_hash<typename traits<It>::value_type> >
struct searcher { Hash h; };
```

```
Error! E912: 'typename' keyword used outside template
```

**Fix**
It is now accepted if there is a template declaration / template parameter scope anywhere
further out. Uses that really are outside a template are still diagnosed
as before.

**Check**: `test/015_typename_default_targ.cpp`

---

## 016. A class-type temporary cannot appear in sizeof at class scope

**Affects**: C++ compiler (wpp386)

**Symptom**
A class-type temporary created while parsing a constant expression at class scope was registered
in that class's own scope. The class completion step treats it as a member
and rejects it.

```cpp
struct is_conv {
    enum { value = sizeof( probe( make_from() ) ) == sizeof( yes_t ) };
};
```

```
Error! E169: invalid storage class for a member
```

It compiles when the argument is a scalar, so the symptom is that the common idiom for testing
"is this class type convertible" cannot be used.

**Fix**
When looking for the scope to place a temporary in, the search now leaves class scopes and goes out to the
nearest non-class scope.

**Check**: `test/016_temp_in_class_scope.cpp`

---

## 017. Redeclaring an extern "C" function is rejected as a linkage mismatch

**Affects**: C++ compiler (wpp386)

**Symptom**
Redeclaring an `extern "C"` function that returns a function pointer, using your own `typedef` of the same
shape, was rejected.

```cpp
#include <windows.h>
typedef int (__stdcall *my_farproc)();
extern "C" __declspec(dllimport) my_farproc __stdcall GetProcAddress( HMODULE, LPCSTR );
```

```
Error! E385: attempt to overload function 'GetProcAddress' with a different return type
Error! E617: cannot overload extern "C" functions
```

The types are the same; the only difference is the "language linkage" embedded in the pointed-to function
type (the platform `typedef` is inside an `extern "C"` block, while your own `typedef` has C++ linkage).
Only the return type comparison, unlike the comparisons used elsewhere, did not ignore linkage.
The C compiler compares for compatibility, so it is
not affected.

**Fix**
This comparison now also ignores linkage. Return types that really differ
(including a different calling convention) are still rejected as before.

**Check**: `test/017_extern_c_return_type.cpp`

---

## 018. Non-type template arguments with unbound values are instantiated too early

**Affects**: C++ compiler (wpp386)

**Symptom**
The test for whether a template argument contains a parameter whose value is not yet known only
looked at the case where "the argument is the parameter itself". When an expression such as a cast
is wrapped around it, it slips through.

```cpp
template <class T>
struct Outer {
    template <int I>
    typename alt<(unsigned)I, T>::type get() const;   /* (unsigned)I slips through */
};
```

As a result, when the outer class is instantiated, `alt<...>` is also instantiated with incomplete
bindings, and compilation stops with `E351` / `E121` or similar without ever pointing at the real cause.

**Fix**
The parsed argument tree is now walked to see whether it contains an unbound parameter.
If it does, argument conversion is skipped and instantiation is deferred until the actual value
is known.

**Check**: `test/018_dependent_nontype_targ.cpp`

---

## 019. Overloads that differ only in const / volatile are ambiguous

**Affects**: C++ compiler (wpp386)

**Symptom**
The two conversions from `int*` to `const void*` and from `int*` to `const volatile void*` were both
represented by the same single "trivial conversion" bit, so they could not be ranked and were
diagnosed as ambiguous.

```cpp
void take( const void * );
void take( const volatile void * );
int i; take( &i );    /* Error! E227: overloaded function is ambiguous */
```

The standard says that the one whose added qualifiers are a subset of the other's is better.
Without this, an output stream `operator<<` that also accepts `volatile` pointers cannot
coexist with the normal version.

**Fix**
When all other criteria are tied and trivial conversions are involved, the target types are compared
level by level; if they are the same apart from qualifiers and one is a subset of the other at every
level, that one is chosen. Combinations with no subset relationship, such as `const int*` and
`volatile int*`, remain ambiguous as before.

**Check**: `test/019_cv_overload_tiebreak.cpp`

---

## 020. A file that only catches by reference cannot be linked

**Affects**: C++ compiler (wpp386)

**Symptom**
A `catch` emits a type information table that includes the names of the caught type's constructor
and destructor. Their inline definitions must then be generated as well.
When catching by reference or pointer, the needed members are not on "the indirection type" but along
its chain of base types, and that chain was not followed.

As a result, a file that "only catches the type, and neither throws nor constructs it" emits just the
declarations and cannot be linked.

```
Error! E2028: ns::my_exc::~my_exc() is an undefined reference
```

**Fix**
When adding references, the chain of base types is now followed as well.

**Check**: `test/020_catch_indirect_inline.cpp` (build with `-xs`)

---

## 021. Operators in the right operand's namespace are not found

**Affects**: C++ compiler (wpp386)

**Symptom**
The candidates collected for operator overload resolution were file scope plus "the namespace of only one
operand" (the left operand, or the right operand only when the left is not a user-defined type).

So with a stream on the left and a type from a different namespace on the right,
`operator<<(Sink&, const M&)` in the right operand's namespace is not found.
At namespace scope this produces a diagnostic; inside a template a member operator combined with an
implicit conversion is silently chosen and only the result differs.

**Fix**
One more namespace lookup result is now carried along, so candidates are also collected
from the right operand's namespace.

**Check**: `test/021_operator_lookup_ns.cpp`

---

## 022. A constructor written only inside sizeof is referenced

**Affects**: C++ compiler (wpp386)

**Symptom**
Expressions inside `sizeof` are not evaluated, so a constructor written there does not count as "used".
However, a reference to it was emitted, so a class whose copy constructor is only declared
(the classic way to forbid copying) could not be linked once the type information for that type
was emitted.

```
Error! E2028: NonCopyable::NonCopyable( NonCopyable const & ) is an undefined reference
```

**Fix**
At parse time every node in the tree of a `sizeof` operand is marked, and while analysis is under that mark
(including trees newly created there), symbols are not marked as "referenced".

**Check**: `test/022_sizeof_odr_use.cpp` (the check is whether it links)

---

## 023. Friend templates defined inside a class cannot be used

**Affects**: C++ compiler (wpp386)

**Symptom**
A friend function template defined inside a class (a so-called hidden friend) is instantiated by re-reading
saved tokens. The scope chain at that point does not include the class scope, so it was caught by
the friend validity check.

```cpp
struct sentinel_t {
    template <class I>
    friend bool operator==( sentinel_t, const I & ) { return false; }
};
```

```
Error! E296: friend declarations may only be declared in a class
```

**Fix**
During template instantiation this check and the duplicate registration are now skipped
(the fact that it is a friend was already recorded when the class definition was read). The crash that
followed (the friend lives at file scope, so the scope used for analysis was empty) was fixed as well,
by using the symbol's own scope. This is the same path that friends defined outside the class
already took.

**Remaining limitation**: friend templates inside a class **template** still
do not compile (the outer class's bindings are not passed on when the tokens are re-read
at instantiation).

**Check**: `test/023_inclass_template_friend.cpp`

---

## 024. The compiler's own debug build does not compile

**Affects**: C++ compiler (wpp386) — DEVBUILD configuration

When a member of an internal compiler structure was moved into a union, the DEVBUILD-only dump code was
not updated, and the compiler could no longer be built in the DEVBUILD configuration.
This fix just brings that code up to date.

It does not change any behavior visible to Watcom users, so there is no check source.

---

## 025. Arrays of objects with destructors corrupt the stack under -xs

**Affects**: C++ compiler (wpp386) — exception handling (`-xs` / `-xss`)

**Symptom**
When the following three conditions all hold, the function's frame is corrupted.

1. There is an **array** of a class with a destructor (separate variables do not trigger it)
2. A member function of that class `throw`s a type derived from `std::exception`
   (it does not happen when throwing `int`, or with a class that does not inherit from `std::exception`)
3. The class has a non-trivial destructor

The `throw` never has to execute. Merely being in the state table is enough.
The symptom is that after an assignment to an array element, an object in the outer scope is destroyed
early, the next statement reads freed memory, and it is destroyed a second time at the end of the scope.
At run time it stops with

```
stack data has been corrupted!
```

or an access violation.

**Fix**
The position where the destructor walk should stop is now resolved to a position the walk can actually
reach (following the state number links, and moving from an entry that was not materialized to a
materialized entry with the same state number). The walk that destroys expression temporaries follows
the state table entries one at a time, so its end position is left as is.

This fixes, all at once, the long-standing kind of bug that "crashes depending on layout".

**Check**: `test/025_dtor_state_xs.cpp` (build with `-xs`),
`test/025b_temp_dtor_bound.cpp` (build with `-xst`)

---

## 026. Expressions like int(X<a,b>::value) - 7 are syntax errors

**Affects**: C++ compiler (wpp386)

**Symptom**
The look-ahead parse that decides "declaration or expression" reads ahead without running semantic
processing. However, the two mechanisms that the interpretation of qualified template IDs relies on
(recording the matching of `<` `>`, and handling chains of `::`) lived in that processing,
so neither worked during look-ahead.

As a result, `X<a,b>::id` was split incorrectly, the expression interpretation failed, it was re-read as
a declaration, and finally an error was reported.

```cpp
template <class T, int V> struct ic { static const int value = V; };
int f() { return int( ic<int, 7>::value ) - 7; }
```

```
Error! E927: syntax error: '::value' has not been declared
```

**Fix**
During look-ahead too, a `<` after a template name now records the nesting level, the closing-bracket
conversion is run, and a chain of `::` right after the closing `>` is classified as a template scope ID.
When the tokens are re-read the real processing runs, so
`X<a,b>::member` is resolved the same way as in a normal parse. The resolution that prefers a declaration
(the so-called most vexing parse) is unchanged.

**Check**: `test/026_template_id_scope.cpp`

---

## 027. Overflow in a constant expression is an error

**Affects**: C++ compiler (wpp386)

**Symptom**
A constant expression whose folded result exceeds the range of its type was treated as an error, and
its value was replaced with 1.0. The common idiom of "writing infinity without a literal" could not
be used.

```cpp
#include <float.h>
static const double inf_like = DBL_MAX * DBL_MAX;
```

```
Error! E172: floating-point constant too large to represent
```

**Fix**
The compiler's internal decimal representation has no limit on exponent size, and conversion to the
target format already saturates to IEEE infinity (or zero on underflow), so the folded value is now
kept as is and the diagnostic was downgraded to a warning. Later comparisons and arithmetic also
behave as infinity.

**Check**: `test/027_fp_overflow_inf.cpp`

---

## 028. Value-initialization with T() does not zero the object

**Affects**: C++ compiler (wpp386)

**Symptom**
For a class without a user-defined constructor, writing `T()` zero-initializes all members.
This was not happening in any of the forms.

```cpp
struct Point { int x; int y; };

Point p = Point();                                     /* not zeroed */
template <class T> struct H { T v_; H() : v_() {} };   /* not zeroed */
Point *q = new Point();                                /* not zeroed */
new (buf) Point();                                     /* not zeroed */
new (buf) int();                                       /* not zeroed */
```

Scalar `int()` correctly became 0, so this is limited to class types.
The `T()` temporary itself was not zeroed, so the workaround of "copying from a value-initialized
temporary" did not work either.

**Fix**
Three separate paths were fixed.

- `T()` and the member initializer `v_()` ... when the initializer list is empty and there is no
  user-defined constructor, a zero-filled static object (BSS) is copied bitwise before the generated
  constructor is called.
  The copy constructor is not used.
- `T x = T();` ... copy elision extracts the constructor call and replaces its target, so the zero fill
  was left on the discarded temporary. Copy elision is no longer performed when the constructor call
  is wrapped in a comma expression.
- `new T()` ... the grammar discarded the empty parentheses, so it could not be distinguished from `new T`.
  Whether parentheses were present is now kept as a flag, and `new T()` performs value-initialization.

Default-initialization such as `T x;` or `new T` (without parentheses) is left uninitialized
as before. Classes with a user-defined constructor are also unchanged.

**Check**: `test/028_value_init_zero.cpp`

---

## 029. A class template's static member is initialized twice

**Affects**: C++ compiler (wpp386)

**Symptom**
The run-time initialization of a class template's static data member was emitted, unguarded, into the
module initialization of every compilation unit that instantiated the template. The linker merges the
member itself into one, so a single object is initialized once for each
compilation unit.

A counting initializer ends up counting compilation units, and reading the member between two
initializations sees its value change partway (this showed up as registration IDs differing between a
prebuilt library and the executable).

**Fix**
It is now guarded the same way as a static inside a function. A 1-byte COMMON whose name is built from
the member's fully qualified name is tested and set around the initialization code (including registration
of the constructor and destructor). The name is the same in every compilation unit,
so initialization runs only once. Ordinary external data and statics inside functions are
unchanged.

**Check**: `test/029_comdat_static_init.cpp` + `test/029_comdat_static_init_b.cpp`

---

## 030. Placement operator delete cannot be declared

**Affects**: C++ compiler (wpp386)

**Symptom**
C++03 requires only two things of a deallocation function: "the return type is `void`" and "the first
parameter is `void*`". Any further parameters are free, and it can be overloaded. However, checks based on
the old (ARM-era) rules were still in place:

- a non-member `operator delete` must have exactly one parameter
- the second parameter of a member must be `size_t`
- `operator delete` cannot be overloaded

As a result, the standard nothrow form could not be declared.

```cpp
void operator delete( void *, const std::nothrow_t & ) throw();
```

```
Error! E267: 'operator delete' must have one argument
Error! E488: 'operator delete' cannot be overloaded
```

This is the function called when a constructor throws during `new (nothrow) T`, so
if it cannot be declared, memory leaks in that case.

**Fix**
The parameter checks were relaxed to match the standard, and overloading the name is now allowed as long as
a scope has at most one "usual deallocation function". Places that picked "the `operator delete`" out of the
symbol list were changed to pick the usual deallocation function. A class that declares only a placement form
no longer hides the global usual version.

**Check**: `test/030_placement_delete.cpp`

---

## 031. Omitting a default argument makes a plain function and a template ambiguous

**Affects**: C++ compiler (wpp386)

**Symptom**
When candidates match equally well, a plain function is preferred over a template specialization.
This was decided from an attribute of the candidate symbol, but a call that omits trailing default arguments
is resolved through "a separate symbol for the default arguments", which does not carry that attribute.
As a result, both look like plain functions and the call is ambiguous.

```cpp
void test( char, bool &, bool = true );
template<class U> void test( char, U &, bool = true );

test( 'C', sw, false );   /* compiles */
test( 'C', sw );          /* Error! E227: overloaded function is ambiguous */
```

On top of that, the two supplementary messages showed the same signature twice, which made the cause
hard to see.

**Fix**
The attribute is now queried from the symbol it was derived from.

**Check**: `test/031_defarg_tiebreak.cpp`

---

## 032. What wctob() and mbsrtowcs() return

**Affects**: C library

**Symptom**

- `wctob()` passed `WEOF` straight to `wctomb()`. `wctomb()` turns an unconvertible value into `'?'`,
  so `wctob(WEOF)` returned `'?'` instead of `EOF`. The caller cannot tell it apart from
  the character `'?'`.
- `mbsrtowcs()` did not write the terminating null character. It converts the string to the end and
  reports "everything consumed", yet the destination has no terminator.
  (It also read an uninitialized value when `len` was 0; that has been fixed too.)

**Fix**
`wctob()` now returns `EOF`, and `mbsrtowcs()` now writes the null character.

**Check**: `test/032_wctob_mbsrtowcs.c`

---

## 033. mbrtowc() does not remember a partial multibyte character

**Affects**: C library

**Symptom**
`mbrtowc()` did not use `mbstate_t` at all. Passing only a lead byte correctly returns `(size_t)-2`,
but the byte is not remembered, so the next call starts over from scratch and the character is lost.
Feeding it one byte at a time (the very purpose of keeping state) does not work.

**Fix**
The pending lead byte is now kept in the state and combined with the first byte of the next call.
If `s` is a null pointer, the state is reset. Nothing was ever written to the state before,
so the only behavior that changes is for "sequences that used to be
discarded".

**Check**: `test/033_mbrtowc_state.c`

---

## 034. The C locale's lconv members are not CHAR_MAX

**Affects**: C library

**Symptom**
Members of `struct lconv` that have no value in the "C" locale are required to be `CHAR_MAX`, and programs
check for that to detect "no value". The library is built with `signed char`, so it stored 127,
but a program built with Watcom's defaults has unsigned `char`, where `CHAR_MAX` is 255. In other words,
the comparison the standard describes did not hold.

**Fix**
It now stores a value that matches when read back in the default configuration.

**Note**: a program built with `-j` (which makes `char` signed) now sees the same mismatch
as before. A single library cannot satisfy both, so it follows
the default.

**Check**: `test/034_lconv_char_max.c`

---

## 035. scanf cannot read hexadecimal floats or wide scansets

**Affects**: C library

**Symptom**
The narrow-character `scanf` family had three gaps.

- `%a` / `%A` were not recognized as conversions, so a format containing them matched
  nothing.
- Number scanning knew only the decimal form and missed hexadecimal forms such as
  `0x1p+4`. `%a` `%e` `%f` `%g` are all required to read what `strtod` accepts,
  and the final conversion itself calls `strtod` (so it can already handle it),
  so the problem was only in the scanning side.
- `%l[...]` ignored the length modifier and wrote raw bytes, so two characters were packed into
  one `wchar_t`.

**Fix**
`%a` / `%A` were added as conversions, number scanning was taught the hexadecimal form, and `%l[...]`
now gets the same character-width handling as `%ls`.

**Check**: `test/035_scanf_hex_wide.c`

---

## 036. printf drops the sign of -0.0

**Affects**: C library (number-to-string conversion)

**Symptom**
When all digits came out zero, the sign that had just been extracted was cleared.

```c
printf( "%f",   -0.0  );   /* "0.000000" — should be "-0.000000" */
printf( "%.1f", -0.04 );   /* "0.0"      — should be "-0.0" */
```

**Fix**
The sign is now kept as is (it is up to the caller whether to use it).

**Check**: `test/036_printf_negative_zero.c`

---

## 037. strtod's endptr when nothing is converted

**Affects**: C library

**Symptom**
When no conversion can be performed, the value of `nptr` is required to be stored in `endptr` unchanged.
This is the only way for the caller to distinguish "an empty or invalid field" from "a real 0".
However, the position advanced past the whitespace and sign that had been examined was left there.

```c
strtod( "   ", &end );   /* end is advanced by 3 characters */
strtod( "  x", &end );   /* same */
strtod( "  +", &end );   /* same */
```

**Fix**
The starting position is now remembered and restored when digit scanning finds nothing.
In addition, strings that end partway through a special form (`"nx"`, `"n1"`, `"inx"`) are no longer
considered convertible, and `"0x"` with no hex digits now converts only the `"0"`, as the standard
requires.

**Check**: `test/037_strtod_endptr.c`

---

## 038. remainder() differs from the C99 definition

**Affects**: Math library

**Symptom**
`remainder()` was implemented as returning the result of `fmod()` as is, and flipping its sign only when it
exceeds `y/2`. That is not "`x - n*y` for the integer `n` nearest to
`x/y`".

```c
remainder(  7.0, 4.0 )   /* was -3 (should be -1) */
remainder( -7.0, 4.0 )   /* was -3 (should be  1) */
```

When `y` was negative the comparison went the wrong way, and the "round to even" rule for the exact
halfway case was ignored.

**Fix**
When the result of `fmod()` exceeds half of `|y|` it is adjusted by `|y|`, and in the exact halfway case
the direction that makes the quotient even is chosen. `remquo()`, which returns this value, is now
correct as well.

**Check**: `test/038_remainder.c`

---

## 039. rint() does not round 0.5 to even

**Affects**: Math library

**Symptom**
In the default rounding mode (`FE_TONEAREST`), `rint()` delegated to `round()`.
`round()` rounds 0.5 away from zero, so

```c
rint( 2.5 )   /* was 3 (should be 2) */
rint( 0.5 )   /* was 1 (should be 0) */
```

`nearbyint()` and `lrint()` are built on top of `rint()`, so they had the same problem.

**Fix**
It now rounds to the nearest even value, and a zero result gets the sign of the argument.
The behavior of `round()` is unchanged.

**Check**: `test/039_rint_half_even.c`

---

## 040. Math function errors do not show up in errno

**Affects**: Math library

**Symptom**
The default error reporting was only Watcom's own `matherr` hook, so
`errno` did not change after `sqrt(-1)` or `log(0)`.

Furthermore, `math_errhandling` was that variable itself and returned 4.
C99 does not allow that value, so a program written with portability in mind sees
both `math_errhandling & MATH_ERRNO` and `& MATH_ERREXCEPT` false while
`math_errhandling` itself is non-zero.

**Fix**
`MATH_ERRNO` is now enabled by default (together with Watcom's own hook), and
`math_errhandling` reports only the two bits defined by the standard.
Places inside the library that check whether the hook is enabled now read the variable directly.

**Check**: `test/040_math_errno.c`

---

## How to run the check sources

`test/build.bat` builds and runs everything.

```
cd test
build.bat C:\WATCOM
```

If the argument is omitted, the location in the environment variable `%WATCOM%` is used. Intermediate files
and executables are placed in `test/out/`.

Each item reports its result in one of the following ways.

- When run, `ok: ...` means correct behavior, and `BROKEN: ...` means the bug
  is reproduced.
- For some items, successful compilation or linking is itself the check
  (in that case the error message is the report).

For reference, the results before and after the fixes were as follows.

| | Passed | Failed |
| --- | --- | --- |
| Before the fixes | 1 | 39 |
| After the fixes | 40 | 0 |

024 does not change any behavior visible to Watcom users, so it has no check
source.
