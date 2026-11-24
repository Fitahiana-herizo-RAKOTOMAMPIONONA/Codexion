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
        printf("Dongle %d : %s | Available at: %ld   current TIme %ld\n",
            sim->dongles[i].id,
            sim->dongles[i].available ? "OCCUPIED" : "FREE",
            sim->dongles[i].available_at,
            get_current_time());
        i++;
    }
}

int join_simulation(t_simulation *sim)
{
    int i;

    i = 0;
    while (i < sim->flag.number_of_coders)
    {
        pthread_join(sim->coders[i].thread, NULL);
        i++;
    }
    pthread_join(sim->scheduler_thread, NULL);
    return (1);
}

int initilize_simulation(t_simulation *sim)
{
    if (!init_coders(sim))
    {
        printf("Error initialisation coders");
        return (0);
    }
    if (!init_dongle(sim))
    {
        printf("Error initialisation dongle");
        free_coders_dongles(sim);
        return (0);
    }
    assign_dongle(sim);
    init_heap(&sim->heap, sim->flag.number_of_coders);
    return (1);
}


int main(int argc, char **argv)
{
    t_simulation sim;

    if (!parsing_flag(argc, argv, &sim.flag))
        return (1);
    if (!initilize_simulation(&sim))
        return (1);
        
    if (!init_simulation_sync(&sim))
    {
        printf("Error initializing simulation synchronization\n");
        return (1);
    }

    if (!start_simulation(&sim))
        return (1);
    join_simulation(&sim);
    free_coders_dongles(&sim);
    return (0);
}