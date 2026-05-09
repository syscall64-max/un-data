// un_data.c
/*
AUTHOR:  George Modebadze
DATE:    2026-04-26
LICENSE: GPL-3.0
*/
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
//
#include "un_data.h"
//
// დროის სტრუქტურები
typedef struct __attribute__((packed)) {
    uint16_t type:2;
    uint16_t type_ex:1;
    uint16_t year:13;
} un_time_year, *pun_time_year;

typedef struct __attribute__((packed)) {
    uint8_t type:2;
    uint8_t type_ex:1;
    uint8_t month:5;
} un_time_month, *pun_time_month;

typedef struct __attribute__((packed)) {
    uint8_t type:2;
    uint8_t type_ex:1;
    uint8_t day:5;
} un_time_day, *pun_time_day;

typedef struct __attribute__((packed)) {
    uint8_t type:2;
    uint8_t type_ex:1;
    uint8_t hour:5;
} un_time_hour, *pun_time_hour;

typedef struct __attribute__((packed)) {
    uint8_t type:2;
    uint8_t type_ex:1;
    uint8_t minute:5;
} un_time_minute, *pun_time_minute;

typedef struct __attribute__((packed)) {
    uint8_t type:2;
    uint8_t second:6;
} un_time_second, *pun_time_second;

typedef struct __attribute__((packed)) {
    uint8_t type:2;
    uint8_t type_ex:1;
    uint8_t size:5;
} un_data_hdr, *pun_data_hdr;


