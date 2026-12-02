;--------------------------------------------------------
; Sprite2 - Performance-critical functions (SDASZ80)
;
; Calling convention: SDCC 4.6.0 sdcccall(1)
;   8-bit arguments  : A, L, ...
;   16-bit arguments : HL
;   32-bit arguments : DE:HL (low word in DE, high word in HL)
;
; Keep the constants below in sync with sprite2.h.
;--------------------------------------------------------
	.module sprite2_asm
	.optsdcc -mz80 sdcccall(1)

; Uncomment the following line to upload sprite data with the VDP HMMC command
; instead of VDP_WriteVRAM_128K() in SetSprite/SetColor/SetPattern/SetAllSprites.
;.define USE_HMMC

;-----------------------------------------------------------------------------
; Sprite2 VRAM layout (see sprite2.h)
;-----------------------------------------------------------------------------
SPRITE2_PATTERN_LO	= 0x7000	; 0x17000
SPRITE2_COLOR1_LO	= 0x7800	; 0x17800
SPRITE2_SAT1_LO		= 0x7A00	; 0x17A00
SPRITE2_COLOR2_LO	= 0x7C00	; 0x17C00
SPRITE2_SAT2_LO		= 0x7E00	; 0x17E00

SPRITE2_PATTERN_PAGE	= 0x70
SPRITE2_COLOR1_PAGE	= 0x78
SPRITE2_SAT1_PAGE	= 0x7A
SPRITE2_COLOR2_PAGE	= 0x7C
SPRITE2_SAT2_PAGE	= 0x7E
SPRITE2_VRAM_HI		= 0x01		; All tables live in VRAM page 1

; Full 17-bit addresses and SCREEN5 line numbers (128 bytes per line) used by
; the HMMC upload path. The line number is the VRAM address divided by 128.
SPRITE2_SAT1_ADDR	= 0x17A00
SPRITE2_SAT2_ADDR	= 0x17E00
SPRITE2_SAT1_LINE	= SPRITE2_SAT1_ADDR / 128	; 0x02F4
SPRITE2_SAT2_LINE	= SPRITE2_SAT2_ADDR / 128	; 0x02FC

;-----------------------------------------------------------------------------
; Sprite table geometry (see sprite2.h)
;-----------------------------------------------------------------------------
SPRITE2_SAT_COUNT	= 32
SPRITE2_SAT_ENTRY_SIZE	= 4
SPRITE2_SAT_SIZE	= SPRITE2_SAT_COUNT * SPRITE2_SAT_ENTRY_SIZE
SPRITE2_COLOR_SIZE	= 16
SPRITE2_PATTERN_SIZE	= 32

;-----------------------------------------------------------------------------
; VDP values (see vdp.h)
;-----------------------------------------------------------------------------
VDP_SPRITE_HIDE		= 0xD5		; Y coordinate that hides a sprite
VDP_SPRITE_DISABLE_SM2	= 0xD8		; Y coordinate that disables this and lower sprites

; VDP command structure offsets (see VDP_Command in vdp.h)
VDP_CMD_DX		= 4
VDP_CMD_DY		= 6
VDP_CMD_NX		= 8
VDP_CMD_NY		= 10
VDP_CMD_CLR		= 12
VDP_CMD_ARG		= 13
VDP_CMD_CMD		= 14
VDP_CMD_HMMC		= 0xF0

; One SCREEN5 line is 128 bytes, so 256 dots in GRAPHIC4 are 128 bytes.
SPRITE2_SAT_NX		= 256

;-----------------------------------------------------------------------------
; External symbols
;-----------------------------------------------------------------------------
	.globl _VDP_SetSpriteAttributeTable
	.globl _VDP_Poke_128K
	.globl _VDP_WriteVRAM_128K
	.globl _g_Sprite2_SAT
	.globl _g_Sprite2_ColorTable
	.globl _g_Sprite2_PatternTable

	.globl _Sprite2_Reset
	.globl _Sprite2_HideSprite
	.globl _Sprite2_HideSprites
	.globl _Sprite2_SetSprite
	.globl _Sprite2_SetSprites
	.globl _Sprite2_SetColor
	.globl _Sprite2_SetColors
	.globl _Sprite2_SetPattern
	.globl _Sprite2_SetPatterns
	.globl _Sprite2_MirrorSAT
	.globl _Sprite2_UseSAT1
	.globl _Sprite2_UseSAT2
	.globl _Sprite2_SetAllSprites

	.ifdef USE_HMMC
	.globl _g_VDP_Command
	.globl _VDP_CommandSetupR36
	.globl _VDP_CommandWriteLoop
	.endif

	.area _CODE

