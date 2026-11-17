#include <stdio.h>
#include "flag/flag.h"
#include "utils/utils.h"
#include "simulation/simulation.h"

int main(int argc, char **argv)
{
    t_simulation sim;
    int debug;

    debug = 1;
    if (!parsing_flag(argc, argv, &sim.flag))
        return (1);
    
    if (debug)
    {
        printf("%d", sim.flag.number_of_coders);
        printf("%d", sim.flag.number_of_compiles_required);
        printf("%d", sim.flag.dongle_cooldown);
        printf("%ld", sim.flag.time_to_burnout);
        printf("%ld", sim.flag.time_to_compile);
        printf("%ld", sim.flag.time_to_debug);
        printf("%ld", sim.flag.time_to_refactor);
    }
    init_coders(&sim);
    init_dongle(&sim);
    if (debug)
    {
        int i = 0;
        while (i < sim.flag.number_of_coders)
        {
            printf("Coder ID: %d\n", sim.coders[i].id);
            i++;
        }
    }
    if (debug)
    {
        int i = 0;
        while (i < sim.flag.number_of_coders)
        {
            printf("Dongle ID: %d  Available at %ld  isAvalaible %d \n", sim.dongles[i].id, sim.dongles[i].available_at, sim.dongles[i].available);
            i++;
        }
    }
    free_coders_dongles(&sim);

    printf("%ld", get_current_time());
}