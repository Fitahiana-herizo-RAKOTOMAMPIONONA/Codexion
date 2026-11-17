#include <stdio.h>
#include "flag/flag.h"
#include "utils/utils.h"
#include "simulation/simulation.h"




void status_coder_can_take(t_simulation *sim)
{
    int i;

    printf(" ============ STATUS DONGLE =============\n");
    i = 0;
    while (i < sim->flag.number_of_coders)
    {
        printf("%d\n",can_take_dongles(&sim->coders[i], get_current_time()));
        i++;
    }
}

void status_dongle(t_simulation *sim)
{
    int i;

    printf(" ============ STATUS DONGLE =============\n");
    i = 0;
    while (i < sim->flag.number_of_coders)
    {
        printf("Dongle %d : %s | Available at: %ld\n",
            sim->dongles[i].id,
            sim->dongles[i].available ? "OCCUPIED" : "FREE",
            sim->dongles[i].available_at);
        i++;
    }
}

int main(int argc, char **argv)
{
    t_simulation sim;
    int debug;

    debug = 1;
    sim.start_time = get_current_time();
    if (!parsing_flag(argc, argv, &sim.flag))
        return (1);
    
    init_coders(&sim);
    init_dongle(&sim);
    assign_dongle(&sim);
    if (debug)
    {
        int i = 0;
        while (i < sim.flag.number_of_coders)
        {
            printf("Coder ID: %d        left: %d    right: %d\n", sim.coders[i].id, sim.coders[i].left->id, sim.coders[i].right->id);
            i++;
        }
        i = 0;
        while (i < sim.flag.number_of_coders)
        {
            printf("Dongle ID: %d  Available at %ld  isAvalaible %d \n", sim.dongles[i].id, sim.dongles[i].available_at, sim.dongles[i].available);
            i++;
        }
        i = 0;
        status_dongle(&sim);
        take_dongles(&sim, &sim.coders[0], get_current_time());
        status_dongle(&sim);
        release_dongles(&sim.coders[0], get_current_time(), sim.flag.dongle_cooldown);
        status_dongle(&sim);
    }
    free_coders_dongles(&sim);
}
