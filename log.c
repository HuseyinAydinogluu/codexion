/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+    */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 12:03:43 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 12:03:43 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	is_stopped(t_sim *sim)
{
	int	res;

	pthread_mutex_lock(&sim->stop_mutex);
	res = sim->stop;
	pthread_mutex_unlock(&sim->stop_mutex);
	return (res);
}

void	set_stopped(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_mutex);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->stop_mutex);
}

static const char	*state_msg(t_state state)
{
	if (state == STATE_DONGLE)
		return ("has taken a dongle");
	if (state == STATE_COMPILE)
		return ("is compiling");
	if (state == STATE_DEBUG)
		return ("is debugging");
	if (state == STATE_REFACTOR)
		return ("is refactoring");
	return ("burned out");
}

void	log_state(t_coder *coder, t_state state)
{
	long	ts;
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->log_mutex);
	if (state != STATE_BURNOUT && is_stopped(sim))
	{
		pthread_mutex_unlock(&sim->log_mutex);
		return ;
	}
	ts = get_time_ms() - sim->start_time;
	printf("%ld %d %s\n", ts, coder->id, state_msg(state));
	pthread_mutex_unlock(&sim->log_mutex);
}
