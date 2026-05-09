# UN Data Format
# AUTHOR:  George Modebadze
# DATE:    2026-04-26
# LICENSE: GPL-3.0
A compact time-series data storage format designed for IoT devices.

## Concept

Traditional formats (CSV, JSON, binary timestamp) store a full timestamp with every record. UN Data Format stores **only the components that have changed**.

If only the minute changed — only the minute and the data are written.

## Bit Layout

```
Year:   000 + 13 bits = 16 bits = 2 bytes
Month:  001 +  5 bits =  8 bits = 1 byte
Day:    010 +  5 bits =  8 bits = 1 byte
Hour:   011 +  5 bits =  8 bits = 1 byte
Minute: 100 +  5 bits =  8 bits = 1 byte
Second:  11 +  6 bits =  8 bits = 1 byte
Data:   101 +  8 bits (index) + N bits (payload)
```

Only changed components are written per record. The second field uses a 2-bit prefix (`11`) instead of 3-bit, making it immediately recognizable.

## Size Comparison

Storing 10 bytes of data every minute for one year:

| Format | Size |
|--------|------|
| CSV | ~21 MB |
| Binary (timestamp + data) | ~9 MB |
| **UN Data Format** | **~5.4 MB** |

~4x smaller than CSV, ~1.7x smaller than raw binary — with no compression.

## Usage

```c
#include "un_data.h"

void my_callback(uint16_t year, uint8_t month, uint8_t day,
                 uint8_t hour, uint8_t minute, uint8_t second,
                 void *p_data, uint8_t size, void *p_user) {
    // process record
}

int main() {
    // init with 4 pages (16KB) buffer
    pun_data_ctx ctx = un_data_init("data.dat", 4);
    if(!ctx) return 1;

    // write
    uint8_t data[10] = {1,2,3,4,5,6,7,8,9,10};
    un_data_write(ctx, 2026, 3, 15, 10, 30, 0, data, sizeof(data));

    // read back
    un_data_read(ctx, my_callback, NULL);

    // cleanup
    un_data_uninit(ctx);
    return 0;
}
```

## API

### `un_data_init`
```c
pun_data_ctx un_data_init(const char *p_name, uint16_t page_count);
```
Opens a file and allocates a buffer using `mmap` (`page_count * 4096` bytes). Returns `NULL` on failure.

### `un_data_write`
```c
uint8_t un_data_write(pun_data_ctx p_ctx,
                      uint16_t year, uint8_t month, uint8_t day,
                      uint8_t hour, uint8_t minute, uint8_t second,
                      void *p_data, uint8_t size);
```
Writes a record to the buffer. Automatically flushes to disk via `pwrite` when the buffer is full.

**Return values:**
- `0` — success
- `1` — year > 8191
- `2` — month > 11
- `3` — day > 30
- `4` — hour > 23
- `5` — minute > 59
- `6` — second > 59
- `7` — size > 32
- `8` — write error

### `un_data_read`
```c
uint8_t un_data_read(pun_data_ctx p_ctx,
                     un_data_callback callback,
                     void *p_user);
```
Reads all records from the file and calls `callback` for each data record. Resumes from `read_offset` on subsequent calls.

**Return values:**
- `0` — success
- `1` — null context
- `2` — seek error
- `3` — mmap error
- `4` — unknown record type

### `un_data_uninit`
```c
void un_data_uninit(pun_data_ctx p_ctx);
```
Flushes remaining buffer to disk, closes the file, and unmaps memory.

## Callback

```c
typedef void (*un_data_callback)(
    uint16_t year, uint8_t month, uint8_t day,
    uint8_t hour, uint8_t minute, uint8_t second,
    void *p_data, uint8_t size,
    void *p_user
);
```

`p_user` is a user-defined pointer passed through from `un_data_read`.

## Build

```bash
gcc -o test un_data.c main.c
```

## Design Notes

- No `malloc`/`free` — buffer and context share a single `mmap` region
- Buffer is one page ahead of the context struct in memory
- `pwrite` is used for atomic offset writes
- `read_offset` persists in the context, enabling incremental reads
- Works on any POSIX system (Linux, macOS, ESP-IDF with VFS)
