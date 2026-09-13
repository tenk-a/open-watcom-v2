/* 035 - two gaps in sscanf
 *
 * %a and %A are float conversions like %e and %f; and every one of the
 * float conversions accepts the same text strtod does, hexadecimal floats
 * such as 0x1p+4 included.
 *
 * %l[...] fills a wchar_t array, the same as %ls does.
 */
#include <stdio.h>
#include <wchar.h>
#include <string.h>

static int bad = 0;

static void chkd( const char *what, int n, int want_n, double got, double want )
{
    if( n != want_n || got != want ) {
        printf( "BROKEN: %-22s n=%d (want %d) value=%g (want %g)\n",
                what, n, want_n, got, want );
        bad = 1;
    }
}

int main( void )
{
    double  d;
    float   f;
    int     n;
    wchar_t wbuf[16];
    char    cbuf[16];

    d = -1.0; n = sscanf( "0x1p+4",   "%lf", &d ); chkd( "%lf of 0x1p+4",  n, 1, d, 16.0 );
    d = -1.0; n = sscanf( "0x1.8p+1", "%lf", &d ); chkd( "%lf of 0x1.8p+1",n, 1, d, 3.0 );
    d = -1.0; n = sscanf( "12.5",     "%la", &d ); chkd( "%la of 12.5",    n, 1, d, 12.5 );
    d = -1.0; n = sscanf( "0x1p+4",   "%la", &d ); chkd( "%la of 0x1p+4",  n, 1, d, 16.0 );
    d = -1.0; n = sscanf( "0X1P+4",   "%lA", &d ); chkd( "%lA of 0X1P+4",  n, 1, d, 16.0 );
    f = -1.0f;n = sscanf( "0x1p+4",   "%a",  &f ); chkd( "%a of 0x1p+4",   n, 1, (double)f, 16.0 );
    d = -1.0; n = sscanf( "1.5e2",    "%le", &d ); chkd( "%le of 1.5e2",   n, 1, d, 150.0 );

    /* "0x" with no hexadecimal digits is the value 0 followed by an 'x' */
    d = -1.0; n = sscanf( "0xg",      "%lf", &d ); chkd( "%lf of 0xg",     n, 1, d, 0.0 );

    memset( wbuf, 0x22, sizeof( wbuf ) );
    n = sscanf( "abcd1", "%l[abcd]", wbuf );
    if( n != 1 || wbuf[0] != L'a' || wbuf[1] != L'b' || wbuf[3] != L'd' || wbuf[4] != 0 ) {
        printf( "BROKEN: %%l[abcd] gave n=%d wbuf={%04x,%04x,%04x,%04x,%04x}\n",
                n, (unsigned)wbuf[0], (unsigned)wbuf[1], (unsigned)wbuf[2],
                (unsigned)wbuf[3], (unsigned)wbuf[4] );
        bad = 1;
    }

    /* control: the narrow scanset */
    memset( cbuf, 0x22, sizeof( cbuf ) );
    n = sscanf( "abcd1", "%[abcd]", cbuf );
    if( n != 1 || strcmp( cbuf, "abcd" ) != 0 ) {
        printf( "BROKEN: %%[abcd] gave n=%d \"%s\"\n", n, cbuf );
        bad = 1;
    }

    if( !bad )
        printf( "ok: hexadecimal floats and wide scansets are read\n" );
    return bad;
}
