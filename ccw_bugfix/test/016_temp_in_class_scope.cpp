/* 016 - a class-type temporary inside sizeof, at class scope
 *
 * This is the classic "can U be converted to T" probe: two overloads ranked
 * by the size of their return type, measured by a sizeof in an enum
 * initialiser.  Because the sizeof sits at class scope and its argument is
 * of class type, the compiler has to put the temporary it builds somewhere
 * outside the class.
 *
 * Compiling this file is the test.
 */
#include <stdio.h>

typedef char yes_t;
struct no_t { char pad[2]; };

struct From { };
struct To   { To( const From & ) {} };

static From make_from();
static yes_t probe( To );
static no_t  probe( ... );

struct is_conv {
    enum { value = sizeof( probe( make_from() ) ) == sizeof( yes_t ) };
};

struct is_conv_scalar {
    enum { value = sizeof( probe( 0 ) ) == sizeof( yes_t ) };   /* control */
};

int main()
{
    if( (int)is_conv::value != 1 ) {
        printf( "BROKEN: the class-argument probe answered %d (want 1)\n",
                (int)is_conv::value );
        return 1;
    }
    printf( "ok: the temporary went to an enclosing scope\n" );
    return 0;
}