;-----------------------------------------------------------------------------
; void Sprite2_Reset(void)
;
; Disable all sprites in both VRAM SATs by writing Y=216 to their first entry.
;-----------------------------------------------------------------------------
_Sprite2_Reset::
	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp			; destHigh argument
	ld	de, #SPRITE2_SAT1_LO
	ld	a, #VDP_SPRITE_DISABLE_SM2
	call	_VDP_Poke_128K

	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp			; destHigh argument
	ld	de, #SPRITE2_SAT2_LO
	ld	a, #VDP_SPRITE_DISABLE_SM2
	call	_VDP_Poke_128K
	ret

;-----------------------------------------------------------------------------
; void Sprite2_HideSprite(u8 sprite_no)
;
; Hide a sprite in both VRAM SATs:
;   SAT1[sprite_no]      = HIDE
;   SAT2[31-sprite_no]   = HIDE
;-----------------------------------------------------------------------------
_Sprite2_HideSprite::
	cp	a, #SPRITE2_SAT_COUNT
	ret	nc			; out of range
	ld	c, a			; C = sprite_no
	push	bc			; save sprite_no across VDP calls
	add	a, a
	add	a, a			; A = sprite_no * 4
	ld	e, a
	ld	d, #SPRITE2_SAT1_PAGE
	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp			; destHigh argument
	ld	a, #VDP_SPRITE_HIDE
	call	_VDP_Poke_128K
	pop	bc			; restore sprite_no

	ld	a, #SPRITE2_SAT_COUNT-1
	sub	a, c			; A = 31 - sprite_no
	add	a, a
	add	a, a			; A = reverse index * 4
	ld	e, a
	ld	d, #SPRITE2_SAT2_PAGE
	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp			; destHigh argument
	ld	a, #VDP_SPRITE_HIDE
	call	_VDP_Poke_128K
	ret

;-----------------------------------------------------------------------------
; void Sprite2_HideSprites(u8 sprite_no, u8 count)
;
; Hide 'count' consecutive sprites, stopping at the last SAT entry.
;-----------------------------------------------------------------------------
_Sprite2_HideSprites::
	ld	c, a			; C = first sprite number
	ld	b, l			; B = count
	ld	a, b
	or	a
	ret	z			; nothing to hide
.hide_loop:
	ld	a, c
	cp	a, #SPRITE2_SAT_COUNT
	ret	nc			; past the last sprite
	push	bc
	call	_Sprite2_HideSprite
	pop	bc
	inc	c
	djnz	.hide_loop
	ret

;-----------------------------------------------------------------------------
; void Sprite2_SetSprite(u8 sprite_no)
;
; Copy RAM SAT1[sprite_no] to:
;   VRAM SAT1[sprite_no]
;   VRAM SAT2[31-sprite_no]
;-----------------------------------------------------------------------------
_Sprite2_SetSprite::
	ld	c, a			; C = sprite_no
	ld	hl, (_g_Sprite2_SAT)
	ld	a, h
	or	l
	ret	z			; RAM SAT not registered
	ld	a, c
	cp	a, #SPRITE2_SAT_COUNT
	ret	nc			; out of range

	; DE = sprite_no * 4, HL = &RAM SAT[sprite_no]
	add	a, a
	add	a, a
	ld	e, a
	ld	d, #0x00
	ld	hl, (_g_Sprite2_SAT)
	add	hl, de

	; --- Write to VRAM SAT1 ---
	ld	d, #SPRITE2_SAT1_PAGE		; DE = destLow
	push	bc			; save sprite_no
	push	hl			; save source pointer
	.ifdef USE_HMMC
	ld	bc, #8			; NX = 8 dots (4 bytes)
	call	Sprite2_HMMC_Transfer
	.else
	ld	bc, #SPRITE2_SAT_ENTRY_SIZE
	push	bc			; count argument (pushed first)
	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp			; destHigh argument (pushed last)
	call	_VDP_WriteVRAM_128K
	.endif
	pop	hl			; restore source pointer
	pop	bc			; restore sprite_no

	; --- Write to VRAM SAT2 in reverse order ---
	ld	a, #SPRITE2_SAT_COUNT-1
	sub	a, c			; A = 31 - sprite_no
	add	a, a
	add	a, a			; A = reverse index * 4
	ld	e, a
	ld	d, #SPRITE2_SAT2_PAGE		; DE = destLow
	.ifdef USE_HMMC
	ld	bc, #8			; NX = 8 dots (4 bytes)
	call	Sprite2_HMMC_Transfer
	.else
	ld	bc, #SPRITE2_SAT_ENTRY_SIZE
	push	bc			; count argument (pushed first)
	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp			; destHigh argument (pushed last)
	call	_VDP_WriteVRAM_128K
	.endif
	ret

