; MUIBasic5 - test of the linker: a unit that needs another one
        xdef    _second
        xref    _third
        section code,code
_second: jsr    _third
        rts
