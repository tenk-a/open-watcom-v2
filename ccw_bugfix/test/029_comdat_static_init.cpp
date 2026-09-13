/* 029 - the initialiser of a class template's static data member
 *
 * Reg<int>::id is a single object: the linker keeps one copy no matter how
 * many files instantiate it.  Its initialiser therefore has to run once, not
 * once per file -- a counting initialiser must leave the count at 1.
 *
 * Link this file together with 029_comdat_static_init_b.cpp.
 */
#include <stdio.h>
#include "029_comdat_static_init.h"

int counter = 0;
int next_id() { return ++counter; }

int main()
{
    int v    = *Reg<int>::addr();
    int runs = counter;

    other_file_touch();

    if( runs == 1 && counter == 1 && v == 1 ) {
        printf( "ok: the initialiser ran once\n" );
        return 0;
    }
    printf( "BROKEN: the initialiser ran %d time(s) (want 1); id is %d (want 1)\n",
            counter, v );
    return 1;
}
