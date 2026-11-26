/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing_flag.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 08:29:40 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:45:05 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../utils/utils.h"
#include <stdio.h>
#include <string.h>

static int	parse_scheduler(char *str, t_scheduler *sched)
{
	char	*lower;

	lower = ft_str_tolower(str);
	if (strcmp(lower, "fifo") == 0)
		*sched = FIFO;
	else if (strcmp(lower, "edf") == 0)
		*sched = EDF;
	else
	{
		printf("Error: invalid scheduler '%s': must be 'fifo' or 'edf'.\n",
			str);
		return (0);
	}
	return (1);
}

int	parsing_flag(int argc, char **argv, t_flag *flag)
{
	if (!first_parse(argc, argv, flag))
		return (0);
	if (!parse_int_field("number_of_coders", argv[1], &flag->number_of_coders))
		return (0);
	if (!parse_long_field("time_to_burnout", argv[2], &flag->time_to_burnout))
		return (0);
	if (!parse_long_field("time_to_compile", argv[3], &flag->time_to_compile))
		return (0);
	if (!parse_long_field("time_to_debug", argv[4], &flag->time_to_debug))
		return (0);
	if (!parse_long_field("time_to_refactor", argv[5], &flag->time_to_refactor))
		return (0);
	if (!parse_int_field("number_of_compiles_required", argv[6],
			&flag->number_of_compiles_required))
		return (0);
	if (!parse_cooldown_field(argv[7], &flag->dongle_cooldown))
		return (0);
	if (!parse_scheduler(argv[8], &flag->scheduler))
		return (0);
	return (1);
}
