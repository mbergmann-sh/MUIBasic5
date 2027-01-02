; MUIBasic5 - test of the linker: a unit that others need
        xdef    _third
        xdef    _number
        xdef    _shared
_number equ     $1234
        section code,code
_third: moveq   #3,d0
        rts
        section vars,bss
_shared: ds.l   1
