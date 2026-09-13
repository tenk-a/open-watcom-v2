/* 006 - negative zero as a compile-time constant
 *
 * -0.0 is a value of its own: its sign bit is set, it compares equal to 0.0
 * and it tests false.  Anything computed at compile time has to keep that
 * sign -- the literal, an expression that folds to it, and a static object
 * initialised with one.
 */
#include <stdio.h>
#include <string.h>

static int neg( double v )
{
    unsigned char b[8];
    memcpy( b, &v, 8 );
    return ( b[7] & 0x80 ) != 0;             /* little-endian x86 */
}

static int negf( float v )
{
    unsigned char b[4];
    memcpy( b, &v, 4 );
    return ( b[3] & 0x80 ) != 0;
}

/* statics: these go through the compiler's constant path only */
static double s_lit   = -0.0;
static double s_paren = -( 0.0 );
static double s_mul   = -0.0 * 1.0;
static double s_sub   = -0.0 - 0.0;
static double s_pos   =  0.0;
static double s_plus  = -0.0 + 0.0;          /* IEEE: +0.0 */
static float  s_flt   = -0.0f;

static int bad = 0;

static void chk( const char *what, int got, int want )
{
    if( got != want ) {
        printf( "BROKEN: %-22s signbit %d (want %d)\n", what, got, want );
        bad = 1;
    }
}

int main( void )
{
    double a = -0.0;
    double p =  0.0;

    chk( "static -0.0",      neg( s_lit ),   1 );
    chk( "static -(0.0)",    neg( s_paren ), 1 );
    chk( "static -0.0*1.0",  neg( s_mul ),   1 );
    chk( "static -0.0-0.0",  neg( s_sub ),   1 );
    chk( "static  0.0",      neg( s_pos ),   0 );
    chk( "static -0.0+0.0",  neg( s_plus ),  0 );
    chk( "static -0.0f",     negf( s_flt ),  1 );
    chk( "auto -0.0",        neg( a ),       1 );
    chk( "auto  0.0",        neg( p ),       0 );

    /* -0.0 still has to behave like zero in comparisons */
    chk( "-0.0 == 0.0",      a == p, 1 );
    chk( "-0.0 <  0.0",      a <  p, 0 );
    chk( "!(-0.0)",          !a,     1 );
    chk( "(int)-0.0 == 0",   (int)a == 0, 1 );

    if( !bad )
        printf( "ok: negative zero survives constant folding\n" );
    return bad;
}
