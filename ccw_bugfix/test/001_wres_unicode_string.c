/* 001 - the length prefix of a unicode string resource
 *
 * Build 001_wres_unicode_string.rc with "wrc -zku8", bind it into this
 * program and read the strings back with LoadStringW.  A string table whose
 * length prefixes disagree with the data walks the reader off the end of the
 * block, so the entries after the multibyte one come back wrong (or the
 * program faults inside the system resource parser).
 */
#include <windows.h>
#include <stdio.h>

static int bad = 0;

static void chk( int id, int want_len, const wchar_t *want )
{
    wchar_t buf[64];
    int     n;

    buf[0] = 0;
    n = LoadStringW( GetModuleHandle( NULL ), id, buf, 64 );
    if( n != want_len || wcscmp( buf, want ) != 0 ) {
        printf( "BROKEN: string %d came back with length %d (want %d)\n",
                id, n, want_len );
        bad = 1;
    } else {
        printf( "  string %d: length %d ok\n", id, n );
    }
}

int main( void )
{
    static const wchar_t s1[] = { 'A', 'B', 'C', 0 };
    static const wchar_t s2[] = { 0x65e5, 0x672c, 0x8a9e, 0 };   /* the 3 kanji */
    static const wchar_t s3[] = { 'X', 'Y', 0 };

    chk( 1, 3, s1 );
    chk( 2, 3, s2 );
    chk( 3, 2, s3 );

    if( !bad )
        printf( "ok: the string table survived the multibyte entry\n" );
    return bad;
}
