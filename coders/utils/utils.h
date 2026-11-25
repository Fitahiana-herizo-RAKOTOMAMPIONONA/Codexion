/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:32:00 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:32:01 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef UTILS_H
# define UTILS_H

# include "../header/codexion.h"
# include <stdio.h>

typedef struct s_simulation	t_simulation;

typedef enum Action
{
	TAKE,
	COMPILE,
	DEBUG,
	REFACTOR,
	BURNOUT
}							t_action;

char						*ft_str_tolower(char *str);
void						print_format(t_simulation *sim, t_action action,
								long timestamp, int coder);
void						precise_sleep(long duration_ms);
long						get_current_time(void);
long						get_elapsed_time(long start_time);
void						*ft_calloc(size_t nmemb, size_t size);
int							interruptible_sleep(t_simulation *sim,
								long duration);

#endif