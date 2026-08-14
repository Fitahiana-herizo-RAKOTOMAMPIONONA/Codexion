#ifndef CODERS_H
# define CODERS_H

#include "codexion.h"

typedef struct s_coder
{
    int             id;
    int             compile_count;
    long            last_compile_start;
    pthread_t       thread;
} t_coder;

#endif