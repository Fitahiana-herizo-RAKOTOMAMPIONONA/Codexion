/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   action_coders2.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:32:50 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:33:09 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

int	can_take_dongles(t_coder *coder, long current_time)
{
	if (coder->left->available == 0 && coder->right->available == 0)
		if (current_time >= coder->left->available_at
			&& current_time >= coder->right->available_at)
			return (1);
	return (0);
}
