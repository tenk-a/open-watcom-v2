/* 008 - <fenv.h> in a plain C compile
 *
 * <stdint.h>, <inttypes.h> and <stdbool.h> are all usable without asking for
 * a particular language dialect.  <fenv.h> should be too: including it has to
 * bring in fenv_t, the FE_* macros and the functions, with no -za99 on the
 * command line.  Compiling this file is the test.
 */
#include <stdio.h>
#include <fenv.h>

int main( void )
{
    fenv_t env;
    int    excepts = FE_DIVBYZERO | FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW | FE_INEXACT;

    feclearexcept( FE_ALL_EXCEPT );
    fegetenv( &env );
    fesetenv( &env );
    (void)fegetround();

    if( excepts == 0 ) {
        printf( "BROKEN: the FE_ macros are all zero\n" );
        return 1;
    }
    printf( "ok: <fenv.h> is usable in the default C dialect\n" );
    return 0;
}
