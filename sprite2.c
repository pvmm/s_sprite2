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

Sprite2_Table* g_Sprite2_Table = NULL;	// RAM table: color1+SAT1+color2+SAT2
u8* g_Sprite2_PatternTable = NULL;		// RAM pattern table

//-----------------------------------------------------------------------------
// SIMPLE C API
//-----------------------------------------------------------------------------

void Sprite2_SetTable(Sprite2_Table* table)
{
	g_Sprite2_Table = table;
}

void Sprite2_SetPatternTable(u8* address)
{
	g_Sprite2_PatternTable = address;
}

void Sprite2_HideAllSprites(void)
{
	Sprite2_HideSprites(0, 32);
}
