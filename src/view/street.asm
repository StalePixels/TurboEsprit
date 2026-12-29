; The street: columns of walls, rows of ground.
;
; void walls_draw(void);      columns of one building far away. wall_*: below
; void stems_draw(void);      the same for a near one, with ready lengths: stems() in tools/art/pack_view.py
; void face_draw(void);       columns of a front that looks at us
; void end_draw(void);        the far end of the street
; void row_copy(void);        a row of ground, both halves. row_*
; void row_fill(void);        the same in one colour
; void row_line(void);        the left half only, in one colour
;
; A column of Layer 2 at 320 x 256 is 256 bytes in a row. A run of one colour is
; written with PUSH from its lower end up, with interrupts off. An odd run
; writes one pixel too many at its top, and the next run writes over it. At row 0
; that is row 255 of the column before, which the clip window hides.
; All keep IX, and change IY. They change slots 0, 1 and 3.

SECTION BANK_17

PUBLIC _stems_draw, _walls_draw, _face_draw, _end_draw, _row_copy, _row_fill, _row_line
PUBLIC _wall_x, _wall_n, _wall_add, _wall_table, _wall_page, _wall_right, _wall_long, _wall_rows, _wall_last, _wall_distance, _wall_roofs
PUBLIC _face_row, _face_y, _face_u, _face_step, _face_low, _face_list
PUBLIC _row_y, _row_n, _row_from, _row_page, _row_colour
PUBLIC _sky_rows, _pushes_make

EXTERN _back_page

defc END_ROWS = 0x6000 + 0x0A88   ; V_END in page PAGE_NUMBERS, which is in slot 3
defc PUSHES = 0xBB00            ; view.h has it too
defc STEM_EXIT = 0              ; the byte there with a jump to stem_done
defc PUSHES_END = PUSHES + 68
defc UNDER = PUSHES + 80
defc UNDER_END = UNDER + 68

_wall_x:        defb 0          ; the first column, counted from the middle. The others are nearer to the middle
_wall_n:        defb 0
_wall_add:      defw 0          ; along less the start of the building, 256ths of a cell
_wall_table:    defw 0          ; 48 pointers to lists of runs
_wall_page:     defb 0          ; the page of the lists
_wall_right:    defb 0          ; 0 left, 1 right
_wall_long:     defb 0          ; 1: 16 cells, not 12
_wall_rows:     defb 0          ; the first page of the rows of this road
_wall_roofs:    defw 0          ; the row of the roof in each column
_wall_last:     defw 0          ; what each column has now
_wall_distance: defw 0
_face_row:      defb 0          ; the column with the size of the front
_face_y:        defb 0          ; the row of its lower edge
_face_u:        defw 0          ; 256ths of a column of the front
_face_step:     defw 0
_face_low:      defb 0          ; 1: down to the wall's own lower edge, with the side street
_face_list:     defs 16         ; colour and upper row of what is under the front, 256 less the row, then a colour 0
_row_y:         defb 0
_row_n:         defb 0
_row_from:      defw 0
_row_page:      defb 0
_row_colour:    defb 0
_sky_rows:      defs 136

; ---------------------------------------------------------------- walls
; Slot 0: the picture. Slot 1: the lists of the fronts. Slots 2, 3: the rows of
; the heights. _wall_page has the page of the lists.
_stems_draw:
    ld hl,stem_column
    jr walls_go
_walls_draw:
    ld hl,wall_column
walls_go:
    ld (walls_call+1),hl
    push ix
    call slots_set
    ld a,(_wall_x)
    ld e,a
    call column_at
    ld a,(_wall_long)
    or a
    ld a,0x18                   ; jr: over the part for 16 cells
    jr z,walls_short
    ld a,0x06                   ; ld b,n: goes on
walls_short:
    ld (walls_long),a
    ld a,(_wall_x)
    ld c,a
    ld l,a
    ld h,0
    add hl,hl
    push hl
    ld de,(_wall_distance)
    add hl,de
    inc hl
    ex (sp),hl                  ; the stack: the distance of the column, its high byte
    ld de,(_wall_last)
    add hl,de
    inc hl
    ex de,hl                    ; DE: what the column has, the high byte
    pop hl
    ld a,(_wall_n)
    ld b,a
    push hl
    ld hl,(_wall_table)
    ld (walls_table+1),hl
    ld hl,(_wall_add)
    ld (walls_add+1),hl
    pop hl
walls_loop:
    push bc
    ld b,(hl)
    dec hl
    ld c,(hl)
    dec hl
    push hl
