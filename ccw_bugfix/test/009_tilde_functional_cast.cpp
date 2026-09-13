/* 009 - ~T(0) where T is a type name
 *
 * A ~ in front of a type name is the bitwise complement of a functional
 * cast, not a destructor name; a destructor name only makes sense after
 * '.' or '->' or in a declarator.  ~size_type(0) is the usual way to spell
 * "all bits set" (string::npos is defined that way).
 */
#include <stdio.h>

typedef unsigned long size_type;

struct S {
    static const size_type npos = ~size_type( 0 );
};

struct C {
    int hit;
    C() : hit( 0 ) {}
    ~C() {}
};

int main()
{
    int      bad = 0;
    unsigned u   = ~unsigned( 1 );
    C        c;
    C       *p = &c;

    if( S::npos != (size_type)-1 ) {
        printf( "BROKEN: ~size_type(0) is not all-bits-set\n" );
        bad = 1;
    }
    if( u != ~1u ) {
        printf( "BROKEN: ~unsigned(1) is wrong\n" );
        bad = 1;
    }

    /* controls: explicit destructor calls must keep working */
    c.~C();
    p->~C();

    if( !bad )
        printf( "ok: ~T(x) is a complement of a cast\n" );
    return bad;
}
