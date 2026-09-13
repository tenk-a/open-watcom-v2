/* 038 - remainder()
 *
 * remainder(x, y) is x - n*y where n is the integer nearest x/y, with a tie
 * going to the even n.  It is not fmod(): the result can have the opposite
 * sign to x, and its magnitude never exceeds |y|/2.
 */
#include <stdio.h>
#include <math.h>

static int bad = 0;

static void chk( double x, double y, double want )
{
    double got = remainder( x, y );

    if( got != want ) {
        printf( "BROKEN: remainder(%g, %g) -> %g (want %g)\n", x, y, got, want );
        bad = 1;
    }
}

int main( void )
{
    int    q;
    double r;

    chk(  7.0,  4.0, -1.0 );
    chk( -7.0,  4.0,  1.0 );
    chk(  7.0, -4.0, -1.0 );
    chk( -7.0, -4.0,  1.0 );
    chk(  5.0,  4.0,  1.0 );
    chk(  1.0,  4.0,  1.0 );
    chk(  3.0,  4.0, -1.0 );
    chk(  8.0,  4.0,  0.0 );
    chk(  5.5,  2.0, -0.5 );
    chk(  2.5,  1.0,  0.5 );      /* tie: n = 2, the even one */
    chk(  1.5,  1.0, -0.5 );      /* tie: n = 2 again */
    chk(  0.5,  1.0,  0.5 );      /* tie: n = 0 */
    chk( -2.5,  1.0, -0.5 );
    chk(  6.0,  4.0, -2.0 );      /* tie: n = 2 */
    chk( 10.0,  4.0,  2.0 );      /* tie: n = 2 */

    /* fmod must be untouched */
    if( fmod( 7.0, 4.0 ) != 3.0 || fmod( -7.0, 4.0 ) != -3.0 ) {
        printf( "BROKEN: fmod changed\n" );
        bad = 1;
    }

    /* remquo returns the same value */
    r = remquo( 7.0, 4.0, &q );
    if( r != -1.0 ) {
        printf( "BROKEN: remquo(7,4) -> %g (want -1)\n", r );
        bad = 1;
    }

    if( !bad )
        printf( "ok: remainder matches its definition\n" );
    return bad;
}
