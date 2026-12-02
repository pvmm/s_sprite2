// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Sprite2 - Dual SAT sprite priority test API
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "msxgl.h"

//-----------------------------------------------------------------------------
// DEFINES
//-----------------------------------------------------------------------------

// Sprite attribute table addresses (SCREEN5/MSX2, 0x200-aligned)
// Layout:
//   0x17000-0x177FF : Sprite pattern table (2 KB)
//   0x17800-0x179FF : Sprite color table 1 (SAT1 - 0x200)
//   0x17A00-0x17A7F : Sprite attribute table 1 (SAT1)
//   0x17C00-0x17DFF : Sprite color table 2 (SAT2 - 0x200)
//   0x17E00-0x17E7F : Sprite attribute table 2 (SAT2)
#define SPRITE2_PATTERN_ADDR		((VADDR)0x17000)
#define SPRITE2_SAT1_ADDR			((VADDR)0x17A00)
#define SPRITE2_SAT2_ADDR			((VADDR)0x17E00)
#define SPRITE2_COLOR1_ADDR			(SPRITE2_SAT1_ADDR - 0x200)
#define SPRITE2_COLOR2_ADDR			(SPRITE2_SAT2_ADDR - 0x200)

#define SPRITE2_SAT_COUNT			32
#define SPRITE2_SAT_ENTRY_SIZE		4
#define SPRITE2_SAT_SIZE			(SPRITE2_SAT_COUNT * SPRITE2_SAT_ENTRY_SIZE) // 128 bytes

// Sprite color block size in SM2 (16 bytes per sprite for 16x16 sprites)
#if (VDP_USE_16X16_SPRITE)
	#define SPRITE2_COLOR_SIZE		16
#else
	#define SPRITE2_COLOR_SIZE		8
#endif

// Sprite pattern size: 8 bytes per 8x8 pattern, 32 bytes per 16x16 pattern
#if (VDP_USE_16X16_SPRITE)
	#define SPRITE2_PATTERN_SIZE	32
#else
	#define SPRITE2_PATTERN_SIZE	8
#endif

//-----------------------------------------------------------------------------
// TYPES
//-----------------------------------------------------------------------------

// Sprite attribute entry mirroring VRAM SAT layout (4 bytes)
typedef struct SAT_Sprite
{
	u8 y;		// Y coordinate (216 disables lower-priority sprites in SM2)
	u8 x;		// X coordinate
	u8 pattern;	// Pattern index
	u8 unused;	// Unused in SM2 (color is in sprite color table)
} SAT_Sprite;

//-----------------------------------------------------------------------------
// FUNCTIONS
//-----------------------------------------------------------------------------

// Reset both VRAM SAT tables by setting first sprite Y=216 in both tables.
void Sprite2_Reset(void);

// Register back-to-back RAM SAT buffers (SAT1 immediately followed by SAT2, 32 entries each).
void Sprite2_SetSAT(SAT_Sprite* sat);

// Register RAM sprite color table pointer (32 * SPRITE2_COLOR_SIZE bytes expected).
void Sprite2_SetColorTable(u8* address);

// Register RAM sprite pattern table pointer (pattern_no * SPRITE2_PATTERN_SIZE bytes expected).
void Sprite2_SetPatternTable(u8* address);

// Hide a single sprite in both VRAM SATs by setting Y=213.
void Sprite2_HideSprite(u8 sprite_no);

// Hide a range of sprites in both VRAM SATs by setting Y=213.
void Sprite2_HideSprites(u8 sprite_no, u8 count);

// Hide a range of sprites in both VRAM SATs by setting Y=213.
void Sprite2_HideAllSprites(void);

// Copy sprite entry from RAM SAT1 to VRAM SAT1[sprite_no] and VRAM SAT2[31-sprite_no].
void Sprite2_SetSprite(u8 sprite_no);

// Copy a range of sprite entries from RAM SAT1 to both VRAM SATs.
void Sprite2_SetSprites(u8 sprite_no, u8 count);

// Copy the complete RAM SAT1 and SAT2 buffers to both VRAM SATs.
// RAM SAT2 is copied verbatim: call Sprite2_MirrorSAT() first to upload the
// reverse-order mirror of SAT1. Define USE_HMMC in sprite2_asm.asm to use the
// VDP HMMC command instead of VDP_WriteVRAM_128K() for all VRAM uploads.
void Sprite2_SetAllSprites(void);

// Copy sprite color from RAM color table to VRAM color table 1[sprite_no] and 2[31-sprite_no].
void Sprite2_SetColor(u8 sprite_no);

// Copy a range of sprite colors from RAM to both VRAM color tables.
void Sprite2_SetColors(u8 sprite_no, u8 count);

// Copy sprite pattern from RAM pattern table to VRAM pattern table.
void Sprite2_SetPattern(u8 pattern_no);

// Copy a range of sprite patterns from RAM to VRAM pattern table.
void Sprite2_SetPatterns(u8 pattern_no, u8 count);

// Copy RAM SAT1 to RAM SAT2 in reverse order.
void Sprite2_MirrorSAT(void);

// Select VRAM SAT1 as active sprite attribute table.
void Sprite2_UseSAT1(void);

// Select VRAM SAT2 as active sprite attribute table.
void Sprite2_UseSAT2(void);
