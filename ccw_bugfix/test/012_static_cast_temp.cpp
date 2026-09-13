/* 012 - the temporary made by static_cast to a class type
 *
 * static_cast<C>(x) builds a temporary through C's converting constructor.
 * That temporary has to be destroyed at the end of the full expression, the
 * same as the one the equivalent C(x) spelling makes -- otherwise a loop
 * doing it leaks one object per turn.
 */
#include <stdio.h>

struct C {
    static int live;
    int v;
    C() : v( 0 )                { ++live; }
    explicit C( int x ) : v( x ){ ++live; }
    C( const C &o ) : v( o.v )  { ++live; }
    C &operator=( const C &o )  { v = o.v; return *this; }
    ~C()                        { --live; }
};
int C::live = 0;

static void sink( const C & ) {}

static int bad = 0;

static void chk( const char *what, int delta )
{
    if( delta != 0 ) {
        printf( "BROKEN: %-30s leaked %d object(s)\n", what, delta );
        bad = 1;
    }
}

int main()
{
    {
        C   src( 1 );
        int before = C::live;
        for( int i = 0; i < 3; ++i )
            sink( static_cast<C>( src ) );
        chk( "sink(static_cast<C>(src))", C::live - before );
    }
    {
        C   src( 1 );
        int before = C::live;
        for( int i = 0; i < 3; ++i )
            sink( C( src ) );                       /* control */
        chk( "sink(C(src))", C::live - before );
    }
    {
        C   src( 2 ), dst;
        int before = C::live;
        for( int i = 0; i < 3; ++i )
            dst = static_cast<C>( src );
        chk( "dst = static_cast<C>(src)", C::live - before );
    }
    {
        C   src( 3 );
        int before = C::live;
        for( int i = 0; i < 3; ++i )
            sink( static_cast<C>( 7 ) );            /* from an int */
        chk( "sink(static_cast<C>(7))", C::live - before );
        (void)src;
    }

    if( !bad )
        printf( "ok: the cast temporaries are destroyed\n" );
    return bad;
}
