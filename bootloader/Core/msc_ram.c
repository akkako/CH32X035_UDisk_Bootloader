#include "usbd_core.h"
#include "usbd_msc.h"
#include "flash_fat16.h"

#define MSC_IN_EP 0x81
#define MSC_OUT_EP 0x02

#define USBD_VID 0xFFFF
#define USBD_PID 0xFFFF
#define USBD_MAX_POWER 250
#define USBD_LANGID_STRING 1033

#define USB_CONFIG_SIZE (9 + MSC_DESCRIPTOR_LEN)

extern const char hex_format[];

uint8_t msc_ram_descriptor[] = {
    USB_DEVICE_DESCRIPTOR_INIT (USB_2_0, 0x00, 0x00, 0x00, USBD_VID, USBD_PID, 0x0200, 0x01),
    USB_CONFIG_DESCRIPTOR_INIT (USB_CONFIG_SIZE, 0x01, 0x01, USB_CONFIG_BUS_POWERED, USBD_MAX_POWER),
    MSC_DESCRIPTOR_INIT (0x00, MSC_OUT_EP, MSC_IN_EP, 0x02),
    /* String 0 (LANGID) */
    USB_LANGID_INIT (USBD_LANGID_STRING),
    /* String 1 (Manufacturer) */
    0x08,                       /* bLength */
    USB_DESCRIPTOR_TYPE_STRING, /* bDescriptorType */
    'A', 0x00,                  /* wcChar0 */
    'R', 0x00,                  /* wcChar1 */
    'M', 0x00,                  /* wcChar2 */
    /* String 2 (Product) */
    0x12,                       /* bLength */
    USB_DESCRIPTOR_TYPE_STRING, /* bDescriptorType */
    'N', 0x00,                  /* wcChar0 */
    'e', 0x00,                  /* wcChar0 */
    'k', 0x00,                  /* wcChar0 */
    'o', 0x00,                  /* wcChar0 */
    ' ', 0x00,                  /* wcChar0 */
    'D', 0x00,                  /* wcChar8 */
    'F', 0x00,                  /* wcChar8 */
    'U', 0x00,                  /* wcChar8 */
    /* String 3 (Serial Number) */
    0x22,                       /* bLength */
    USB_DESCRIPTOR_TYPE_STRING, /* bDescriptorType */
    '0', 0x00,                  /* wcChar0 */
    '0', 0x00,                  /* wcChar1 */
    '0', 0x00,                  /* wcChar2 */
    '0', 0x00,                  /* wcChar3 */
    '0', 0x00,                  /* wcChar4 */
    '0', 0x00,                  /* wcChar5 */
    '0', 0x00,                  /* wcChar6 */
    '0', 0x00,                  /* wcChar7 */
    '0', 0x00,                  /* wcChar8 */
    '0', 0x00,                  /* wcChar9 */
    '0', 0x00,                  /* wcChar10 */
    '0', 0x00,                  /* wcChar11 */
    '0', 0x00,                  /* wcChar12 */
    '0', 0x00,                  /* wcChar13 */
    '0', 0x00,                  /* wcChar14 */
    '0', 0x00,                  /* wcChar15 */
    /* End */
    0x00};

void usbd_configure_done_callback (void) {
    /* do nothing */
}

#define BLOCK_SIZE 2048
#define BLOCK_COUNT 40

void usbd_msc_get_cap (uint8_t lun, uint32_t *block_num, uint16_t *block_size) {
    *block_num = BLOCK_COUNT;  // Pretend having so many buffer,not has actually.
    *block_size = BLOCK_SIZE;
}

int usbd_msc_sector_read (uint32_t sector, uint8_t *buffer, uint32_t length) {
    flash_fat16_read (sector * BLOCK_SIZE, buffer, length);
    return 0;
}

int usbd_msc_sector_write (uint32_t sector, uint8_t *buffer, uint32_t length) {
    flash_fat16_write (sector * BLOCK_SIZE, buffer, length);
    return 0;
}

struct usbd_interface intf0;

void msc_ram_init (void) {
    uint8_t *pdest = &msc_ram_descriptor[82];

    // Fix UID
    for (int j = 0; j < 2; j++) {
        uint32_t IC_UID = *(uint32_t *)(0x1FFFF7E8 + j * 4);
        for (int i = 0; i < 8; i++) {
            pdest[(i + j * 8)*2] = hex_format[(IC_UID >> i * 4) & 0xF];
        }
    }

    usbd_desc_register (msc_ram_descriptor);
    usbd_add_interface (usbd_msc_init_intf (&intf0, MSC_OUT_EP, MSC_IN_EP));

    usbd_initialize();
}
