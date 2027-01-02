; MUIBasic5 - functions for tests/run/machine/calls.b: C rules, and those of a SUB of ACE
        xdef    _Less,_digits,_half,_greet,_pick,_total,_word,_text,_SUB_JOIN
        xdef    _inc_total,_spoil
        xref    _Tally
        section code,code
_Less:  move.w  4(sp),d0                ; Less%(a%,b%)
        sub.w   6(sp),d0
        rts
_digits: move.l 4(sp),d0                ; digits&(a&,b%,c&)
        move.w  8(sp),d1
        ext.l   d1
        add.l   d1,d0
        add.l   10(sp),d0
        rts
_half:  move.l  4(sp),d0                ; half!(x!): the exponent
        sub.l   #$800000,d0
        rts
_greet: move.l  4(sp),a0                ; greet$(a$): the text with a new first letter
        lea     _text,a1
        move.l  a1,d0
.copy:  move.b  (a0)+,(a1)+
        bne.s   .copy
        move.b  #'#',_text
        rts
_pick:  move.l  4(sp),a0                ; pick&(@a&): doubles it
        move.l  (a0),d0
        add.l   d0,(a0)
        rts
_inc_total: addq.l #1,_total
        addq.l  #2,_Tally
        rts
_spoil: moveq   #1,d2                   ; what C may not change; the caller has to bear it
        move.l  d2,d3
        move.l  d2,d4
        move.l  d2,d5
        move.l  d2,d6
        move.l  d2,d7
        move.l  d2,a2
        move.l  d2,a3
        move.l  d2,a4
        move.l  d2,a5
        move.l  d2,a6
        rts
; SUB join(LONGINT a, SHORTINT b): the arguments lie below the stack, Permit() is ours
_SUB_JOIN: link a5,#-8
        move.l  a6,-(sp)
        move.l  4.w,a6
        jsr     -138(a6)
        move.l  (sp)+,a6
        move.l  -4(a5),d0
        move.w  -6(a5),d1
        ext.l   d1
        sub.l   d1,d0
        unlk    a5
        rts
        section data,data
_total: dc.l    1000
_word:  dc.w    -7
_text:  dc.b    "start",0
        ds.b    60
