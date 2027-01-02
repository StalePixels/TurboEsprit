; sp.py asset: src/splash/keys.bin
; symbol: keys_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove keys_bin splash
; keys_bin is the first byte of src/splash/keys.bin. No length is stored after the data.

SECTION BANK_21

PUBLIC _keys_bin

_keys_bin:
    BINARY "keys.bin"
