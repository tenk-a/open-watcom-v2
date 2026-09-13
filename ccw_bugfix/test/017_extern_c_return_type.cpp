/* 017 - redeclaring an extern "C" function whose return type is a
 *       function pointer
 *
 * The typedef below has exactly the same shape as the FARPROC in the
 * platform headers.  The only difference is where each typedef was written:
 * the platform's is inside an extern "C" block, ours is not.  That is a
 * property of the name, not of the type, so the redeclaration has to be
 * accepted.
 *
 * Compiling this file (with <windows.h> included) is the test.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

typedef int (__stdcall *my_farproc)();

extern "C" __declspec(dllimport) my_farproc __stdcall GetProcAddress( HMODULE, LPCSTR );

int main()
{
    printf( "ok: the redeclaration was accepted\n" );
    return GetProcAddress( 0, "x" ) ? 1 : 0;
}
