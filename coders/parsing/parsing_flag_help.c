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

int	first_parse(int argc, char **argv, t_flag *flag)
{
	if (!argv || !flag || argc != 9)
	{
		printf("Error: numbers of argument must 8.\n");
		return (0);
	}
	return (1);
}