;-----------------------------------------------------------------------------
; void Sprite2_SetSprites(u8 sprite_no, u8 count)
;
; Copy 'count' consecutive RAM SAT entries, stopping at the last SAT entry.
;-----------------------------------------------------------------------------
_Sprite2_SetSprites::
	ld	c, a			; C = first sprite number
	ld	b, l			; B = count
	ld	a, b
	or	a
	ret	z			; nothing to copy
.set_loop:
	ld	a, c
	cp	a, #SPRITE2_SAT_COUNT
	ret	nc			; past the last sprite
	push	bc
	call	_Sprite2_SetSprite
	pop	bc
	inc	c
	djnz	.set_loop
	ret

	.ifdef USE_HMMC
;-----------------------------------------------------------------------------
; Sprite2_HMMC_Transfer (internal, USE_HMMC only)
;
; Transfer NY=1 line from RAM to VRAM page 1 using VDP HMMC command.
;   HL = source RAM address
;   DE = destination VRAM low word (page 1, 0x7000-0x7FFF range)
;   BC = NX in dots (SCREEN5/GM4: 2 dots per byte, must be even)
;
; Clobbers: AF, BC, DE, HL
;-----------------------------------------------------------------------------
Sprite2_HMMC_Transfer:
	ld	a, (hl)
	ld	(_g_VDP_Command + VDP_CMD_CLR), a	; CLR = first byte
	push	hl				; save source
	push	bc				; save NX
	push	de				; save destLow

	; DX = (destLow & 0x7F) * 2
	ld	a, e
	and	a, #0x7F
	add	a, a
	ld	l, a
	ld	h, #0x00
	ld	(_g_VDP_Command + VDP_CMD_DX), hl

	; DY = 0x0200 + (destLow >> 7)
	pop	hl				; HL = destLow
	add	hl, hl				; H = destLow >> 7 (destLow < 0x8000)
	ld	a, h
	ld	h, #0x02				; VRAM page 1 base line offset
	ld	l, a
	ld	(_g_VDP_Command + VDP_CMD_DY), hl

	; NX / NY / ARG / CMD
	pop	hl				; HL = NX
	ld	(_g_VDP_Command + VDP_CMD_NX), hl
	ld	hl, #1
	ld	(_g_VDP_Command + VDP_CMD_NY), hl
	xor	a
	ld	(_g_VDP_Command + VDP_CMD_ARG), a
	ld	a, #VDP_CMD_HMMC
	ld	(_g_VDP_Command + VDP_CMD_CMD), a

	call	_VDP_CommandSetupR36
	pop	hl				; HL = source
	call	_VDP_CommandWriteLoop
	ret
	.endif

;-----------------------------------------------------------------------------
; void Sprite2_SetAllSprites(void)
;
; Copy the complete RAM SAT1 and SAT2 buffers to VRAM:
;   RAM SAT1[0..31]  -> VRAM SAT1 (0x17A00)
;   RAM SAT2[32..63] -> VRAM SAT2 (0x17E00)
;
; Both RAM SATs are contiguous (256 bytes total), but the VRAM destinations are
; separated by color table 2, so two VDP transfers are performed. RAM SAT2 is
; copied as-is; call Sprite2_MirrorSAT() first if it should be the reverse of
; SAT1. Define USE_HMMC to use the VDP HMMC command instead of
; VDP_WriteVRAM_128K().
;-----------------------------------------------------------------------------
_Sprite2_SetAllSprites::
	ld	hl, (_g_Sprite2_SAT)
	ld	a, h
	or	l
	ret	z			; RAM SAT not registered

	.ifdef USE_HMMC
	; --- HMMC: copy SAT1 (128 bytes) to VRAM 0x17A00 ---
	ld	hl, (_g_Sprite2_SAT)		; source = RAM SAT1
	ld	de, #SPRITE2_SAT1_LO		; destLow
	ld	bc, #SPRITE2_SAT_NX		; NX = 256 dots (128 bytes)
	call	Sprite2_HMMC_Transfer

	; --- HMMC: copy SAT2 (128 bytes) to VRAM 0x17E00 ---
	ld	hl, (_g_Sprite2_SAT)
	ld	bc, #SPRITE2_SAT_SIZE
	add	hl, bc				; source = RAM SAT2
	ld	de, #SPRITE2_SAT2_LO		; destLow
	ld	bc, #SPRITE2_SAT_NX		; NX = 256 dots (128 bytes)
	call	Sprite2_HMMC_Transfer
	ret

	.else
	; --- WriteVRAM: copy SAT1 (128 bytes) to VRAM 0x17A00 ---
	ld	hl, (_g_Sprite2_SAT)		; source = RAM SAT1
	ld	de, #SPRITE2_SAT1_LO		; destLow
	ld	bc, #SPRITE2_SAT_SIZE
	push	bc				; count argument (pushed first)
	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp				; destHigh argument (pushed last)
	call	_VDP_WriteVRAM_128K

	; --- WriteVRAM: copy SAT2 (128 bytes) to VRAM 0x17E00 ---
	ld	hl, (_g_Sprite2_SAT)
	ld	bc, #SPRITE2_SAT_SIZE
	add	hl, bc				; source = RAM SAT2
	ld	de, #SPRITE2_SAT2_LO		; destLow
	ld	bc, #SPRITE2_SAT_SIZE
	push	bc				; count argument (pushed first)
	ld	a, #SPRITE2_VRAM_HI
	push	af
	inc	sp				; destHigh argument (pushed last)
	call	_VDP_WriteVRAM_128K
	ret
	.endif

