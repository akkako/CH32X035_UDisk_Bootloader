# Flash alloc

bootloader : 0x00000000 - 0x000037FF     (14KB)
information: 0x00003800 - 0x0000383F     (64B)

    Compile Time    : string    (20B)
    Description Str : string    (40B)
    Firmware size   : uint32    (4B)

application: 0x00003840 - 0x0000EFFF     (48KB - 68B)

    CRC32 checksum  : uint32    (4B)  at tail of firmware
