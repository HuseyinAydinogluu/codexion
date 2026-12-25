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

void	dongle_release(t_sim *sim, t_dongle *dongle)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->in_use = 0;
	dongle->cooldown_until = get_time_ms() + sim->dongle_cooldown;
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}
void    wake_all_dongles(t_sim *sim)
{
    int i;

    i = 0;
    while (i < sim->num_coders)
    {
        pthread_mutex_lock(&sim->dongles[i].mutex);
        pthread_cond_broadcast(&sim->dongles[i].cond);
        pthread_mutex_unlock(&sim->dongles[i].mutex);
        i++;
    }
}

static t_req	build_req(t_coder *coder)
{
	t_req	req;
	long	start;

	pthread_mutex_lock(&coder->state_mutex);
	start = coder->last_compile_start;
	pthread_mutex_unlock(&coder->state_mutex);
	req.coder_id = coder->id;
	req.deadline = start + coder->sim->time_to_burnout;
	req.seq = 0;
	return (req);
}

static int	try_acquire_step(t_coder *coder, t_dongle *dongle)
{
	t_req			top;
	struct timespec	ts;
	long			now;
	int				is_turn;

	heap_peek(&dongle->queue, &top);
	now = get_time_ms();
	is_turn = (top.coder_id == coder->id);
	if (!dongle->in_use && is_turn && now >= dongle->cooldown_until)
	{
		heap_pop(&dongle->queue, &top);
		dongle->in_use = 1;
		return (1);
	}
	if (!dongle->in_use && is_turn && now < dongle->cooldown_until)
	{
		ms_to_timespec(dongle->cooldown_until, &ts);
		pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &ts);
	}
	else
		pthread_cond_wait(&dongle->cond, &dongle->mutex);
	return (0);
}

int	dongle_acquire(t_coder *coder, t_dongle *dongle)
{
	t_req	req;

	req = build_req(coder);
	pthread_mutex_lock(&dongle->mutex);
	req.seq = dongle->next_seq++;
	if (!heap_push(&dongle->queue, req))
	{
		pthread_mutex_unlock(&dongle->mutex);
		return (0);
	}
	while (!is_stopped(coder->sim))
	{
		if (try_acquire_step(coder, dongle))
		{
			pthread_mutex_unlock(&dongle->mutex);
			return (1);
		}
	}
	pthread_mutex_unlock(&dongle->mutex);
	return (0);
}
