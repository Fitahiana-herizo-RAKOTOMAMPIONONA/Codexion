/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap2.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:38:45 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:39:02 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

int	heap_remove_at(t_heap *heap, int index, t_scheduler scheduler)
{
	if (!heap || index < 0 || index >= heap->queue.size)
		return (0);
	heap->queue.size--;
	if (index < heap->queue.size)
	{
		heap->queue.requests[index] = heap->queue.requests[heap->queue.size];
		heap_down(heap, index, scheduler);
		heap_up(heap, index, scheduler);
	}
	return (1);
}

int	heap_extract(t_heap *heap, t_request *request, t_scheduler scheduler)
{
	if (!heap || !request || heap->queue.size == 0)
		return (0);
	*request = heap->queue.requests[0];
	return (heap_remove_at(heap, 0, scheduler));
}

int	heap_peek(t_heap *heap, t_request *request)
{
	if (!heap || !request || heap->queue.size == 0)
		return (0);
	*request = heap->queue.requests[0];
	return (1);
}
