/* 004 - the smallest representable floating-point constants
 *
 * These are FLT_TRUE_MIN and DBL_TRUE_MIN: the smallest positive values a
 * float and a double can hold.  They are subnormal, and writing them as a
 * constant has to be accepted (the value is representable, so it is not
 * "too small").  Compiling this file is the test.
 */
#include <stdio.h>

static const double dbl_true_min = 4.9406564584124654e-324;
static const float  flt_true_min = 1.40129846e-45f;
static const double half_denorm  = 1.0e-323;   /* a subnormal, 2x the smallest */

int main()
{
    int bad = 0;

    if( !( dbl_true_min > 0.0 ) ) {
        printf( "BROKEN: DBL_TRUE_MIN became zero\n" );
        bad = 1;
    }
    if( !( flt_true_min > 0.0f ) ) {
        printf( "BROKEN: FLT_TRUE_MIN became zero\n" );
        bad = 1;
    }
    if( !( half_denorm > 0.0 ) ) {
        printf( "BROKEN: a subnormal constant became zero\n" );
        bad = 1;
    }
    if( !bad )
        printf( "ok: subnormal constants are accepted\n" );
    return bad;
}
