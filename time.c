/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 12:04:30 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 12:04:30 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long get_time_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_REALTIME, &ts);
    return (ts.tv_sec * 1000L + ts.tv_nsec / 1000000L);
}

void	ms_to_timespec(long target_ms, struct timespec *ts)
{
    if (target_ms < 0)
        target_ms = 0;
    (*ts).tv_sec = target_ms / 1000L;
    (*ts).tv_nsec = (target_ms % 1000L) * 1000000L;

}

void precise_sleep(t_sim *sim, long duration_ms)
{
    long end;
    long rem;

    if (duration_ms <= 0)
        return ;
    
    end = get_time_ms() + duration_ms;
    
    while (!is_stopped(sim))
    {
        rem = end - get_time_ms();
        if (rem <= 0)
            break;
        
        if (rem > 1)
            usleep(500);
        else
            usleep(100);
    }
}
