/* 029 - the other file; see 029_comdat_static_init.cpp */
#include "029_comdat_static_init.h"

void other_file_touch()
{
    (void)Reg<int>::addr();
}
