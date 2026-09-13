/* 011 - a 64-bit non-type template argument in a linked name
 *
 * The name of rat64<1,1> has to be a function of the argument VALUES, so
 * that this file and 011_mangle64_targ_b.cpp agree on it.  If the value is
 * not what gets encoded, the two files produce different names and the
 * function cannot be linked, even though the definition is plainly there.
 *
 * The 32-bit version is the control.  Link both files together to test.
 */
#include <stdio.h>

template <long long N, long long D> struct rat64 { };
template <int N, int D>             struct rat32 { };

int takes_rat64( rat64<1, 1> );      /* defined in 011_mangle64_targ_b.cpp */
int takes_rat32( rat32<1, 1> );
int takes_big( rat64<1000000000000LL, 3LL> );

int main()
{
    rat64<1, 1>                     a;
    rat32<1, 1>                     b;
    rat64<1000000000000LL, 3LL>     c;
    int                             bad = 0;

    if( takes_rat64( a ) != 42 ) { printf( "BROKEN: 64-bit argument\n" ); bad = 1; }
    if( takes_rat32( b ) != 42 ) { printf( "BROKEN: 32-bit argument\n" ); bad = 1; }
    if( takes_big( c )   != 42 ) { printf( "BROKEN: large 64-bit argument\n" ); bad = 1; }

    if( !bad )
        printf( "ok: the two files agree on the name\n" );
    return bad;
}
