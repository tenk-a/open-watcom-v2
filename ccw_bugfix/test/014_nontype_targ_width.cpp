/* 014 - matching a partial specialization on a 64-bit non-type argument
 *
 * gcd_<A,0> is the base case of the recursion.  Selecting it means comparing
 * the argument 0 against the pattern, and that comparison has to look at all
 * 64 bits -- otherwise the base case is never picked and the recursion runs
 * into A % 0.  The 32-bit version is the control (it always worked).
 *
 * Compiling this file is the test.
 */
#include <stdio.h>

typedef long long ll;

template <ll A, ll B> struct gcd_    { static const ll value = gcd_<B, A % B>::value; };
template <ll A>       struct gcd_<A, 0> { static const ll value = A; };

template <int A, int B> struct gcd32_      { static const int value = gcd32_<B, A % B>::value; };
template <int A>        struct gcd32_<A, 0> { static const int value = A; };

extern int check64[ gcd_<12, 8>::value == 4 ? 1 : -1 ];
extern int check32[ gcd32_<12, 8>::value == 4 ? 1 : -1 ];

int main()
{
    int bad = 0;

    if( gcd_<1000000000000LL, 40LL>::value != 40 ) {
        printf( "BROKEN: gcd of large 64-bit values\n" );
        bad = 1;
    }
    if( !bad )
        printf( "ok: the 64-bit base case is selected\n" );
    return bad;
}
