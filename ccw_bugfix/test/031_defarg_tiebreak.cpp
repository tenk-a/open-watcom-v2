/* 031 - a plain function against a template, when a default argument is left off
 *
 * When two candidates match equally well, the plain function wins over the
 * template.  Leaving off a trailing default argument must not change that,
 * otherwise the call is reported ambiguous.
 */
#include <stdio.h>

static int picked;

static void ftest( char, bool &b, bool a = true ) { picked = 1; b = a; }
template <class U>
static void ftest( char, U &u, bool a = true )    { picked = 2; u = U( a ); }

template <class T>
struct Foo {
    void test( char, bool &b, bool a = true )     { picked = 1; b = a; }
    template <class U>
    void test( char, U &u, bool a = true )        { picked = 2; u = U( a ); }
};

static int bad;

static void chk( const char *what, int got, int want )
{
    if( got != want ) {
        printf( "BROKEN: %-34s -> %d (want %d)\n", what, got, want );
        bad = 1;
    }
}

int main()
{
    bool     sw = false;
    long     lv = 0;
    Foo<int> f;

    picked = 0; ftest( 'C', sw, false );
    chk( "free, all arguments given", picked, 1 );

    picked = 0; sw = false; ftest( 'C', sw );
    chk( "free, default argument left off", picked, 1 );
    chk( "free, the default was applied", sw ? 1 : 0, 1 );

    picked = 0; ftest( 'C', lv );
    chk( "free, only the template matches", picked, 2 );

    picked = 0; sw = false; f.test( 'C', sw );
    chk( "member, default argument left off", picked, 1 );

    picked = 0; f.test( 'C', lv );
    chk( "member, only the template matches", picked, 2 );

    if( !bad )
        printf( "ok: the plain function still wins\n" );
    return bad;
}
