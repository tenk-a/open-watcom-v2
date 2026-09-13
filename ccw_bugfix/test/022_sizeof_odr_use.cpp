/* 022 - a construction inside sizeof
 *
 * The operand of sizeof is never evaluated, so naming a constructor there
 * must not count as using it.  A class that only DECLARES its copy
 * constructor (the usual way to make a type non-copyable) has no body to
 * link against, so if the reference is emitted the link fails.
 *
 * Linking this file is the test.
 */
#include <stdio.h>

typedef char yes_t;
struct no_t { char pad[2]; };

template <class T> const T &clval();

template <class T>
struct is_copy_ctorable {
    template <class U> static yes_t probe( char (*)[sizeof( ( U( clval<U>() ), 0 ) )] );
    template <class U> static no_t  probe( ... );
    enum { value = sizeof( probe<T>( 0 ) ) == sizeof( yes_t ) };
};

struct NonCopyable {
    NonCopyable() {}
    ~NonCopyable() {}
private:
    NonCopyable( const NonCopyable & );      /* declared, never defined */
};

NonCopyable g_obj;                           /* the type must be used in this file */

int main()
{
    printf( "ok: linked; sizeof did not reference the constructor (value=%d)\n",
            (int)is_copy_ctorable<NonCopyable>::value );
    return 0;
}
