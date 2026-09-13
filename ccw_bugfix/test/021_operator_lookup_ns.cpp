/* 021 - an operator found through the RIGHT operand's namespace
 *
 * When an operator is looked up, both operands contribute: the namespaces of
 * the left type AND of the right type are searched.  Here the stream lives
 * in one namespace and the value in another, and the free operator<< sits
 * next to the value -- which is where a library puts the printing support
 * for its own types.
 */
#include <stdio.h>

namespace io {
    struct Sink {
        int last;
        Sink() : last( 0 ) {}
        Sink &operator<<( int )    { last = 1; return *this; }   /* member fallback */
        Sink &operator<<( long )   { last = 2; return *this; }
    };
}

namespace units {
    struct Metres {
        long v;
        Metres( long x ) : v( x ) {}
        operator long() const { return v; }        /* makes the wrong answer silent */
    };
    io::Sink &operator<<( io::Sink &s, const Metres & ) { s.last = 9; return s; }
}

template <class T>
static int print_via_template( io::Sink &s, const T &v )
{
    s << v;
    return s.last;
}

int main()
{
    io::Sink      s;
    units::Metres m( 5 );
    int           bad = 0;
    int           direct, in_template;

    s << m;
    direct = s.last;
    if( direct != 9 ) {
        printf( "BROKEN: at namespace scope the free operator<< was not used (%d)\n",
                direct );
        bad = 1;
    }

    s.last = 0;
    in_template = print_via_template( s, m );
    if( in_template != 9 ) {
        printf( "BROKEN: inside a template the member operator won (%d)\n",
                in_template );
        bad = 1;
    }

    if( !bad )
        printf( "ok: the right operand's namespace was searched\n" );
    return bad;
}
