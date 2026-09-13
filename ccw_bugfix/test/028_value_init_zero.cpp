/* 028 - value-initialising a class that has no constructor of its own
 *
 * T() zero-initialises every member of such a class, in all of its
 * spellings: the expression T(), a mem-initialiser v_(), the copy
 * T x = T(), and new T().  new T without the parentheses is the one form
 * that deliberately leaves the object alone.
 */
#include <stdio.h>
#include <new>

struct Point { int x; int y; };

template <class T> struct Holder {
    T v_;
    Holder() : v_() {}
};

struct VPoint { int x; int y; virtual ~VPoint() {} };

struct NoCopyBase {
protected:
    NoCopyBase() {}
private:
    NoCopyBase( const NoCopyBase & );
};
struct NoCopy : NoCopyBase { int x; };
static NoCopy no_copy_static;
inline NoCopy &no_copy_local() { static NoCopy c; return c; }

/* Dirty the stack so a missing initialisation shows up. */
static void dirty_stack()
{
    volatile char buf[512];
    for( int i = 0; i < 512; ++i )
        buf[i] = (char)0xA5;
}

static int bad;

static void chk( const char *what, int x, int y )
{
    if( x != 0 || y != 0 ) {
        printf( "BROKEN: %-28s -> {%d,%d} (want {0,0})\n", what, x, y );
        bad = 1;
    }
}

int main()
{
    dirty_stack();
    {
        Holder<Point> h;
        Holder<int>   hi;
        chk( "mem-initialiser v_()", h.v_.x, h.v_.y );
        if( hi.v_ != 0 ) { printf( "BROKEN: scalar mem-initialiser\n" ); bad = 1; }
    }
    dirty_stack();
    {
        Point p = Point();
        chk( "Point p = Point()", p.x, p.y );
    }
    dirty_stack();
    {
        char  buf[sizeof( Point ) * 2];
        Point *p;
        for( unsigned i = 0; i < sizeof( buf ); ++i )
            buf[i] = (char)0xCD;
        p = ::new( (void *)buf ) Point();
        chk( "new (buf) Point()", p->x, p->y );
    }
    dirty_stack();
    {
        char buf[sizeof( int ) * 2];
        int *p;
        for( unsigned i = 0; i < sizeof( buf ); ++i )
            buf[i] = (char)0xCD;
        p = ::new( (void *)buf ) int();
        if( *p != 0 ) { printf( "BROKEN: new (buf) int() -> %d\n", *p ); bad = 1; }
    }
    {
        Point *p = new Point();
        chk( "new Point()", p->x, p->y );
        delete p;
    }
    dirty_stack();
    {
        Holder<VPoint> hv;
        chk( "mem-initialiser v_() (vptr)", hv.v_.x, hv.v_.y );
    }
    dirty_stack();
    {
        VPoint v = VPoint();
        chk( "VPoint v = VPoint()", v.x, v.y );
    }
    {
        VPoint *p = new VPoint();
        chk( "new VPoint()", p->x, p->y );
        delete p;
    }
    {
        NoCopy local;
        (void)local;
        (void)no_copy_static;
        (void)no_copy_local();
    }

    if( !bad )
        printf( "ok: value-initialisation zeroes the members\n" );
    return bad;
}
