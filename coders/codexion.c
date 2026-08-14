#include <stdio.h>
#include "flag/flag.h"

int main(int argc, char **argv)
{
    t_flag flag;

    if (!parsing_flag(argc, argv, &flag))
        return (1);
    
}