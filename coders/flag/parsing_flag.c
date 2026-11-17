/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing_flag.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 08:29:40 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/17 14:30:55 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "flag.h"
#include "../utils/utils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int	is_number(char *str)
{
	int	i;

	if (!str || !str[0])
		return (0);
	i = 0;
	while (str[i])
	{
		if (str[i] < '0' || str[i] > '9')
			return (0);
		i++;
	}
	return (1);
}

static int	parse_int(char *str, int *value)
{
	if (!is_number(str))
		return (0);
	*value = atoi(str);
	if (*value <= 0)
		return (0);
	return (1);
}

static int	parse_int_zero(char *str, int *value)
{
	if (!is_number(str))
		return (0);
	*value = atoi(str);
	if (*value < 0)
		return (0);
	return (1);
}

static int	parse_long(char *str, long *value)
{
	if (!is_number(str))
		return (0);
	*value = atol(str);
	if (*value <= 0)
		return (0);
	return (1);
}

int	parsing_flag(int argc, char **argv, t_flag *flag)
{
	if (!argv || !flag || argc != 9)
	{
		printf("Error: numbers of argument must 8.\n");
		return (0);
	}
	if (!parse_int(argv[1], &flag->number_of_coders)
        || !parse_long(argv[2], &flag->time_to_burnout)
        || !parse_long(argv[3], &flag->time_to_compile)
        || !parse_long(argv[4], &flag->time_to_debug)
        || !parse_long(argv[5], &flag->time_to_refactor)
        || !parse_int(argv[6], &flag->number_of_compiles_required)
        || !parse_int_zero(argv[7], &flag->dongle_cooldown))
    {
        printf("Error: number argument invalid.\n");
        return (0);
    }
	if (strcmp(ft_str_tolower(argv[8]), "fifo") == 0)
		flag->scheduler = FIFO;
	else if (strcmp(ft_str_tolower(argv[8]), "edf") == 0)
		flag->scheduler = EDF;
	else
	{
		printf("Error: scheduler invalid (fifo or edf).\n");
		return (0);
	}
	return (1);
}