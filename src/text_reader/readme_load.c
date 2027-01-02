#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <arch/zxn/esxdos.h>

#include "mem/mem.h"
#include "text_reader/text_reader.h"

void *readme_load(void *to)
{
    text_file_t *text = to;
    char name[11];              /* in main memory, as a file call needs it */
    uint8_t file, more, old;
    uint16_t n;

    text->length = 0;
    strcpy(name, "README.TXT");
    errno = 0;
    file = esx_f_open(name, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (errno)
        return 0;
    old = sp_mmu_slot_get(3);
    sp_mmu_slot_map(3, text->page);
    n = esx_f_read(file, SP_PTR(0x6000), 8192);
    if (!errno && !esx_f_read(file, &more, 1) && !errno)
        text->length = n;
    sp_mmu_slot_map(3, old);
    esx_f_close(file);
    return 0;
}
