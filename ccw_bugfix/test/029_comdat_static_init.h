/* 029 - shared by both files */
#ifndef CCW_029_H
#define CCW_029_H

int next_id();

template <class T>
struct Reg {
    static int id;
    static int *addr() { return &id; }
};

template <class T>
int Reg<T>::id = next_id();      /* one object, so one initialisation */

void other_file_touch();

#endif
