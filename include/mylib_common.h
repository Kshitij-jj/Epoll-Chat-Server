#ifndef MYLIB_COMMON_H
#define MYLIB_COMMON_H

#include <sys/types.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define MIN(m, n) ((m) < (n) ? (m) : (n))
#define MAX(m, n) ((m) > (n) ? (m) : (n))
#define IN_RANGE(x, min, max) ((x) >= (min) && (x) <= (max))
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

#endif