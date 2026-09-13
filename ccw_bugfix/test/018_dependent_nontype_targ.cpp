/* 018 - a non-type template argument that is still an expression
 *
 * The argument (unsigned)I below still mentions the enclosing template's
 * parameter, so nothing about alt<...> can be worked out until I has a real
 * value.  A cast around the parameter must not hide that from the compiler:
 * instantiating too early either fails outright or picks the wrong branch.
 *
 * Compiling this file is the test.
 */
#include <stdio.h>

template <unsigned N, class T> struct alt          { typedef T    type; };
template <class T>             struct alt<0u, T>   { typedef char type; };

template <class T>
struct Outer {
    template <int I>
    typename alt<(unsigned)I, T>::type get() const
    {
        return (typename alt<(unsigned)I, T>::type)I;
    }

    template <int I>
    typename alt<(unsigned)( I + 1 ), T>::type shifted() const
    {
        return (typename alt<(unsigned)( I + 1 ), T>::type)I;
    }
};

int main()
{
    Outer<long> o;
    int         bad = 0;

    if( sizeof( o.get<0>() ) != sizeof( char ) ) {
        printf( "BROKEN: alt<0> did not select the specialization\n" );
        bad = 1;
    }
    if( sizeof( o.get<3>() ) != sizeof( long ) ) {
        printf( "BROKEN: alt<3> did not select the primary\n" );
        bad = 1;
    }
    if( sizeof( o.shifted<(-1)>() ) != sizeof( char ) ) {
        printf( "BROKEN: alt<I+1> with I == -1\n" );
        bad = 1;
    }
    if( !bad )
        printf( "ok: the dependent argument was left alone\n" );
    return bad;
}
