/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitoring.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+    */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-26 11:19:04 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-26 11:19:04 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"


static int	check_one_coder(t_sim *sim, t_coder *coder, int *all_done)
{
	long	last;
	int		count;

	pthread_mutex_lock(&coder->state_mutex);
	last = coder->last_compile_start;
	count = coder->compile_count;
	pthread_mutex_unlock(&coder->state_mutex);
	if (get_time_ms() - last >= sim->time_to_burnout)
	{
		set_stopped(sim);
		log_state(coder, STATE_BURNOUT);
		wake_all_dongles(sim);
		return (1);
	}
	if (count < sim->compiles_required)
		*all_done = 0;
	return (0);
}

static int	check_coders(t_sim *sim)
{
	int	i;
	int	all_done;

	i = 0;
	all_done = 1;
	while (i < sim->num_coders)
	{
		if (check_one_coder(sim, &sim->coders[i], &all_done))
			return (1);
		i++;
	}
	if (all_done)
	{
		set_stopped(sim);
		wake_all_dongles(sim);
		return (1);
	}
	return (0);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	while (!is_stopped(sim))
	{
		if (check_coders(sim))
			return (NULL);
		usleep(500);
	}
	return (NULL);
}
