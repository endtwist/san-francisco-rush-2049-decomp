/*
 * pak_pfs.h -- the OSPfs of a Controller Pak port record, as the typed library (boot/boot_pfs.h) takes it.
 *
 * The port record (PakState, paks[port]) holds the libultra OSPfs from byte 12 on (status, the SI queue word, channel, id, label, version,
 * the directory and inode members, banks, active bank). The functions below copy it into an OSPfs object and back, so a caller works on
 * the typed object and the record keeps what the library changed. pak_file_state fills one of the sixteen file entries (size, game code,
 * company, extension, game name) from osPfsFileState.
 *
 * ROM: none (C helper)
 */
#ifndef PAK_PFS_H
#define PAK_PFS_H

#include <string.h>
#include "native/types.h"
#include "boot/boot_pfs.h"

/* rom_calls.h names the library's functions as registry calls (N64 addresses); here the names are the typed functions */
#undef osPfsInitPak
#undef osPfsFileState
#undef osPfsDeleteFile
#undef osPfsAllocateFile
#undef osPfsReadWriteFile
#undef osPfsFreeBlocks
#undef osPfsRepairId
#undef osMotorInit
#undef __osMotorAccess

static inline void pak_pfs_load(OSPfs *pfs, const PakState *p)
{
    pfs->status = p->pfs_status;
    pfs->queue = pfs_queue_from_word(p->unk_4);
    pfs->channel = p->channel;
    memcpy(pfs->id, p->pfs_id, sizeof pfs->id);
    memcpy(pfs->label, p->pfs_label, sizeof pfs->label);
    pfs->version = p->pfs_version;
    pfs->dir_size = p->dirsize;
    pfs->inode_table = p->inode;
    pfs->minode_table = p->minode;
    pfs->dir_table = p->dirtab;
    pfs->inode_start_page = p->istart;
    pfs->banks = p->banks;
    pfs->activebank = p->active_bank;
}

static inline void pak_pfs_store(PakState *p, const OSPfs *pfs)
{
    p->pfs_status = pfs->status;
    p->unk_4 = pfs_queue_word(pfs->queue);
    p->channel = pfs->channel;
    memcpy(p->pfs_id, pfs->id, sizeof pfs->id);
    memcpy(p->pfs_label, pfs->label, sizeof pfs->label);
    p->pfs_version = pfs->version;
    p->dirsize = pfs->dir_size;
    p->inode = pfs->inode_table;
    p->minode = pfs->minode_table;
    p->dirtab = pfs->dir_table;
    p->istart = pfs->inode_start_page;
    p->banks = pfs->banks;
    p->active_bank = pfs->activebank;
}

/* osPfsFreeBlocks on the record's own OSPfs: the free bytes land in the record */
static inline int32_t pak_free_blocks(PakState *p)
{
    OSPfs pfs;
    int32_t result;

    pak_pfs_load(&pfs, p);
    result = osPfsFreeBlocks(&pfs, &p->free_bytes);
    pak_pfs_store(p, &pfs);
    return result;
}

/* osPfsDeleteFile of the file entry `file` of the record (its company, game code, game name and extension) */
static inline int32_t pak_file_delete(PakState *p, int32_t file)
{
    OSPfs pfs;
    int32_t result;

    pak_pfs_load(&pfs, p);
    result = osPfsDeleteFile(&pfs, p->file_company[file], p->file_game[file], p->file_text[file].game_name, p->file_text[file].ext_name);
    pak_pfs_store(p, &pfs);
    return result;
}

/* osPfsFileState of file `file` into the record's entry of that file */
static inline int32_t pak_file_state(PakState *p, int32_t file)
{
    OSPfs pfs;
    OSPfsState state;
    int32_t result;

    pak_pfs_load(&pfs, p);
    memset(&state, 0, sizeof state);
    state.file_size = (uint32_t)p->file_size[file];
    state.game_code = p->file_game[file];
    state.company_code = p->file_company[file];
    memcpy(state.ext_name, p->file_text[file].ext_name, sizeof state.ext_name);
    memcpy(state.game_name, p->file_text[file].game_name, sizeof state.game_name);
    result = osPfsFileState(&pfs, file, &state);
    pak_pfs_store(p, &pfs);
    p->file_size[file] = (s32)state.file_size;
    p->file_game[file] = state.game_code;
    p->file_company[file] = state.company_code;
    memcpy(p->file_text[file].ext_name, state.ext_name, sizeof state.ext_name);
    memcpy(p->file_text[file].game_name, state.game_name, sizeof state.game_name);
    return result;
}

/* osPfsReadWriteFile on the record's OSPfs */
static inline int32_t pak_file_transfer(PakState *p, int32_t file, uint8_t flag, int32_t offset, int32_t nbytes, uint8_t *buffer)
{
    OSPfs pfs;
    int32_t result;

    pak_pfs_load(&pfs, p);
    result = osPfsReadWriteFile(&pfs, file, flag, offset, nbytes, buffer);
    pak_pfs_store(p, &pfs);
    return result;
}

#endif
