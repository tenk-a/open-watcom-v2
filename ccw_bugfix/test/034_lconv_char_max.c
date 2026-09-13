/* 034 - the members of struct lconv that the "C" locale does not fill in
 *
 * Every one of them holds CHAR_MAX, and that is how a program tells "not
 * available" from a real value.  The comparison is made with the CHAR_MAX
 * the program itself sees, so the value stored has to match a default build.
 */
#include <stdio.h>
#include <locale.h>
#include <limits.h>

static int bad = 0;

static void chk( const char *name, char v )
{
    if( v != CHAR_MAX ) {
        printf( "BROKEN: lconv.%-18s = %d (want CHAR_MAX, %d)\n",
                name, (int)v, (int)CHAR_MAX );
        bad = 1;
    }
}

int main( void )
{
    struct lconv *lc;

    setlocale( LC_ALL, "C" );
    lc = localeconv();

    chk( "frac_digits",      lc->frac_digits );
    chk( "p_cs_precedes",    lc->p_cs_precedes );
    chk( "n_cs_precedes",    lc->n_cs_precedes );
    chk( "p_sep_by_space",   lc->p_sep_by_space );
    chk( "n_sep_by_space",   lc->n_sep_by_space );
    chk( "p_sign_posn",      lc->p_sign_posn );
    chk( "n_sign_posn",      lc->n_sign_posn );
    chk( "int_frac_digits",  lc->int_frac_digits );

    /* the members that ARE defined in the C locale */
    if( lc->decimal_point == 0 || lc->decimal_point[0] != '.' ) {
        printf( "BROKEN: decimal_point is not \".\"\n" );
        bad = 1;
    }

    if( !bad )
        printf( "ok: the unavailable members read back as CHAR_MAX\n" );
    return bad;
}
