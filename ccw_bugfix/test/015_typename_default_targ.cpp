/* 015 - typename inside a default template argument
 *
 * A default template argument is still part of the template declaration, so
 * the typename keyword is allowed there.  This is the shape the standard
 * uses for the Hash parameter of the searchers in <functional>.
 *
 * Compiling this file is the test.
 */
#include <stdio.h>

template <class It> struct iter_traits           { typedef char value_type; };
template <class T>  struct iter_traits<T *>      { typedef T    value_type; };
template <class T>  struct my_hash               { unsigned operator()( T ) const { return 0; } };

template <class It, class Hash = my_hash<typename iter_traits<It>::value_type> >
struct searcher {
    Hash h;
    unsigned probe( int v ) const { return h( (typename iter_traits<It>::value_type)v ); }
};

template <class T, class U = typename iter_traits<T *>::value_type>
struct pair_like {
    U second;
    pair_like() : second( U() ) {}
};

int main()
{
    searcher<char *>  s;
    pair_like<int>    p;

    if( s.probe( 1 ) != 0 || p.second != 0 ) {
        printf( "BROKEN: unexpected value\n" );
        return 1;
    }
    printf( "ok: typename is accepted in a default template argument\n" );
    return 0;
}
