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


static  void if_single_coder(t_coder *coder)
{
    if (!dongle_acquire(coder, coder->first))
        return ;
    log_state(coder, STATE_DONGLE);
    while(!is_stopped(coder->sim))
        usleep(500);
    dongle_release(coder->sim, coder->first);
}


static int do_compile(t_coder *coder)
{
    if (dongle_acquire(coder, coder->first) == 0)
        return (0);
    log_state(coder, STATE_DONGLE);
    if (dongle_acquire(coder, coder->second) == 0)
        {
            dongle_release(coder->sim, coder->first);
            return (0);
        }
    log_state(coder, STATE_DONGLE);
    pthread_mutex_lock(&coder->state_mutex);
    coder->last_compile_start = get_time_ms();
    coder->compile_count++;
    pthread_mutex_unlock(&coder->state_mutex);
    log_state(coder, STATE_COMPILE);
    precise_sleep(coder->sim, coder->sim->time_to_compile);
    dongle_release(coder->sim, coder->first);
    dongle_release(coder->sim, coder->second);
    return (1); 
}

void *coder_routine(void *arg)
{
    t_coder *coder;

    coder = (t_coder *)arg;
    if (coder->sim->num_coders == 1)
    {
        if_single_coder(coder);
        return (NULL);
    }

    while (!is_stopped(coder->sim))
    {
        if (!do_compile(coder))
            break;
        if (is_stopped(coder->sim))
            break;
        log_state(coder, STATE_DEBUG);
        precise_sleep(coder->sim, coder->sim->time_to_debug);
        if (is_stopped(coder->sim))
            break;
        log_state(coder, STATE_REFACTOR);
        precise_sleep(coder->sim, coder->sim->time_to_refactor);
    }
    return (NULL);
}
