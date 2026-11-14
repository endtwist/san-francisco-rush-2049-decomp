/* gamecore/boot/boot_pak.c — the accessory slot of each N64 controller as the
 * host provides it: a Controller Pak (32 KB of battery-backed SRAM, kept in an
 * image file), a Rumble Pak (a motor), or nothing (docs/111).
 *
 * This is HARDWARE, like the PIF model in boot_os.c that calls it: the game's
 * own libultra code (boot_pfs.c, the osPfs and osMotor library hand-ported
 * from the ROM) talks to it with the joybus accessory commands, exactly as on
 * the N64:
 *   status (0x00 / 0xFF)  byte 3 of the answer: 0x01 accessory inserted
 *                         (| 0x02 once after the accessory changed), 0x02 none
 *                         (the value boot_os.c always answered before docs/111)
 *   read   0x02 {cmd, addr hi, addr lo | addr CRC}      -> 32 data bytes + data CRC
 *   write  0x03 {cmd, addr hi, addr lo | addr CRC, 32 bytes} -> data CRC
 * Address map (the accessory decodes A15..A5; a 32-byte block per command):
 *   Controller Pak  0x0000-0x7FFF SRAM; 0x8000+ reads 0, writes are ignored (no
 *                   bank switching: libultra's ID repair then finds one bank)
 *   Rumble Pak      0x8000-0x8FFF reads 0x80 (the identification osMotorInit
 *                   checks), other reads 0; a write to 0xC000-0xCFFF sets the
 *                   motor (data byte 0 nonzero = on)
 * Data CRC: the accessory's CRC-8 (polynomial 0x85) over the 32 bytes, the one
 * libultra's __osContDataCrc 0x8000FAC0 computes on its side.
 *
 * Without an accessory nothing changes: boot_pak_joybus answers 0 and the PIF
 * model keeps flagging the command as unanswered (rx |= 0x80).
 *
 * A Controller Pak image is the raw 32 KB SRAM (the layout mupen64plus .mpk
 * files use per pak). A missing file is created blank and formatted the way a
 * new pak leaves the factory (libultra ID blocks, empty inode tables and
 * directory): hardware state, nothing from the ROM. Every block write goes
 * through to the file at once, so a quit or crash loses nothing. */
#define _XOPEN_SOURCE 700
#include "boot.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define PAK_SIZE 0x8000

typedef struct {
    int kind;                    /* BOOT_PAK_NONE / MEM / RUMBLE */
    int changed;                 /* status bit 0x02 pending (accessory changed since the last status) */
    int motor;
    int has_img;                 /* img holds this port's Controller Pak (kept while pulled out) */
    u8 img[PAK_SIZE];
    FILE *f;                     /* write-through image file, NULL: memory only */
    char path[1024];
    unsigned long reads, writes;
} Pak;

static Pak g_pak[4];
static pthread_mutex_t g_pak_mx = PTHREAD_MUTEX_INITIALIZER;
void (*boot_pak_motor_hook)(int port, int on);

/* the accessory's data CRC (libultra __osContDataCrc 0x8000FAC0, same bit order) */
u8 boot_pak_crc(const u8 *d)
{
    u32 t = 0;
    for (int i = 0; i < 32; i++)
        for (u32 m = 0x80; m; m >>= 1) {
            t <<= 1;
            if (d[i] & m) t = (t & 0x100) ? (t ^ 0x84) : (t + 1);
            else if (t & 0x100) t ^= 0x85;
        }
    for (int i = 0; i < 8; i++) { t <<= 1; if (t & 0x100) t ^= 0x85; }
    return (u8)t;
}

