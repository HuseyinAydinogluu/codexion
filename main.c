#include "codexion.h"

int	main(int ac, char **av)
{
    t_sim sim;
    if (!parse_args(&sim, ac, av))
        return (1);
}