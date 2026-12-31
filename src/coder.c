/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+    */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-25 13:03:30 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-25 13:03:30 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	wait_start(t_sim *sim)
{
	pthread_mutex_lock(&sim->sched_mutex);
	while (!sim->ready && !is_stopped(sim))
		pthread_cond_wait(&sim->sched_cond, &sim->sched_mutex);
	pthread_mutex_unlock(&sim->sched_mutex);
	return (!is_stopped(sim) && sim->compiles_required > 0);
}

static void	if_single_coder(t_coder *coder)
{
	pthread_mutex_lock(&coder->first->mutex);
	coder->first->in_use = 1;
	pthread_mutex_unlock(&coder->first->mutex);
	log_state(coder, STATE_DONGLE);
	while (!is_stopped(coder->sim))
		usleep(500);
	pthread_mutex_lock(&coder->first->mutex);
	coder->first->in_use = 0;
	pthread_mutex_unlock(&coder->first->mutex);
}

static int	do_compile(t_coder *coder)
{
	if (dongle_acquire_pair(coder) == 0)
		return (0);
	pthread_mutex_lock(&coder->state_mutex);
	coder->last_compile_start = get_time_ms();
	pthread_mutex_unlock(&coder->state_mutex);
	log_state(coder, STATE_DONGLE);
	log_state(coder, STATE_DONGLE);
	log_state(coder, STATE_COMPILE);
	precise_sleep(coder->sim, coder->sim->time_to_compile);
	pthread_mutex_lock(&coder->state_mutex);
	coder->compile_count++;
	pthread_mutex_unlock(&coder->state_mutex);
	dongle_release_pair(coder->sim, coder->first, coder->second);
	return (1);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	if (!wait_start(coder->sim))
		return (NULL);
	if (coder->sim->num_coders == 1)
		return (if_single_coder(coder), NULL);
	if (coder->id % 2 == 0 || coder->id == coder->sim->num_coders)
		usleep(1000);
	while (!is_stopped(coder->sim))
	{
		if (!do_compile(coder) || is_stopped(coder->sim))
			break ;
		log_state(coder, STATE_DEBUG);
		precise_sleep(coder->sim, coder->sim->time_to_debug);
		if (is_stopped(coder->sim))
			break ;
		log_state(coder, STATE_REFACTOR);
		precise_sleep(coder->sim, coder->sim->time_to_refactor);
	}
	return (NULL);
}
