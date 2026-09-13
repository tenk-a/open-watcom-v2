/* 036 - printing a value whose sign is negative but whose digits are zero
 *
 * -0.0 prints as "-0.000000", and a small negative number rounded to the
 * requested precision prints as "-0.0", not "0.0".  The sign belongs to the
 * value, whatever the digits come out as.
 */
#include <stdio.h>
#include <string.h>

static int bad = 0;

static void chk( const char *what, const char *got, const char *want )
{
    if( strcmp( got, want ) != 0 ) {
        printf( "BROKEN: %-22s -> \"%s\" (want \"%s\")\n", what, got, want );
        bad = 1;
    }
}

int main( void )
{
    char                out[64];
    double              nz;
    unsigned char       raw[8] = { 0, 0, 0, 0, 0, 0, 0, 0x80 };   /* -0.0 */

    memcpy( &nz, raw, 8 );

    sprintf( out, "%f", nz );        chk( "%f of -0.0",     out, "-0.000000" );
    sprintf( out, "%.1f", nz );      chk( "%.1f of -0.0",   out, "-0.0" );
    sprintf( out, "%g", nz );        chk( "%g of -0.0",     out, "-0" );
    sprintf( out, "%e", nz );        chk( "%e of -0.0",     out, "-0.000000e+00" );
    sprintf( out, "%.1f", -0.04 );   chk( "%.1f of -0.04",  out, "-0.0" );
    sprintf( out, "%.0f", -0.4 );    chk( "%.0f of -0.4",   out, "-0" );

    /* controls */
    sprintf( out, "%f", 0.0 );       chk( "%f of 0.0",      out, "0.000000" );
    sprintf( out, "%.1f", 0.04 );    chk( "%.1f of 0.04",   out, "0.0" );
    sprintf( out, "%.2f", -1.5 );    chk( "%.2f of -1.5",   out, "-1.50" );

    if( !bad )
        printf( "ok: the sign is kept\n" );
    return bad;
}
