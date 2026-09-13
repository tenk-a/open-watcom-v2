/* 025 - an array of objects with a destructor, under -xs
 *
 * All three of these together are needed: the objects live in an ARRAY, the
 * class has a non-trivial destructor, and one of its member functions throws
 * a type derived from std::exception.  The throw is never executed -- only
 * its presence matters.  When the bookkeeping that decides how far to unwind
 * is off by one entry, the enclosing scope's objects are destroyed early and
 * the program then reads freed memory or reports a corrupted stack.
 *
 * Compile with -xs and run.
 */
#include <stdio.h>
#include <exception>

struct E : public std::exception {
    E() {}
    virtual ~E() throw() {}
};

static int g_live = 0;

struct Payload {
    char v_;
    Payload( char c ) : v_( c )              { ++g_live; }
    Payload( const Payload &o ) : v_( o.v_ ) { ++g_live; }
    Payload &operator=( const Payload &o )   { v_ = o.v_; return *this; }
    ~Payload()                               { --g_live; }
    int get() const { return (int)v_; }
};

class Holder {
    Payload *p_;
public:
    Holder() : p_( 0 ) {}
    Holder( const Payload &v ) : p_( new Payload( v ) ) {}
    Holder( const Holder &o ) : p_( o.p_ ? new Payload( *o.p_ ) : 0 ) {}
    Holder &operator=( const Holder &o )
    {
        if( this != &o ) {
            delete p_;
            p_ = o.p_ ? new Payload( *o.p_ ) : 0;
        }
        return *this;
    }
    ~Holder() { delete p_; }
    int call( int x ) const
    {
        if( !p_ )
            throw E();
        return x + p_->get();
    }
};

int main()
{
    int r0 = 0, r1 = 0;

    {
        Payload src( 1 );
        Holder  f = src;
        Holder  c( f );
        Payload other( 2 );

        c = other;
        {
            Holder hv[2];
            hv[0] = f;
            hv[1] = c;
            r0 = hv[0].call( 10 );
            r1 = hv[1].call( 10 );
        }
    }

    if( r0 == 11 && r1 == 12 && g_live == 0 ) {
        printf( "ok: the objects were destroyed exactly once\n" );
        return 0;
    }
    printf( "BROKEN: r0=%d (want 11) r1=%d (want 12) live=%d (want 0)\n",
            r0, r1, g_live );
    return 1;
}