;-----------------------------------------------------------------------------
; void Sprite2_SetColor(u8 sprite_no)
;
; Copy RAM color block[sprite_no] to:
;   VRAM color table 1[sprite_no]
;   VRAM color table 2[31-sprite_no]
;-----------------------------------------------------------------------------
_Sprite2_SetColor::
	ld	c, a			; C = sprite_no
	ld	hl, (_g_Sprite2_ColorTable)
	ld	a, h
	or	l
	ret	z			; RAM color table not registered
	ld	a, c
	cp	a, #SPRITE2_SAT_COUNT
	ret	nc			; out of range

	; HL = sprite_no * 16 (16-bit offset)
	ld	h, #0x00
	ld	l, c
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl

	; DE = offset, HL = &RAM color[sprite_no]
	ld	d, h
	ld	e, l
	ld	hl, (_g_Sprite2_ColorTable)
	add	hl, de

	; --- Write to VRAM color table 1 ---
	; destLow = 0x17800 + offset (low word part)
	ld	a, d
	add	a, #SPRITE2_COLOR1_PAGE
	ld	d, a
	push	bc			; save sprite_no
	push	hl			; save source pointer
	.ifdef USE_HMMC
	ld	bc, #SPRITE2_COLOR_SIZE * 2	; NX = 32 dots (16 bytes)
	call	Sprite2_HMMC_Transfer
	.else
	ld	a, #SPRITE2_VRAM_HI
	adc	a, #0x00		; add carry from the low-word addition
	ld	bc, #SPRITE2_COLOR_SIZE
	push	bc			; count argument (pushed first)
	push	af
	inc	sp			; destHigh argument (pushed last)
	call	_VDP_WriteVRAM_128K
	.endif
	pop	hl			; restore source pointer
	pop	bc			; restore sprite_no

	; --- Write to VRAM color table 2 in reverse order ---
	; DE = (31 - sprite_no) * 16 (dest offset), HL = &RAM color[sprite_no]
	push	hl			; save source pointer
	ld	a, #SPRITE2_SAT_COUNT-1
	sub	a, c
	ld	l, a
	ld	h, #0x00
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	ld	d, h
	ld	e, l
	pop	hl			; restore source pointer

	; destLow = 0x17C00 + offset (low word part)
	ld	a, d
	add	a, #SPRITE2_COLOR2_PAGE
	ld	d, a
	.ifdef USE_HMMC
	ld	bc, #SPRITE2_COLOR_SIZE * 2	; NX = 32 dots (16 bytes)
	call	Sprite2_HMMC_Transfer
	.else
	ld	a, #SPRITE2_VRAM_HI
	adc	a, #0x00		; add carry from the low-word addition
	ld	bc, #SPRITE2_COLOR_SIZE
	push	bc			; count argument (pushed first)
	push	af
	inc	sp			; destHigh argument (pushed last)
	call	_VDP_WriteVRAM_128K
	.endif
	ret

;-----------------------------------------------------------------------------
; void Sprite2_SetColors(u8 sprite_no, u8 count)
;
; Copy 'count' consecutive RAM color blocks, stopping at the last SAT entry.
;-----------------------------------------------------------------------------
_Sprite2_SetColors::
	ld	c, a			; C = first sprite number
	ld	b, l			; B = count
	ld	a, b
	or	a
	ret	z			; nothing to copy
