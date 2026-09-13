/* 026 - a template-id followed by :: inside a functional cast
 *
 * int( X<a,b>::value ) - 7 can be read as the start of a declaration or as
 * an expression, so the compiler parses ahead to decide which.  During that
 * look-ahead the '>' that closes the template argument list and the '::'
 * that follows it still have to be recognised for what they are.
 *
 * Compiling this file is the test.
 */
#include <stdio.h>

template <class T, int V> struct integral_constant { static const int value = V; };
template <int A, int B>   struct sum               { static const int value = A + B; };

static int cast_then_minus()   { return int( integral_constant<int, 7>::value ) - 7; }
static int widen_then_minus()  { return long( sum<3, 4>::value ) - 7; }
static int cast_then_plus()    { return int( sum<1, 2>::value ) + 1; }

int main()
{
    int a = cast_then_minus();
    int b = widen_then_minus();
    int c = cast_then_plus();

    /* controls: the same value reached without the ambiguity */
    int d = (int)( sum<1, 2>::value ) + 1;
    int e = int( integral_constant<int, 7>::value );

    if( a != 0 || b != 0 || c != 4 || d != 4 || e != 7 ) {
        printf( "BROKEN: a=%d b=%d c=%d d=%d e=%d (want 0 0 4 4 7)\n",
                a, b, c, d, e );
        return 1;
    }
    printf( "ok: the template-id was parsed in the look-ahead\n" );
    return 0;
}
