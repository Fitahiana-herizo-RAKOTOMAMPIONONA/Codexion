/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/18 14:24:06 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/19 09:43:12 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HEAP_H
#define HEAP_H

# include "../request/request.h"
# include "../flag/flag.h"

typedef struct s_heap
{
    t_request_queue queue;
}   t_heap;

int     init_heap(t_heap *heap, int capacity);
int     heap_insert(t_heap *heap, t_request request, t_scheduler scheduler);
int     heap_extract(t_heap *heap, t_request *request, t_scheduler scheduler);
int     heap_peek(t_heap *heap, t_request *request);
void    heap_up(t_heap *heap, int index, t_scheduler scheduler);
void    heap_down(t_heap *heap, int index, t_scheduler scheduler);
#endif