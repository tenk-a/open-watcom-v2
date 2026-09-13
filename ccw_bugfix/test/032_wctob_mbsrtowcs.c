/* 032 - wctob() and mbsrtowcs()
 *
 * wctob(WEOF) has to return EOF; anything else is indistinguishable from a
 * real character.  mbsrtowcs() has to write the terminating null wide
 * character when it converts a whole string.
 */
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include <locale.h>

int main( void )
{
    int      bad = 0;
    wchar_t  wbuf[16];
    char     src[8];
    const char *p;
    mbstate_t st;
    size_t   n;
    unsigned i;

    setlocale( LC_ALL, "C" );

    if( wctob( WEOF ) != EOF ) {
        printf( "BROKEN: wctob(WEOF) -> %d (want EOF, %d)\n", wctob( WEOF ), EOF );
        bad = 1;
    }
    if( wctob( L'A' ) != 'A' ) {
        printf( "BROKEN: wctob(L'A') -> %d (want %d)\n", wctob( L'A' ), 'A' );
        bad = 1;
    }

    for( i = 0; i < 16; ++i )
        wbuf[i] = (wchar_t)0x2222;
    strcpy( src, "abc" );
    p = src;
    memset( &st, 0, sizeof( st ) );
    n = mbsrtowcs( wbuf, &p, 16, &st );
    if( n != 3 ) {
        printf( "BROKEN: mbsrtowcs returned %d (want 3)\n", (int)n );
        bad = 1;
    } else if( wbuf[3] != 0 ) {
        printf( "BROKEN: mbsrtowcs did not store the terminating null\n" );
        bad = 1;
    } else if( wbuf[0] != L'a' || wbuf[2] != L'c' ) {
        printf( "BROKEN: mbsrtowcs converted the wrong characters\n" );
        bad = 1;
    }
    if( p != NULL ) {
        printf( "BROKEN: mbsrtowcs left the source pointer at %p (want NULL)\n",
                (void *)p );
        bad = 1;
    }

    /* a zero-length destination must simply report nothing converted */
    p = src;
    memset( &st, 0, sizeof( st ) );
    n = mbsrtowcs( wbuf, &p, 0, &st );
    if( n != 0 ) {
        printf( "BROKEN: mbsrtowcs with len 0 returned %d (want 0)\n", (int)n );
        bad = 1;
    }

    if( !bad )
        printf( "ok: wctob and mbsrtowcs behave\n" );
    return bad;
}
