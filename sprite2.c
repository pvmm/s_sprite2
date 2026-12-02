// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Sprite2 - Dual SAT sprite priority test API
//─────────────────────────────────────────────────────────────────────────────

#include "sprite2.h"
#include "vdp.h"

//-----------------------------------------------------------------------------
// INTERNAL STATE (accessed by sprite2_asm.asm)
//-----------------------------------------------------------------------------

SAT_Sprite* g_Sprite2_SAT = NULL;		// Back-to-back RAM SATs: [0..31]=SAT1, [32..63]=SAT2
u8* g_Sprite2_ColorTable = NULL;		// RAM color table (32 * SPRITE2_COLOR_SIZE bytes)
u8* g_Sprite2_PatternTable = NULL;		// RAM pattern table (pattern_no * SPRITE2_PATTERN_SIZE bytes)

//-----------------------------------------------------------------------------
// SIMPLE C API
//-----------------------------------------------------------------------------

void Sprite2_SetSAT(SAT_Sprite* sat)
{
	g_Sprite2_SAT = sat;
}

void Sprite2_SetColorTable(u8* address)
{
	g_Sprite2_ColorTable = address;
}

void Sprite2_SetPatternTable(u8* address)
{
	g_Sprite2_PatternTable = address;
}

void Sprite2_HideAllSprites(void)
{
	Sprite2_HideSprites(0, 32);
}
