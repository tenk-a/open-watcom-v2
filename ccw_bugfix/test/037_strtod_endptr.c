/* 037 - what strtod() leaves in *endptr when it converts nothing
 *
 * When no conversion is possible the pointer that was passed in is stored
 * back, unchanged.  It is the only way a caller can tell an empty or
 * malformed field from a genuine zero.
 */
#include <stdio.h>
#include <stdlib.h>

static int bad = 0;

static void chk_none( const char *s )
{
    char  *end = (char *)0x1;
    double v   = strtod( s, &end );

    if( end != s ) {
        printf( "BROKEN: strtod(\"%s\") consumed %d character(s), value %g "
                "(want 0 consumed)\n", s, (int)( end - s ), v );
        bad = 1;
    }
}

static void chk_some( const char *s, double want, int want_len )
{
    char  *end = 0;
    double v   = strtod( s, &end );

    if( v != want || (int)( end - s ) != want_len ) {
        printf( "BROKEN: strtod(\"%s\") -> %g after %d character(s) "
                "(want %g after %d)\n", s, v, (int)( end - s ), want, want_len );
        bad = 1;
    }
}

int main( void )
{
    chk_none( "" );
    chk_none( "   " );
    chk_none( "  x" );
    chk_none( "  +" );
    chk_none( "-" );
    chk_none( "." );
    chk_none( "  .e5" );
    chk_none( "nx" );
    chk_none( "n1" );
    chk_none( "inx" );
    chk_none( "e5" );

    chk_some( "0", 0.0, 1 );
    chk_some( "  1.5abc", 1.5, 5 );
    chk_some( "-2.5", -2.5, 4 );
    chk_some( "0x", 0.0, 1 );          /* just the "0"; the "x" is left */
    chk_some( "0x1p+4", 16.0, 6 );
    chk_some( "1e3", 1000.0, 3 );
    chk_some( "1e", 1.0, 1 );          /* the exponent never started */

    if( !bad )
        printf( "ok: endptr is left where it belongs\n" );
    return bad;
}
