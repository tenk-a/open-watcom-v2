# Open Watcom v2 — bugs and limitations that were not fixed

Where [ccw_bugfix.md](ccw_bugfix.md) is the record of "what was fixed", this is a list of
**what could not be fixed / was not fixed**. It is ordered by area, not by how
likely you are to run into each item.

- The source is Open Watcom v2 master at
  `39349919cd52aa0fb37b896c79b1331f1dc00b7e` (2026-08-31), and the build with
  the fixes from [ccw_bugfix.md](ccw_bugfix.md) applied to it.
- All symptoms, error numbers and measured values below were taken with the following configuration.
  Other configurations may give different results.

  | Item | Value |
  | --- | --- |
  | Host | Windows 10 x64 (using the 64-bit tools in `binnt64`) |
  | Target | 32-bit x86 / Win32 (`-bt=nt`) |
  | Compiler | `wcc386` (C) / `wpp386` (C++) |
  | Linker | `wlink option quiet system nt` |
  | Common options | `-zq -bt=nt`. Anything else needed is stated in each item |
  | Baseline for comparison | A build of the same source without the fixes above (2026-08-31 build) |

- Only the **compiler, code generation, C runtime and tools** are covered.
  The bundled C++ standard library is incomplete, so it is not discussed.
- Each item gives a **Workaround** as far as one is known.
- Right after each item's heading there is a **Confidence** line. It has only these two meanings.

  | Label | Meaning |
  | --- | --- |
  | **Confidence**: reproduced in minimal form | Building the code shown in the text with the configuration above always shows it |
  | **Confidence**: no minimal form yet | Encountered in real code, but it disappears when the code is cut down, and neither the cause nor the conditions for reproducing it have been identified. Read it only as a reference for what the symptom looks like |

The reasons for not fixing vary by item, but are roughly one of these.

- Beyond reach (it requires going into how the compiler represents types internally or
  how overload resolution is built, which a local fix cannot reach)
- No minimal form could be made, so there is no way to check whether a fix works
- It is a matter of the language specification, not a bug (features missing because the level is C++03, etc.)
- Fixing it would break compatibility with existing code or binaries (errno numbers, etc.)

---

## Table of contents

### What the fixes left behind

