#include "time.h"
#include <sys/time.h>

long get_current_time(void)
{
    struct timeval  tv;

    gettimeofday(&tv, NULL);
    return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}

long get_elapsed_time(long start_time)
{
    return (get_current_time() - start_time);
}