/*
 * physics_host — host glue for the decompiled car code.
 *
 * A registry from N64 table addresses to host tables (car-type tables, bound by
 * hand or pulled as a 0xB0-byte window from the RDRAM mirror on first use) and the
 * conversion between the host Car struct and the RDRAM mirror (big-endian words,
 * with the byte and halfword fields listed in kSubword kept in place). Also
 * remembers which mirror address each host Car was loaded from so callees that are
 * mirror ports can run on it.
 *
 * ROM: none (C helper)
 */
#include "car_physics.h"

#include <stdio.h>
#include <stdlib.h>

#define MAX_TABLES 64
static struct { u32 addr, len; void* host; int owned; } s_tab[MAX_TABLES];
static int s_ntab = 0;

int physics_bind_table(u32 addr, void* host, u32 len)
{
    for (int i = 0; i < s_ntab; i++)
        if (s_tab[i].addr == addr) {
            if (s_tab[i].owned) free(s_tab[i].host);
            s_tab[i].host = host; s_tab[i].len = len; s_tab[i].owned = 0;
            return 0;
        }
    if (s_ntab >= MAX_TABLES) return -1;
    s_tab[s_ntab].addr = addr; s_tab[s_ntab].len = len;
    s_tab[s_ntab].host = host; s_tab[s_ntab].owned = 0;
    s_ntab++;
    return 0;
}

int physics_bind_table_from_rdram(u32 addr, u32 len)
{
    len = (len + 3) & ~3u;
    u32* t = (u32*)malloc(len);
    if (!t) return -1;
    gc_read_words(addr, t, len / 4);
    if (physics_bind_table(addr, t, len) != 0) { free(t); return -1; }
    for (int i = 0; i < s_ntab; i++) if (s_tab[i].addr == addr) s_tab[i].owned = 1;
    return 0;
}

void physics_unbind_all(void)
{
    for (int i = 0; i < s_ntab; i++) if (s_tab[i].owned) free(s_tab[i].host);
    s_ntab = 0;
}

void* car_type_ptr(u32 addr)
{
    for (int i = 0; i < s_ntab; i++) if (s_tab[i].addr == addr) return s_tab[i].host;
    /* Not bound: pull a window from the RDRAM mirror. 0xB0 bytes covers every
     * offset the decompiled code reads from a type table (max +0xA8). This is
     * a read window, not a claim about the table's real size. */
    if (gc_rdram && gc_addr_valid(addr, 0xB0) && physics_bind_table_from_rdram(addr, 0xB0) == 0)
        return car_type_ptr(addr);
    gc_fatal("car_type_ptr: no table for N64 address 0x%08X", addr);
}

/* sub-word fields: {offset, size}. size 1 = byte, 2 = halfword. */
static const struct { u16 off; u8 size; u8 count; } kSubword[] = {
    { 0x008, 1, 4 },   /* b008, driveType, preSubFlag, b00B */
    { 0x3F4, 2, 2 },   /* steerA, steerB */
    { 0x488, 1, 1 },   /* AI: lb 0x488 (== 0x28 test in 0x800E5100) */
    { 0x4E4, 1, 1 },   /* AI: lb 0x4E4 */
    { 0x5A8, 1, 2 },   /* gate5A8, gate5A9 */
    { 0x61C, 2, 4 },   /* wheelFlag[4] */
    { 0x730, 1, 4 },   /* in730..mode733 */
    { 0x7C6, 2, 1 },   /* aiIndex (lh 0x7C6) */
    { 0x7E0, 1, 8 },   /* engFlags[8] */
};

/* The mirror address each host Car was loaded from, so callees
 * that are mirror hand ports (helpers.c via_mirror) can run on it. */
#define MAX_CAR_ADDRS 16
static struct { const Car* car; u32 addr; } s_car_addr[MAX_CAR_ADDRS];
static int s_ncar_addr;
static void note_car_addr(const Car* car, u32 addr)
{
    for (int i = 0; i < s_ncar_addr; i++)
        if (s_car_addr[i].car == car) { s_car_addr[i].addr = addr; return; }
    if (s_ncar_addr < MAX_CAR_ADDRS) { s_car_addr[s_ncar_addr].car = car; s_car_addr[s_ncar_addr].addr = addr; s_ncar_addr++; }
    else { s_car_addr[MAX_CAR_ADDRS - 1].car = car; s_car_addr[MAX_CAR_ADDRS - 1].addr = addr; }
}
u32 physics_car_addr(const Car* car)
{
    for (int i = 0; i < s_ncar_addr; i++) if (s_car_addr[i].car == car) return s_car_addr[i].addr;
    return 0;
}

void physics_car_from_rdram(Car* car, u32 addr)
{
    note_car_addr(car, addr);
    u8 window[sizeof(Car)];
    const u8* src;
    if (gc_mem_ops) { gc_read(addr, window, sizeof(Car)); src = window; }     /* the native state's address view hands out no pointer */
    else src = gc_ptr(addr, sizeof(Car));
    u8* dst = (u8*)car;
    for (u32 i = 0; i < sizeof(Car); i += 4) {
        u32 w = gc_be32(src + i);
        memcpy(dst + i, &w, 4);
    }
    for (size_t k = 0; k < GC_ARRAY_COUNT(kSubword); k++)
        for (u32 j = 0; j < kSubword[k].count; j++) {
            u32 o = kSubword[k].off + j * kSubword[k].size;
            if (kSubword[k].size == 1) dst[o] = src[o];
            else { u16 h = gc_be16(src + o); memcpy(dst + o, &h, 2); }
        }
}

void physics_car_to_rdram(const Car* car, u32 addr)
{
    u8 window[sizeof(Car)];
    u8* dst = gc_mem_ops ? window : gc_ptr(addr, sizeof(Car));
    const u8* src = (const u8*)car;
    for (u32 i = 0; i < sizeof(Car); i += 4) {
        u32 w;
        memcpy(&w, src + i, 4);
        gc_put_be32(dst + i, w);
    }
    for (size_t k = 0; k < GC_ARRAY_COUNT(kSubword); k++)
        for (u32 j = 0; j < kSubword[k].count; j++) {
            u32 o = kSubword[k].off + j * kSubword[k].size;
            if (kSubword[k].size == 1) dst[o] = src[o];
            else { u16 h; memcpy(&h, src + o, 2); dst[o] = (u8)(h >> 8); dst[o + 1] = (u8)h; }
        }
    if (gc_mem_ops) gc_write(addr, window, sizeof(Car));
}
