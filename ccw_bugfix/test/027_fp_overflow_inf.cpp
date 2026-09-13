/* 027 - a constant expression that overflows to infinity
 *
 * DBL_MAX * DBL_MAX is the usual way to write "infinity" without a literal
 * for it.  The value the target format gives is an IEEE infinity, so the
 * expression has to fold to that rather than be rejected.
 *
 * Compiling this file is most of the test; the checks confirm the value.
 */
#include <stdio.h>
#include <float.h>

static const double inf_like  = DBL_MAX * DBL_MAX;
static const double ninf_like = -DBL_MAX * DBL_MAX;
static const float  finf_like = FLT_MAX * FLT_MAX;
static const double zero_like = DBL_MIN * DBL_MIN;    /* underflow: 0 */

int main()
{
    int bad = 0;

    if( !( inf_like > DBL_MAX ) ) {
        printf( "BROKEN: DBL_MAX*DBL_MAX did not become infinity\n" );
        bad = 1;
    }
    if( !( ninf_like < -DBL_MAX ) ) {
        printf( "BROKEN: -DBL_MAX*DBL_MAX did not become -infinity\n" );
        bad = 1;
    }
    if( !( finf_like > FLT_MAX ) ) {
        printf( "BROKEN: FLT_MAX*FLT_MAX did not become infinity\n" );
        bad = 1;
    }
    if( zero_like != 0.0 ) {
        printf( "BROKEN: DBL_MIN*DBL_MIN did not underflow to zero\n" );
        bad = 1;
    }
    if( !bad )
        printf( "ok: the overflow folded to infinity\n" );
    return bad;
}
