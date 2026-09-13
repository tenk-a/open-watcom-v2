/* 003 - a constant-folded 64-bit sum that wraps around
 *
 * (unsigned long long)(-128) + (unsigned long long)(-1) is mathematically
 * larger than 2^64, so it wraps to 0xffffffffffffff7f and the low byte is
 * 127.  When both operands are compile-time constants and the addition is
 * inlined, the fold has to wrap the same way the running code would.
 *
 * The positive case and the run-time case are the controls.
 */
#include <stdio.h>

typedef long long          i64;
typedef unsigned long long u64;

static __inline void store( void *result, unsigned size, u64 value )
{
    unsigned       i;
    unsigned char *p = (unsigned char *)result;

    for( i = 0; i < size; ++i ) {
        p[i] = (unsigned char)( value & 0xff );
        value >>= 8;
    }
}

static __inline void wrap_add( void *result, unsigned size, i64 a, i64 b )
{
    store( result, size, (u64)a + (u64)b );
}

static volatile int rt_m128 = -128;
static volatile int rt_m1   = -1;

int main( void )
{
    signed char neg = 0, pos = 0, run = 0;
    int         bad = 0;

    wrap_add( &neg, 1, -128, -1 );                      /* -129 -> 127  */
    wrap_add( &pos, 1,  127,  1 );                      /*  128 -> -128 */
    wrap_add( &run, 1, (i64)rt_m128, (i64)rt_m1 );      /* same, at run time */

    if( (int)neg != 127 ) {
        printf( "BROKEN: constant negative sum -> %d (want 127)\n", (int)neg );
        bad = 1;
    }
    if( (int)pos != -128 ) {
        printf( "BROKEN: constant positive sum -> %d (want -128)\n", (int)pos );
        bad = 1;
    }
    if( (int)run != 127 ) {
        printf( "BROKEN: run-time operands -> %d (want 127)\n", (int)run );
        bad = 1;
    }
    if( !bad )
        printf( "ok: the fold wraps like the running code\n" );
    return bad;
}
