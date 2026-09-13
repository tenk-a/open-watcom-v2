/* 020 - catching by reference a class whose members are all defined in-class
 *
 * A catch handler emits a type table that names the class's constructors and
 * destructor.  When the handler catches by reference or by pointer, those
 * members are still needed, so their inline bodies have to be generated in
 * this file.  Nothing here throws, so this is the only file that mentions
 * the type -- if no body is emitted the link fails.
 *
 * Compile with exception handling (-xs) and link; that is the test.
 */
#include <stdio.h>

namespace ns {

class my_exc {
public:
    my_exc() {}
    virtual ~my_exc() {}
    virtual const char *what() const { return "my_exc"; }
};

class my_derived : public my_exc {
public:
    my_derived() {}
    virtual ~my_derived() {}
    virtual const char *what() const { return "my_derived"; }
};

}

static void g() { }        /* never throws */

int main()
{
    try {
        g();
    } catch( ns::my_derived & ) {
        printf( "BROKEN: unreachable\n" );
        return 1;
    } catch( ns::my_exc * ) {
        printf( "BROKEN: unreachable\n" );
        return 1;
    } catch( ns::my_exc & ) {
        printf( "BROKEN: unreachable\n" );
        return 1;
    }
    printf( "ok: a catch-only file linked\n" );
    return 0;
}
