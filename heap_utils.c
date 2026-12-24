/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_utils.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 12:04:02 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 12:04:02 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int req_is_higher(t_req a, t_req b, t_sched sched)
{
     if (sched == CODEX_EDF && a.deadline != b.deadline)
     {
        if (a.deadline < b.deadline)
            return (1);
        else
            return (0);
     }
     else if (a.seq != b.seq)
        if (a.seq < b.seq)
            return (1);
        else
            return (0);
    if (a.coder_id < b.coder_id)
        return (1);
     else
        return (0);
}

void swap_req(t_req *a, t_req *b)
{
    t_req tmp;
    
    tmp = *a;
    *a = *b;
    *b = tmp;
}