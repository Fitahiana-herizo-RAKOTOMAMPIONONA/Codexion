/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coders.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 08:29:51 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/16 11:58:03 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODERS_H
# define CODERS_H

#include <pthread.h>

typedef struct s_coder
{
    int             id;
    int             compile_count;
    long            last_compile_start;
    pthread_t       thread;
}   t_coder;

#endif