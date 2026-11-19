/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/18 14:47:43 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/19 09:42:51 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "heap.h"
#include "../request/request.h"
#include "../flag/flag.h"

int init_heap(t_heap *heap, int capacity)
{
    if (!heap)
        return (0);
    return (init_requests(&heap->queue, capacity));
}

void heap_up(t_heap *heap, int index, t_scheduler scheduler)
{
    int         parent;
    t_request   temp;

    while (index > 0)
    {
        parent = (index - 1) / 2;
        if (!compare_request(heap->queue.requests[index],
                heap->queue.requests[parent], scheduler))
            break ;
        temp = heap->queue.requests[index];
        heap->queue.requests[index] = heap->queue.requests[parent];
        heap->queue.requests[parent] = temp;
        index = parent;
    }
}

int heap_insert(t_heap *heap, t_request request, t_scheduler scheduler)
{
    int index;

    if (!heap)
        return (0);
    if (!add_request(&heap->queue, request))
        return (0);
    index = heap->queue.size - 1;
    heap_up(heap, index, scheduler);
    return (1);
}

void heap_down(t_heap *heap, int index, t_scheduler scheduler)
{
    int         left;
    int         right;
    int         priority;
    t_request   temp;

    while (1)
    {
        left = 2 * index + 1;
        right = 2 * index + 2;
        priority = index;
        if (left < heap->queue.size
            && compare_request(heap->queue.requests[left],
                heap->queue.requests[priority], scheduler))
            priority = left;
        if (right < heap->queue.size
            && compare_request(heap->queue.requests[right],
                heap->queue.requests[priority], scheduler))
            priority = right;
        if (priority == index)
            break ;
        temp = heap->queue.requests[index];
        heap->queue.requests[index] = heap->queue.requests[priority];
        heap->queue.requests[priority] = temp;
        index = priority;
    }
}

int heap_extract(t_heap *heap, t_request *request, t_scheduler scheduler)
{
    if (!heap || !request || heap->queue.size == 0)
        return (0);
    *request = heap->queue.requests[0];
    heap->queue.size--;
    if (heap->queue.size > 0)
    {
        heap->queue.requests[0] =
            heap->queue.requests[heap->queue.size];
        heap_down(heap, 0, scheduler);
    }
    return (1);
}

int heap_peek(t_heap *heap, t_request *request)
{
    if (!heap || !request || heap->queue.size == 0)
        return (0);
    *request = heap->queue.requests[0];
    return (1);
}