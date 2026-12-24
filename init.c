/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 12:04:13 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 12:04:13 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	clean_dongles(t_sim *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		heap_destroy(&sim->dongles[i].queue);
		pthread_cond_destroy(&sim->dongles[i].cond);
		pthread_mutex_destroy(&sim->dongles[i].mutex);
		i++;
	}
	free(sim->dongles);
	sim->dongles = NULL;
}

static int	init_dongles(t_sim *sim)
{
	int			i;
	t_dongle	*d;

	sim->dongles = malloc(sizeof(t_dongle) * sim->num_coders);
	if (!sim->dongles)
		return (0);
	i = 0;
	while (i < sim->num_coders)
	{
		d = &sim->dongles[i];
		d->id = i;
		d->in_use = 0;
		d->cooldown_until = 0;
		d->next_seq = 0;
		if (pthread_mutex_init(&d->mutex, NULL) != 0)
			return (clean_dongles(sim, i), 0);
		if (pthread_cond_init(&d->cond, NULL) != 0)
			return (pthread_mutex_destroy(&d->mutex),
				clean_dongles(sim, i), 0);
		if (!heap_init(&d->queue, sim->num_coders, sim->sched))
			return (pthread_cond_destroy(&d->cond),
				pthread_mutex_destroy(&d->mutex), clean_dongles(sim, i), 0);
		i++;
	}
	return (1);
}

static int	init_coders(t_sim *sim)
{
	int			i;
	t_dongle	*next_dongle;

	sim->coders = malloc(sizeof(t_coder) * sim->num_coders);
	if (!sim->coders)
		return (0);
	memset(sim->coders, 0, sizeof(t_coder) * sim->num_coders);
	i = -1;
	while (++i < sim->num_coders)
	{
		next_dongle = &sim->dongles[(i + 1) % sim->num_coders]; //burada sonu başa bagliyo modulo
		sim->coders[i].sim = sim;
		sim->coders[i].first = &sim->dongles[i];
		sim->coders[i].second = next_dongle;
		if (sim->dongles[i].id > next_dongle->id)
			sim->coders[i].first = next_dongle;
		if (sim->dongles[i].id > next_dongle->id)
			sim->coders[i].second = &sim->dongles[i];
		if (pthread_mutex_init(&sim->coders[i].state_mutex, NULL) != 0)
			return (0);
		sim->coders[i].id = i + 1;
	}
	return (1);
}


void sim_destroy(t_sim *sim)
{
    int i;

    if(sim->dongles != NULL)
        clean_dongles(sim, sim->num_coders);
    i = 0;
    if (sim->coders != NULL)
    {
        while(i < sim->num_coders)
        {
            if (sim->coders[i].id > 0)
                pthread_mutex_destroy(&sim->coders[i].state_mutex);
            i++;
        }
        free(sim->coders);
        sim->coders = NULL;
    }
    pthread_mutex_destroy(&sim->log_mutex);
    pthread_mutex_destroy(&sim->stop_mutex);
}

int sim_init(t_sim *sim)
{
    sim->stop = 0;
    if (pthread_mutex_init(&sim->stop_mutex, NULL) != 0)
        return (0);
    if (pthread_mutex_init(&sim->log_mutex, NULL) != 0)
    {
        pthread_mutex_destroy(&sim->stop_mutex);
        return (0);
    }
    if (init_dongles(sim) == 0)
    {
        pthread_mutex_destroy(&sim->log_mutex);
        pthread_mutex_destroy(&sim->stop_mutex);
        return (0);
    }
    if (init_coders(sim) == 0)
    {
        sim_destroy(sim);
        return (0);
    }
    return (1);
}


