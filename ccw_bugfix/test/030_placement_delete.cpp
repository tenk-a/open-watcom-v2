/* 030 - placement forms of operator delete
 *
 * A deallocation function has to return void and take void* first; it may
 * take further parameters, and the name may be overloaded.  That is what
 * makes the standard nothrow form declarable:
 *
 *     void operator delete( void *, const std::nothrow_t & ) throw();
 *
 * It is the function the compiler calls when a constructor throws during
 * new (nothrow) T, so without it such an allocation leaks.
 *
 * Compiling and running this file is the test.
 */
#include <stdio.h>
#include <stddef.h>

struct my_nothrow_t { };
static const my_nothrow_t my_nothrow = my_nothrow_t();

static int placement_delete_calls = 0;
static int usual_delete_calls     = 0;

void *operator new( size_t n, const my_nothrow_t & ) throw();
void  operator delete( void *, const my_nothrow_t & ) throw();

void *operator new( size_t n, const my_nothrow_t & ) throw()
{
    return operator new( n );
}

void operator delete( void *p, const my_nothrow_t & ) throw()
{
    ++placement_delete_calls;
    operator delete( p );
}

struct WithPlacement {
    int v;
    WithPlacement() : v( 1 ) {}
    void *operator new( size_t n )                     { return ::operator new( n ); }
    void  operator delete( void *p )                   { ++usual_delete_calls; ::operator delete( p ); }
    void  operator delete( void *p, const my_nothrow_t & ) { ++placement_delete_calls; ::operator delete( p ); }
};

struct OnlyPlacement {
    int v;
    OnlyPlacement() : v( 2 ) {}
    /* only a placement form here: the global usual one must stay visible */
    void operator delete( void *p, const my_nothrow_t & ) { ++placement_delete_calls; ::operator delete( p ); }
};

int main()
{
    int bad = 0;

    {
        WithPlacement *p = new WithPlacement;
        if( p->v != 1 ) { printf( "BROKEN: ctor\n" ); bad = 1; }
        delete p;
        if( usual_delete_calls != 1 ) {
            printf( "BROKEN: the usual operator delete was not used\n" );
            bad = 1;
        }
    }
    {
        OnlyPlacement *p = new OnlyPlacement;
        delete p;                         /* must reach the global operator delete */
    }
    {
        void *raw = operator new( sizeof( int ), my_nothrow );
        operator delete( raw, my_nothrow );
        if( placement_delete_calls != 1 ) {
            printf( "BROKEN: the placement operator delete was not called\n" );
            bad = 1;
        }
    }

    if( !bad )
        printf( "ok: placement operator delete is declarable and callable\n" );
    return bad;
}
