#pragma once
#include <stdint.h>
#include <string.h>

constexpr unsigned menuCapacity = 85;
constexpr unsigned rowBytes = 6 * 11;
constexpr unsigned rasterBase = 4096;

// One octal digit per scanline. Title and status use fixed-width cells.
// The first entry doubles as the fallback for unsupported characters.
static const char alphabet[] = "_ (),-.0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char glyphs[][12] = {
    "00000000007",  // _
    "00000000000",  // space
    "24444444442",  // (
    "42111111124",  // )
    "00000000224",  // ,
    "00000700000",  // -
    "00000000022",  // .
    "75555555557",  // 0
    "26622222227",  // 1
    "61111244447",  // 2
    "61111211116",  // 3
    "55555711111",  // 4
    "74444611116",  // 5
    "34444655552",  // 6
    "71111222222",  // 7
    "25555255552",  // 8
    "25555311116",  // 9
    "25555755555",  // A
    "65555655556",  // B
    "34444444443",  // C
    "65555555556",  // D
    "74444644447",  // E
    "74444644444",  // F
    "34444435553",  // G
    "55555755555",  // H
    "72222222227",  // I
    "11111111552",  // J
    "55556665555",  // K
    "44444444447",  // L
    "57755555555",  // M
    "65555555555",  // N
    "25555555552",  // O
    "65555644444",  // P
    "25555555532",  // Q
    "65555665555",  // R
    "34444211116",  // S
    "72222222222",  // T
    "55555555557",  // U
    "55555555522",  // V
    "55555555575",  // W
    "55552225555",  // X
    "55555222222",  // Y
    "71112224447",  // Z
};
static_assert(sizeof(alphabet) - 1 == sizeof(glyphs) / sizeof(glyphs[0]));

static const char *glyphFor(char value) {
    unsigned code = value & 0x7f;
    const char *match = code ? strchr(alphabet, code) : nullptr;
    return glyphs[match ? match - alphabet : 0];
}

static void renderName(uint8_t *out, const char *name) {
    for (unsigned pair = 0; pair < 6; ++pair) {
        const char *left = glyphFor(name[2 * pair]);
        const char *right = glyphFor(name[2 * pair + 1]);
        for (unsigned y = 0; y < 11; ++y) {
            out[y * 6 + pair] = ((left[y] - '0') << 5) | ((right[y] - '0') << 1);
        }
    }
}


// Two complete pages live in the game buffer while the menu is running.
// Core 0 builds the inactive page. Core 1 changes pages only on a VBLANK read.
struct MenuPage {
    uint8_t count;
    uint8_t info[menuCapacity]; // directory bit and maximum scroll offset
    uint8_t rows[88][rowBytes];
    // Overlapping bytes at four-pixel intervals for fast cartridge reads.
    uint8_t pairs[menuCapacity][11 * 48];
};
static_assert(rasterBase + 2 * sizeof(MenuPage) <= 144 * 1024);
static inline MenuPage *pageAt(uint8_t *rom, unsigned bank) {
    return reinterpret_cast<MenuPage *>(rom + rasterBase + bank * sizeof(MenuPage));
}

static void buildPage(MenuPage &page, const char *names, const char *shortNames, unsigned count) {
    page.count = count;
    for (unsigned i = 0; i < count; ++i) {
        const char *name = names + 48*i;
        unsigned length = strnlen(name, 47);
        bool directory = (shortNames[12*i] & 128);
        if (i == 0 && name[0] == '.' && name[1] == '.' && name[2] == ' ') {
            directory = true;
            length = 2;
        }
        // A maximum of 47 four-pixel cells plus one blank cell.
        uint8_t widths[47];
        const char *shapes[47];
        unsigned width = 0, visible = 0;
        for (unsigned j = 0; j < length; ++j) {
            char c = name[j];
            if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
            unsigned advance = 4;
            const char *shape = glyphFor(c);
            switch (c) {
                case 'I': shape = "44444444444"; advance = 2; break;
                case 'L': shape = "44444444446"; advance = 3; break;
                case '1': shape = "26222222226"; advance = 3; break;
                case '.': shape = "00000000044"; advance = 2; break;
                case ' ': advance = 2; break;
                case ',': case '(': advance = 3; break;
                case ')': shape = "42222222224"; advance = 3; break;
            }
            shapes[j] = shape;
            widths[j] = advance;
            width += advance;
            if (width <= 49) visible = width; // final spacer may fall outside
        }
        unsigned steps = width <= 49 ? 0 : (width - 49 + 3) / 4;
        page.info[i] = (directory ? 128 : 0) | steps;
        for (unsigned y = 0; y < 11; ++y) {
            uint8_t bits[25] = {};
            unsigned x = 0;
            for (unsigned j = 0; j < length; ++j) {
                unsigned ink = shapes[j][y] - '0';
                for (unsigned k = 0; k < 3; ++k)
                    if (ink & (4u >> k))
                        bits[(x+k)/8] |= 128u >> ((x+k)%8);
                x += widths[j];
            }
            if (steps) {
                for (unsigned j = 0; j < 24; ++j) {
                    page.pairs[i][48*y+2*j] = bits[j];
                    page.pairs[i][48*y+2*j+1] = (bits[j]<<4) | (bits[j+1]>>4);
                }
            }
            // Do not show a partial letter while the row is at rest.
            for (unsigned k = visible; k < 48; ++k)
                bits[k/8] &= ~(128u >> (k%8));
            memcpy(page.rows[i]+6*y, bits, 6);
        }
    }
    renderName(page.rows[85], "PICO A10400 ");
    renderName(page.rows[86], "V.0.3 AHNL66");
    memset(page.rows[87], 0, rowBytes);
}

static uint32_t publishedBank;
static void publishMenu(uint8_t *rom, const char *names, const char *shortNames, unsigned count) {
    unsigned next = __atomic_load_n(&publishedBank, __ATOMIC_RELAXED) ^ 1;
    buildPage(*pageAt(rom, next), names, shortNames, count);
    __atomic_store_n(&publishedBank, next, __ATOMIC_RELEASE);
}
