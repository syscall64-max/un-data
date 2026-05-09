// main.c
/*
AUTHOR:  George Modebadze
DATE:    2026-04-26
LICENSE: GPL-3.0
*/
#include <stdio.h>
#include "un_data.h"
//
void my_callback(uint16_t year, uint8_t month, uint8_t day,
                 uint8_t hour, uint8_t minute, uint8_t second,
                 void *p_data, uint8_t size, void *p_user) {
    printf("%04d-%02d-%02d %02d:%02d:%02d: ",
           year, month+1, day+1, hour, minute, second);
    for(uint8_t i = 0; i < size; i++)
        printf("%02x ", ((uint8_t*)p_data)[i]);
    printf("\n");
}
//
int main() {
    pun_data_ctx ctx = un_data_init("test.dat", 4);
    if(!ctx) return 1;
    uint8_t data[10] = {1,2,3,4,5,6,7,8,9,10};
    for(uint8_t day = 0; day <= 2; day++)
        for(uint8_t hour = 0; hour <= 23; hour++)
            for(uint8_t minute = 0; minute <= 59; minute++)
                un_data_write(ctx, 2026, 3, day, hour, minute, 0, data, sizeof(data));
    un_data_read(ctx, my_callback, NULL);
    un_data_uninit(ctx);
    return 0;
}
