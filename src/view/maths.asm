; uint16_t times(uint16_t a, uint16_t b) __z88dk_callee;
;   a * b / 256, the low 16 bits. Keeps IX and IY.
SECTION BANK_17
PUBLIC _times

_times:
    pop bc
    pop hl
    pop de
    push bc
    ld b,h
    ld c,l                      ; BC = a, DE = b
    push de
    ld h,d
    ld l,e                      ; HL = b
    ld d,b
    ld e,l
    mul d,e                     ; ah * bl
    push de
    ld d,c
    ld e,h
    mul d,e                     ; al * bh
    push de
    ld d,b
    ld e,h
    mul d,e                     ; ah * bh
    ld h,e
    ld e,l
    ld d,c
    ld l,0
    mul d,e                     ; al * bl
    ld a,d
    ld e,a
    ld d,0
    add hl,de
    pop de
    add hl,de
    pop de
    add hl,de
    pop de
    ret
; uint16_t times(uint16_t a, uint16_t b) { return (uint32_t)a * b >> 8; }

; int16_t part_of(int16_t n, uint8_t part) __z88dk_callee;     n * part / 256. Keeps IX and IY.
PUBLIC _part_of
_part_of:
    pop hl
    pop de
    dec sp
    pop af                      ; A: part
    push hl
    ld c,a
    bit 7,d
    jr z,part_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    call part_up
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret
part_up:
    ld b,d
    ld d,c
    mul d,e                     ; low * part
    ld l,d
    ld h,0
    ld d,b
    ld e,c
    mul d,e
    add hl,de
    ret
