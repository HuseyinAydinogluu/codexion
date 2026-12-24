/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 12:04:07 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 12:04:07 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int		heap_init(t_heap *h, int capacity, t_sched sched)
{
    if (!h || capacity <= 0)
        return (0);

    (*h).data = malloc (sizeof (t_req) * capacity);

    if (!(*h).data)
        return (0);
    
    (*h).size = 0;
    (*h).capacity = capacity;
    (*h).sched = sched;
    return (1);
}

void	heap_destroy(t_heap *h)
{
    if (!h)
        return ;
    free((*h).data);
    (*h).size = 0;
    (*h).data = NULL;
    (*h).capacity = 0;
}

int heap_peek(const t_heap *h, t_req *out)
{
    if (!h || !(*h).data || !out || (*h).size == 0)
        return (0);  
    *out = (*h).data[0];
    return (1);
}

int heap_push(t_heap *h, t_req req)
{
    int i;
    int parent;

    if (!h || !(*h).data || (*h).size >= (*h).capacity)
        return (0);
    
    i = h->size;
    h->data[i] = req;
    h->size ++;

    while (i > 0)
    {
        parent = (i - 1) / 2;
        if (req_is_higher(h->data[i], h->data[parent],h->sched) == 0)
            break;
        else
        {
            swap_req(&h->data[i], &h->data[parent]);
            i = parent;
        }
            
    }
    return (1);
}


