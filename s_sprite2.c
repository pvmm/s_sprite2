// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Dual SAT sprite priority test
//─────────────────────────────────────────────────────────────────────────────

#include "msxgl.h"
#include "bios.h"
#include "vdp.h"
#include "keyboard.h"
#include "print.h"
#include "sprite2.h"
#include "font/font_mgl_sample6.h"

//-----------------------------------------------------------------------------
// DEFINES
//-----------------------------------------------------------------------------

#define SPRITE_X				120
#define SPRITE_Y				98
#define SPRITE_PATTERN			0
#define SPRITE_COLOR			0x0F
#define SPRITE_MOVE_STEP		1
#define SPRITE_MAX				SPRITE2_SAT_COUNT

//-----------------------------------------------------------------------------
// DATA
//-----------------------------------------------------------------------------

// Simple 16x16 sprite pattern (32 bytes: 4 blocks of 8 bytes)
static const u8 g_SpritePattern[SPRITE2_PATTERN_SIZE] =
{
	// Top-left
	0b00111100,
	0b01111110,
	0b11111111,
	0b11111111,
	0b11111111,
	0b11111111,
	0b01111110,
	0b00111100,
	// Bottom-left
	0b00111100,
	0b01111110,
	0b11111111,
	0b11111111,
	0b11111111,
	0b11111111,
	0b01111110,
	0b00111100,
	// Top-right
	0b00111100,
	0b01111110,
	0b11111111,
	0b11111111,
	0b11111111,
	0b11111111,
	0b01111110,
	0b00111100,
	// Bottom-right
	0b00111100,
	0b01111110,
	0b11111111,
	0b11111111,
	0b11111111,
	0b11111111,
	0b01111110,
	0b00111100,
};

//-----------------------------------------------------------------------------
// GLOBALS
//-----------------------------------------------------------------------------

static Sprite2_Table g_SpriteTable;		// color1 + SAT1 + color2 + SAT2
static u8 g_SpritePatternTable[SPRITE2_PATTERN_SIZE];
static u8 g_VBlank;
static u8 g_CurrentSprite;
static u8 g_SpriteCount;

//-----------------------------------------------------------------------------
// HELPERS
//-----------------------------------------------------------------------------

// H_TIMI interrupt hook
void VBlankHook()
{
	g_VBlank = 1;
}

static void WaitVBlank()
{
	while (g_VBlank == 0) {}
	g_VBlank = 0;
}

static void DrawUI()
{
	Print_SetColor(0xF, 0x4);
	Print_DrawTextAt(8, 8,   "Dual SAT Sprite Mode 2 Priority Test");
	Print_DrawTextAt(8, 24,  "Arrows: move current sprite");
	Print_DrawTextAt(8, 32,  "N: create new sprite");
	Print_DrawTextAt(8, 40,  "A: select next sprite");
	Print_DrawTextAt(8, 48,  "Z: select previous sprite");
}

static void DrawStatus()
{
	Print_SetColor(0xF, 0x4);
	Print_DrawTextAt(8, 72,  "Current sprite:   ");
	Print_DrawTextAt(128, 72, "   ");
	Print_DrawIntAt(128, 72, g_CurrentSprite);
	Print_DrawTextAt(8, 80,  "Sprite count:     ");
	Print_DrawTextAt(128, 80, "   ");
	Print_DrawIntAt(128, 80, g_SpriteCount);
	Print_DrawTextAt(8, 88,  "X:      Y:      ");
	Print_DrawTextAt(24, 88, "    ");
	Print_DrawIntAt(24, 88, g_SpriteTable.sat1[g_CurrentSprite].x);
	Print_DrawTextAt(72, 88, "    ");
	Print_DrawIntAt(72, 88, g_SpriteTable.sat1[g_CurrentSprite].y);
}

static void CreateSprite(u8 idx)
{
	g_SpriteTable.sat1[idx].x = (u8)(8 + ((idx % 9) * 27));
	g_SpriteTable.sat1[idx].y = (u8)(SPRITE_Y + ((idx / 9) * 20));
	g_SpriteTable.sat1[idx].pattern = SPRITE_PATTERN;
	g_SpriteTable.sat1[idx].unused = 0;
	Sprite2_MirrorSAT();
	Sprite2_SetSprite(idx);
}

//-----------------------------------------------------------------------------
// MAIN
//-----------------------------------------------------------------------------

