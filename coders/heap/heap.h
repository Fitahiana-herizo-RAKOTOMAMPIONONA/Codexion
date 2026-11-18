/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/18 14:24:06 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/18 14:34:44 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HEAP_H
#define HEAP_H

# include "../request/request.h"

typedef struct s_heap
{
    t_request_queue queue;
}   t_heap;

#endif