/* 007 - comparing a float or a double against zero without an 8087 (-fpc)
 *
 * Without a coprocessor a comparison against the constant 0.0 is reduced to
 * an integer comparison.  Two values make that reduction visible: a negative
 * zero (equal to zero, but with the sign bit set) and a double so small that
 * its high 32 bits are all zero while the low half is not (not zero at all).
 */
#include <stdio.h>
#include <string.h>

static int bad = 0;

static void chk( const char *what, int got, int want )
{
    if( got != want ) {
        printf( "BROKEN: %-26s -> %d (want %d)\n", what, got, want );
        bad = 1;
    }
}

static double bits( unsigned long long u )
{
    double d;
    memcpy( &d, &u, 8 );
    return d;
}

int main( void )
{
    volatile double nz  = bits( 0x8000000000000000ULL );   /* -0.0 */
    volatile double lo  = bits( 0x0000000000000001ULL );   /* smallest subnormal */
    volatile double nlo = bits( 0x8000000000000001ULL );   /* and its negative */
    volatile float  nzf;
    unsigned long   uf = 0x80000000UL;

    memcpy( (void *)&nzf, &uf, 4 );

    chk( "-0.0 == 0.0",            nz == 0.0, 1 );
    chk( "-0.0 != 0.0",            nz != 0.0, 0 );
    chk( "!(-0.0)",                !nz,       1 );
    chk( "-0.0f == 0.0f",          nzf == 0.0f, 1 );
    chk( "-0.0f != 0.0f",          nzf != 0.0f, 0 );

    chk( "denorm_min == 0.0",      lo == 0.0, 0 );
    chk( "denorm_min != 0.0",      lo != 0.0, 1 );
    chk( "if( denorm_min )",       lo ? 1 : 0, 1 );
    chk( "-denorm_min == 0.0",     nlo == 0.0, 0 );
    chk( "-denorm_min != 0.0",     nlo != 0.0, 1 );

    /* controls */
    chk( "1.0 != 0.0",             1.0 != 0.0, 1 );
    chk( "0.0 == 0.0",             0.0 == 0.0, 1 );

    if( !bad )
        printf( "ok: the zero comparison looks at the whole value\n" );
    return bad;
}
