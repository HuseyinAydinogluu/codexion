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

int	main(int ac, char **av)
{
	t_sim	sim;
	t_coder	*c;

	if (!parse_args(&sim, ac, av))
		return (1);
	if (!sim_init(&sim))
		return (1);
	sim.start_time = get_time_ms();
	c = &sim.coders[0];
	c->last_compile_start = sim.start_time;
	if (dongle_acquire(c, c->first))
		log_state(c, STATE_DONGLE);
	if (sim.num_coders > 1 && dongle_acquire(c, c->second))
	{
		log_state(c, STATE_DONGLE);
		log_state(c, STATE_COMPILE);
		precise_sleep(&sim, sim.time_to_compile);
		dongle_release(&sim, c->first);
		dongle_release(&sim, c->second);
		log_state(c, STATE_DEBUG);
		precise_sleep(&sim, sim.time_to_debug);
		log_state(c, STATE_REFACTOR);
		precise_sleep(&sim, sim.time_to_refactor);
	}
	else
		dongle_release(&sim, c->first);
	set_stopped(&sim);
	wake_all_dongles(&sim);
	sim_destroy(&sim);
	return (0);
}