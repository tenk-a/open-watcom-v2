/* 025b - an object initialised from a temporary
 *
 * The object must still be destroyed at the end of its scope.
 *
 * Compile with -xst and run.
 */
#include <stdio.h>

inline void *operator new( unsigned, void *p ) { return p; }

struct C {
    static int live;
    int v;
    C() : v( 0 )                    { ++live; }
    explicit C( int x ) : v( x )    { ++live; }
    C( const C &o ) : v( o.v )      { ++live; }
    C &operator=( const C &o )      { v = o.v; return *this; }
    ~C()                            { --live; }
};
int C::live = 0;

template <class T> class Opt {
    union st { char b[sizeof( T )]; double d; void *p; long l; };
    st   s;
    bool has;
    typedef void (Opt::*bool_type)() const;
    void true_bool() const {}
    T *ptr() { return reinterpret_cast<T *>( s.b ); }
    void construct( const T &v ) { ::new( static_cast<void *>( ptr() ) ) T( v ); has = true; }
    void destroy() { if( has ) { ptr()->~T(); has = false; } }
public:
    Opt() : has( false ) {}
    Opt( const T &v ) : has( false ) { construct( v ); }
    Opt( const Opt &o ) : has( false ) { if( o.has ) construct( *const_cast<Opt &>( o ).ptr() ); }
    ~Opt() { destroy(); }
    Opt &operator=( const Opt &o )
    {
        if( this != &o ) {
            if( o.has ) {
                if( has ) *ptr() = *const_cast<Opt &>( o ).ptr();
                else      construct( *const_cast<Opt &>( o ).ptr() );
            } else {
                destroy();
            }
        }
        return *this;
    }
    bool has_value() const { return has; }
    operator bool_type() const { return has ? &Opt::true_bool : 0; }
    T &value() { return *ptr(); }
    void reset() { destroy(); }
};

int main()
{
    int after_temp;
    int after_lval;

    {
        Opt<C> o( C( 3 ) );
        printf( "" );
    }
    after_temp = C::live;
    C::live = 0;
    {
        C t( 3 );
        {
            Opt<C> o( t );
            printf( "" );
        }
        printf( "" );
    }
    after_lval = C::live;

    if( after_temp == 0 && after_lval == 0 ) {
        printf( "ok: the object built from a temporary was destroyed\n" );
        return 0;
    }
    printf( "BROKEN: live after temp=%d (want 0) after lvalue=%d (want 0)\n",
            after_temp, after_lval );
    return 1;
}