void main()
{
	BIOS_SetKeyClick(FALSE);
	if (Sys_GetMSXVersion() == MSXVER_1)
	{
		BIOS_ClearScreen();
		BIOS_TextPrint("This sample needs MSX2 or above");
		BIOS_GetCharacter();
		return;
	}

	// Setup screen
	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_SetColor(COLOR_DARK_BLUE);
	VDP_CommandHMMV(0, 0, 256, 212, COLOR_MERGE(COLOR_DARK_BLUE, COLOR_DARK_BLUE));
	VDP_CommandWait();

	// Setup sprite tables
	VDP_EnableSprite(TRUE);
	VDP_SetSpritePatternTable(SPRITE2_PATTERN_ADDR);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16);

	// Initialize RAM buffers
	for (u8 i = 0; i < SPRITE2_SAT_COUNT; ++i)
	{
		g_SpriteTable.sat1[i].y = VDP_SPRITE_HIDE;
		g_SpriteTable.sat1[i].x = 0;
		g_SpriteTable.sat1[i].pattern = 0;
		g_SpriteTable.sat1[i].unused = 0;
		g_SpriteTable.sat2[i] = g_SpriteTable.sat1[i];
	}

	for (u16 i = 0; i < (u16)SPRITE2_COLOR_TABLE_SIZE; ++i)
	{
		g_SpriteTable.color1[i] = SPRITE_COLOR;
		g_SpriteTable.color2[i] = SPRITE_COLOR;
	}

	for (u8 i = 0; i < SPRITE2_PATTERN_SIZE; ++i)
		g_SpritePatternTable[i] = g_SpritePattern[i];

	// Register RAM tables
	Sprite2_SetTable(&g_SpriteTable);
	Sprite2_SetPatternTable(g_SpritePatternTable);

	// Set all sprites to y=213
	Sprite2_HideAllSprites();

	// Reset both VRAM SATs and upload sprite data
	Sprite2_SetPattern(SPRITE_PATTERN);
	Sprite2_SetColors(0, SPRITE2_SAT_COUNT);

	// Create initial sprites on the same line
	g_CurrentSprite = 0;
	g_SpriteCount = 9;
	for (u8 i = 0; i < g_SpriteCount; ++i)
		CreateSprite(i);

	Sprite2_UseSAT1();

	// Setup print
	Print_SetBitmapFont(g_Font_MGL_Sample6);
	DrawUI();
	DrawStatus();

	// VBlank hook
	g_VBlank = 0;
	BIOS_SetHookCallback(H_TIMI, VBlankHook);

	// Main loop
	u8 frame = 0;
	while (TRUE)
	{
		WaitVBlank();
		Keyboard_Update();

		bool changed = FALSE;

		// Move current sprite
		if (Keyboard_IsKeyPressed(KEY_LEFT))
		{
			g_SpriteTable.sat1[g_CurrentSprite].x -= SPRITE_MOVE_STEP;
			changed = TRUE;
		}
		if (Keyboard_IsKeyPressed(KEY_RIGHT))
		{
			g_SpriteTable.sat1[g_CurrentSprite].x += SPRITE_MOVE_STEP;
			changed = TRUE;
		}
		if (Keyboard_IsKeyPressed(KEY_UP))
		{
			g_SpriteTable.sat1[g_CurrentSprite].y -= SPRITE_MOVE_STEP;
			changed = TRUE;
		}
		if (Keyboard_IsKeyPressed(KEY_DOWN))
		{
			g_SpriteTable.sat1[g_CurrentSprite].y += SPRITE_MOVE_STEP;
			changed = TRUE;
		}

		// Create new sprite
		if (Keyboard_IsKeyPushed(KEY_N))
		{
			if (g_SpriteCount < SPRITE_MAX)
			{
				g_CurrentSprite = g_SpriteCount;
				CreateSprite(g_CurrentSprite);
				g_SpriteCount++;
				changed = TRUE;
			}
		}

		// Select next sprite
		if (Keyboard_IsKeyPushed(KEY_A))
		{
			g_CurrentSprite++;
			if (g_CurrentSprite >= g_SpriteCount)
				g_CurrentSprite = 0;
			changed = TRUE;
		}

		// Select previous sprite
		if (Keyboard_IsKeyPushed(KEY_Z))
		{
			if (g_CurrentSprite == 0)
				g_CurrentSprite = (u8)(g_SpriteCount - 1);
			else
				g_CurrentSprite--;
			changed = TRUE;
		}

		if (changed)
		{
			Sprite2_MirrorSAT();
			Sprite2_SetSprite(g_CurrentSprite);
			DrawStatus();
		}

		// Alternate SAT every other frame
		if (frame & 1)
			Sprite2_UseSAT2();
		else
			Sprite2_UseSAT1();
		frame++;
	}
}
