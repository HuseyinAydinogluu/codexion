/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: haydinog <haydinog@student.42istanbul.com.tr>  #+#  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026-12-24 12:04:25 by haydinog          #+#    #+#             */
/*   Updated: 2026-12-24 12:04:25 by haydinog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	parse_nonneg_long(const char *s, long max, long *out)
{
    long val;
    int i;

    if (!s || !s[0])
        return (0);
    
    val = 0;
    i = 0;
    while (s[i])
    {
        if (s[i] < '0' || s[i] > '9')
            return (0);
        if (val > (max - (s[i] - '0')) / 10)
            return (0);
        val = val * 10 + (s[i] - '0');
        i ++;
    }
    *out = val;
    return (1);
}


static int	parse_sched(const char *s, t_sched *sched)
{
    if (s == NULL)
        return (0);
    if (strcmp(s, "fifo") == 0)
        {
            *sched = CODEX_FIFO;
            return (1);
        }
    if (strcmp(s, "edf") == 0)
        {
            *sched = CODEX_EDF;
            return (1);
        }
    return (0);
}


static int parse_error(const char *msg)
{
    fprintf(stderr, "%s", msg);
    return (0);
}


int	parse_args(t_sim *sim, int ac, char **av)
{
	long	tmp;

	if (ac != 9)
		return (parse_error("Error: expected 8 arguments\n"));
	memset(sim, 0, sizeof(*sim)); // garbage cop degerlerle dolu geldigi icin ilk basta temizliyoruz güvenlik icin
	if (!parse_nonneg_long(av[1], INT_MAX, &tmp) || tmp < 1)
		return (parse_error("Error: invalid number_of_coders\n"));
	sim->num_coders = (int)tmp;
	if (!parse_nonneg_long(av[2], LONG_MAX, &sim->time_to_burnout)
		|| !parse_nonneg_long(av[3], LONG_MAX, &sim->time_to_compile)
		|| !parse_nonneg_long(av[4], LONG_MAX, &sim->time_to_debug)
		|| !parse_nonneg_long(av[5], LONG_MAX, &sim->time_to_refactor))
		return (parse_error("Error: invalid time argument\n"));
	if (!parse_nonneg_long(av[6], INT_MAX, &tmp))
		return (parse_error("Error: invalid number_of_compiles_required\n"));
	sim->compiles_required = (int)tmp;
	if (!parse_nonneg_long(av[7], LONG_MAX, &sim->dongle_cooldown))
		return (parse_error("Error: invalid dongle_cooldown\n"));
	if (!parse_sched(av[8], &sim->sched))
		return (parse_error("Error: scheduler must be fifo or edf\n"));
	return (1);
}