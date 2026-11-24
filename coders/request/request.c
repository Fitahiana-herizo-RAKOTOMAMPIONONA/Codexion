/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   request.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/18 15:31:46 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/19 09:39:54 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "request.h"
#include <stdlib.h>
#include "../flag/flag.h"

t_request create_request(int coder_id, long request_time, long deadline)
{
    t_request request;

    request.coder_id = coder_id;
    request.request_time = request_time;
    request.deadline = deadline;
    return (request);
}


int init_requests(t_request_queue *queue, int capacity)
{
    if (!queue || capacity <= 0)
        return (0);

    queue->requests = malloc(sizeof(t_request) * capacity);
    if (!queue->requests)
        return (0);

    queue->size = 0;
    queue->capacity = capacity;
    return (1);
}

int add_request(t_request_queue *queue, t_request request)
{
    t_request   *new_requests;
    int         i;
    int         new_capacity;

    if (!queue || !queue->requests)
        return (0);

    if (queue->size == queue->capacity)
    {
        new_capacity = queue->capacity * 2;
        new_requests = malloc(sizeof(t_request) * new_capacity);
        if (!new_requests)
            return (0);

        i = 0;
        while (i < queue->size)
        {
            new_requests[i] = queue->requests[i];
            i++;
        }
        free(queue->requests);
        queue->requests = new_requests;
        queue->capacity = new_capacity;
    }

    queue->requests[queue->size] = request;
    queue->size++;
    return (1);
}

int compare_request(t_request a, t_request b, t_scheduler scheduler)
{
    if (scheduler == FIFO)
    {
        if (a.request_time != b.request_time)
            return (a.request_time < b.request_time);
    }
    else if (scheduler == EDF)
    {
        if (a.deadline != b.deadline)
            return (a.deadline < b.deadline);
    }
    return (a.coder_id < b.coder_id);
}

void free_requests(t_request_queue *queue)
{
    if (!queue)
        return ;
    free(queue->requests);
    queue->requests = NULL;
    queue->size = 0;
    queue->capacity = 0;
}