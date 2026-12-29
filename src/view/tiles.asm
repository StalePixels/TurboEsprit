; void tiles_out(void);
;   The tiles of one picture, as sprites. pic_from: where the picture is, in slot
;   2: how many tiles, then x, y and the number of each. pic_x, pic_y: the place on
;   the screen. pic_colour: the palette in the high bits, and 8 for a mirror.
;   What is outside clip_left to clip_right - 1 is cut away.
;   Slot 3 has PAGE_SLOTS: a byte for each tile, the pattern that has it.
;   Writes at tiles_at, and counts in tiles_used.
; uint8_t *find_post(uint8_t *from) __z88dk_fastcall;
;   The next cell from there on with 4 to 11 in it, in the find_left cells that are
;   left, or 0.
; They keep IX.

SECTION BANK_17

PUBLIC _tiles_out, _pic_from, _pic_x, _pic_y, _pic_colour, _clip_left, _clip_right
EXTERN _up
PUBLIC _tiles_at, _tiles_used, _tiles_stamp, _slot_stamp, _slot_tile, _find_post, _find_left

INCLUDE "src/view/pages.inc"    ; PAGE_SLOTS, PAGE_TILES

defc ROWS = 136

_pic_from:      defw 0
_pic_x:         defw 0
_pic_y:         defw 0
_pic_colour:    defb 0
_clip_left:     defw 0
_clip_right:    defw 0
_tiles_at:      defw 0
_tiles_used:    defb 0
_tiles_stamp:   defb 2
next_slot:      defb 0
_slot_stamp:    defs 128
_slot_tile:     defs 256
_find_left:     defb 0

_tiles_out:
    push ix
    ld hl,(_pic_from)
    ld b,(hl)
    inc hl
tile_next:
    push bc
    ld e,(hl)                   ; x
    inc hl
    ld a,(hl)                   ; y
    inc hl
    push hl
    ld c,a
    rla
    sbc a,a
    ld b,a
    ld hl,(_pic_y)
    add hl,bc
    ld a,h
    or a
    jr nz,tile_above
    ld a,l
    cp ROWS
    jp nc,tile_skip
    jr tile_row
tile_above:
    inc a
    jp nz,tile_skip
    ld a,l
    cp 0xF1
    jp c,tile_skip
tile_row:
    ld a,(_up)
    ld c,a
    ld b,0
    or a
    sbc hl,bc
    ld (tile_y+1),hl
    ld a,e
    rla
    sbc a,a
    ld d,a
    ld hl,(_pic_x)
    ld a,(_pic_colour)
    bit 3,a
    jr z,tile_right
    ld bc,-16
    add hl,bc
    or a
    sbc hl,de
    jr tile_across
tile_right:
    add hl,de
tile_across:
    ld (tile_x+1),hl
    xor a
    ld (cut_from),a
    ld a,16
    ld (cut_to),a
    ex de,hl
    ld hl,(_clip_left)
    or a
    sbc hl,de                   ; so many columns are too far left
    jp m,tile_no_left
    ld a,h
    or a
    jp nz,tile_skip
    ld a,l
    cp 16
    jp nc,tile_skip
    ld (cut_from),a
tile_no_left:
    ld hl,(_clip_right)
    or a
    sbc hl,de                   ; so many are not too far right
    jp m,tile_skip
    ld a,h
    or a
    jr nz,tile_no_right
    ld a,l
    or a
    jp z,tile_skip
    cp 16
    jr nc,tile_no_right
    ld (cut_to),a
tile_no_right:
    ld a,(_tiles_used)
    cp 127
    jp z,tile_skip
    pop hl
    push hl
    ld e,(hl)
    inc hl
    ld d,(hl)                   ; DE: its number
    ld a,(cut_from)
    ld h,a
    ld a,(cut_to)
    sub h
    ld hl,0x6000
    add hl,de
    cp 16
    jr nz,tile_new              ; a part of a tile gets a pattern of its own
    ld a,(hl)
    cp 128
    jr nc,tile_new
    ld c,a
    add a,a
    push hl
    ld hl,_slot_tile
    add hl,a
    ld a,(hl)
    inc hl
    cp e
    jr nz,tile_gone
    ld a,(hl)
    cp d
    jr nz,tile_gone
    pop hl
    ld a,c
    ld hl,_slot_stamp
    add hl,a
    ld a,(_tiles_stamp)
    ld (hl),a
    jr tile_out
tile_gone:
    pop hl
tile_new:
    push hl
    ld a,(next_slot)
    ld c,a
    ld b,128
tile_find:
    ld a,c
    inc a
    and 127
    ld c,a
    ld hl,_slot_stamp
    add hl,a
    ld a,(_tiles_stamp)
    sub (hl)
    cp 3                        ; the last two pictures still need theirs
    jr nc,tile_found
    djnz tile_find
    pop hl
    jp tile_skip
