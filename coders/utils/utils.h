#ifndef UTILS_H
#define UTILS_H

# include <stdio.h>

typedef enum Action
{
    TAKE,
    COMPILE,
    DEBUG,
    REFACTOR,
    BURNOUT
} t_action;


char    *ft_str_tolower(char *str);
void    print_format(t_action action, long timestamp, int coder);
void    precise_sleep(long duration_ms);
long    get_current_time(void);
long    get_elapsed_time(long start_time);
void	*ft_calloc(size_t nmemb, size_t size);

#endif