walls_add:
    ld hl,0
    add hl,bc
    add hl,hl
    add hl,hl                   ; H: the column of the front, 4 to a cell
    ld a,h
    and 63
walls_long:
    jr walls_twelve
    ld b,a
    srl b
    srl b
    sub b
walls_twelve:
    add a,a
    ld c,a
    ld b,0
walls_table:
    ld hl,0
    add hl,bc
    ld c,(hl)
    inc hl
    ld b,(hl)                   ; BC: its list
    ld a,(de)
    cp b
    jr nz,walls_new
    dec de
    ld a,(de)
    cp c
    jr z,walls_same
    inc de
walls_new:
    ld a,b
    ld (de),a
    dec de
    ld a,c
    ld (de),a
    dec de
    pop hl
    ex (sp),hl                  ; L: the column
    push hl
    push de
    ld e,l
    ld h,b
    ld l,c
walls_call:
    call wall_column
    pop de
    pop bc
    pop hl
walls_next:
    call column_next
    dec c
    dec b
    jp nz,walls_loop
    pop ix
    ret
walls_same:
    dec de
    pop hl
    pop bc
    jr walls_next

slots_set:
    ld a,(_wall_page)
    nextreg 0x51,a
    ld a,(_wall_rows)
    nextreg 0x52,a
    inc a
    nextreg 0x53,a
    ret

; E: the column, from the middle. HL: its list.
wall_column:
    ld d,0x40
    ld a,(de)                   ; the lower edge: height 0
    ld ixl,a
; HL: a list. IXL: 256 less the row under it. E: the column that has the size.
; The column on the screen is in slot 0, and column_high its high byte.
runs:
    ld a,ixl
    neg
    ld (run_from+1),a
    ld iy,run
    di
    ld (stack+1),sp
run_from:
    ld sp,0
run:
    ld b,(hl)
    inc b
    djnz run_go
    jp sky
run_go:
    ld c,b
    inc hl
    ld d,(hl)
    inc hl
    ld a,(de)
    ld d,a
    sub ixl
    ld ixl,d
    srl a                       ; not RRA: there is a carry when the run ends at row 0
    jr c,run_odd
    xor 127
    ld (run_jump+1),a
run_jump:
    jp PUSHES                   ; PUSH BC, then jp run
run_odd:
    cpl
    sub 5
    ld (run_jump_odd+1),a
run_jump_odd:
    jp PUSHES                   ; PUSH BC, INC SP, then back to run

; E: the column, from the middle. HL: near() in pack_view.py describes it.
stem_column:
    ld a,(run_from+2)
    ld (stem_from+2),a
    ld d,0x40
    ld a,(de)                   ; the lower edge
    neg
    ld (stem_from+1),a
    ld a,(hl)                   ; the page of the stem
    ld (stem_page+3),a
    inc hl
    ld c,(hl)
    inc hl
    ld b,(hl)                   ; BC: its pointers
    inc hl
    push de
    ld d,b
    ld e,c
    ld c,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld (stem_colours+1),a
    ld a,c
    ld (stem_colours_low+1),a
    ld c,(hl)                   ; runs in it
    inc hl
    ex (sp),hl                  ; the roof
    push hl                     ; L: the column
stem_page:
    nextreg 0x51,0
    ld h,0
    add hl,hl
    add hl,de
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a                      ; HL: how many jumps, then the jumps
    ld e,c
    ld a,(hl)
    inc hl
    cp e
    jr c,stem_whole             ; the top of the screen comes before the roof
    ld d,0
    push hl
    add hl,de
    ld a,(hl)
    ld (stem_was+1),a
    ld (stem_was_at+1),hl
    ld (hl),STEM_EXIT
    pop hl
    ld a,1
    jr stem_go
stem_whole:
    xor a
stem_go:
    ld (stem_roof+1),a
stem_colours:
    ld d,0
stem_colours_low:
    ld e,0
    ld iy,stem
    di
    ld (stem_stack+1),sp
stem_from:
    ld sp,0
stem:
    ld a,(de)
    inc de
    ld b,a
    ld c,a
    ld a,(hl)
    inc hl
    ld (stem_jump+1),a
stem_jump:
    jp PUSHES                   ; the pushes, then back to stem. The last jump goes to stem_done
stem_done:
stem_stack:
    ld sp,0
stem_roof:
    ld a,0
    or a
    jp z,stem_top
stem_was:
    ld a,0
