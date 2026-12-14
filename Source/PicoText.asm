; The Pico supplies six bytes per scanline through the $1780 window.
        icl 'registers.asm'
        icl 'macro.asm'
        opt h-f+l+
        org $f000
Current = $80
Count = $a6
Top = $a7
Bank = $ab
Pending = $ac
Held = $ad
Previous = $ae
Offset = $af
Pause = $b0
LastOffset = $b1
RowsPerPage = 8
        ; Replace the page stride in the original joystick routines.
        ins 'pal-base.bin',0,$91
        cmp #RowsPerPage
        ins 'pal-base.bin',$93,3
        sbc #RowsPerPage
        ins 'pal-base.bin',$98,$10
        adc #RowsPerPage
        ins 'pal-base.bin',$aa,$3a
        jsr Refresh
        ins 'pal-base.bin',$e7,6
        lda #3
        sta NUSIZ0
        sta NUSIZ1
        lda #56
        ldx #0
        jsr $f300
        lda #64
        ldx #1
        jsr $f300
        ; Keep the original entry address and calculate the first visible item.
        lda Current
        and #$f8
        sta Top
        jsr AdvanceScroll
        jmp Screen
        .ds $f22d-*
        ins 'pal-base.bin',$22d,$ec
Screen
        bit $0285
        bpl Screen
        .rept 8
        sta WSYNC
        .endr
        sta WSYNC
        lda #0
        sta VBLANK
        sta $a9
        sta $8a
        lda #85
        ldx #$9e
        ldy #$94
        jsr Paint
NextName
        lda $a7
        clc
        adc $a9
        ldx #$0e
        ldy #$b0
        cmp $a6
        bcc Existing
        lda #87
        bne Show
Existing
        cmp $80
        bne CheckFolder
        ldx #$5e
        ldy #$52
        bne Show
CheckFolder
        pha
        tax
        lda $fc00,x
        bmi Folder
        ldx #$0e
        bne File
Folder
        ldx #$ba
File
        pla
        ldy #$b0
Show
        jsr WaitRow
        lda $8a
        clc
        adc #12
        sta $8a
        inc $a9
        lda $a9
        cmp #RowsPerPage
        bne NextName
        lda #86
        ldx #$0e
        ldy #4
        jsr WaitRow
        lda #2
        sta VBLANK
        TIMER_SETUP 36
        jsr CheckFire
        TIMER_WAIT
        sta WSYNC
        jmp $f0cd
WaitRow
        bit $0285
        bpl WaitRow
Paint
        stx COLUP0
        stx COLUP1
        tax
        lda $f720,x
        cpy #$52
        bne Ready
        ldx Offset
        beq Ready
        lda $fd00,x
Ready
        sta WSYNC
        sty COLUBK
        sta WSYNC
        jsr Draw0
        jsr Draw1
        jsr Draw2
        jsr Draw3
        jsr Draw4
        jsr Draw5
        jsr Draw6
        jsr Draw7
        jsr Draw8
        jsr Draw9
        jsr Draw10
        jsr Draw11
        jsr Draw12
        sta WSYNC
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        sta WSYNC
        sta WSYNC
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        lda #$b0
        sta COLUBK
        lda #7
        sta TIM64T
        rts
        org $f410
; $1d80 latches an entire directory snapshot for this frame.
Refresh
        lda $fd80
        tax
        and #$7f
        sta Count
        txa
        and #$80
        cmp Bank
        beq SamePage
        sta Bank
        lda #0
        sta Pending
        sta Current
        sta $aa
        lda #$ff
        sta Previous
SamePage
        lda Pending
        ora Held
        bne NoMove
        lda Count
        beq NoMove
        jmp $f052
NoMove
        rts

AdvanceScroll
        lda Current
        cmp Previous
        beq Tick
        sta Previous
        tax
        lda $fc00,x
        and #$7f
        sta LastOffset
Restart
        lda #0
        sta Offset
        lda #60
        sta Pause
        rts
Tick
        lda LastOffset
        beq NoScroll
        dec Pause
        bne NoScroll
        cmp Offset
        beq Restart
        inc Offset
        ldx #12
        cmp Offset
        bne SetPause
        ldx #60
SetPause
        stx Pause
NoScroll
        rts

; Keep rendering the current directory until the Pico publishes the next one.
CheckFire
        bit INPT4
        bpl Press
        lda SWCHB
        lsr
        bcc Press
        lda #0
        sta Held
        rts
Press
        lda Held
        bne Ignore
        inc Held
        lda Pending
        bne Ignore
        lda Count
        beq Ignore
        ldx Current
        lda $fc00,x
        bpl Game
        inc Pending
        lda $fe00,x
Ignore
        rts
Game
        ; Return to the original RAM-based game loader after overscan.
        TIMER_WAIT
        sta WSYNC
        pla
        pla
        rts

        .macro Raster
        sta WSYNC
        lda $f780+:1
        sta GRP0
        lda $f781+:1
        sta GRP1
        lda $f782+:1
        sta GRP0
        ldx $f783+:1
        ldy $f784+:1
        lda $f785+:1
        SLEEP 7
        stx.w GRP1
        sty GRP0
        sta GRP1
        sta GRP0
        rts
        .endm
        org $f500
Draw0
        Raster 0
Draw1
        Raster 6
Draw2
        Raster 12
Draw3
        Raster 18
Draw4
        Raster 24
Draw5
        Raster 30
Draw6
        Raster 36
Draw7
        Raster 42
Draw8
        Raster 48
Draw9
        Raster 54
Draw10
        Raster 60
Draw11
        Raster 66
Draw12
        Raster 72
        .ds $f800-*
        ins 'pal-base.bin',$800,$800
