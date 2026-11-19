/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 09:29:49 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/19 09:49:50 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SCHEDULER_H
# define SCHEDULER_H

# include "../simulation/simulation.h"

void    *scheduler_routine(void *arg);
int     submit_request(t_simulation *sim, t_coder *coder);
int     wait_for_grant(t_coder *coder);

#endif