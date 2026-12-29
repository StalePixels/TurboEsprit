; void sprites_send(const uint8_t *from, uint8_t n, uint8_t before) __z88dk_callee;
;   n sprites of 5 bytes to the port, from the number that is
;   selected on, then hides those that the last picture had more. Keeps IX and IY.
SECTION code_user
PUBLIC _sprites_send

_sprites_send:
    pop bc
    pop hl
    pop de                      ; E = n, D = before
    push bc
    ld a,d
    sub e
    push af
    ld c,0x57
    ld a,e
    or a
    jr z,send_rest
send_one:
    outi
    outi
    outi
    outi
    outi
    dec a
    jr nz,send_one
send_rest:
    pop af
    ret z
    ret c
    ld b,a
    xor a
send_hide:
    out (0x57),a
    out (0x57),a
    out (0x57),a
    ld a,0x40                   ; 5 bytes, not visible
    out (0x57),a
    xor a
    out (0x57),a
    djnz send_hide
    ret
