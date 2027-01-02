; MUIBasic5 - test of the linker: two sections, a library, all kinds of references
        xdef    _first
        xref    _second
        xref    _shared
        xref    _number
        section code,code
_first: move.l  #_second+4,d0
        bsr.w   _second
        lea     text(pc),a0
        move.l  word,d1
        move.w  #_number,d2
        add.l   d0,_shared
        rts
text:   dc.b    "MB5",0
        section data,data_c
        dc.l    _first
word:   dc.l    word,zeros+8
        section none,bss
zeros:  ds.l    3