/* a blank, formatted 32 KB Controller Pak: libultra's layout (os_pfs.h / the
 * checks of osPfsInitPak, __osCheckPackId, __osPfsRWInode, osPfsChecker):
 *   block 0           the bank test area (zeros)
 *   blocks 1,3,4,6    the four copies of the 32-byte pack ID
 *   block 7           the label (zeros)
 *   page 1 / page 2   inode table / its mirror: pages 0-4 system, 5-127 free (3);
 *                     byte 1 of the table = the low byte of the sum of entries 5-127
 *   pages 3-4         the 16-entry directory (empty)
 *   pages 5-127       data (zeros)
 * Every real pak leaves the factory with its own serial number, and the game
 * tells paks apart by the whole ID (track_render_process 0x800A377C compares
 * the 32 bytes against the other ports' paks: two paks with one ID count as
 * one pak moved between controllers). `serial` fills serial_mid. */
void boot_pak_format_serial(u8 *img, u32 serial)
{
    memset(img, 0, PAK_SIZE);
    u8 id[32];
    memset(id, 0, sizeof id);
    memset(id + 0x00, 0xFF, 4);                    /* repaired */
    id[4] = 0x52; id[5] = 0x32; id[6] = 0x30; id[7] = 0x34;   /* random */
    id[0x0C] = (u8)(serial >> 24); id[0x0D] = (u8)(serial >> 16); id[0x0E] = (u8)(serial >> 8); id[0x0F] = (u8)serial;
    memset(id + 0x10, 0xFF, 8);                    /* serial_low */
    id[0x18] = 0x00; id[0x19] = 0x01;              /* deviceid: bit 0 = formatted */
    id[0x1A] = 1;                                  /* banks */
    id[0x1B] = 0;                                  /* version */
    u16 cs = 0, ics = 0;                           /* __osIdCheckSum: 14 big-endian halfwords */
    for (int j = 0; j < 28; j += 2) { u16 v = (u16)(id[j] << 8 | id[j + 1]); cs += v; ics += (u16)~v; }
    id[0x1C] = (u8)(cs >> 8); id[0x1D] = (u8)cs; id[0x1E] = (u8)(ics >> 8); id[0x1F] = (u8)ics;
    static const int idblk[4] = { 1, 3, 4, 6 };
    for (int k = 0; k < 4; k++) memcpy(img + idblk[k] * 32, id, 32);
    for (int page = 1; page <= 2; page++) {
        u8 *t = img + page * 256;
        unsigned sum = 0;
        for (int e = 5; e < 128; e++) { t[2 * e] = 0; t[2 * e + 1] = 3; sum += 3; }
        t[1] = (u8)sum;
    }
}
void boot_pak_format(u8 *img) { boot_pak_format_serial(img, 0); }

/* a stable serial per pak: FNV-1a of its file name, or the port for a pak in memory */
static u32 pak_serial(const char *path, int port)
{
    u32 h = 2166136261u;
    if (!path) return 0x50414B31u + (u32)port;       /* "PAK1".. */
    for (const char *c = path; *c; c++) { h ^= (u8)*c; h *= 16777619u; }
    return h;
}

static int load_or_create(Pak *p, const char *path)
{
    FILE *f = fopen(path, "r+b");
    if (f) {
        size_t n = fread(p->img, 1, PAK_SIZE, f);
        if (n == PAK_SIZE) { p->f = f; return 0; }
        fclose(f);
        fprintf(stderr, "[pak] %s: %zu bytes, not a 32 KB Controller Pak image: reformatted\n", path, n);
    }
    boot_pak_format_serial(p->img, pak_serial(path, 0));
    f = fopen(path, "w+b");
    if (!f) { fprintf(stderr, "[pak] cannot create %s: memory-only pak\n", path); return -1; }
    if (fwrite(p->img, 1, PAK_SIZE, f) != PAK_SIZE) { fclose(f); return -1; }
    fflush(f);
    p->f = f;
    return 0;
}

