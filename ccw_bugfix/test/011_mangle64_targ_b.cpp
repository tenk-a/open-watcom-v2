/* 011 - the other file; see 011_mangle64_targ.cpp */
template <long long N, long long D> struct rat64 { };
template <int N, int D>             struct rat32 { };

int takes_rat64( rat64<1, 1> )                  { return 42; }
int takes_rat32( rat32<1, 1> )                  { return 42; }
int takes_big( rat64<1000000000000LL, 3LL> )    { return 42; }
