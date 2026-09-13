/* 040 - errno after a math error, and the value of math_errhandling
 *
 * math_errhandling is made of MATH_ERRNO and MATH_ERREXCEPT, and at least
 * one of them has to be set -- a program reads it to decide which way to
 * check for errors.  With MATH_ERRNO set, sqrt(-1) sets errno to EDOM and
 * log(0) sets it to ERANGE; a call that succeeds leaves errno alone.
 */
#include <stdio.h>
#include <math.h>
#include <errno.h>

static int bad = 0;

static void chk_errno( const char *what, double v, int want )
{
    (void)v;
    if( errno != want ) {
        printf( "BROKEN: after %s errno is %d (want %d)\n", what, errno, want );
        bad = 1;
    }
}

int main( void )
{
    volatile double x;

    printf( "  math_errhandling = %d\n", (int)math_errhandling );
    if( ( math_errhandling & ~( MATH_ERRNO | MATH_ERREXCEPT ) ) != 0 ) {
        printf( "BROKEN: math_errhandling has bits outside "
                "MATH_ERRNO|MATH_ERREXCEPT\n" );
        bad = 1;
    }
    if( ( math_errhandling & ( MATH_ERRNO | MATH_ERREXCEPT ) ) == 0 ) {
        printf( "BROKEN: math_errhandling reports neither way of checking\n" );
        bad = 1;
    }

    if( math_errhandling & MATH_ERRNO ) {
        errno = 0; x = sqrt( -1.0 );  chk_errno( "sqrt(-1)", x, EDOM );
        errno = 0; x = log( 0.0 );    chk_errno( "log(0)",   x, ERANGE );
        errno = 0; x = log( -1.0 );   chk_errno( "log(-1)",  x, EDOM );
        errno = 0; x = acos( 2.0 );   chk_errno( "acos(2)",  x, EDOM );

        errno = 0; x = sqrt( 4.0 );
        if( errno != 0 ) {
            printf( "BROKEN: sqrt(4) set errno to %d\n", errno );
            bad = 1;
        }
    } else {
        printf( "  (MATH_ERRNO is off, so errno is not checked)\n" );
    }

    if( !bad )
        printf( "ok: math errors are reported\n" );
    return bad;
}
