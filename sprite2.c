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
// INTERNAL STATE
//-----------------------------------------------------------------------------

static SAT_Sprite* g_Sprite2_SAT = NULL;	// Back-to-back RAM SATs: [0..31]=SAT1, [32..63]=SAT2
static u8* g_Sprite2_ColorTable = NULL;			// RAM color table (32 * SPRITE2_COLOR_SIZE bytes)
static u8* g_Sprite2_PatternTable = NULL;		// RAM pattern table (pattern_no * SPRITE2_PATTERN_SIZE bytes)

//-----------------------------------------------------------------------------
// HELPERS
//-----------------------------------------------------------------------------

inline static u8 Sprite2_Reverse(u8 sprite_no)
{
	return (u8)(31 - sprite_no);
}

inline static void Sprite2_WriteVRAM(const u8* src, VADDR dest, u16 count)
{
	VDP_WriteVRAM(src, VADDR_LO(dest), VADDR_HI(dest), count);
}

inline static void Sprite2_PokeVRAM(u8 val, VADDR dest)
{
	VDP_Poke(val, VADDR_LO(dest), VADDR_HI(dest));
}

//-----------------------------------------------------------------------------
// API
//-----------------------------------------------------------------------------

void Sprite2_Reset(void)
{
	// SM2: setting first sprite Y=216 disables this sprite and all lower-priority sprites.
	Sprite2_PokeVRAM(VDP_SPRITE_DISABLE_SM2, SPRITE2_SAT1_ADDR);
	Sprite2_PokeVRAM(VDP_SPRITE_DISABLE_SM2, SPRITE2_SAT2_ADDR);
}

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

void Sprite2_HideSprite(u8 sprite_no)
{
	if (sprite_no >= SPRITE2_SAT_COUNT)
		return;

	const u8 rev = Sprite2_Reverse(sprite_no);
	Sprite2_PokeVRAM(VDP_SPRITE_HIDE, SPRITE2_SAT1_ADDR + ((u16)sprite_no * SPRITE2_SAT_ENTRY_SIZE));
	Sprite2_PokeVRAM(VDP_SPRITE_HIDE, SPRITE2_SAT2_ADDR + ((u16)rev * SPRITE2_SAT_ENTRY_SIZE));
}

void Sprite2_HideSprites(u8 sprite_no, u8 count)
{
	for (u8 i = 0; i < count; ++i)
	{
		const u8 idx = (u8)(sprite_no + i);
		if (idx >= SPRITE2_SAT_COUNT)
			break;
		Sprite2_HideSprite(idx);
	}
}

inline void Sprite2_HideAllSprites()
{
	Sprite2_HideSprites(0, 32);
}

void Sprite2_SetSprite(u8 sprite_no)
{
	if ((g_Sprite2_SAT == NULL) || (sprite_no >= SPRITE2_SAT_COUNT))
		return;

	const u8 rev = Sprite2_Reverse(sprite_no);
	const u8* src = (const u8*)&g_Sprite2_SAT[sprite_no];
	Sprite2_WriteVRAM(src, SPRITE2_SAT1_ADDR + ((u16)sprite_no * SPRITE2_SAT_ENTRY_SIZE), SPRITE2_SAT_ENTRY_SIZE);
	Sprite2_WriteVRAM(src, SPRITE2_SAT2_ADDR + ((u16)rev * SPRITE2_SAT_ENTRY_SIZE), SPRITE2_SAT_ENTRY_SIZE);
}

void Sprite2_SetSprites(u8 sprite_no, u8 count)
{
	for (u8 i = 0; i < count; ++i)
	{
		const u8 idx = (u8)(sprite_no + i);
		if (idx >= SPRITE2_SAT_COUNT)
			break;
		Sprite2_SetSprite(idx);
	}
}

void Sprite2_SetColor(u8 sprite_no)
{
	if ((g_Sprite2_ColorTable == NULL) || (sprite_no >= SPRITE2_SAT_COUNT))
		return;

	const u8 rev = Sprite2_Reverse(sprite_no);
	const u8* src = g_Sprite2_ColorTable + ((u16)sprite_no * SPRITE2_COLOR_SIZE);
	Sprite2_WriteVRAM(src, SPRITE2_COLOR1_ADDR + ((u16)sprite_no * SPRITE2_COLOR_SIZE), SPRITE2_COLOR_SIZE);
	Sprite2_WriteVRAM(src, SPRITE2_COLOR2_ADDR + ((u16)rev * SPRITE2_COLOR_SIZE), SPRITE2_COLOR_SIZE);
}

void Sprite2_SetColors(u8 sprite_no, u8 count)
{
	for (u8 i = 0; i < count; ++i)
	{
		const u8 idx = (u8)(sprite_no + i);
		if (idx >= SPRITE2_SAT_COUNT)
			break;
		Sprite2_SetColor(idx);
	}
}

void Sprite2_SetPattern(u8 pattern_no)
{
	if (g_Sprite2_PatternTable == NULL)
		return;

	const u8* src = g_Sprite2_PatternTable + ((u16)pattern_no * SPRITE2_PATTERN_SIZE);
	Sprite2_WriteVRAM(src, SPRITE2_PATTERN_ADDR + ((u16)pattern_no * SPRITE2_PATTERN_SIZE), SPRITE2_PATTERN_SIZE);
}

void Sprite2_SetPatterns(u8 pattern_no, u8 count)
{
	for (u8 i = 0; i < count; ++i)
		Sprite2_SetPattern((u8)(pattern_no + i));
}

void Sprite2_MirrorSAT(void)
{
	if (g_Sprite2_SAT == NULL)
		return;

	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
		g_Sprite2_SAT[SPRITE2_SAT_COUNT + Sprite2_Reverse(i)] = g_Sprite2_SAT[i];
}

void Sprite2_UseSAT1(void)
{
	VDP_SetSpriteAttributeTable(SPRITE2_SAT1_ADDR);
}

void Sprite2_UseSAT2(void)
{
	VDP_SetSpriteAttributeTable(SPRITE2_SAT2_ADDR);
}
