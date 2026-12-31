/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+    */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 14:43:47 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 14:43:47 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	dongle_release_pair(t_sim *sim, t_dongle *d1, t_dongle *d2)
{
	long	ready_at;

	pthread_mutex_lock(&sim->sched_mutex);
	pthread_mutex_lock(&d1->mutex);
	pthread_mutex_lock(&d2->mutex);
	ready_at = get_time_ms() + sim->dongle_cooldown;
	d1->in_use = 0;
	d2->in_use = 0;
	d1->cooldown_until = ready_at;
	d2->cooldown_until = ready_at;
	pthread_mutex_unlock(&d2->mutex);
	pthread_mutex_unlock(&d1->mutex);
	pthread_cond_broadcast(&sim->sched_cond);
	pthread_mutex_unlock(&sim->sched_mutex);
}

void	wake_all_dongles(t_sim *sim)
{
	pthread_mutex_lock(&sim->sched_mutex);
	pthread_cond_broadcast(&sim->sched_cond);
	pthread_mutex_unlock(&sim->sched_mutex);
}

static int	claim_or_check(t_coder *c, t_dongle *d1, t_dongle *d2, long *wait)
{
	t_req	t1;
	t_req	t2;

	*wait = d1->cooldown_until;
	if (d2->cooldown_until > *wait)
		*wait = d2->cooldown_until;
	if (d1->in_use || d2->in_use)
		return (0);
	if (!heap_peek(&d1->queue, &t1) || !heap_peek(&d2->queue, &t2))
		return (0);
	if (t1.coder_id != c->id || t2.coder_id != c->id)
		return (0);
	if (get_time_ms() < *wait)
		return (1);
	heap_pop(&d1->queue, &t1);
	heap_pop(&d2->queue, &t2);
	d1->in_use = 1;
	d2->in_use = 1;
	return (2);
}

static int	try_claim_pair(t_coder *coder, t_dongle *d1, t_dongle *d2)
{
	long			wait_at;
	int				status;
	struct timespec	ts;

	pthread_mutex_lock(&d1->mutex);
	pthread_mutex_lock(&d2->mutex);
	status = claim_or_check(coder, d1, d2, &wait_at);
	pthread_mutex_unlock(&d2->mutex);
	pthread_mutex_unlock(&d1->mutex);
	if (status == 2)
		return (1);
	if (status == 1)
	{
		ms_to_timespec(wait_at, &ts);
		pthread_cond_timedwait(&coder->sim->sched_cond,
			&coder->sim->sched_mutex, &ts);
	}
	else
		pthread_cond_wait(&coder->sim->sched_cond, &coder->sim->sched_mutex);
	return (0);
}

int	dongle_acquire_pair(t_coder *coder)
{
	t_req	req;
	t_sim	*sim;
	int		ok;

	sim = coder->sim;
	pthread_mutex_lock(&coder->state_mutex);
	req.deadline = coder->last_compile_start + sim->time_to_burnout;
	pthread_mutex_unlock(&coder->state_mutex);
	req.coder_id = coder->id;
	pthread_mutex_lock(&sim->sched_mutex);
	req.seq = sim->next_seq++;
	pthread_mutex_lock(&coder->first->mutex);
	pthread_mutex_lock(&coder->second->mutex);
	ok = (heap_push(&coder->first->queue, req)
			&& heap_push(&coder->second->queue, req));
	pthread_mutex_unlock(&coder->second->mutex);
	pthread_mutex_unlock(&coder->first->mutex);
	while (ok && !is_stopped(sim))
	{
		if (try_claim_pair(coder, coder->first, coder->second))
			return (pthread_mutex_unlock(&sim->sched_mutex), 1);
	}
	pthread_mutex_unlock(&sim->sched_mutex);
	return (0);
}
