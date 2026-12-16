#include "tusb.h"
#include "diskio.h"

static uint8_t device;
static uint32_t generation;
static bool pending;
static bool success;
static TU_ATTR_ALIGNED(4) uint8_t sector_buffer[512];

void tuh_msc_mount_cb(uint8_t address)
{
    device = address;
    ++generation;
}

void tuh_msc_umount_cb(uint8_t address)
{
    if (address == device) {
        device = 0;
        ++generation;
        pending = false;
    }
}

static bool transfer_complete(uint8_t address, const tuh_msc_complete_data_t *result)
{
    if (address == device && result->user_arg == generation && pending) {
        success = result->csw && result->cbw &&
                  result->csw->signature == MSC_CSW_SIGNATURE &&
                  result->csw->tag == result->cbw->tag &&
                  result->csw->status == 0 && result->csw->data_residue == 0;
        pending = false;
    }
    return true;
}

DSTATUS disk_status(BYTE drive)
{
    if (drive == 0 && device && tuh_msc_mounted(device) &&
        tuh_msc_get_block_size(device, 0) == sizeof(sector_buffer)) {
        return 0;
    }
    return STA_NOINIT | STA_NODISK;
}

DSTATUS disk_initialize(BYTE drive)
{
    return disk_status(drive);
}

static DRESULT transfer(BYTE drive, BYTE *read_buffer, const BYTE *write_buffer, DWORD lba, UINT count)
{
    if (disk_status(drive) || pending) {
        return RES_NOTRDY;
    }

    const uint32_t blocks = tuh_msc_get_block_count(device, 0);
    if (!count || lba >= blocks || count > blocks - lba) {
        return RES_PARERR;
    }
    const uint32_t epoch = generation;
    for (UINT i = 0; i < count; ++i) {
        if (write_buffer) {
            memcpy(sector_buffer, write_buffer, sizeof(sector_buffer));
        }

        success = false;
        pending = true;
        const bool queued = write_buffer
            ? tuh_msc_write10(device, 0, sector_buffer, lba + i, 1, transfer_complete, epoch)
            : tuh_msc_read10(device, 0, sector_buffer, lba + i, 1, transfer_complete, epoch);
        if (!queued) {
            pending = false;
            return RES_ERROR;
        }

        const uint32_t start = tusb_time_millis_api();
        while (pending && epoch == generation) {
            tuh_task_ext(0, false);
            if (tusb_time_millis_api() - start >= 2000) {
                return RES_ERROR;  // Keep the buffer reserved until completion or removal.
            }
        }
        if (epoch != generation || !success) {
            return RES_ERROR;
        }
        if (write_buffer) {
            write_buffer += sizeof(sector_buffer);
        } else {
            memcpy(read_buffer, sector_buffer, sizeof(sector_buffer));
            read_buffer += sizeof(sector_buffer);
        }
    }
    return RES_OK;
}

DRESULT disk_read(BYTE drive, BYTE *buffer, DWORD lba, UINT count)
{
    return buffer ? transfer(drive, buffer, NULL, lba, count) : RES_PARERR;
}

DRESULT disk_write(BYTE drive, const BYTE *buffer, DWORD lba, UINT count)
{
    return buffer ? transfer(drive, NULL, buffer, lba, count) : RES_PARERR;
}

DRESULT disk_ioctl(BYTE drive, BYTE command, void *buffer)
{
    if (disk_status(drive)) {
        return RES_NOTRDY;
    }
    switch (command) {
    case CTRL_SYNC:
        return pending ? RES_NOTRDY : RES_OK;
    case GET_SECTOR_COUNT:
        *(DWORD *)buffer = tuh_msc_get_block_count(device, 0);
        return RES_OK;
    case GET_SECTOR_SIZE:
        *(WORD *)buffer = sizeof(sector_buffer);
        return RES_OK;
    case GET_BLOCK_SIZE:
        *(DWORD *)buffer = 1;
        return RES_OK;
    default:
        return RES_PARERR;
    }
}

DWORD get_fattime(void)
{
    return ((DWORD)(2026 - 1980) << 25) | ((DWORD)1 << 21) | ((DWORD)1 << 16);
}
