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

