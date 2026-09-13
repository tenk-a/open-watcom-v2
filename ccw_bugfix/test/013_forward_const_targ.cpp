/* 013 - passing a template's own non-type parameter on to another template
 *
 * Inside rat<N,D> the names N and D are constants of type long long.  When
 * they are handed to another template verbatim -- here the self-referential
 * "typedef rat<N,D> type" -- the value and the type both have to survive.
 *
 * The same applies to an enum-typed parameter: forwarding it must not turn
 * it into an int.
 */
#include <stdio.h>

template <long long N, long long D>
struct rat {
    static const long long num = N;
    static const long long den = D;
    typedef rat<N, D> type;
};

enum Mode { ModeA, ModeB };

template <class T, Mode M> struct base_    { static const int mode = (int)M; };
template <class T, Mode M> struct derived_ { typedef base_<T, M> type; };

int main()
{
    long long direct = rat<2, 4>::num;
    long long via    = rat<2, 4>::type::num;      /* the same entity, via ::type */
    long long dvia   = rat<2, 4>::type::den;
    int       bad    = 0;

    if( direct != 2 ) {
        printf( "BROKEN: rat<2,4>::num = %ld (want 2)\n", (long)direct );
        bad = 1;
    }
    if( via != 2 || dvia != 4 ) {
        printf( "BROKEN: through ::type num=%ld den=%ld (want 2/4)\n",
                (long)via, (long)dvia );
        bad = 1;
    }
    if( derived_<int, ModeB>::type::mode != 1 ) {
        printf( "BROKEN: the enum parameter did not survive forwarding\n" );
        bad = 1;
    }
    if( !bad )
        printf( "ok: forwarded constants keep their type and value\n" );
    return bad;
}
