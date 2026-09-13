/* 010 - the empty braced initializer, A a = {};
 *
 * An aggregate may be initialised with an empty list; every member is then
 * value-initialised, i.e. zero for scalars.  It is the usual way to zero an
 * aggregate without repeating its element count.
 */
#include <stdio.h>

struct Inner { int a; double b; };
struct A     { int e[4]; Inner in; char *p; };

static A make_empty()    { A a = {};              return a; }
static A make_nonempty() { A a = { { 1, 2, 3, 4 } }; return a; }

int main()
{
    A   z = make_empty();
    A   n = make_nonempty();
    int i, bad = 0;

    for( i = 0; i < 4; ++i ) {
        if( z.e[i] != 0 ) {
            printf( "BROKEN: e[%d] is %d (want 0)\n", i, z.e[i] );
            bad = 1;
        }
    }
    if( z.in.a != 0 || z.in.b != 0.0 || z.p != 0 ) {
        printf( "BROKEN: the nested members were not zeroed\n" );
        bad = 1;
    }
    if( n.e[0] != 1 || n.e[3] != 4 || n.in.a != 0 ) {
        printf( "BROKEN: the non-empty list broke too\n" );
        bad = 1;
    }
    if( !bad )
        printf( "ok: A a = {} zeroes the aggregate\n" );
    return bad;
}
