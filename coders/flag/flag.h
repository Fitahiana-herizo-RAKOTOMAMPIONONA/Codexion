#ifndef FLAG_H
#define FLAG_H

typedef enum s_scheduler
{
    FIFO,
    EDF
} t_scheduler;

typedef struct s_flag
{
    int number_of_coders;
    int time_to_burnout;
    int time_to_compile;
    int time_to_debug;
    int time_to_refactor;
    int number_of_compiles_required;
    int dongle_cooldown;
    t_scheduler scheduler;
} t_flag;

#endif

