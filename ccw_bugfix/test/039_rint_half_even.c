/* 039 - rint() in the default rounding mode
 *
 * The default mode is round-to-nearest, ties to even: rint(2.5) is 2 and
 * rint(3.5) is 4.  round() is the one that rounds halves away from zero,
 * and it has to stay that way.  nearbyint() and lrint() follow rint().
 */
#include <stdio.h>
#include <math.h>
#include <string.h>

static int bad = 0;

static int signbit_of( double v )
{
    unsigned char b[8];
    memcpy( b, &v, 8 );
    return ( b[7] & 0x80 ) != 0;
}

static void chk( double x, double want )
{
    double r = rint( x );
    double n = nearbyint( x );

    if( r != want || n != want ) {
        printf( "BROKEN: rint(%g) -> %g, nearbyint -> %g (want %g)\n",
                x, r, n, want );
        bad = 1;
    }
}

int main( void )
{
    chk(  0.5,  0.0 );
    chk(  1.5,  2.0 );
    chk(  2.5,  2.0 );
    chk(  3.5,  4.0 );
    chk(  4.5,  4.0 );
    chk( -0.5, -0.0 );
    chk( -1.5, -2.0 );
    chk( -2.5, -2.0 );
    chk( -3.5, -4.0 );
    chk(  2.4,  2.0 );
    chk(  2.6,  3.0 );
    chk( -2.4, -2.0 );
    chk( -2.6, -3.0 );
    chk(  0.0,  0.0 );

    if( !signbit_of( rint( -0.4 ) ) ) {
        printf( "BROKEN: rint(-0.4) lost the sign of its zero result\n" );
        bad = 1;
    }
    if( lrint( 2.5 ) != 2 || lrint( 3.5 ) != 4 ) {
        printf( "BROKEN: lrint(2.5)=%ld lrint(3.5)=%ld (want 2 and 4)\n",
                lrint( 2.5 ), lrint( 3.5 ) );
        bad = 1;
    }

    /* round() keeps rounding halves away from zero */
    if( round( 2.5 ) != 3.0 || round( -2.5 ) != -3.0 ) {
        printf( "BROKEN: round() changed\n" );
        bad = 1;
    }

    if( !bad )
        printf( "ok: rint rounds halves to even\n" );
    return bad;
}
