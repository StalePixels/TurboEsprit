/* Shows a text that is in RAM, 80 x 32, with lines that are too long wrapped.
 * docs/library.md of SPO/OGE describes it. */
#ifndef TEXT_READER_H
#define TEXT_READER_H

#include <stdint.h>

#define TEXT_LENGTH_MAX 32767   /* bytes, and 1024 rows on the screen */

typedef struct {
    uint8_t page;               /* the text is from the start of this page on */
    uint16_t length;            /* bytes. 0: there is no text */
} text_file_t;

/* Shows a text_file_t until the player goes back. Returns 0. */
void *text_reader(void *text);

/* An item of start_menu that opens a text. It is left out when there is none. */
#define START_TEXT(label, text) \
    { START_KIND_PAGE, label, text, text_reader, &(text)->length, 0, 0, 0, 0 }

/* Page disk: reads README.TXT, beside the NEX, to the page of a text_file_t in main
 * memory, and writes its length there: 0 when the file is missing, empty,
 * longer than 8192 bytes or cannot be read. The rules for a file call in
 * disk/disk.h are also the rules here. */
void *readme_load(void *text);

#endif
