#ifndef DONGLE_H
# define DONGLE_H

#include "codexion.h"

typedef struct s_dongle
{
    int             id;
    int             available;
    long            available_at;
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
} t_dongle;

#endif