int boot_pak_insert(int port, int kind, const char *path)
{
    if (port < 0 || port > 3) return -1;
    pthread_mutex_lock(&g_pak_mx);
    Pak *p = &g_pak[port];
    int had = p->kind;
    if (p->f) { fclose(p->f); p->f = NULL; }
    if (p->motor && boot_pak_motor_hook) boot_pak_motor_hook(port, 0);
    p->motor = 0;
    p->path[0] = 0;
    p->kind = kind;
    int rc = 0;
    if (kind == BOOT_PAK_MEM) {
        if (path && *path) { snprintf(p->path, sizeof p->path, "%s", path); rc = load_or_create(p, path); }
        else if (!p->has_img) boot_pak_format_serial(p->img, pak_serial(NULL, port));   /* NULL path: the same pak again, or a new blank one */
        p->has_img = 1;
    }
    /* a change the game can see: the next status answer carries 0x02 (libultra: NEW_PACK) */
    if (had != kind || kind == BOOT_PAK_MEM) p->changed = 1;
    pthread_mutex_unlock(&g_pak_mx);
    return rc;
}

/* power-on state: an accessory present from the start is not a "change" */
void boot_pak_power_on(void)
{
    pthread_mutex_lock(&g_pak_mx);
    for (int i = 0; i < 4; i++) g_pak[i].changed = 0;
    pthread_mutex_unlock(&g_pak_mx);
}

int boot_pak_kind(int port) { return (port >= 0 && port < 4) ? g_pak[port].kind : 0; }
int boot_pak_motor(int port) { return (port >= 0 && port < 4) ? g_pak[port].motor : 0; }
const u8 *boot_pak_image(int port) { return (port >= 0 && port < 4 && g_pak[port].kind == BOOT_PAK_MEM) ? g_pak[port].img : NULL; }
void boot_pak_counts(int port, unsigned long *reads, unsigned long *writes)
{
    if (port < 0 || port > 3) return;
    if (reads) *reads = g_pak[port].reads;
    if (writes) *writes = g_pak[port].writes;
}

u8 boot_pak_status(int port)
{
    if (port < 0 || port > 3) return 0x02;
    pthread_mutex_lock(&g_pak_mx);
    Pak *p = &g_pak[port];
    u8 s = p->kind == BOOT_PAK_NONE ? 0x02 : (u8)(0x01 | (p->changed ? 0x02 : 0));
    p->changed = 0;
    pthread_mutex_unlock(&g_pak_mx);
    return s;
}

int boot_pak_joybus(int port, const u8 *cmd, int tx, u8 *res, int rx)
{
    if (port < 0 || port > 3) return 0;
    pthread_mutex_lock(&g_pak_mx);
    Pak *p = &g_pak[port];
    int ok = 0;
    if (p->kind != BOOT_PAK_NONE && cmd[0] == 0x02 && tx >= 3 && rx >= 33) {
        u32 a = ((u32)cmd[1] << 8 | cmd[2]) & 0xFFE0u;
        if (p->kind == BOOT_PAK_MEM) {
            if (a < PAK_SIZE) memcpy(res, p->img + a, 32); else memset(res, 0, 32);
        } else {
            memset(res, (a >= 0x8000u && a < 0x9000u) ? 0x80 : 0x00, 32);
        }
        res[32] = boot_pak_crc(res);
        p->reads++;
        ok = 1;
    } else if (p->kind != BOOT_PAK_NONE && cmd[0] == 0x03 && tx >= 35 && rx >= 1) {
        u32 a = ((u32)cmd[1] << 8 | cmd[2]) & 0xFFE0u;
        const u8 *d = cmd + 3;
        if (p->kind == BOOT_PAK_MEM) {
            if (a < PAK_SIZE) {
                memcpy(p->img + a, d, 32);
                if (p->f && (fseek(p->f, (long)a, SEEK_SET) != 0 || fwrite(d, 1, 32, p->f) != 32 || fflush(p->f) != 0))
                    fprintf(stderr, "[pak] port %d: write-through to %s failed\n", port + 1, p->path);
            }
        } else if (a >= 0xC000u && a < 0xD000u) {
            int on = d[0] != 0;
            if (on != p->motor) { p->motor = on; if (boot_pak_motor_hook) boot_pak_motor_hook(port, on); }
        }
        res[0] = boot_pak_crc(d);
        p->writes++;
        ok = 1;
    }
    pthread_mutex_unlock(&g_pak_mx);
    return ok;
}
