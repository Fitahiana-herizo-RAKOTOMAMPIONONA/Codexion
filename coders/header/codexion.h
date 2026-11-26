/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:04:44 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 11:35:46 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include "../utils/utils.h"
# include <pthread.h>
# include <stdlib.h>

typedef struct s_simulation	t_simulation;

typedef enum s_scheduler
{
	FIFO,
	EDF
}							t_scheduler;

typedef struct s_request
{
	int						coder_id;
	long					request_time;
	long					deadline;
}							t_request;

typedef struct s_request_queue
{
	t_request				*requests;
	int						size;
	int						capacity;
}							t_request_queue;

typedef struct s_heap
{
	t_request_queue			queue;
}							t_heap;

typedef struct s_flag
{
	int						number_of_coders;
	long					time_to_burnout;
	long					time_to_compile;
	long					time_to_debug;
	long					time_to_refactor;
	int						number_of_compiles_required;
	int						dongle_cooldown;
	t_scheduler				scheduler;
}							t_flag;

typedef struct s_dongle
{
	int						id;
	int						available;
	long					available_at;
	pthread_mutex_t			mutex;
	pthread_cond_t			cond;
}							t_dongle;

typedef struct s_coder
{
	int						id;
	int						compile_count;
	long					last_compile_start;
	pthread_t				thread;
	t_dongle				*left;
	t_dongle				*right;
	pthread_mutex_t			mutex;
	pthread_cond_t			cond;
	int						granted;
	int						waiting;
	t_simulation			*sim;
}							t_coder;

typedef struct s_simulation
{
	t_flag					flag;
	t_coder					*coders;
	t_dongle				*dongles;
	long					start_time;
	int						stop;
	t_heap					heap;
	pthread_t				scheduler_thread;
	pthread_t				monitor;
	pthread_mutex_t			print_mutex;
	pthread_mutex_t			state_mutex;
	pthread_mutex_t			scheduler_mutex;
	pthread_cond_t			scheduler_cond;
	pthread_cond_t			sleep_cond;
}							t_simulation;

int							init_requests(t_request_queue *queue, int capacity);
int							add_request(t_request_queue *queue,
								t_request request);
int							compare_request(t_request a, t_request b,
								t_scheduler scheduler);
void						free_requests(t_request_queue *queue);
t_request					create_request(int coder_id, long request_time,
								long deadline);

int							parsing_flag(int argc, char **argv, t_flag *flag);
int							first_parse(int argc, char **argv, t_flag *flag);
int							parse_int_field(char *name, char *str, int *out);
int							parse_long_field(char *name, char *str, long *out);
int							parse_cooldown_field(char *str, int *out);
long						ft_atol_pos(char *str);

int							init_heap(t_heap *heap, int capacity);
int							heap_insert(t_heap *heap, t_request request,
								t_scheduler scheduler);
int							heap_extract(t_heap *heap, t_request *request,
								t_scheduler scheduler);
int							heap_peek(t_heap *heap, t_request *request);
int							heap_remove_at(t_heap *heap, int index,
								t_scheduler scheduler);
void						heap_up(t_heap *heap, int index,
								t_scheduler scheduler);
void						heap_down(t_heap *heap, int index,
								t_scheduler scheduler);

t_coder						*find_coder(t_simulation *sim, int coder_id);
void						*scheduler_routine(void *arg);
int							submit_request(t_simulation *sim, t_coder *coder);
int							wait_for_grant(t_coder *coder);

int							check_burnout(t_simulation *sim, t_coder *coder);
void						*monitor_routine(void *arg);

int							init_coders(t_simulation *sim);
int							init_dongle(t_simulation *sim);
void						free_coders_dongles(t_simulation *sim);
void						destroy_coders_mutexes(t_simulation *sim,
								int count);
void						assign_dongle(t_simulation *sim);

int							take_dongles(t_simulation *sim, t_coder *coder,
								long current_time);
void						release_dongles(t_simulation *sim, t_coder *coder,
								long current_time, int dongle_cooldown);
int							can_take_dongles(t_coder *coder, long current_time);

int							debug(t_simulation *sim, t_coder *coder);
int							refactoring(t_simulation *sim, t_coder *coder);
int							compile(t_simulation *sim, t_coder *coder);
void						*coder_routine(void *arg);

int							start_simulation(t_simulation *sim);
int							init_simulation_sync(t_simulation *sim);
int							simulation_stopped(t_simulation *sim);
int							join_simulation(t_simulation *sim);
int							initilize_simulation(t_simulation *sim);

#endif
