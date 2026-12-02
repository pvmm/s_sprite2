// ____________________________
// Sprite2 API test harness
// Runs in openMSX; reports PASS/FAIL via DEBUG_PRINT (debugdevice).
//─────────────────────────────────────────────────────────────────────────────

#include "msxgl.h"
#include "bios.h"
#include "vdp.h"
#include "debug.h"
#include "system.h"
#include "../sprite2.h"

static SAT_Sprite g_SAT[SPRITE2_SAT_COUNT * 2];
static u8 g_Color[SPRITE2_SAT_COUNT * SPRITE2_COLOR_SIZE];
static u8 g_Pattern[SPRITE2_PATTERN_SIZE];

static u16 g_Fail;

static void PrintHex8(u8 v)
{
	const char* hex = "0123456789ABCDEF";
	DEBUG_PRINT("%c%c", hex[(v >> 4) & 0xF], hex[v & 0xF]);
}

static void CheckByte(const char* name, u16 addrLow, u8 addrHigh, u8 expected)
{
	u8 got = VDP_Peek_128K(addrLow, addrHigh);
	if (got != expected)
	{
		DEBUG_PRINT("FAIL %s exp=");
		PrintHex8(expected);
		DEBUG_PRINT(" got=");
		PrintHex8(got);
		DEBUG_PRINT("\n");
		g_Fail++;
	}
}

static void CheckSATEntry(const char* name, u16 baseLow, u8 baseHigh, u8 slot, u8 y, u8 x, u8 pat, u8 unused)
{
	u16 addr = baseLow + (u16)slot * 4;
	CheckByte(name, addr + 0, baseHigh, y);
	CheckByte(name, addr + 1, baseHigh, x);
	CheckByte(name, addr + 2, baseHigh, pat);
	CheckByte(name, addr + 3, baseHigh, unused);
}

static void FillTestPattern(u8 base1, u8 base2)
{
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		g_SAT[i].y       = (u8)(base1 + i);
		g_SAT[i].x       = (u8)(i * 7 + base1);
		g_SAT[i].pattern = (u8)(i * 4);
		g_SAT[i].unused  = i;

		g_SAT[i + SPRITE2_SAT_COUNT].y       = (u8)(base2 + i);
		g_SAT[i + SPRITE2_SAT_COUNT].x       = (u8)(i * 3 + base2);
		g_SAT[i + SPRITE2_SAT_COUNT].pattern = (u8)(i * 2);
		g_SAT[i + SPRITE2_SAT_COUNT].unused  = (u8)(0x80 + i);
	}
}

void main()
{
	g_Fail = 0;
	DEBUG_PRINT("SPRITE2_TEST_START\n");

	if (Sys_GetMSXVersion() == MSXVER_1)
	{
		DEBUG_PRINT("FAIL msx1\n");
		DEBUG_PRINT("SPRITE2_TEST_END FAIL=1\n");
		return;
	}

	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_SetColor(COLOR_DARK_BLUE);
	VDP_EnableSprite(TRUE);
	VDP_SetSpritePatternTable(SPRITE2_PATTERN_ADDR);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16);

	for (u16 i = 0; i < (u16)(SPRITE2_SAT_COUNT * SPRITE2_COLOR_SIZE); ++i)
		g_Color[i] = 0x0F;
	for (u8 i = 0; i < SPRITE2_PATTERN_SIZE; ++i)
		g_Pattern[i] = (u8)(0xC0 | i);

	Sprite2_SetSAT(g_SAT);
	Sprite2_SetColorTable(g_Color);
	Sprite2_SetPatternTable(g_Pattern);

	// Test 1: HideAllSprites sets Y=213 in both SATs
	Sprite2_HideAllSprites();
	CheckByte("hide1_0", (u16)(SPRITE2_SAT1_ADDR + 0), 1, VDP_SPRITE_HIDE);
	CheckByte("hide1_31", (u16)(SPRITE2_SAT1_ADDR + 31*4), 1, VDP_SPRITE_HIDE);
	CheckByte("hide2_0", (u16)(SPRITE2_SAT2_ADDR + 0), 1, VDP_SPRITE_HIDE);
	CheckByte("hide2_31", (u16)(SPRITE2_SAT2_ADDR + 31*4), 1, VDP_SPRITE_HIDE);

	// Test 2: SetSprite copies to SAT1[n] and SAT2[31-n]
	FillTestPattern(0x10, 0x80);
	g_SAT[3].y = 0x20; g_SAT[3].x = 0x30; g_SAT[3].pattern = 0x40; g_SAT[3].unused = 0x50;
	Sprite2_SetSprite(3);
	CheckSATEntry("set_s1_3", SPRITE2_SAT1_ADDR, 1, 3, 0x20, 0x30, 0x40, 0x50);
	CheckSATEntry("set_s2_28", SPRITE2_SAT2_ADDR, 1, 28, 0x20, 0x30, 0x40, 0x50);

	// Test 3: SetAllSprites uploads full SAT1 and SAT2 as-is
	FillTestPattern(0x10, 0x80);
	Sprite2_SetAllSprites();
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		CheckSATEntry("all_s1", SPRITE2_SAT1_ADDR, 1, i,
			g_SAT[i].y, g_SAT[i].x, g_SAT[i].pattern, g_SAT[i].unused);
		CheckSATEntry("all_s2", SPRITE2_SAT2_ADDR, 1, i,
			g_SAT[i + SPRITE2_SAT_COUNT].y, g_SAT[i + SPRITE2_SAT_COUNT].x,
			g_SAT[i + SPRITE2_SAT_COUNT].pattern, g_SAT[i + SPRITE2_SAT_COUNT].unused);
	}

	// Test 4: MirrorSAT then SetAllSprites gives reverse in SAT2
	FillTestPattern(0x00, 0x00);
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		g_SAT[i].y = (u8)(10 + i);
		g_SAT[i].x = (u8)(20 + i);
		g_SAT[i].pattern = (u8)(i * 2);
		g_SAT[i].unused = 0;
	}
	Sprite2_MirrorSAT();
	Sprite2_SetAllSprites();
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		u8 rev = 31 - i;
		CheckSATEntry("mir_s1", SPRITE2_SAT1_ADDR, 1, i,
			(u8)(10 + i), (u8)(20 + i), (u8)(i * 2), 0);
		CheckSATEntry("mir_s2", SPRITE2_SAT2_ADDR, 1, rev,
			(u8)(10 + i), (u8)(20 + i), (u8)(i * 2), 0);
	}

	// Test 5: SetPattern/SetColor write both color tables
	Sprite2_SetPattern(0);
	CheckByte("pat0", (u16)(SPRITE2_PATTERN_ADDR + 0), 1, g_Pattern[0]);
	CheckByte("pat31", (u16)(SPRITE2_PATTERN_ADDR + 31), 1, g_Pattern[31]);

	g_Color[2 * SPRITE2_COLOR_SIZE] = 0x3A;
	Sprite2_SetColor(2);
	CheckByte("col1_2", (u16)(SPRITE2_COLOR1_ADDR + 2*SPRITE2_COLOR_SIZE), 1, 0x3A);
	CheckByte("col2_29", (u16)(SPRITE2_COLOR2_ADDR + 29*SPRITE2_COLOR_SIZE), 1, 0x3A);

	if (g_Fail == 0)
		DEBUG_PRINT("SPRITE2_TEST_END PASS\n");
	else
		DEBUG_PRINT("SPRITE2_TEST_END FAIL=%d\n", g_Fail);

	while (TRUE)
		Halt();
}
