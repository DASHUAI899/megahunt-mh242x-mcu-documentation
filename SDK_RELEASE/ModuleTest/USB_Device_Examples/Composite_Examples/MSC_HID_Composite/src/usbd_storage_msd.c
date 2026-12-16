#include "sdio_sd.h"
#include "tusb.h"

enum { SD_BLOCK_SIZE = 512 };
static TU_ATTR_ALIGNED(4) uint8_t sector[SD_BLOCK_SIZE];
static uint32_t blocks;
static bool ejected;

void tud_umount_cb(void)
{
    ejected = false;
    blocks = 0;
}

static bool card_ready(void)
{
    if (ejected || SD_Detect() != SD_PRESENT) {
        blocks = 0;
        return false;
    }
    if (blocks == 0) {
        SD_CardInfo info;
        if (SD_Init() != SD_OK || SD_GetCardInfo(&info) != SD_OK) {
            return false;
        }
        blocks = (uint32_t)(info.CardCapacity / SD_BLOCK_SIZE);
    }
    return blocks != 0;
}

bool tud_msc_test_unit_ready_cb(uint8_t lun)
{
    if (card_ready()) {
        return true;
    }
    tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3a, 0);
    return false;
}

void tud_msc_inquiry_cb(uint8_t lun, uint8_t vendor[8], uint8_t product[16], uint8_t rev[4])
{
    (void)lun;
    memcpy(vendor, "MEGAHUNT", 8);
    memcpy(product, "SD Card Reader  ", 16);
    memcpy(rev, "1.00", 4);
}

void tud_msc_capacity_cb(uint8_t lun, uint32_t *count, uint16_t *size)
{
    (void)lun;
    *count = card_ready() ? blocks : 0;
    *size = SD_BLOCK_SIZE;
}

bool tud_msc_start_stop_cb(uint8_t lun, uint8_t power, bool start, bool load_eject)
{
    (void)lun;
    (void)power;
    if (load_eject) {
        ejected = !start;
    }
    return true;
}

static bool sd_wait_ready(void)
{
    const uint32_t start = tusb_time_millis_api();
    SDTransferState status;
    do {
        status = SD_GetStatus();
    } while (status == SD_TRANSFER_BUSY && tusb_time_millis_api() - start < 1000);
    return status == SD_TRANSFER_OK;
}

static int32_t storage_transfer(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer,
                                uint32_t size, bool write)
{
    if (!tud_msc_test_unit_ready_cb(lun)) {
        return -1;
    }
    uint64_t address = (uint64_t)lba * SD_BLOCK_SIZE + offset;
    if (address + size > (uint64_t)blocks * SD_BLOCK_SIZE) {
        tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x21, 0);
        return -1;
    }
    uint32_t remaining = size;
    while (remaining) {
        const uint16_t part_offset = address % SD_BLOCK_SIZE;
        const uint16_t count = tu_min32(remaining, SD_BLOCK_SIZE - part_offset);
        const uint64_t sector_address = address - part_offset;
        if (!write || count != SD_BLOCK_SIZE) {
            if (SD_ReadBlock(sector, sector_address, SD_BLOCK_SIZE) != SD_OK ||
                SD_WaitReadOperation() != SD_OK || !sd_wait_ready()) {
                tud_msc_set_sense(lun, SCSI_SENSE_MEDIUM_ERROR, 0x11, 0);
                return -1;
            }
        }
        if (write) {
            memcpy(sector + part_offset, buffer, count);
            if (SD_WriteBlock(sector, sector_address, SD_BLOCK_SIZE) != SD_OK ||
                SD_WaitWriteOperation() != SD_OK || !sd_wait_ready()) {
                tud_msc_set_sense(lun, SCSI_SENSE_MEDIUM_ERROR, 0x0c, 0);
                return -1;
            }
        } else {
            memcpy(buffer, sector + part_offset, count);
        }
        remaining -= count;
        buffer += count;
        address += count;
    }
    return (int32_t)size;
}

int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t size)
{
    return storage_transfer(lun, lba, offset, buffer, size, false);
}

int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t size)
{
    return storage_transfer(lun, lba, offset, buffer, size, true);
}

int32_t tud_msc_scsi_cb(uint8_t lun, const uint8_t command[16], void *buffer, uint16_t size)
{
    (void)buffer;
    (void)size;
    if (command[0] == 0x35) {
        return 0;  // Each SD write completes before its SCSI callback returns.
    }
    tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0);
    return -1;
}