tile_found:
    ld a,(_tiles_stamp)
    ld (hl),a
    ld a,(cut_from)
    ld h,a
    ld a,(cut_to)
    sub h
    cp 16
    ld a,c
    ld (next_slot),a
    pop hl
    jr nz,tile_part
    ld (hl),a
    add a,a
    ld hl,_slot_tile
    add hl,a
    ld (hl),e
    inc hl
    ld (hl),d
    call tile_send
    jr tile_out
tile_part:
    add a,a
    ld hl,_slot_tile
    add hl,a
    ld (hl),0xFF                ; nobody finds it again
    inc hl
    ld (hl),0xFF
    call tile_cut
tile_out:
    ld hl,(_tiles_at)
tile_x:
    ld de,0
    ld (hl),e
    inc hl
    ld a,(tile_y+1)
    ld (hl),a
    inc hl
    ld a,(_pic_colour)
    bit 0,d
    jr z,tile_low
    inc a
tile_low:
    ld (hl),a
    inc hl
    ld a,c
    srl a
    or 0xC0
    ld (hl),a
    inc hl
    ld a,c
    rrca
    rrca
    and 0x40
    or 0x80
tile_y:
    ld de,0
    bit 0,d
    jr z,tile_y_low
    inc a
tile_y_low:
    ld (hl),a
    inc hl
    ld (_tiles_at),hl
    ld hl,_tiles_used
    inc (hl)
tile_skip:
    pop hl
    inc hl
    inc hl
    pop bc
    dec b
    jp nz,tile_next
    pop ix
    ret

cut_from:       defb 0          ; the columns of the tile that show, as on the screen
cut_to:         defb 16
cut_mask:       defs 8
cut_tile:       defs 128

; The columns cut_from to cut_to - 1 of tile DE to pattern C. Keeps C.
tile_cut:
    push bc
    call tile_find_page
    ld a,(cut_from)
    ld b,a
    ld a,(cut_to)
    ld c,a
    ld a,(_pic_colour)
    bit 3,a
    jr z,cut_straight
    ld a,16
    sub b
    ld e,a
    ld a,16
    sub c
    ld b,a
    ld c,e
cut_straight:
    push hl
    ld hl,cut_mask
    ld d,0                      ; D: the column. A mask has F for each that shows
cut_columns:
    call cut_one
    rlca
    rlca
    rlca
    rlca
    ld e,a
    call cut_one
    or e
    ld (hl),a
    inc hl
    ld a,d
    cp 16
    jr nz,cut_columns
    pop hl
    ld de,cut_tile
    ld b,16
cut_rows:
    push bc
    push hl
    pop ix
    ld hl,cut_mask
    ld b,8
cut_bytes:
    ld a,(hl)
    cpl
    and 0x33                    ; 3 is the transparent colour
    ld c,a
    ld a,(ix+0)
    and (hl)
    or c
    ld (de),a
    inc de
    inc hl
    inc ix
    djnz cut_bytes
    push ix
    pop hl
    pop bc
    djnz cut_rows
    ld hl,cut_tile
    pop bc
    jr tile_send_from

; A: 15 when column D is from B to C - 1, or 0. D goes on.
cut_one:
    ld a,d
    inc d
    cp b
    jr c,cut_no
    cp c
    jr nc,cut_no
    ld a,15
    ret
cut_no:
    xor a
    ret

; Tile DE to pattern C, 128 bytes by DMA. Keeps C.
tile_send:
    call tile_find_page
tile_send_from:
    ld (dma_from),hl
    push bc
    ld a,c
    rrca                        ; bit 0 is bit 7 of the port: the second half of a pattern
    ld bc,0x303B
    di
    out (c),a
    ld hl,dma
    ld bc,0x6B + (dma_end - dma) * 256
    otir
    ei
    pop bc
    nextreg 0x53,PAGE_SLOTS
    ret

; HL: tile DE, in slot 3. Changes A.
tile_find_page:
    ld a,e
    and 63
    ld h,a
    ld l,0
    srl h
    rr l
    ld a,h
    add a,0x60
    ld h,a
    push hl
    ld a,e
    ld h,d
    add a,a
    rl h
    add a,a
    rl h
    ld a,h
    add a,PAGE_TILES
    nextreg 0x53,a
    pop hl
    ret

dma:
    defb 0x83                   ; stop
    defb 0x7D                   ; from A to B, address and length follow
dma_from:
    defw 0
    defw 128
    defb 0x54, 0x02             ; A: memory, up, 2 cycles
    defb 0x68, 0x02             ; B: a port, 2 cycles
    defb 0xAD                   ; continuous
    defw 0x005B
    defb 0x82                   ; stop at the end
    defb 0xCF, 0x87             ; load, go
dma_end:

_find_post:
    ld a,(_find_left)
    or a
    jr z,find_none
    ld b,a
find_next:
    ld a,(hl)
    sub 4
    cp 8
    jr c,find_done
    inc l
    djnz find_next
find_none:
    ld hl,0
    ret
find_done:
    ld a,b
    dec a
    ld (_find_left),a
    ret
