/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing_flag_help.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:44:24 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:45:13 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"
#include <stdio.h>

long	ft_atol_pos(char *str)
{
	long	res;
	int		i;

	if (!str || !str[0])
		return (-1);
	i = 0;
	if (str[0] == '+')
		i++;
	if (!str[i])
		return (-1);
	res = 0;
	while (str[i])
	{
		if (str[i] < '0' || str[i] > '9')
			return (-1);
		if (res > (9223372036854775807L - (str[i] - '0')) / 10)
			return (-1);
		res = res * 10 + (str[i] - '0');
		i++;
	}
	return (res);
}

int	parse_int_field(char *name, char *str, int *out)
{
	long	val;

	val = ft_atol_pos(str);
	if (val <= 0 || val > 2147483647)
	{
		printf("Error: invalid %s '%s': must be a positive integer.\n",
			name, str);
		return (0);
	}
	*out = (int)val;
	return (1);
}

int	parse_long_field(char *name, char *str, long *out)
{
	long	val;

	val = ft_atol_pos(str);
	if (val <= 0)
	{
		printf("Error: invalid %s '%s': must be a positive number (> 0).\n",
			name, str);
		return (0);
	}
	*out = val;
	return (1);
}

int	parse_cooldown_field(char *str, int *out)
{
	long	val;

	val = ft_atol_pos(str);
	if (val < 0 || val > 2147483647)
	{
		printf("Error: invalid dongle_cooldown '%s': must be >= 0.\n",
			str);
		return (0);
	}
	*out = (int)val;
	return (1);
}

int	first_parse(int argc, char **argv, t_flag *flag)
{
	if (!argv || !flag || argc != 9)
	{
		printf("Error: expected 8 arguments, got %d.\n", argc - 1);
		return (0);
	}
	return (1);
}
