# MSXgl Sprite2 — Dual SAT Sprite Mode 2 Priority Test

A small MSX2 experiment for [MSXgl](https://github.com/aoineko-fr/MSXgl) that demonstrates sprite priority flipping by switching between two Sprite Attribute Tables (SATs). It is intended to mimic the sprite flickering behavior commonly used on MSX1, but applied to MSX2 sprites.

The idea: keep two VRAM SATs with opposite sprite ordering. SAT1 uses normal priority (lower sprite number in front), while SAT2 mirrors sprite positions using `rev = 31 - sprite_no`. Alternating the active SAT every frame reverses the priority order — the front-most sprite in SAT1 becomes the back-most sprite in SAT2, and vice versa — without rewriting sprite patterns or colors.

## What it does

![s_sprite2 screenshot](screenshot.png)

The sample ROM (from compiled `s_sprite2.c`) initializes SCREEN5, places 9 16x16 sprites on the same scanline, and alternates between `Sprite2_UseSAT1()` and `Sprite2_UseSAT2()` every VBlank. Use the on-screen controls to move/select/create sprites.

The project is intended as a base for testing overlapping-sprite priority behavior and flickering.

## Repository layout

| File | Description |
|------|-------------|
| `s_sprite2.c` | SCREEN5 ROM sample |
| `sprite2.h` | Sprite2 API declarations and VRAM layout constants |
| `sprite2.c` | Sprite2 API implementation (state/setters) |
| `sprite2_asm.asm` | Performance-critical Sprite2 routines in SDASZ80 assembly |
| `project_config.js` | MSXgl project configuration |
| `msxgl_config.h` | MSXgl library configuration |
| `build.sh` / `build.bat` | Build scripts |
| `run.sh` | Launch openMSX with debugdevice/debug scripts |
| `debug_print.tcl` | OpenMSX script routing debugdevice output to stdout |
| `emul/rom/s_sprite2.rom` | The actual ROM |

## Build

This project is meant to live inside an MSXgl workspace (it uses `../../engine/script/js/build.js`).

```bash
cd projects/s_sprite2
bash build.sh
```

Output:

- `out/s_sprite2.rom` — 32 KB ROM
- `emul/rom/s_sprite2.rom` — deployed copy for emulator use

Target: **ROM_32K**, **MSX2** (SCREEN5 / V9938 sprite mode 2).

## Run with debugging

Launch openMSX with the debugdevice extension and debug output enabled:

```bash
./run.sh
```

`run.sh` loads `debug_print.tcl`, which routes MSXgl `DEBUG_PRINT`/debugdevice output to stdout. `DEBUG_BREAK()` is already present in `s_sprite2.c`. Override `OPENMSX_BIN`, `ROM`, or `MACHINE` as needed.

## API

```c
typedef struct SAT_Sprite
{
    u8 y;       // Y coordinate (216 disables lower-priority sprites in SM2)
    u8 x;       // X coordinate
    u8 pattern; // Pattern index
    u8 unused;  // Unused in SM2 (color comes from sprite color table)
} SAT_Sprite;

// RAM table mirroring VRAM layout (packed): color1 + SAT1 + color2 + SAT2
typedef struct Sprite2_Table
{
    u8 color1[32 * SPRITE2_COLOR_SIZE];
    SAT_Sprite sat1[32];
    u8 color2[32 * SPRITE2_COLOR_SIZE];
    SAT_Sprite sat2[32];
} Sprite2_Table;

void Sprite2_Reset(void);
void Sprite2_SetTable(Sprite2_Table* table);
void Sprite2_SetPatternTable(u8* address);

void Sprite2_HideSprite(u8 sprite_no);
void Sprite2_HideSprites(u8 sprite_no, u8 count);

void Sprite2_UpdateSprite(u8 sprite_no);
void Sprite2_UpdateSprites(u8 sprite_no, u8 count);
void Sprite2_UpdateAllSprites(void);

void Sprite2_UpdateColor(u8 sprite_no);
void Sprite2_UpdateColors(u8 sprite_no, u8 count);

void Sprite2_UpdatePattern(u8 pattern_no);
void Sprite2_UpdatePatterns(u8 pattern_no, u8 count);
void Sprite2_UpdateAllPatterns(void);

void Sprite2_MirrorSAT(void);
void Sprite2_UseSAT1(void);
void Sprite2_UseSAT2(void);
```

### Behavior

- **`Sprite2_Reset()`** — Sets first sprite Y=216 in both VRAM SATs. In SM2 this disables that sprite and all lower-priority sprites.
- **`Sprite2_SetTable(table)`** — Registers a RAM sprite table containing `color1 + SAT1 + color2 + SAT2` (packed).
- **`Sprite2_SetPatternTable(address)`** — Registers RAM sprite pattern table (`pattern_no × SPRITE2_PATTERN_SIZE` bytes).
- **`Sprite2_HideSprite/HideSprites`** — Writes Y=213 to VRAM SAT1 slot `sprite_no` and VRAM SAT2 slot `31 - sprite_no`.
- **`Sprite2_UpdateSprite/UpdateSprites`** — Copies RAM SAT1 entry `n` to VRAM SAT1 slot `n` and RAM SAT2 entry `31-n` to VRAM SAT2 slot `31-n`.
- **`Sprite2_UpdateAllSprites()`** — Copies the full packed RAM table to VRAM as two contiguous banks (`color1+SAT1` at 0x17800, `color2+SAT2` at 0x17C00). The VRAM has a 128-byte gap between SAT1 and color2, so this uses two VDP transfers. Define `USE_HMMC` in `sprite2_asm.asm` to use HMMC instead of `VDP_WriteVRAM_128K()` for `UpdateSprite/UpdateSprites/UpdateColor/UpdateColors/UpdatePattern/UpdatePatterns/UpdateAllSprites`.
- **`Sprite2_UpdateColor/UpdateColors`** — Copies RAM color1 block `n` to VRAM color1 slot `n` and RAM color2 block `31-n` to VRAM color2 slot `31-n`.
- **`Sprite2_UpdatePattern/UpdatePatterns/UpdateAllPatterns`** — Copies RAM pattern data to the VRAM sprite pattern table. `UpdateAllPatterns()` copies the full 2 KB pattern table. The pattern table is shared (not SAT-relative).
- **`Sprite2_MirrorSAT()`** — Mirrors RAM SAT1/color1 into RAM SAT2/color2 in reverse order (`slot 31-i = slot i`).
- **`Sprite2_UseSAT1/UseSAT2()`** — Selects the active VRAM SAT by updating VDP R#5/R#11 and MSXgl internal SAT/color pointers.

## Memory layout

### RAM

- **SAT buffer**: 2 × 32 × 4 bytes = 256 bytes, back-to-back.
- **Color buffer**: 32 × 16 bytes = 512 bytes for 16x16 SM2 sprites.
- **Pattern buffer**: depends on pattern count; 32 bytes per 16x16 pattern.

### VRAM (SCREEN5)

| Address | Size | Usage |
|---------|------|-------|
| `0x17000` | 2 KB | Sprite pattern table |
| `0x17800` | 512 B | Sprite color table 1 (`SAT1 - 0x200`) |
| `0x17A00` | 128 B | Sprite Attribute Table 1 |
| `0x17C00` | 512 B | Sprite color table 2 (`SAT2 - 0x200`) |
| `0x17E00` | 128 B | Sprite Attribute Table 2 |

## Known limitations

- **Combined sprites**: The API does not handle combined sprites. Combined sprites are multiple hardware sprites placed at the same position to form a single visual object (for example, to add colors/details or use MSX2 OR-color/CC mode). If a single sprite that is part of a combined sprite set is overwritten, it may unintentionally combine with the remaining sprite elements. Programmers must be aware of combined sprites and track how many sprites make up each combined sprite.

- **Reversed priority on SAT2**: Alternating the two SATs does not just redistribute sprite positions; it skews MSX2 sprite priority order. Sprite numbers determine priority (lower numbers are drawn in front), but SAT2 stores the same sprites at `31 - sprite_no`. The highest-priority sprite in SAT1 therefore becomes the lowest-priority sprite in SAT2, and vice versa. A sprite that is in front on one frame may be hidden behind overlapping sprites on the next, which might not be what the user expected. Choose sprite numbering accordingly (highest priority sprites are the ones in the middle of the sprite list), or avoid SAT alternation when stable priority is required.

## Implementation details

- **Reverse index**: The second SAT uses `31 - sprite_no` (0-based), where `sprite_no` comes from the first SAT.
- **SAT-tied color table**: On V9938 sprite mode 2, the sprite color table base is tied to SAT at `SAT - 0x200`. MSXgl's `VDP_SetSpriteAttributeTable()` reflects this behavior. Because each SAT has its own implied color table, sprite colors must be duplicated/initialized in both color table regions.
- **Pattern table is shared**: Sprite pattern generator table is not SAT-relative; pattern copies are written once to the configured VRAM pattern table.
- **Bounds**: Sprite/color functions ignore out-of-range sprite indexes (`>= 32`); range functions clamp at 32.
- **8x8 sprites**: 8x8 sprites were considered, but they are rarely used and offer no practical advantage here, especially given the VDP limit of 8 sprites per scanline.
- **Sprite flickering**: This sprite management approach is intended to help work around the 8-sprites-per-scanline limit by flickering/alternating sprite sets, allowing up to 16 sprites to be perceived on a line.

## TODO

- [x] Implement performance-critical functions in SDASZ80 assembly.
- [ ] Add stack interface (push/pop) to API.
- [ ] Add possibility to create some priority-stable sprites to the API.

## License

This sample follows the licensing terms of the surrounding [MSXgl](https://github.com/aoineko-fr/MSXgl) project unless noted otherwise.
