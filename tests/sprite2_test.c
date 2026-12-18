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

static Sprite2_Table g_Table;
static u8 g_Pattern[SPRITE2_PATTERN_TABLE_SIZE];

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
		g_Table.sat1[i].y       = (u8)(base1 + i);
		g_Table.sat1[i].x       = (u8)(i * 7 + base1);
		g_Table.sat1[i].pattern = (u8)(i * 4);
		g_Table.sat1[i].unused  = i;

		g_Table.sat2[i].y       = (u8)(base2 + i);
		g_Table.sat2[i].x       = (u8)(i * 3 + base2);
		g_Table.sat2[i].pattern = (u8)(i * 2);
		g_Table.sat2[i].unused  = (u8)(0x80 + i);

		for (u8 j = 0; j < SPRITE2_COLOR_SIZE; ++j)
		{
			g_Table.color1[i * SPRITE2_COLOR_SIZE + j] = (u8)(base1 + i + j);
			g_Table.color2[i * SPRITE2_COLOR_SIZE + j] = (u8)(base2 + i + j);
		}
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

	for (u16 i = 0; i < (u16)SPRITE2_COLOR_TABLE_SIZE; ++i)
	{
		g_Table.color1[i] = 0x0F;
		g_Table.color2[i] = 0x0F;
	}
	for (u16 i = 0; i < SPRITE2_PATTERN_TABLE_SIZE; ++i)
		g_Pattern[i] = (u8)(0xC0 ^ (u8)i);

	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		g_Table.sat1[i].y = VDP_SPRITE_HIDE;
		g_Table.sat1[i].x = 0;
		g_Table.sat1[i].pattern = 0;
		g_Table.sat1[i].unused = 0;
		g_Table.sat2[i] = g_Table.sat1[i];
	}

	Sprite2_SetTable(&g_Table);
	Sprite2_SetPatternTable(g_Pattern);

	// Test 1: HideAllSprites sets Y=213 in both SATs
	Sprite2_HideAllSprites();
	CheckByte("hide1_0", (u16)(SPRITE2_SAT1_ADDR + 0), 1, VDP_SPRITE_HIDE);
	CheckByte("hide1_31", (u16)(SPRITE2_SAT1_ADDR + 31*4), 1, VDP_SPRITE_HIDE);
	CheckByte("hide2_0", (u16)(SPRITE2_SAT2_ADDR + 0), 1, VDP_SPRITE_HIDE);
	CheckByte("hide2_31", (u16)(SPRITE2_SAT2_ADDR + 31*4), 1, VDP_SPRITE_HIDE);

	// Test 2: SetSprite copies SAT1[n] and SAT2[31-n] from RAM table
	FillTestPattern(0x10, 0x80);
	g_Table.sat1[3].y = 0x20; g_Table.sat1[3].x = 0x30; g_Table.sat1[3].pattern = 0x40; g_Table.sat1[3].unused = 0x50;
	g_Table.sat2[28].y = 0x21; g_Table.sat2[28].x = 0x31; g_Table.sat2[28].pattern = 0x41; g_Table.sat2[28].unused = 0x51;
	Sprite2_UpdateSprite(3);
	CheckSATEntry("set_s1_3", (u16)SPRITE2_SAT1_ADDR, 1, 3, 0x20, 0x30, 0x40, 0x50);
	CheckSATEntry("set_s2_28", (u16)SPRITE2_SAT2_ADDR, 1, 28, 0x21, 0x31, 0x41, 0x51);

	// Test 3: UpdateAllSprites uploads full packed table as-is
	FillTestPattern(0x10, 0x80);
	Sprite2_UpdateAllSprites();
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		CheckSATEntry("all_s1", (u16)SPRITE2_SAT1_ADDR, 1, i,
			g_Table.sat1[i].y, g_Table.sat1[i].x, g_Table.sat1[i].pattern, g_Table.sat1[i].unused);
		CheckSATEntry("all_s2", (u16)SPRITE2_SAT2_ADDR, 1, i,
			g_Table.sat2[i].y, g_Table.sat2[i].x, g_Table.sat2[i].pattern, g_Table.sat2[i].unused);
	}
	// Also verify colors were uploaded as part of the full table
	CheckByte("all_c1_0", (u16)SPRITE2_COLOR1_ADDR, 1, g_Table.color1[0]);
	CheckByte("all_c2_0", (u16)SPRITE2_COLOR2_ADDR, 1, g_Table.color2[0]);

	// Test 4: MirrorSAT then UpdateAllSprites gives reverse in SAT2/color2
	FillTestPattern(0x00, 0x00);
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		g_Table.sat1[i].y = (u8)(10 + i);
		g_Table.sat1[i].x = (u8)(20 + i);
		g_Table.sat1[i].pattern = (u8)(i * 2);
		g_Table.sat1[i].unused = 0;
		g_Table.color1[i * SPRITE2_COLOR_SIZE] = (u8)(0xA0 + i);
	}
	Sprite2_MirrorSAT();
	Sprite2_UpdateAllSprites();
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		u8 rev = 31 - i;
		CheckSATEntry("mir_s1", (u16)SPRITE2_SAT1_ADDR, 1, i,
			(u8)(10 + i), (u8)(20 + i), (u8)(i * 2), 0);
		CheckSATEntry("mir_s2", (u16)SPRITE2_SAT2_ADDR, 1, rev,
			(u8)(10 + i), (u8)(20 + i), (u8)(i * 2), 0);
		CheckByte("mir_c1", (u16)(SPRITE2_COLOR1_ADDR + i * SPRITE2_COLOR_SIZE), 1, (u8)(0xA0 + i));
		CheckByte("mir_c2", (u16)(SPRITE2_COLOR2_ADDR + rev * SPRITE2_COLOR_SIZE), 1, (u8)(0xA0 + i));
	}

	// Test 5: UpdatePattern/UpdateAllPatterns/UpdateColor
	Sprite2_UpdatePattern(0);
	CheckByte("pat0", (u16)(SPRITE2_PATTERN_ADDR + 0), 1, g_Pattern[0]);
	CheckByte("pat31", (u16)(SPRITE2_PATTERN_ADDR + 31), 1, g_Pattern[31]);

	Sprite2_UpdateAllPatterns();
	CheckByte("allpat0", (u16)(SPRITE2_PATTERN_ADDR + 0), 1, g_Pattern[0]);
	CheckByte("allpat255", (u16)(SPRITE2_PATTERN_ADDR + 255), 1, g_Pattern[255]);
	CheckByte("allpat2047", (u16)(SPRITE2_PATTERN_ADDR + 2047), 1, g_Pattern[2047]);

	g_Table.color1[2 * SPRITE2_COLOR_SIZE] = 0x3A;
	g_Table.color2[29 * SPRITE2_COLOR_SIZE] = 0x5C;
	Sprite2_UpdateColor(2);
	CheckByte("col1_2", (u16)(SPRITE2_COLOR1_ADDR + 2*SPRITE2_COLOR_SIZE), 1, 0x3A);
	CheckByte("col2_29", (u16)(SPRITE2_COLOR2_ADDR + 29*SPRITE2_COLOR_SIZE), 1, 0x5C);

	if (g_Fail == 0)
		DEBUG_PRINT("SPRITE2_TEST_END PASS\n");
	else
		DEBUG_PRINT("SPRITE2_TEST_END FAIL=%d\n", g_Fail);

	while (TRUE)
		Halt();
}
