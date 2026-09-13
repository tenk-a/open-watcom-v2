/* 023 - a friend function template defined inside a class
 *
 * Writing the definition right there in the class is how a "hidden friend"
 * operator is spelled.  Using it -- which instantiates it -- has to work.
 */
#include <stdio.h>

struct sentinel_t {
    template <class I>
    friend bool operator==( sentinel_t, const I & ) { return false; }
    template <class I>
    friend bool operator!=( sentinel_t, const I & ) { return true; }
    template <class I>
    friend int  distance_to( sentinel_t, const I &v ) { return (int)v + 1; }
};

int main()
{
    int i = 4;
    int bad = 0;

    if( sentinel_t() == i )              { printf( "BROKEN: operator==\n" ); bad = 1; }
    if( !( sentinel_t() != i ) )         { printf( "BROKEN: operator!=\n" ); bad = 1; }
    if( distance_to( sentinel_t(), i ) != 5 ) { printf( "BROKEN: distance_to\n" ); bad = 1; }

    if( !bad )
        printf( "ok: the in-class friend template was instantiated\n" );
    return bad;
}
