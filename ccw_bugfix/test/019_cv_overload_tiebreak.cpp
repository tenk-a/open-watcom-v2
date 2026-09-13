/* 019 - two overloads that differ only in cv-qualifiers
 *
 * int* converts to both const void* and const volatile void*.  Neither
 * conversion is "better" in the coarse sense, but one adds a subset of the
 * other's qualifiers, and that is the one to pick.  Without the rule the
 * call is reported ambiguous, so the two overloads cannot coexist -- which
 * is what an output stream that accepts volatile pointers needs.
 */
#include <stdio.h>

static int picked;

static void take( const void * )          { picked = 1; }
static void take( const volatile void * ) { picked = 2; }

struct Sink {
    int last;
    Sink() : last( 0 ) {}
    Sink &operator<<( const void * )          { last = 1; return *this; }
    Sink &operator<<( const volatile void * ) { last = 2; return *this; }
};

static int bad;

static void chk( const char *what, int got, int want )
{
    if( got != want ) {
        printf( "BROKEN: %-28s -> %d (want %d)\n", what, got, want );
        bad = 1;
    }
}

int main()
{
    int                   i = 0;
    int                  *p  = &i;
    volatile int         *vp = &i;
    const int            *cp = &i;
    Sink                  s;

    picked = 0; take( p );  chk( "take(int*)",          picked, 1 );
    picked = 0; take( cp ); chk( "take(const int*)",    picked, 1 );
    picked = 0; take( vp ); chk( "take(volatile int*)", picked, 2 );

    s << p;  chk( "sink << int*",          s.last, 1 );
    s << vp; chk( "sink << volatile int*", s.last, 2 );

    if( !bad )
        printf( "ok: the smaller qualifier set wins\n" );
    return bad;
}
