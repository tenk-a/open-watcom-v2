/* 002 - a zero test on a constant-folded 64-bit AND
 *
 * The result of (v & m) here is 0x0000010000000000, which is plainly not
 * zero -- but only its high half is set.  Every test that asks "is it zero"
 * must still answer no.
 */
#include <stdio.h>

typedef unsigned long long u64;

int main( void )
{
    u64 v = (u64)1 << 40;                   /* 0x0000010000000000 */
    u64 m = 0xffffffff00000000ULL;
    int a, b, c, d, e, f;
    int bad = 0;

    a = ( ( v & m ) == 0 );                 /* want 0 */
    b = ( ( v & m ) != 0 );                 /* want 1 */
    c = ( !( v & m ) );                     /* want 0 */
    d = 0;
    if( v & m )
        d = 1;                              /* want 1 */

    /* controls: a comparison against a non-zero constant was always right */
    e = ( ( v & m ) == 0x0000010000000000ULL );  /* want 1 */
    f = ( ( v & m ) > 0 );                       /* want 1 */

    if( a != 0 ) { printf( "BROKEN: (v & m) == 0  -> %d (want 0)\n", a ); bad = 1; }
    if( b != 1 ) { printf( "BROKEN: (v & m) != 0  -> %d (want 1)\n", b ); bad = 1; }
    if( c != 0 ) { printf( "BROKEN: !(v & m)      -> %d (want 0)\n", c ); bad = 1; }
    if( d != 1 ) { printf( "BROKEN: if( v & m )   -> %d (want 1)\n", d ); bad = 1; }
    if( e != 1 ) { printf( "BROKEN: control == const -> %d (want 1)\n", e ); bad = 1; }
    if( f != 1 ) { printf( "BROKEN: control > 0      -> %d (want 1)\n", f ); bad = 1; }

    if( !bad )
        printf( "ok: the zero tests see the whole 64-bit value\n" );
    return bad;
}