//
pun_data_ctx un_data_init(const char *p_name, uint16_t page_count) {
    int fd = open(p_name, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if(fd == -1) return NULL;
    size_t total = (page_count + 1) * PAGE_SIZE;
    pun_data_ctx p_ctx = mmap(NULL, total,
        PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if(p_ctx == MAP_FAILED) { close(fd); return NULL; }
    p_ctx->fd           = fd;
    p_ctx->write_offset = 0;
    p_ctx->read_offset  = 0;
    p_ctx->buffer       = (uint8_t*)p_ctx + PAGE_SIZE;
    p_ctx->buffer_size  = page_count * PAGE_SIZE;
    p_ctx->buf_pos      = 0;
    p_ctx->last_year    = 0;
    p_ctx->last_month   = 0;
    p_ctx->last_day     = 0;
    p_ctx->last_hour    = 0;
    p_ctx->last_minute  = 0;
    p_ctx->last_second  = 0;
    return p_ctx;
}
//
void un_data_uninit(pun_data_ctx p_ctx) {
    if(!p_ctx) return;
    if(p_ctx->buf_pos > 0)
        pwrite(p_ctx->fd, p_ctx->buffer, p_ctx->buf_pos, p_ctx->write_offset);
    close(p_ctx->fd);
    p_ctx->fd = -1;
    munmap(p_ctx, p_ctx->buffer_size + PAGE_SIZE);
}
//
uint8_t un_data_write(pun_data_ctx p_ctx,
                      uint16_t year, uint8_t month, uint8_t day,
                      uint8_t hour, uint8_t minute, uint8_t second,
                      void *p_data, uint8_t size) {
    if(year   > 0x1FFF) return 1;
    if(month  > 11)     return 2;
    if(day    > 30)     return 3;
    if(hour   > 23)     return 4;
    if(minute > 59)     return 5;
    if(second > 59)     return 6;
    if(size   > 32)     return 7;

    #define FLUSH(needed) \
        if(p_ctx->buf_pos + (needed) > p_ctx->buffer_size) { \
            if(pwrite(p_ctx->fd, p_ctx->buffer, p_ctx->buf_pos, p_ctx->write_offset) == -1) { \
                close(p_ctx->fd); \
                munmap(p_ctx, p_ctx->buffer_size + PAGE_SIZE); \
                return 8; \
            } \
            p_ctx->write_offset += p_ctx->buf_pos; \
            p_ctx->buf_pos = 0; \
        }

    if(year != p_ctx->last_year) {
        FLUSH(sizeof(un_time_year));
        pun_time_year p = (pun_time_year)(p_ctx->buffer + p_ctx->buf_pos);
        p->type = 0; p->type_ex = 0; p->year = year;
        p_ctx->last_year = year;
        p_ctx->buf_pos += 2;
    }
    if(month != p_ctx->last_month) {
        FLUSH(sizeof(un_time_month));
        pun_time_month p = (pun_time_month)(p_ctx->buffer + p_ctx->buf_pos);
        p->type = 0; p->type_ex = 1; p->month = month;
        p_ctx->last_month = month;
        p_ctx->buf_pos++;
    }
    if(day != p_ctx->last_day) {
        FLUSH(sizeof(un_time_day));
        pun_time_day p = (pun_time_day)(p_ctx->buffer + p_ctx->buf_pos);
        p->type = 1; p->type_ex = 0; p->day = day;
        p_ctx->last_day = day;
        p_ctx->buf_pos++;
    }
    if(hour != p_ctx->last_hour) {
        FLUSH(sizeof(un_time_hour));
        pun_time_hour p = (pun_time_hour)(p_ctx->buffer + p_ctx->buf_pos);
        p->type = 1; p->type_ex = 1; p->hour = hour;
        p_ctx->last_hour = hour;
        p_ctx->buf_pos++;
    }
    if(minute != p_ctx->last_minute) {
        FLUSH(sizeof(un_time_minute));
        pun_time_minute p = (pun_time_minute)(p_ctx->buffer + p_ctx->buf_pos);
        p->type = 2; p->type_ex = 0; p->minute = minute;
        p_ctx->last_minute = minute;
        p_ctx->buf_pos++;
    }
    if(second != p_ctx->last_second) {
        FLUSH(sizeof(un_time_second));
        pun_time_second p = (pun_time_second)(p_ctx->buffer + p_ctx->buf_pos);
        p->type = 3; p->second = second;
        p_ctx->last_second = second;
        p_ctx->buf_pos++;
    }
    FLUSH(sizeof(un_data_hdr) + size);
    pun_data_hdr p = (pun_data_hdr)(p_ctx->buffer + p_ctx->buf_pos);
    p->type = 2; p->type_ex = 1; p->size = size;
    p_ctx->buf_pos++;
    for(uint8_t i = 0; i < size; i++)
        p_ctx->buffer[p_ctx->buf_pos + i] = ((uint8_t*)p_data)[i];
    p_ctx->buf_pos += size;
    #undef FLUSH
    return 0;
}
//
uint8_t un_data_read(pun_data_ctx p_ctx,
                     un_data_callback callback,
                     void *p_user) {
    if(!p_ctx) return 1;
    if(p_ctx->buf_pos > 0)
        pwrite(p_ctx->fd, p_ctx->buffer, p_ctx->buf_pos, p_ctx->write_offset);
    off_t file_size = lseek(p_ctx->fd, 0, SEEK_END);
    if(file_size == -1) return 2;
    uint8_t *p_data = mmap(NULL, file_size, PROT_READ, MAP_PRIVATE, p_ctx->fd, 0);
    if(p_data == MAP_FAILED) return 3;
    uint16_t year = 0; uint8_t month = 0, day = 0;
    uint8_t hour = 0, minute = 0, second = 0;
    off_t pos = p_ctx->read_offset;
    while(pos < file_size) {
        uint8_t type    =  p_data[pos] & 0x03;
        uint8_t type_ex = (p_data[pos] >> 2) & 0x01;
        if(type == 3) {
            second = ((pun_time_second)(p_data + pos))->second; pos++;
        } else if(type == 0 && type_ex == 0) {
            year = ((pun_time_year)(p_data + pos))->year; pos += 2;
        } else if(type == 0 && type_ex == 1) {
            month = ((pun_time_month)(p_data + pos))->month; pos++;
        } else if(type == 1 && type_ex == 0) {
            day = ((pun_time_day)(p_data + pos))->day; pos++;
        } else if(type == 1 && type_ex == 1) {
            hour = ((pun_time_hour)(p_data + pos))->hour; pos++;
        } else if(type == 2 && type_ex == 0) {
            minute = ((pun_time_minute)(p_data + pos))->minute; pos++;
        } else if(type == 2 && type_ex == 1) {
            uint8_t size = ((pun_data_hdr)(p_data + pos))->size;
            pos++;
            callback(year, month, day, hour, minute, second,
                     p_data + pos, size, p_user);
            pos += size;
        } else {
            munmap(p_data, file_size);
            return 4;
        }
    }
    p_ctx->read_offset = pos;
    munmap(p_data, file_size);
    return 0;
}
//