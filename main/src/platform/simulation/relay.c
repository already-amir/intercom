#include "hal/relay.h"
#include <stdio.h>
static int state=-1;


int relay_init(int value){
    if (value !=0 && value!=1){
        printf("SIM:error initing relay");
        return -1;
    }
    state = value;
    printf("SIM:initing relay successfull");
    return 0;
}

int relay_on_off(int value){
    if (state ==-1){
        printf("SIM:error giving value relay");
        return -1;
    }
    if (value !=0 && value!=1){
        printf("SIM:error value relay");
        return -1;
    }
    state =value;
     printf("SIM:valueing relay successfull:  %d",value);
    return 0;
}

int relay_status(void)
{
     printf("SIM:return relay value:  %d",state);
    return state;
}