stem_was_at:
    ld (0),a
    pop de                      ; E: the column
    pop hl                      ; the roof: the page of the row where it starts, then its runs
    ld a,(_wall_page)
    nextreg 0x51,a
    ld d,(hl)
    inc hl
    ld a,(de)
    ld ixl,a
    jp runs
stem_top:
    pop de
    pop hl
    ld a,(_wall_page)
    nextreg 0x51,a
    ei
    ld hl,(sky_have)            ; no sky here
    ld (hl),0
    ret

; The sky down to the roof: only what the last house hid.
sky:
stack:
    ld sp,0
    ei
    ld a,ixl
    neg
    ld b,a                      ; the row of the roof
    ld hl,(sky_have)
    ld a,(hl)
    ld (hl),b
    cp b
    jr c,sky_more
    ld a,b                      ; one pixel: an odd run went over it
    or a
    ret z
    dec a
sky_more:
    ld c,a
    ld a,b
    sub c
    ld b,0
    ld hl,_sky_rows
    add hl,bc
    ld e,c
column_high:
    ld d,0
    ld c,a
    ldir
    ret

sky_have:       defw 0

; The next column nearer to the middle. Keeps all but AF.
column_next:
    push hl
    ld hl,(sky_have)
    dec hl
    ld (sky_have),hl
    ld a,(_wall_right)
    or a
    ld a,(run_from+2)
    jr nz,column_less
    inc a
    cp 32
    jr nz,column_same
    ld a,(column_slot+3)
    inc a
    ld (column_slot+3),a
    xor a
    jr column_slot
column_less:
    dec a
    jp p,column_same
    ld a,(column_slot+3)
    dec a
    ld (column_slot+3),a
    ld a,31
column_slot:
    nextreg 0x50,0
column_same:
    ld (run_from+2),a
    ld (column_high+1),a
    pop hl
    ret

; E: a column from the middle. Puts it in slot 0. Keeps DE and HL.
column_at:
    push hl
    ld a,(_wall_right)
    or a
    ld a,e
    ld hl,(_wall_roofs)
    jr nz,column_right
    ld a,159
    sub e
    ld b,0
    jr column_page
column_right:
    ld b,5
column_page:
    ld c,a
    rlca
    rlca
    rlca
    and 7
    add a,b
    ld b,a
    ld a,(_back_page)
    add a,b
    ld (column_slot+3),a
    nextreg 0x50,a
    ld a,c
    and 31
    ld (run_from+2),a
    ld (column_high+1),a
    ld a,e
    add hl,a
    ld (sky_have),hl
    pop hl
    ret

; ---------------------------------------------------------------- fronts that look at us
_face_draw:
    push ix
    call slots_set
    ld a,(_wall_x)
    ld c,a
    ld l,a
    ld h,0
    add hl,hl
    ld de,(_wall_last)
    add hl,de
    ex de,hl
    ld a,(_wall_n)
    ld b,a
face_loop:
    push bc
    push de
    ld a,(_face_u+1)
face_wrap:
    cp 48
    jr c,face_in
    sub 48
    jr face_wrap
face_in:
    ld (_face_u+1),a
    add a,a
    ld l,a
    ld h,0
    ld de,(_wall_table)
    add hl,de
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    pop de
    set 7,h                     ; not the same as the list on a wall
    ld a,(de)
    cp l
    jr nz,face_new
    inc de
    ld a,(de)
    dec de
    cp h
    jr z,face_next
face_new:
    ld a,l
    ld (de),a
    inc de
    ld a,h
    ld (de),a
    dec de
    res 7,h
    push de
    ld e,c
    call column_at
    ld a,(_face_low)
    or a
    call nz,face_under
    ld a,(_face_row)
    ld e,a
    ld a,(_face_y)
    neg
    ld ixl,a
    call runs
    pop de
face_next:
    dec de
    dec de
    push de
    ld hl,(_face_u)
    ld de,(_face_step)
    add hl,de
    ld (_face_u),hl
    pop de
    pop bc
    dec c
    djnz face_loop
    pop ix
    ret

; Under the front: the side street, down to the lower edge of the wall that would be in this column.
face_under:
    push hl
    ld d,0x40
    ld a,(de)
    ld ixl,a
    neg
    ld l,a
    ld a,(run_from+2)
    ld h,a
    ld de,_face_list
    ld iy,under
    di
    ld (under_sp+1),sp
    ld sp,hl