.color_loop:
	ld	a, c
	cp	a, #SPRITE2_SAT_COUNT
	ret	nc			; past the last sprite
	push	bc
	call	_Sprite2_SetColor
	pop	bc
	inc	c
	djnz	.color_loop
	ret

;-----------------------------------------------------------------------------
; void Sprite2_SetPattern(u8 pattern_no)
;
; Copy one pattern from RAM to the VRAM pattern table.
;-----------------------------------------------------------------------------
_Sprite2_SetPattern::
	ld	c, a			; C = pattern_no
	ld	hl, (_g_Sprite2_PatternTable)
	ld	a, h
	or	l
	ret	z			; RAM pattern table not registered

	; HL = pattern_no * 32 (16-bit)
	ld	l, c
	ld	h, #0x00
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl

	; DE = offset, HL = &RAM pattern[pattern_no]
	ld	d, h
	ld	e, l
	ld	hl, (_g_Sprite2_PatternTable)
	add	hl, de

	; destLow = 0x17000 + offset (low word part)
	ld	a, d
	add	a, #SPRITE2_PATTERN_PAGE
	ld	d, a
	.ifdef USE_HMMC
	ld	bc, #SPRITE2_PATTERN_SIZE * 2	; NX = 64 dots (32 bytes)
	call	Sprite2_HMMC_Transfer
	.else
	ld	a, #SPRITE2_VRAM_HI
	adc	a, #0x00		; add carry from the low-word addition
	ld	bc, #SPRITE2_PATTERN_SIZE
	push	bc			; count argument (pushed first)
	push	af
	inc	sp			; destHigh argument (pushed last)
	call	_VDP_WriteVRAM_128K
	.endif
	ret

;-----------------------------------------------------------------------------
; void Sprite2_SetPatterns(u8 pattern_no, u8 count)
;
; Copy 'count' consecutive patterns from RAM to the VRAM pattern table.
;-----------------------------------------------------------------------------
_Sprite2_SetPatterns::
	ld	c, a			; C = first pattern number
	ld	b, l			; B = count
	ld	a, b
	or	a
	ret	z			; nothing to copy
.pattern_loop:
	ld	a, c
	push	bc
	call	_Sprite2_SetPattern
	pop	bc
	inc	c
	djnz	.pattern_loop
	ret

;-----------------------------------------------------------------------------
; void Sprite2_MirrorSAT(void)
;
; Copy RAM SAT1[0..31] to RAM SAT2[31..0] (reverse order).
;-----------------------------------------------------------------------------
_Sprite2_MirrorSAT::
	ld	hl, (_g_Sprite2_SAT)
	ld	a, h
	or	l
	ret	z			; RAM SAT not registered

	ld	b, #SPRITE2_SAT_COUNT
.mirror_loop:
	; HL = &SAT1[32-B]
	ld	a, #SPRITE2_SAT_COUNT
	sub	a, b
	ld	l, a
	ld	h, #0x00
	add	hl, hl
	add	hl, hl			; i * 4
	ld	de, (_g_Sprite2_SAT)
	add	hl, de			; HL = source entry
	push	hl

	; HL = &SAT2[B-1] (RAM index 32 + (B-1))
	ld	a, b
	add	a, #SPRITE2_SAT_COUNT-1
	ld	l, a
	ld	h, #0x00
	add	hl, hl
	add	hl, hl			; destination index * 4
	ld	de, (_g_Sprite2_SAT)
	add	hl, de			; HL = destination entry
	pop	de			; DE = source entry
	ex	de, hl			; HL = source, DE = destination

	push	bc			; save loop counter
	ld	bc, #SPRITE2_SAT_ENTRY_SIZE
	ldir
	pop	bc
	djnz	.mirror_loop
	ret

;-----------------------------------------------------------------------------
; void Sprite2_UseSAT1(void)
;-----------------------------------------------------------------------------
_Sprite2_UseSAT1::
	ld	de, #SPRITE2_SAT1_LO
	ld	hl, #SPRITE2_VRAM_HI
	jp	_VDP_SetSpriteAttributeTable

;-----------------------------------------------------------------------------
; void Sprite2_UseSAT2(void)
;-----------------------------------------------------------------------------
_Sprite2_UseSAT2::
	ld	de, #SPRITE2_SAT2_LO
	ld	hl, #SPRITE2_VRAM_HI
	jp	_VDP_SetSpriteAttributeTable

	.area _CODE
	.area _INITIALIZER
	.area _CABS (ABS)
