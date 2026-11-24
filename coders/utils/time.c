#include "time.h"
#include <sys/time.h>
#include "../simulation/simulation.h"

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

void precise_sleep(long duration_ms)
{
    struct timespec req;

    req.tv_sec = duration_ms / 1000;
    req.tv_nsec = (duration_ms % 1000) * 1000000L;

    while (nanosleep(&req, &req) == -1)
    {}
}