- [Relational operators compared with zero under `-fpc`](#relational-operators-compared-with-zero-under--fpc)
- [Placement delete is not called when a placement new constructor throws](#placement-delete-is-not-called-when-a-placement-new-constructor-throws)
- [Friend templates inside a class template](#friend-templates-inside-a-class-template)
- [`localeconv()` as seen from a program built with `-j`](#localeconv-as-seen-from-a-program-built-with--j)

### C++ — templates and overload resolution

- [Sized array types `T[N]` do not match templates](#sized-array-types-tn-do-not-match-templates)
- [Overload ranking is weak in general](#overload-ranking-is-weak-in-general)
- [Conversion operators to another specialization of the same class template disappear](#conversion-operators-to-another-specialization-of-the-same-class-template-disappear)
- [Member templates of a class template cannot be defined outside the class](#member-templates-of-a-class-template-cannot-be-defined-outside-the-class)
- [Remaining gaps in dependent name resolution](#remaining-gaps-in-dependent-name-resolution)
- [Merely examining candidates instantiates templates, and a failure is a hard error](#merely-examining-candidates-instantiates-templates-and-a-failure-is-a-hard-error)
- [No access check on copy-initialization](#no-access-check-on-copy-initialization)
- [The `.template` disambiguator cannot be used](#the-template-disambiguator-cannot-be-used)

### C++ — exception issues not yet confirmed

- [Throwing from an inline function crashes (configuration-dependent)](#throwing-from-an-inline-function-crashes-configuration-dependent)
- [An unnamed first parameter breaks overload resolution (configuration-dependent)](#an-unnamed-first-parameter-breaks-overload-resolution-configuration-dependent)
- [Adding a default argument to a template constructor corrupts values (configuration-dependent)](#adding-a-default-argument-to-a-template-constructor-corrupts-values-configuration-dependent)

### C++ — other

- [A template's static member became separate objects in a library and an exe (unconfirmed)](#a-templates-static-member-became-separate-objects-in-a-library-and-an-exe-unconfirmed)
- [A template's static member cannot be referenced from a global initializer](#a-templates-static-member-cannot-be-referenced-from-a-global-initializer)
- [Wide string literals are sometimes not placed on a 2-byte boundary](#wide-string-literals-are-sometimes-not-placed-on-a-2-byte-boundary)
- [`near` / `far` / `huge` are still reserved words](#near--far--huge-are-still-reserved-words)
- [`<stdlib.h>` makes `__min` / `__max` / `min` / `max` macros](#stdlibh-makes-__min--__max--min--max-macros)

### C library

- [The wide format directives `%s` `%c` `%[...]` do not convert to and from narrow](#the-wide-format-directives-s-c--do-not-convert-to-and-from-narrow)
- [`memset_s` has no implementation](#memset_s-has-no-implementation)
- [errno numbers are completely different from POSIX / MSVC](#errno-numbers-are-completely-different-from-posix--msvc)
- [The locale machinery is effectively for show](#the-locale-machinery-is-effectively-for-show)
- [`sqrt(-1.0)` returns 0.0](#sqrt-10-returns-00)

### Headers and tools

- [`<complex.h>` is a facade](#complexh-is-a-facade)
- [`<stdlib.h>` and others define only the `errno` macro](#stdlibh-and-others-define-only-the-errno-macro)
- [`wcl386` drops `.obj` files on the same command line (conditions unknown)](#wcl386-drops-obj-files-on-the-same-command-line-conditions-unknown)
- [Processing `<windows.h>` under a forced include can hang](#processing-windowsh-under-a-forced-include-can-hang)

### Language limitations (not bugs)

- [Features missing because the language level is C++03](#features-missing-because-the-language-level-is-c03)
- [No `__declspec(selectany)`](#no-__declspecselectany)
- [`__cplusplus` is 1](#__cplusplus-is-1)
- [No type-trait intrinsics and no `_Generic`](#no-type-trait-intrinsics-and-no-_generic)
- [No `__builtin_LINE` / `__builtin_FILE`](#no-__builtin_line--__builtin_file)
- [Evaluation order of `obj.method(f())`](#evaluation-order-of-objmethodf)

---

## What the fixes left behind

### Relational operators compared with zero under `-fpc`

**Confidence**: reproduced in minimal form

[007 in ccw_bugfix.md](ccw_bugfix.md#007-zero-comparisons-without-an-8087--fpc-look-at-the-sign-bit)
fixed only `==` and `!=`. Comparisons of `<` `<=` `>` `>=` against the constant 0
are still a single integer comparison as before, and give wrong answers for these values.

- Negative zero (`-0.0 < 0.0` is true, etc.)
- Very small subnormal `double` values (those whose upper 32 bits are all 0)

```c
/* wcc386 -zq -bt=nt -fpc */
volatile double nz = -0.0;
double d;  unsigned char sub[8] = { 1,0,0,0, 0,0,0,0 };  memcpy( &d, sub, 8 );

nz <  0.0   /* returns 1 (correct is 0) */
nz >= 0.0   /* returns 0 (correct is 1) */
d  >  0.0   /* returns 0 (correct is 1) */
```

A generalized fix that also covered the relational operators was tried, but it was withdrawn
because the code generator itself started crashing with the combination `-ox -fpc`.

**Workaround**: if you handle these values under `-fpc`, look at the bit pattern instead of comparing.
Or use the `-fpi` family (the default).

### Placement delete is not called when a placement new constructor throws

**Confidence**: reproduced in minimal form

[030 in ccw_bugfix.md](ccw_bugfix.md#030-placement-operator-delete-cannot-be-declared)
made it possible to **declare** a placement `operator delete`. However,
the compiler does not automatically call the matching placement delete when the constructor
in a placement `new` expression throws an exception.

```cpp
/* wpp386 -zq -bt=nt -xs */
#include <stdio.h>
#include <stddef.h>

struct my_nothrow_t { };
static const my_nothrow_t my_nothrow = my_nothrow_t();
static int placement_delete_calls = 0;

void *operator new( size_t n, const my_nothrow_t & ) throw();
void  operator delete( void *, const my_nothrow_t & ) throw();
void *operator new( size_t n, const my_nothrow_t & ) throw() { return operator new( n ); }
void  operator delete( void *p, const my_nothrow_t & ) throw()
{ ++placement_delete_calls; operator delete( p ); }

struct T { T() { throw 1; } };

int main()
{
    try { new (my_nothrow) T; } catch( int ) { printf( "caught\n" ); }
    printf( "placement delete calls = %d\n", placement_delete_calls );  /* prints 0 */
    return 0;
}
```

The leaked memory **cannot be freed explicitly afterwards**. When `new (my_nothrow) T`
ends with an exception, the pointer returned by the placement `operator new` cannot be obtained as the
value of the expression, and it is not kept anywhere on the caller's side. What 030 enabled
is the style of "pairing and calling `operator new` / `operator delete` yourself";
it does not make cleanup of a `new` expression work.

Also, the form using the standard `std::nothrow_t` cannot be tried here. The bundled C++ standard
library is incomplete, and even after reading `<new>`, `std::nothrow` is not found
(E926). You need to provide your own type as above.

**Workaround**: do not use a class whose constructor may throw as the target of a placement `new`
expression. If needed, do not use a `new` expression; separate allocation and construction and clean up
yourself. The pointer stays in your hands, so it can be freed in this form.

```cpp
inline void *operator new( size_t, void *p ) throw() { return p; }  /* our own, since <new> is unusable */

void *raw = operator new( sizeof( T ), my_nothrow );
try {
    new (raw) T;
} catch( ... ) {
    operator delete( raw, my_nothrow );   /* this one really is called */
    throw;
}
```

### Friend templates inside a class template

**Confidence**: reproduced in minimal form

[023 in ccw_bugfix.md](ccw_bugfix.md#023-friend-templates-defined-inside-a-class-cannot-be-used)
made "friend templates defined inside an ordinary class" compile, but
ones placed inside a **class template** still do not compile. The re-reading done at
instantiation is not given the bindings of the enclosing class.

```cpp
template <class C> struct Box {
    C v;
    template <class U> friend Box<U> wrap( U x ) { Box<U> b; b.v = x; return b; }
};
int main() { Box<int> b = wrap( 3 ); return b.v; }
/* Error! E029: symbol 'U' has not been declared
   Note!  N634: template function instantiation for 'wrap' was in: ... */
```

A friend template that does not touch the outer `C` (such as `template <class U> friend U twice( U )`)
compiles, so the cause is believed to be that the bindings of the enclosing class are not passed along.

**Workaround**: make it a free function template outside the class.

### `localeconv()` as seen from a program built with `-j`

**Confidence**: reproduced in minimal form

[034 in ccw_bugfix.md](ccw_bugfix.md#034-the-c-locales-lconv-members-are-not-char_max)
is a fix aimed at "programs built with the default configuration (`char` is unsigned)".
A program that makes `char` signed with `-j` now sees the same mismatch
as before. A single library cannot satisfy both in principle, so it
leans toward the default.

The measured values are as follows. The byte the library writes is `0xff` in both cases,
but because the signedness of `char` differs, the value read and `CHAR_MAX` disagree.

| Build | `CHAR_MAX` | `lc->frac_digits` read as is | `(unsigned char)lc->frac_digits` |
| --- | --- | --- | --- |
| Default (`char` is unsigned) | 255 | 255 | 255 |
| `-j` (`char` is signed) | 127 | **-1** | 255 |

**Workaround**: compare directly with neither `CHAR_MAX` nor `255`; convert to `unsigned char` first and
compare with `UCHAR_MAX` (= 255). Written this way it holds with or without `-j`.

```c
#include <limits.h>
struct lconv *lc = localeconv();

if( (unsigned char)lc->frac_digits == UCHAR_MAX ) { /* not set */ }
```

With `-j`, writing `lc->frac_digits == CHAR_MAX` (compared with 127) or
`lc->frac_digits == 255` (comparing -1 with 255) never matches.
Alternatively, do not rely on the unset members of `lconv`.

---

## C++ — templates and overload resolution

### Sized array types `T[N]` do not match templates

**Confidence**: reproduced in minimal form

**Symptom**
The form `T[N]` (an array type with an element count) is caught by neither partial specialization nor argument deduction.

For partial specialization, compilation itself succeeds, but the primary template is selected.

```cpp
#include <stdio.h>
template <class T>         struct X       { enum { v = 0 }; };   /* the primary template has 1 parameter */
template <class T, int N>  struct X<T[N]> { enum { v = 1 }; };
template <class T>         struct Y       { enum { v = 0 }; };
template <class T>         struct Y<T[]>  { enum { v = 1 }; };

int main() {
    printf( "%d\n", (int)X<char[4]>::v );   /* prints 0 (correct is 1) */
    printf( "%d\n", (int)Y<char[]>::v );    /* prints 1 (this one is correct) */
    return 0;
}
```

For argument deduction, the call is an error.

```cpp
template <class T, unsigned N> T *first( T (&a)[N] ) { return a; }
int main() { char buf[4]; return *first( buf ); }
/* Error! E189: overloaded function cannot be selected for arguments used in call
   Note!  N652: rejected function template: ?1 * first( ?1 (& )[1]) */
```

As shown, `T[]` **without** an element count does match, but `char[4]` and `char[]` are
different types, so it is no substitute.

**Impact**
None of the ways of receiving an array's element count through a template work.
The style of "catching only arrays with an overload that takes a pointer" also becomes ambiguous because of
the weak ranking described below.

**Why it is not fixed**
It would need to start by making the compiler's internal type representation hold "sized arrays"
as something template matching can work on, and a local fix could not reach that.

**Workaround**: do not receive the element count through a template; pass it as a separate argument.

### Overload ranking is weak in general

The compiler tends to diagnose as "ambiguous" (E227 / E293 / E904) candidates that the standard
would rank. In [ccw_bugfix.md](ccw_bugfix.md), 019 (cv qualification), 021 (the right operand's namespace) and
031 (default arguments and templates) could be fixed individually, but the following remain.
They are separate mechanisms, so they are described by symptom.

#### (a) Partial ordering between function templates

**Confidence**: reproduced in minimal form

A more specialized function template cannot beat a generic function template, and the call is ambiguous.

```cpp
template <class T> int f( T )   { return 1; }   /* generic */
template <class T> int f( T * ) { return 2; }   /* more specialized; the standard selects this one */
int main() { int i = 0; return f( &i ); }
/* Error! E227: overloaded function is ambiguous for arguments used in call
   Note!  N650: ambiguous function template: int f( int * )
   Note!  N650: ambiguous function template: int f( int * ) */
```

**Workaround**: do not rely on ordering; split into functions with different names distinguished by argument type.
If you really want the same name, move the implementation into a helper class template
and dispatch through its explicit specializations (the same form as (c) below).

```cpp
template <class T> struct FImpl        { static int go( T )   { return 1; } };
template <class T> struct FImpl<T *>   { static int go( T * ) { return 2; } };
template <class T> int f( T x ) { return FImpl<T>::go( x ); }
```

#### (b) Ranking a plain function against a function template

**Confidence**: no minimal form yet

A **plain function** written for a particular type may be ambiguous with a generic function template of the same name
(in the standard, the plain function wins when the conversion ranks are equal).
It was encountered as E227 in real code, but does not reproduce when cut down.
What 031 fixed was a different case in the same place, so how much remains has not been narrowed down.

**Workaround**: do not put an overload for a particular type side by side with a generic version of the same name.

#### (c) Partial specializations of class templates

**Confidence**: no minimal form yet

Writing the base case of a recursive metafunction as a partial specialization may give E904
(`partial template specialization for '...' ambiguous`).
It was encountered in real code, but could not be produced in minimal form.

**Workaround**: do not have two or more partial specializations of the same primary template. Flatten the branching
into the form "combine the tag into one non-type argument and dispatch through its **explicit** specializations".
C++03 has no `if constexpr`, so write the test with explicit specializations of a class template
as follows.

```cpp
/* instead of a row of partial specializations, explicitly specialize on one boolean */
template <bool B> struct Branch;
template <> struct Branch<true>  { template <class T> static int go( T ) { return 1; } };
template <> struct Branch<false> { template <class T> static int go( T ) { return 0; } };

template <class T> struct IsPtr      { enum { value = false }; };
template <class T> struct IsPtr<T *> { enum { value = true  }; };   /* only one partial specialization */

template <class T> int g( T x ) { return Branch< IsPtr<T>::value >::go( x ); }
```

#### (d) Dispatch through user-defined conversion operators

**Confidence**: no minimal form yet

Candidates that go through conversion operators may not be ranked against each other, giving E227.
This too has only been encountered in real code.

**Workaround**: do not dispatch between candidates by implicit conversion through a conversion operator. Call an explicit
conversion function first, then pass the result.

#### Why these are not fixed (common to (a)–(d))

They involve how the ranking mechanism itself is built, and could not be isolated: fixing one place
made something else ambiguous.

### Conversion operators to another specialization of the same class template disappear

**Confidence**: reproduced in minimal form

**Symptom**
An `operator X<A2,B2>()` written inside `X<A,B>` is regarded as "a conversion to itself"
and discarded.

```cpp
template <class A, class B> struct X {
    template <class C, class D> operator X<C,D>() const { return X<C,D>(); }
};
int main() { X<int,char> a; X<char,int> b = a; return 0; }
/* Error! E400: cannot convert right expression for initialization
   Note!  N630: source conversion type is 'X<int,char> (lvalue)'
   Note!  N631: target conversion type is 'X<char,int>' */
```

- Member template form … silently treated as nonexistent; using it gives E400.
  Writing `r.operator X<C,D>()` explicitly gives E375.
- Non-template form … warning W446 "cannot convert to own class or a base class"
  appears, which reveals what is going on.

If the target is a **different** class template it works, so the cause is that "a different specialization of the same
template" is not treated as a different type.

**Workaround**: use a converting constructor instead of a conversion operator. However, having a user-declared
constructor makes the class no longer an aggregate (`X x = {a, b};` can no longer be written),
so you have to choose one or the other.

### Member templates of a class template cannot be defined outside the class

**Confidence**: reproduced in minimal form

**Symptom**
A definition with two levels of template parameter lists is itself a syntax error.

```cpp
template<class T> struct Foo { template<class U> void test( U & ); };

template<class T>
template<class U>            /* Error! E121: syntax error */
void Foo<T>::test( U &u ) {}
```

Everything around it works, so it is easy to miss.

| Form | Works? |
| --- | --- |
| Member template defined **inside** the class template | Yes |
| Non-template member of a class template defined outside the class | Yes |
| Member template of an **ordinary class** defined outside the class | Yes |
| Member template of a class template defined outside the class | **E121** |

The same applies to static member templates and constructor templates.
This syntax exists in standard C++. What lacks it is **the grammar definition of the Watcom parser**,
which has no rule accepting two levels of template parameter lists. The compiler even has
a diagnostic for "templates cannot be nested",
but parsing fails before reaching it.

**Workaround**: define member templates **inside** the class template.

### Remaining gaps in dependent name resolution

In [ccw_bugfix.md](ccw_bugfix.md), 015 (`typename` in default arguments) and
018 (arguments containing unbound values) could be fixed, but the following two remain.
They are different in nature, so they are described separately.

#### (a) Nested dependent typedefs are not treated as types

**Confidence**: no minimal form yet

There was a case where a form such as `typedef typename helper<typename strip<T>::type>::type U;`, which feeds a dependent type
to another template and takes a type again, gave E157
(`left expression must be integral`). Splitting it into intermediate typedefs did not make it go away.
However, the following code, which extracts that form as is,
compiles with the current build, and the conditions under which it appeared in real code have not been narrowed down.

```cpp
template <class T> struct strip     { typedef T type; };
template <class T> struct strip<T&> { typedef T type; };
template <class T> struct helper    { typedef T *type; };
template <class T> struct User {
    typedef typename helper<typename strip<T>::type>::type U;   /* this compiles */
    U p;
};
```

**Workaround**: make the nesting of dependent names shallower (put `typedef typename strip<T>::type S;`
first, and write `typename helper<S>::type` one level at a time). As noted above, there was a case where
intermediate typedefs did not help, so there is no guarantee this works.

#### (b) Non-type members cannot be read in a function template's return type

**Confidence**: reproduced in minimal form

Writing a dependent non-type member such as `X<T>::value` in the return type (or a parameter type)
gives E029.

```cpp
template <int N>   struct Sel { typedef int type; };
template <class T> struct X   { enum { value = 3 }; };
template <class T> typename Sel<X<T>::value>::type g( T ) { return 1; }
int main() { return g( 1 ); }
/* Error! E029: symbol 'value' has not been declared
   Error! E189: overloaded function cannot be selected for arguments used in call */
```

Writing the same expression in the type of a default argument also gives E029, and the compiler may then
terminate abnormally.

**Workaround**: move the reading of the non-type member out of the function template and confine it inside a class
template. The following form compiles (measured).

```cpp
template <class T> struct GRet { typedef typename Sel<X<T>::value>::type type; };
template <class T> typename GRet<T>::type g( T ) { return 1; }
```

### Merely examining candidates instantiates templates, and a failure is a hard error

**Confidence**: reproduced in minimal form

**Symptom**
Templates are instantiated while overload candidates are being examined, and if that instantiation
fails, it is a hard error on the spot. In other words, so-called SFINAE (a candidate whose substitution fails
silently drops out) does not work in many situations.

The result depends on where the substitution failure is placed. Using the same gate
(`not_bool<bool>` has no `type`), in a form where **another candidate always survives**,
the measurements were as follows.

| Position of the gate | When a candidate survives | When no candidates remain |
| --- | --- | --- |
| Parameter type | Silently drops out, another candidate is selected (as the standard says) | **The compiler terminates abnormally** |
| Return type | Does not drop out; **compile error E336** | E336 + E189 |

**(1) Placed in a parameter type — silently drops out**

```cpp
#include <stdio.h>
template <class T> struct not_bool       { typedef T type; };
template <>        struct not_bool<bool> { };                   /* no type */

template <class T> int pick( T, typename not_bool<T>::type * = 0 ) { return 1; }
int pick( long ) { return 2; }        /* needs a conversion from bool, so it ranks lower */

int main() {
    printf( "%d\n", pick( 5 ) );      /* 1 : the template is selected */
    printf( "%d\n", pick( true ) );   /* 2 : the result of the template silently dropping out */
    return 0;
}
```

`pick( long )` ranks lower because it needs a conversion, so as long as the template is alive as a candidate,
it is always selected. Since 2 is still printed, you can tell that dropping out due to substitution failure
is happening.

However, if no candidate at all survives in this form, `wpp386` terminates abnormally
(the same with the build before the fixes).

```cpp
template <class T> struct not_bool       { typedef T type; };
template <>        struct not_bool<bool> { };
template <class T> int pick( T, typename not_bool<T>::type * = 0 ) { return 1; }
int main() { return pick( true ); }   /* Segmentation fault (no diagnostic) */
```

**(2) Placed in the return type — does not drop out**

```cpp
#include <stdio.h>
template <class T> struct not_bool       { typedef T type; };
template <>        struct not_bool<bool> { };

template <class T> typename not_bool<T>::type gcd( T m, T n ) { return m < n ? m : n; }
int gcd( bool, bool ) { return 99; }   /* a candidate that should survive as an exact match */

int main() { printf( "%d\n", gcd( true, false ) ); return 0; }
/* Error! E336: declaration specifiers are required to declare 'gcd' */
```

There is an exact match `int gcd( bool, bool )`, so according to the standard 99 should be printed.
In practice the substitution failure on the template side is an error on the spot, and compilation stops.
So "rejecting the candidate with an error" means **a diagnostic is issued regardless of whether other candidates exist**,
and it cannot be used as SFINAE. Conversely, it reliably works for the purpose of
"making it an error to call with this type".

**Workaround**: limit code that assumes "a candidate whose substitution fails silently drops out" to
gates placed in parameter types, and only when at least one candidate that always survives is provided.
Do not use return-type gates.

### No access check on copy-initialization

**Confidence**: reproduced in minimal form

**Symptom**
The standard C++03 way to forbid copying a class is to "declare the copy constructor private
but not define it". An accidental copy then becomes a compile error;
that is the trick.

```cpp
class Holder {
    int *p_;
    Holder( Holder & );                  /* private: declared only, not defined */
    Holder &operator=( Holder & );
public:
    explicit Holder( int *p ) : p_( p ) {}
    ~Holder() { delete p_; }
    int get() const { return p_ ? *p_ : -1; }
};
```

However, of the 4 forms tried next, **only direct initialization produced a diagnostic**.
The other 3 pass through (no forms other than these were tried).

```cpp
/* continues the Holder above; builds as is */
void take( Holder v );

Holder make()
{
    Holder t( new int( 1 ) );
    return t;           /* return by value : passes */
}

int main()
{
    Holder h( new int( 1 ) );

    Holder a( h );      /* direct init     : correctly stops with E148 */
    Holder b = h;       /* copy init       : passes */
    take( h );          /* pass by value   : passes */
    return h.get();
}
```

The ones that pass through fail at link time, because the copy constructor has **no definition**.

```
Error! E2028: Holder::Holder( Holder & ) is an undefined reference
```

The measurements (official build) were as follows.

| Form | Result |
| --- | --- |
| `Holder a( h );` (direct initialization) | `E148: access to private member 'Holder::Holder' is not allowed` |
| `Holder b = h;` (copy initialization) | No diagnostic → E2028 at link |
| `return t;` (return by value) | No diagnostic → E2028 at link |
| `take( h );` (pass by value) | No diagnostic → E2028 at link |

**Why it is a problem**
"A copy happens here", which should be known at compile time, is not known until link time.
Moreover the linker message only says "the copy constructor is undefined" and
**does not show where the copy happened**. Even if a type meant to be non-copyable is actually passed
around by value, you cannot trace it from where the error is reported.

**Workaround**: when E2028 appears, look for places that pass that type by value (initialization with `=`,
return by value, pass by value). If you rewrite them in the `Holder a( h );` form (direct initialization),
they show up as compile errors on the spot.

### The `.template` disambiguator cannot be used

**Confidence**: reproduced in minimal form

**Symptom**
`obj.template f<int>()` on a dependent name gives E929.

```cpp
struct Obj { template <class T> T f() { return T(); } };
template <class U> int use( U &o ) { return o.template f<int>(); }
int main() { Obj o; return use( o ); }
/* Error! E929: syntax error: token 'template', but expected: 'id-expression' */
```

`o.f<int>()` without the disambiguator compiles with Watcom, but standard-conforming
compilers reject that spelling. In other words, **no single token sequence can satisfy both Watcom and
standard-conforming implementations**.

**Workaround**: switch the spelling with conditional compilation. One source is enough.

```cpp
#ifdef __WATCOMC__
#define TPL_KW                  /* cannot be written with Watcom */
#else
#define TPL_KW template
#endif

template <class U> int use( U &o ) { return o.TPL_KW f<int>(); }
```

If you can push the call out to a place where the type is fixed to a non-dependent one, `.template`
becomes unnecessary in the first place, so that also works around it. However, inserting a wrapper function that is still
a template does not help, because `o` inside it is still a dependent name.

---

## C++ — exception issues not yet confirmed

[025 in ccw_bugfix.md](ccw_bugfix.md#025-arrays-of-objects-with-destructors-corrupt-the-stack-under--xs)
fixed the core of the "crashes depending on layout" bugs around the exception state tables.
However, the following 3 have **no minimal form yet**, and it has not been possible to confirm
whether the 025 fix resolved them. Read them only as a reference when you meet similar symptoms
in real code.

### Throwing from an inline function crashes (configuration-dependent)

**Confidence**: no minimal form yet

**Symptom**
When a constructor defined as `inline` outside the class does a `throw`, an access violation occurs
at the moment of throwing. `catch (...)` does not catch it either (things are already broken before
unwinding). Making the same body non-inline works, and throwing directly from `main` also works.

It is believed to belong to the same family as 025, but it is unconfirmed because it stops reproducing when cut down.

**Workaround**: do not make small functions that throw inline (put them in a separate translation unit).
If you newly add a throw of a `std::exception` derivative to an inline function and configuration-dependent breakage
appears, first try moving the throw out into a non-inline helper.

### An unnamed first parameter breaks overload resolution (configuration-dependent)

**Confidence**: no minimal form yet

**Symptom**
When an overload set of "function templates whose first parameter is fixed and the rest are deduced"
is made as members of a class template, **only when the first parameter has no name**,
depending on the translation unit, it becomes E189, or it compiles and then crashes at run time.

**Workaround**: always give the fixed first parameter a name (if unused, write
`(void)h;`).

### Adding a default argument to a template constructor corrupts values (configuration-dependent)

**Confidence**: no minimal form yet

**Symptom**
There was a case where adding a substitution-failure gate
(a default argument such as `typename gate<T>::type * = 0`) to a constructor template meant that
**it compiled, but the value of the constructed object was garbage**. All the type checks
pass, so it looks like "the types are right but only the numbers are wrong". In another configuration it may be E189.

**Workaround**: change the design so the constructor is not a template. If you add a gate,
measure the values to confirm.

---

## C++ — other

### A template's static member became separate objects in a library and an exe (unconfirmed)

**Confidence**: no minimal form yet

**Symptom (seen in real code before the fixes)**
A static data member of a class template became **separate objects in a translation unit inside a
prebuilt library (.lib) and in a translation unit on the exe side**.
It surfaced in an id object of the "assign a serial number on first access" kind, as the numbers
on the registering side and the referencing side getting out of step.

**Current state**
[029 in ccw_bugfix.md](ccw_bugfix.md#029-a-class-templates-static-member-is-initialized-twice)
fixed the problem "the initializer runs once per translation unit", which explains part of the same symptom.
On top of that, when a form that crosses a .lib was extracted and checked,
**it was correctly merged into one both with the fixed build and with the build before the fixes**.

```cpp
/* id.h : included by both the library side and the exe side */
template <class T> struct Id {
    static int next;
    static int get() { return next++; }
};
template <class T> int Id<T>::next = 100;
```

Calling `Id<int>::get()` in a translation unit on the library side, packing it into a .lib with `wlib`, and then
calling `Id<int>::get()` in a translation unit on the exe side, the serial numbers continued 100 → 101, and
the value of `&Id<int>::next` also matched on both sides.

So **it has not been confirmed as a bug that still remains**. Since no minimal form exists,
it is unknown whether the symptom seen in real code went away with 029, or whether another path remains.

**Workaround**: to be safe, do not put state shared across libraries in a static member of a template.

### A template's static member cannot be referenced from a global initializer

**Confidence**: no minimal form yet

**Symptom**
In some configurations a form such as `static Sink &out = X<...>::member;` gives
`function templates can only name functions`.
It has not been reproduced in minimal form.

**Workaround**: make it a function that returns a static inside the function, and access it through that.

### Wide string literals are sometimes not placed on a 2-byte boundary

**Confidence**: no minimal form yet (depends on the link configuration)

**Symptom**
`L"abc"` is sometimes placed at an **odd address**, and a `wchar_t*` pointing to it does not
satisfy an alignment of 2. It depends on the link configuration; measurements showed an even address in a standalone build
and an odd one in a full build.

On x86 the access itself works, so the practical damage is limited, but code that checks or
assumes alignment breaks.

**Workaround**: do not assume alignment for pointers into wide literals.

### `near` / `far` / `huge` are still reserved words

**Confidence**: reproduced in minimal form

The DOS-era memory model modifiers remain reserved words of the compiler. Even without
a single include, the following declarations are syntax errors (the same for C and C++).

```cpp
bool near( double, double );      /* Error! E121: syntax error         (wpp386) */
int  near( double, double );      /* Error! E1009: Expecting ')' ...   (wcc386) */
```

**Workaround**: with `-za`, which turns off extensions, these become ordinary identifiers again (measured).
Both of the above compile when `-za` is added. However, `-za` also disables Watcom extensions such as
`__declspec` and `__int64`, so it cannot be used in translation units
that read Win32 headers. If you cannot switch, avoid these names.

### `<stdlib.h>` makes `__min` / `__max` / `min` / `max` macros

**Confidence**: reproduced in minimal form

This one is about a header, not the compiler. Nothing happens if you do not include it, so
the conditions differ from reserved words such as `near`.

```c
/* rel/h/stdlib.h (in C++, only __min / __max, via <cstdlib>) */
#ifndef __max
#define __max(a,b)  (((a) > (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a,b)  (((a) > (b)) ? (a) : (b))
#endif
/* __min / min have the same form */
```

After `<stdlib.h>` has been read (directly or indirectly), declaring or using these names as functions or members
breaks because of macro expansion.

```c
#include <stdlib.h>
int __min( int, int );     /* Error! E1009 (C) / E121 (C++) : result of macro expansion */
```

Which ones are defined depends on the language mode (measured).

| Name | C default | C `-za` | C++ default | C++ `-za` |
| --- | --- | --- | --- | --- |
| `min` / `max` | Defined | Not defined | Not defined | Not defined |
| `__min` / `__max` | Defined | Not defined | Defined | Not defined |

In particular, reading `<stdlib.h>` in C brings in even the unqualified `min` / `max`.

**Workaround**: after reading `<stdlib.h>`, do `#undef min` / `#undef max` /
`#undef __min` / `#undef __max` (this compiles, measured). If only at the call site,
wrapping in parentheses like `(min)( a, b )` also stops macro expansion.

---

## C library

### The wide format directives `%s` `%c` `%[...]` do not convert to and from narrow

**Confidence**: reproduced in minimal form

**Symptom**
C99 specifies conversion in both directions, "narrow arguments to wide formats and wide arguments to narrow formats",
but the storage units are copied as they are.

```c
wchar_t w[8];  char n[8];

swprintf( w, 8, L"%s", "bc" );          /* w[0] == 0x6362, w[1] == 0x0000 */
swscanf( L"abcdefgh", L"%5s", n );      /* n = 61 00 62 00 63 00 64 00    */
sprintf( n, "%ls", L"bc" );             /* this one is correct: "bc"      */
```

**Only** `%ls` in `sprintf` (the wide → narrow direction) **is correct**, so if you only test
that one, you will miss it.

The narrower gaps (`%a` / hexadecimal floating-point / `%l[...]`) were fixed in
[035 in ccw_bugfix.md](ccw_bugfix.md#035-scanf-cannot-read-hexadecimal-floats-or-wide-scansets).
What remains is only this matter of "the direction of conversion".

**Why it is not fixed**
MSVC behaves the same way, so this appears to be a design decision intended for compatibility.
Fixing it would break existing code written to match this behavior.

**Workaround**: do not pass narrow arguments to wide formats (or the reverse). Format in narrow, and
**leave the conversion to `mbsrtowcs` / `mbrtowc`, not to the format functions**. These were
fixed in [032 and 033 in ccw_bugfix.md](ccw_bugfix.md), and convert multibyte characters
correctly as well.

```c
char buf[64];  wchar_t wbuf[64];  const char *p;  mbstate_t st;

sprintf( buf, "%s %d", name, n );          /* format on the narrow side */
p = buf;
memset( &st, 0, sizeof st );
mbsrtowcs( wbuf, &p, 64, &st );            /* convert here */
```

Casting one byte at a time, as in `(wchar_t)buf[i]`, is only correct within the ASCII range.
Do not use it if the text may contain multibyte characters.

### `memset_s` has no implementation

**Confidence**: reproduced in minimal form

**Symptom**
`__STDC_LIB_EXT1__` is defined as 200509L (= it claims Annex K), yet
`memset_s` alone has no declaration in `<string.h>` and no implementation in the CRT.
The Annex K block of `<string.h>` does list `memcpy_s` / `memmove_s` / `strcpy_s` and others,
and these can actually be linked. `memset_s` is the one missing.

```c
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
int main( void ) { char b[8]; memset_s( b, sizeof b, 0, sizeof b ); return 0; }
```

- **C (`wcc386`, both default and `-za99`)**: there is no declaration, so it is implicitly declared, and
  `Warning! W131: No prototype found for function 'memset_s'` is issued.
  Compilation does not stop there, and at link time it becomes
  `Error! E2028: memset_s_ is an undefined reference`.
- **C++ (`wpp386`)**: there are no implicit declarations, so it is immediately
  `Error! E029: symbol 'memset_s' has not been declared`.

So getting as far as E2028 happens only in C, as a result of implicit declarations being allowed.

**Workaround**: write it yourself. However, the Annex K guarantee of "not being removed by optimization" is
hard to obtain in your own implementation, so it needs to be written through `volatile`.

Note that the Annex K block of `<string.h>` is not enabled unless
`__STDC_WANT_LIB_EXT1__` is defined as 1 before the include
(this is standard behavior).

### errno numbers are completely different from POSIX / MSVC

**Confidence**: reproduced in minimal form

**Symptom**
`ENOENT` is **1**, `EPERM` is **28**, `EINVAL` is **9**, `EACCES` is **6**,
and so on; the numbers do not match other implementations. They only go up to `EILSEQ` (40), and
`EADDRINUSE`, `ETIMEDOUT` and others do not exist.

**Why it is not fixed**
The numbers are part of the ABI itself; changing them would make them disagree with existing binaries and libraries.

Measured values (`-bt=nt`): `ENOENT=1`, `EPERM=28`, `EINVAL=9`, `EACCES=6`,
`EILSEQ=40`. `ETIMEDOUT` is not defined.

**Workaround**: never hard-code the numbers in source; always use the `E*` macros.

**Note when you `#define` a missing constant yourself**: that is a measure
"**only to get it to compile**", not a functional substitute.

- Neither the CRT nor the OS API will start setting `errno` to that value.
  Reading `errno` and comparing it with your own constant will never match.
- `strerror` / `perror` do not know that value either, so they will not return a meaningful string.

Therefore you need to decide yourself where the numbers come from and where they are converted. When handling Win32
errors, take the value from `GetLastError()`, carry it in a variable separate from `errno`,
and classify it through your own mapping table right after the API call (= where the origin is known).
Avoid writing your own values back into `errno`, because the CRT overwrites the same `errno`.

### The locale machinery is effectively for show

**Confidence**: reproduced in minimal form

`setlocale` accepts only `"C"` and `""`, and none of the CRT internals
(`ctype`, `printf`, `strftime`) look at the locale setting.

```c
setlocale( LC_ALL, "C" )       /* -> "C"          */
setlocale( LC_ALL, "" )        /* -> "" (empty string) */
setlocale( LC_ALL, "ja_JP" )   /* -> NULL         */
```

**Workaround**: do not count on locale-dependent formatting or character classification.

### `sqrt(-1.0)` returns 0.0

**Confidence**: reproduced in minimal form

[040 in ccw_bugfix.md](ccw_bugfix.md#040-math-function-errors-do-not-show-up-in-errno)
made `errno` get `EDOM`, but **the return value itself is still 0.0**
(not even NaN). Measured, `sqrt(-1.0)` gives `0` and `errno` is
`13` (= `EDOM` in this implementation). The return value outside the domain is implementation-defined, so it is
not a standard violation, and changing it would change existing behavior, so it has not been touched.

**Workaround**: look at `errno`, not the return value. Or check the argument before calling.

---

## Headers and tools

### `<complex.h>` is a facade

**Confidence**: reproduced in minimal form

The header has more than 400 lines, but what is actually usable goes only as far as the type declarations.
It needs `-za99` (C99 mode). Without it, it stops with
`Error! E1091: complex.h is for use with C++ or C99`.

The measurements with `-za99` are as follows.

| What was written | Result |
| --- | --- |
| `double _Complex z;` / `z = 1.0;` / `z = z + z;` | Compiles |
| `I` (imaginary unit) | `Error! E1060: Invalid type` |
| Calls such as `creal( z )` / `cabs( z )` | **`wcc386` terminates abnormally** (the same with the build before the fixes) |

`I` does not work because `<complex.h>` has `#define I _Imaginary_I`, and
the compiler has no `_Imaginary` type. `creal` / `cabs` and others have no implementation in the CRT
(`clib3r.lib`) either.

[008 in ccw_bugfix.md](ccw_bugfix.md#008-fenvh-is-empty-in-the-default-c-mode)
made `<fenv.h>` usable, but `<complex.h>` needs both adding `_Imaginary`
and fixing the compiler's abnormal termination, so it has not been
touched.

**Workaround**: provide your own struct of real and imaginary parts for complex numbers.

### `<stdlib.h>` and others define only the `errno` macro

**Confidence**: reproduced in minimal form

**Symptom**
Even if `errno` is already defined as a macro, that does not mean `<errno.h>` has been read, and
the constants `EDOM` to `EILSEQ` are not available.

```c
#include <stdlib.h>
#ifndef errno
#include <errno.h>       /* not reached, so EDOM etc. stay undefined */
#endif
int main( void ) { return EDOM; }
/* Error! E1011: Symbol 'EDOM' has not been declared */
```

**Workaround**: do not assume "if `errno` is defined, `<errno.h>` has been read".
If needed, always include `<errno.h>`.

### `wcl386` drops `.obj` files on the same command line (conditions unknown)

**Confidence**: no minimal form yet

**Symptom (seen in a real build)**
In the form `wcl386 a.cpp b.obj`, there were link errors with symbols in `b.obj` left undefined.

**What was checked**
With the configuration above (Windows 10 x64 host, `-bt=nt -l=nt`), a minimal form was made in which `a.cpp` calls
a function in `b.obj` built from `b.cpp`, and the following 4 variants were tried;
**all of them linked correctly and ran**.

| Command line | Result |
| --- | --- |
| `wcl386 a.cpp b.obj -bt=nt -l=nt` | Works |
| `wcl386 b.obj a.cpp -bt=nt -l=nt` (order swapped) | Works |
| `wcl386 a.cpp b.obj -bt=nt -l=nt -fe=t.exe` | Works |
| `wcl386 a.cpp sub/b.obj -bt=nt -l=nt -fe=t.exe` (different directory) | Works |

So it has not been identified which combination of options makes it fail. The command line used when
it was encountered in real code was not kept, so the conditions for reproducing it remain unknown.

**Workaround**: split compiling and linking into two steps with `-c`, and pass `.obj` files directly to `wlink`.
In this form, `wcl386`'s command-line interpretation is not involved.

### Processing `<windows.h>` under a forced include can hang

**Confidence**: no minimal form yet

**Symptom**
When `<windows.h>` is processed while a forced include via `-fi=` is in use,
the preprocessor may stop. It is a hang rather than an error, so
it cannot be put into automated tests. The conditions for reproducing it have not been narrowed down.

**Workaround**: do not combine `-fi=` with `<windows.h>`. If you work around it by declaring the Win32 API
yourself, watch out for the issue in
[017 in ccw_bugfix.md](ccw_bugfix.md#017-redeclaring-an-extern-c-function-is-rejected-as-a-linkage-mismatch)
(APIs whose return value is a function pointer).

---

## Language limitations (not bugs)

These are things that are "missing", not bugs. They are not targets for fixing, so there is no confidence label,
but everything in this section was actually checked with the configuration at the top.

### Features missing because the language level is C++03

| Missing | What you can do instead |
| --- | --- |
| Variadic templates | Expand fixed argument counts 0 to N with macros |
| Rvalue references | None |
| Lambdas | Expand into function objects |
| `enum class` | None. Substitute an `enum` nested in a `struct` |
| `auto` / `constexpr` / `decltype` | None |
| Reference collapsing | None |
| Full SFINAE | See "Merely examining candidates..." above |

### No `__declspec(selectany)`

This is not a C++03 language feature but an MSVC implementation extension (it is a separate matter from the table above,
so it is split out). Watcom does not have it; writing it gives
`Error! E722: __declspec( 'selectany' ) is not supported`.

MSVC uses `selectany` to make a namespace-scope definition placed in a header
"visible from multiple translation units, with a single instance". Nothing within C++03
replaces this directly, so **how to write it depends on what you want to preserve**.

| What to preserve | How to write it |
| --- | --- |
| That it links (the number of instances does not matter) | `static const` in the header. Each translation unit gets a separate instance |
| A single instance, with the same address in all translation units | Make it an `inline` function that returns a `static` inside the function |
| Sharing modifiable state | Same as above (`inline` function + `static` inside the function) |

`static const` has internal linkage, so a copy per translation unit is in fact guaranteed.
It cannot be used if you need identical addresses or shared state. In that case use the following form
(measured: the address matches even when called from different translation units).

```cpp
/* k.h */
struct Big { int v; };
inline const Big &k() { static const Big b = { 5 }; return b; }
```

### `__cplusplus` is 1

The standard requires 199711L or higher even for C++98, but this implementation gives **1**
(the customary value from before ISO standardization). Gates such as `#if __cplusplus >= 199711L` are also
false.

### No type-trait intrinsics and no `_Generic`

`__is_enum` `__is_class` `__is_union` `__is_empty` `__is_polymorphic`
`__is_base_of` `__underlying_type` are all syntax errors.

C11 `_Generic` cannot be used either. This is not "because it was tried in C99 mode".
`wcc386`'s `-zastd=` accepts `c11` / `c17` / `c23` in addition to `c89` / `c99`
(`checkSTD` in `bld/cc/c/coptions.c`), so it can be tried with C11 specified.

```c
int main( void ) { int x = 0; return _Generic( x, int: 1, default: 0 ); }
```

Even when this is compiled with `-zastd=c11`, `_Generic` is not treated as a reserved word and is parsed
as an ordinary function call.

```
Warning! W131: No prototype found for function '_Generic'
Error!   E1063: Missing operand
Error!   E1009: Expecting ')' but found 'int'
```

The result was the same with the default (extensions enabled) and with `-za99`. In other words, **it is not a matter of
choosing a mode; the syntax itself is not implemented**.

As clues for inspecting types, here are two properties of this implementation.

- The empty base optimization works (giving a class an empty base does not increase its size).
- An enum has the **smallest size** that fits its values (`enum { A = 1 }` is 1 byte).
  Techniques that determine the nature of a type from the type it promotes to cannot be used.

### No `__builtin_LINE` / `__builtin_FILE`

The call site cannot be captured automatically.

**Workaround**: pass `__LINE__` / `__FILE__` explicitly through a macro.

### Evaluation order of `obj.method(f())`

In C++03, whether the object being called or the arguments are evaluated first is unspecified.
Watcom evaluates **the arguments first**, and the object-side expression after that.

```cpp
#include <stdio.h>
struct Obj { int m( int ) { return 0; } };
Obj o;
Obj &obj() { printf( "object\n" ); return o; }
int   arg() { printf( "argument\n" ); return 0; }
int main() { obj().m( arg() ); return 0; }
/* printed in the order argument -> object; the same with -od / -ox */
```

Therefore, code such as `v[0].get( f() )`, where **the object-side expression is invalidated by a side effect of `f()`**,
gives different results from implementations that fix the object side first (MSVC, etc.).
Watcom computes `&v[0]` in the state after `f()`, so it
gets the new instance after reallocation. Conversely, code written for implementations that evaluate the object side first
changes behavior here when brought over.

It is not a bug according to the standard, but it is a difference that is easy to trip over when porting.

**Workaround**: do not put side effects in either expression. If needed, take both the object and the arguments
into variables first, then call.

---

## How reliable this list is

- The **Confidence** line right after each item's heading shows how strongly that item is backed up.
  - **Reproduced in minimal form** … confirmed that building the code shown in the text with the configuration at the top
    always shows it (the verification sources for this list are not included in
    [test/](test/); the code in the text is itself the minimal form).
  - **No minimal form yet** … encountered in real code, but disappears when
    cut down. Neither the cause nor whether it has been fixed could be determined.
    Treat it only as a reference for what the symptom looks like.
- The baseline is master `39349919cd52aa0fb37b896c79b1331f1dc00b7e` with
  the fixes from [ccw_bugfix.md](ccw_bugfix.md) applied. In a build without the fixes,
  the 40 items in ccw_bugfix.md also remain as they are.
- Places marked "the same with the build before the fixes" were checked to give the same result with a build of the same source
  without the fixes (2026-08-31 build).
