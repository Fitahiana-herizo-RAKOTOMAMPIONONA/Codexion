/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_print_format.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 08:29:23 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/24 09:06:18 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "utils.h"

void print_format(t_simulation *sim, t_action action,
    long timestamp, int coder)
{
    pthread_mutex_lock(&sim->print_mutex);

    printf("%ld %d ", timestamp, coder);
    if (action == TAKE)
        printf("has taken a dongle");
    else if (action == COMPILE)
        printf("is compiling");
    else if (action == DEBUG)
        printf("is debugging");
    else if (action == REFACTOR)
        printf("is refactoring");
    else if (action == BURNOUT)
        printf("burned out");
    printf("\n");

    pthread_mutex_unlock(&sim->print_mutex);
}