/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+    */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 12:04:19 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 12:04:19 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	join_coders(t_sim *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}

static int	abort_start(t_sim *sim, int created, int locked)
{
	set_stopped(sim);
	if (locked)
	{
		sim->ready = 1;
		pthread_cond_broadcast(&sim->sched_cond);
		pthread_mutex_unlock(&sim->sched_mutex);
	}
	else
		wake_all_dongles(sim);
	join_coders(sim, created);
	return (0);
}

static int	start_threads(t_sim *sim)
{
	int	i;

	pthread_mutex_lock(&sim->sched_mutex);
	i = 0;
	while (i < sim->num_coders)
	{
		if (pthread_create(&sim->coders[i].thread, NULL,
				coder_routine, &sim->coders[i]) != 0)
			return (abort_start(sim, i, 1));
		i++;
	}
	sim->start_time = get_time_ms();
	i = -1;
	while (++i < sim->num_coders)
		sim->coders[i].last_compile_start = sim->start_time;
	sim->ready = 1;
	pthread_cond_broadcast(&sim->sched_cond);
	pthread_mutex_unlock(&sim->sched_mutex);
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
		return (abort_start(sim, sim->num_coders, 0));
	return (1);
}

int	main(int ac, char **av)
{
	t_sim	sim;

	if (!parse_args(&sim, ac, av))
		return (1);
	if (!sim_init(&sim))
		return (1);
	if (!start_threads(&sim))
	{
		sim_destroy(&sim);
		return (1);
	}
	pthread_join(sim.monitor, NULL);
	join_coders(&sim, sim.num_coders);
	sim_destroy(&sim);
	return (0);
}
