// un_data.h
/*
AUTHOR:  George Modebadze
DATE:    2026-04-26
LICENSE: GPL-3.0
*/
#ifndef _UN_DATA_H_
#define _UN_DATA_H_
//
#include <stdint.h>
//
#ifndef PAGE_SIZE
#define PAGE_SIZE 4096
#endif

// კონტექსტი
typedef struct _un_data_ctx {
    int         fd;
    int64_t    write_offset;
    int64_t    read_offset;
    uint8_t     *buffer;
    uint64_t    buffer_size;
    uint64_t    buf_pos;
    uint16_t    last_year;
    uint8_t     last_month;
    uint8_t     last_day;
    uint8_t     last_hour;
    uint8_t     last_minute;
    uint8_t     last_second;
} un_data_ctx, *pun_data_ctx;

// callback
typedef void (*un_data_callback)(
    uint16_t year, uint8_t month, uint8_t day,
    uint8_t hour, uint8_t minute, uint8_t second,
    void *p_data, uint8_t size,
    void *p_user
);

// ფუნქციების პროტოტიპები
pun_data_ctx
un_data_init(
    const char *p_name,
    uint16_t page_count
    );
//
void
un_data_uninit(
    pun_data_ctx p_ctx
    );
//
uint8_t
un_data_write(
    pun_data_ctx p_ctx,
    uint16_t year, uint8_t month, uint8_t day,
    uint8_t hour, uint8_t minute, uint8_t second,
    void *p_data, uint8_t size);
//
uint8_t
un_data_read(
    pun_data_ctx p_ctx,
    un_data_callback callback,
    void *p_user);
//
#endif
//