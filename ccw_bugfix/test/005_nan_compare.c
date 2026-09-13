/* 005 - comparing against a NaN with the x87 code (-fpi / -fpi87)
 *
 * A NaN is unordered with everything, itself included: x != x is true, and
 * x < 0, x <= 0, x > 0, x >= 0 and x == 0 are all false.  Ordinary values
 * must of course keep answering as before.
 */
#include <stdio.h>

static int bad = 0;

static void chk( const char *what, int got, int want )
{
    if( got != want ) {
        printf( "BROKEN: %-22s -> %d (want %d)\n", what, got, want );
        bad = 1;
    }
}

int main( void )
{
    union { unsigned long long u; double d; } x;
    volatile double nan, one, zero;

    x.u  = 0x7ff8000000000000ULL;        /* a quiet NaN, built by bit pattern */
    nan  = x.d;
    one  = 1.0;
    zero = 0.0;

    chk( "nan != nan",  nan != nan, 1 );
    chk( "nan == nan",  nan == nan, 0 );
    chk( "nan <  0.0",  nan <  zero, 0 );
    chk( "nan <= 0.0",  nan <= zero, 0 );
    chk( "nan >  0.0",  nan >  zero, 0 );
    chk( "nan >= 0.0",  nan >= zero, 0 );
    chk( "nan == 0.0",  nan == zero, 0 );
    chk( "nan != 1.0",  nan != one, 1 );

    /* controls: ordinary values */
    chk( "1.0 == 1.0",  one == one, 1 );
    chk( "1.0 != 1.0",  one != one, 0 );
    chk( "0.0 <  1.0",  zero < one, 1 );
    chk( "1.0 <= 1.0",  one <= one, 1 );
    chk( "1.0 >  0.0",  one > zero, 1 );
    chk( "0.0 >= 1.0",  zero >= one, 0 );

    if( !bad )
        printf( "ok: a NaN compares unordered\n" );
    return bad;
}
