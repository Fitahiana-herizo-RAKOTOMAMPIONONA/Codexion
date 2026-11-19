/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   request.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/18 13:58:30 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/19 10:13:16 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#ifndef REQUEST_H
# define REQUEST_H

# include "../flag/flag.h"

typedef struct s_request
{
    int     coder_id;
    long    request_time;
    long    deadline;
}   t_request;

typedef struct s_request_queue
{
    t_request   *requests;
    int         size;
    int         capacity;
}   t_request_queue;


int         init_requests(t_request_queue *queue, int capacity);
int         add_request(t_request_queue *queue, t_request request);
int         compare_request(t_request a, t_request b, t_scheduler scheduler);
void        free_requests(t_request_queue *queue);
t_request   create_request(int coder_id, long request_time, long deadline);


#endif
