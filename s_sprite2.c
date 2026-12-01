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
#include "sprite2.h"

//-----------------------------------------------------------------------------
// DEFINES
//-----------------------------------------------------------------------------

#define SPRITE_X				120
#define SPRITE_Y				98
#define SPRITE_PATTERN			0
#define SPRITE_COLOR			0x0F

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

SAT_Sprite g_SAT[SPRITE2_SAT_COUNT * 2];		// Back-to-back: SAT1 then SAT2
static u8 g_SpriteColor[SPRITE2_SAT_COUNT * SPRITE2_COLOR_SIZE];
static u8 g_SpritePatternTable[SPRITE2_PATTERN_SIZE];
static u8 g_VBlank;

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
	for (u8 i = 0; i < SPRITE2_SAT_COUNT * 2; ++i)
	{
		g_SAT[i].y = VDP_SPRITE_HIDE;
		g_SAT[i].x = 0;
		g_SAT[i].pattern = 0;
		g_SAT[i].unused = 0;
	}

	for (u16 i = 0; i < (u16)(SPRITE2_SAT_COUNT * SPRITE2_COLOR_SIZE); ++i)
		g_SpriteColor[i] = SPRITE_COLOR;

	for (u8 i = 0; i < SPRITE2_PATTERN_SIZE; ++i)
		g_SpritePatternTable[i] = g_SpritePattern[i];

	// Register RAM tables
	Sprite2_SetSAT(g_SAT);
	Sprite2_SetColorTable(g_SpriteColor);
	Sprite2_SetPatternTable(g_SpritePatternTable);
	Sprite2_UseSAT1();

	// Reset both VRAM SATs and upload sprite data
	//Sprite2_Reset();
	// Move pattern to Sprite Pattern Table in VRAM
	Sprite2_SetPattern(SPRITE_PATTERN);
	// Move the colors of a sprite number to VRAM
	Sprite2_SetColors(0, SPRITE2_SAT_COUNT);

	// Set all sprites to y=213
	Sprite2_HideAllSprites();

	// Place sprite 0 at (120, 98)
	g_SAT[0].y = SPRITE_Y;
	g_SAT[0].x = SPRITE_X;
	g_SAT[0].pattern = SPRITE_PATTERN;
	g_SAT[0].unused = 0;
	Sprite2_SetSprite(0);
	DEBUG_BREAK();

	// VBlank hook
	g_VBlank = 0;
	BIOS_SetHookCallback(H_TIMI, VBlankHook);

	// Main loop: alternate SAT every other frame
	u8 frame = 0;
	while (!Keyboard_IsKeyPressed(KEY_ESC))
	{
		WaitVBlank();
		/*
		if (frame & 1)
			Sprite2_UseSAT2();
		else
			Sprite2_UseSAT1();
			*/
		frame++;
	}

	BIOS_ClearHook(H_TIMI);
	BIOS_Exit(0);
}