under:
    ld a,(de)
    inc de
    or a
    jr z,under_sp
    ld b,a
    ld c,a
    ld a,(de)
    inc de
    ld h,a
    sub ixl
    jr c,under                  ; this column starts over it. The rows count down from 256
    ld l,a
    ld a,h
    ld ixl,a
    ld a,l
    rra
    jr c,under_odd
    xor 127
    jr under_go
under_odd:
    cpl
    sub 5
under_go:
    ld (under_jump+1),a
under_jump:
    jp PUSHES
under_sp:
    ld sp,0
    ei
    pop hl
    ret

; ---------------------------------------------------------------- the far end
; 16 columns to each side.
_end_draw:
    push ix
    ld ixl,2
    xor a
end_side:
    ld (_wall_right),a
    ld a,(_wall_n)
    ld b,a
    ld c,0
    ld hl,END_ROWS
end_loop:
    push bc
    ld e,c
    call column_at
    ld a,(column_high+1)
    ld d,a
    ld e,0
    ld a,(_face_y)              ; so many rows
    ld c,a
    ld b,0
    push hl
    ldir
    pop hl
    ld de,136
    add hl,de
    pop bc
    inc c
    djnz end_loop
    ld a,1
    dec ixl
    jr nz,end_side
    pop ix
    ret

; ---------------------------------------------------------------- rows of ground
; Slot 0 has the right half's page and slot 1 that of the left half.
_row_copy:
    ld a,(_row_page)
    nextreg 0x53,a
    ld de,(_row_from)
    ld a,(_back_page)
    add a,5
    ld (row_right+1),a
    dec a
    ld (row_left+1),a
    ld a,(_row_n)
row_page:
    or a
    ret z
    ld b,a                      ; what is left
    sub 32
    jr nc,row_whole
    xor a
    jr row_part
row_whole:
    ld b,32
row_part:
    push af
row_right:
    ld a,0
    nextreg 0x50,a
    inc a
    ld (row_right+1),a
row_left:
    ld a,0
    nextreg 0x51,a
    dec a
    ld (row_left+1),a
    ld a,(_row_y)
    ld l,a
    ld h,0
    ld c,a
    ld a,b
    ld b,0x3F
row_pixel:
    ex af,af'
    ld a,(de)
    inc de
    ld (hl),a
    ld (bc),a
    inc h
    dec b
    ex af,af'
    dec a
    jr nz,row_pixel
    pop af
    jr row_page

_row_fill:
    ld a,0x02                   ; ld (bc),a
    ld (fill_other),a
    ld a,0x77                   ; ld (hl),a
    jr fill_go
_row_line:
    ld a,0x02
    ld (fill_other),a
    xor a                       ; the right half stays
fill_go:
    ld (fill_one),a
    ld a,(_back_page)
    add a,5
    ld (fill_right+1),a
    dec a
    ld (fill_left+1),a
    ld a,(_row_n)
fill_page:
    or a
    ret z
    ld b,a
    sub 32
    jr nc,fill_whole
    xor a
    jr fill_part
fill_whole:
    ld b,32
fill_part:
    push af
fill_right:
    ld a,0
    nextreg 0x50,a
    inc a
    ld (fill_right+1),a
fill_left:
    ld a,0
    nextreg 0x51,a
    dec a
    ld (fill_left+1),a
    ld e,b
    ld a,(_row_y)
    ld l,a
    ld h,0
    ld c,a
    ld b,0x3F
    ld a,(_row_colour)
fill_pixel:
fill_one:
    ld (hl),a
fill_other:
    ld (bc),a
    inc h
    dec b
    dec e
    jr nz,fill_pixel
    pop af
    jr fill_page

; ---------------------------------------------------------------- the pushes
; Two blocks of PUSH BC in one page of main memory. A jump to byte 127 - n makes n
; pushes and goes to IY. A jump to 250 - n makes n + 1, takes back the byte that is
; too many, and goes to IY. void pushes_make(void);
_pushes_make:
    ld hl,PUSHES + 127 - 70
    call block
    ld l,251 - 70
    call block
    dec l
    dec l
    ld (hl),0x33                ; inc sp
    inc l
    ld (hl),0xFD
    inc l
    ld (hl),0xE9
    ld l,STEM_EXIT              ; and a jump for the end of a stem
    ld (hl),0xC3
    inc l
    ld (hl),stem_done % 256
    inc l
    ld (hl),stem_done / 256
    ret
block:
    ld b,70
block_push:
    ld (hl),0xC5                ; push bc
    inc l
    djnz block_push
    ld (hl),0xFD                ; jp (iy)
    inc l
    ld (hl),0xE9
    inc l
    ret
