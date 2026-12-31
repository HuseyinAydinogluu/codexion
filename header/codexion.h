/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+    */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 13:17:52 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 13:17:52 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <limits.h>
# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <time.h>
# include <unistd.h>

typedef enum e_sched
{
	CODEX_FIFO,
	CODEX_EDF
}	t_sched;

typedef enum e_state
{
	STATE_DONGLE,
	STATE_COMPILE,
	STATE_DEBUG,
	STATE_REFACTOR,
	STATE_BURNOUT
}	t_state;

typedef struct s_req
{
	long			deadline;
	unsigned long	seq;
	int				coder_id;
}	t_req;

typedef struct s_heap
{
	t_req	*data;
	int		size;
	int		capacity;
	t_sched	sched;
}	t_heap;

typedef struct s_dongle
{
	int				id;
	int				in_use;
	long			cooldown_until;
	pthread_mutex_t	mutex;
	t_heap			queue;
}	t_dongle;

typedef struct s_sim	t_sim;

typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	long			last_compile_start;
	int				compile_count;
	pthread_mutex_t	state_mutex;
	t_dongle		*first;
	t_dongle		*second;
	t_sim			*sim;
}	t_coder;

struct s_sim
{
	int				num_coders;
	long			time_to_burnout;
	long			time_to_compile;
	long			time_to_debug;
	long			time_to_refactor;
	int				compiles_required;
	long			dongle_cooldown;
	t_sched			sched;
	int				stop;
	int				ready;
	unsigned long	next_seq;
	pthread_t		monitor;
	pthread_mutex_t	stop_mutex;
	pthread_mutex_t	log_mutex;
	pthread_mutex_t	sched_mutex;
	pthread_cond_t	sched_cond;
	t_dongle		*dongles;
	t_coder			*coders;
	long			start_time;
};

int		main(int ac, char **av);

int		parse_args(t_sim *sim, int ac, char **av);

long	get_time_ms(void);
void	ms_to_timespec(long target_ms, struct timespec *ts);
void	precise_sleep(t_sim *sim, long duration_ms);

int		dongle_acquire_pair(t_coder *coder);
void	dongle_release_pair(t_sim *sim, t_dongle *d1, t_dongle *d2);
void	wake_all_dongles(t_sim *sim);

int		req_is_higher(t_req a, t_req b, t_sched sched);
void	swap_req(t_req *a, t_req *b);

int		heap_init(t_heap *h, int capacity, t_sched sched);
void	heap_destroy(t_heap *h);
int		heap_peek(const t_heap *h, t_req *out);
int		heap_push(t_heap *h, t_req req);
int		heap_pop(t_heap *h, t_req *out);

int		sim_init(t_sim *sim);
void	sim_destroy(t_sim *sim);

int		is_stopped(t_sim *sim);
void	set_stopped(t_sim *sim);
void	log_state(t_coder *coder, t_state state);

void	*coder_routine(void *arg);

void	*monitor_routine(void *arg);

#endif
