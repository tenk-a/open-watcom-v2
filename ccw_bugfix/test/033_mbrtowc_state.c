/* 033 - feeding mbrtowc() one byte at a time
 *
 * mbrtowc() returns (size_t)-2 when the bytes it was given are the start of
 * a character but not all of it.  The bytes it has already seen belong in
 * the mbstate_t, so that the next call can finish the character; that is the
 * whole point of holding a state.
 */
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include <locale.h>

int main( void )
{
    /* Shift-JIS for one kanji; works when the C library's multibyte
       encoding is a two-byte one.  Skipped when it is not. */
    static const unsigned char seq[2] = { 0x93, 0xfa };
    mbstate_t st;
    wchar_t   wc;
    size_t    r1, r2;
    int       bad = 0;

    setlocale( LC_ALL, "C" );

    memset( &st, 0, sizeof( st ) );
    wc = 0;
    r1 = mbrtowc( &wc, (const char *)seq, 1, &st );
    if( r1 != (size_t)-2 ) {
        printf( "skipped: this build converts %02x in one byte (r=%d)\n",
                seq[0], (int)r1 );
        printf( "ok: nothing to check here\n" );
        return 0;
    }

    r2 = mbrtowc( &wc, (const char *)seq + 1, 1, &st );
    if( r2 != 1 ) {
        printf( "BROKEN: the second byte gave %d (want 1); "
                "the lead byte was forgotten\n", (int)r2 );
        bad = 1;
    } else if( wc == 0 || wc == (wchar_t)seq[1] ) {
        printf( "BROKEN: the character came out as %04x, "
                "so only the trail byte was used\n", (unsigned)wc );
        bad = 1;
    }

    /* a null source resets the state */
    memset( &st, 0, sizeof( st ) );
    mbrtowc( &wc, (const char *)seq, 1, &st );
    mbrtowc( NULL, NULL, 0, &st );
    wc = 0;
    if( mbrtowc( &wc, "A", 1, &st ) != 1 || wc != L'A' ) {
        printf( "BROKEN: the state was not reset by a null source\n" );
        bad = 1;
    }

    if( !bad )
        printf( "ok: the incomplete character was remembered\n" );
    return bad;
}
