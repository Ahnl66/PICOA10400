#pragma once
#include <stdint.h>
#include <string.h>

constexpr unsigned menuCapacity = 85;
constexpr unsigned rowBytes = 6 * 13;
constexpr unsigned rasterBase = 4096;

// One octal digit per scanline. Title and status use fixed-width cells.
// The first entry doubles as the fallback for unsupported characters.
static const char alphabet[] = "_ (),-.0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char glyphs[][14] = {
    "0000000000077",  // _
    "0000000000000",  // space
    "2444444444442",  // (
    "4211111111124",  // )
    "0000000000224",  // ,
    "0000077000000",  // -
    "0000000000022",  // .
    "7755555555577",  // 0
    "2666222222277",  // 1
    "6611122244477",  // 2
    "6611133311166",  // 3
    "5555577111111",  // 4
    "7744466611166",  // 5
    "3344466555522",  // 6
    "7711112222222",  // 7
    "2255522555522",  // 8
    "2255533111166",  // 9
    "2255557755555",  // A
    "6655566555566",  // B
    "3344444444433",  // C
    "6655555555566",  // D
    "7744466444477",  // E
    "7744466444444",  // F
    "3344444355533",  // G
    "5555577555555",  // H
    "7722222222277",  // I
    "1111111155522",  // J
    "5555566655555",  // K
    "4444444444477",  // L
    "5777755555555",  // M
    "5555667333555",  // N
    "2255555555522",  // O
    "6655566444444",  // P
    "2255555555331",  // Q
    "6655566455555",  // R
    "3344422211166",  // S
    "7722222222222",  // T
    "5555555555577",  // U
    "5555555555522",  // V
    "5555555577775",  // W
    "5555522255555",  // X
    "5555552222222",  // Y
    "7711122244477",  // Z
};
static_assert(sizeof(alphabet) - 1 == sizeof(glyphs) / sizeof(glyphs[0]));

// Four-column filename glyphs. Each hex digit encodes one scanline.
// Narrow letters use the three-column table above.
static const char wideAlphabet[] = "ABDGHKMNOPQRUVWXY";
static const char wide[][14] = {
    "669999FF99999", // A
    "EE999EE9999EE", // B
    "CCEE999999ECC", // D
    "778888BB99977", // G
    "99999FF999999", // H
    "999AACCCAA999", // K
    "99FF669999999", // M
    "999DDDBBB9999", // N
    "6699999999966", // O
    "EE999EE888888", // P
    "669999999BB67", // Q
    "EE999EEAA9999", // R
    "9999999999966", // U
    "9999999999666", // V
    "999999966FF99", // W
    "9999966699999", // X
    "9999966622222", // Y
};
static_assert(sizeof(wideAlphabet) - 1 == sizeof(wide) / sizeof(wide[0]));

static const char *glyphFor(char value) {
    unsigned code = value & 0x7f;
    const char *match = code ? strchr(alphabet, code) : nullptr;
    return glyphs[match ? match - alphabet : 0];
}

static void renderName(uint8_t *out, const char *name) {
    for (unsigned pair = 0; pair < 6; ++pair) {
        const char *left = glyphFor(name[2 * pair]);
        const char *right = glyphFor(name[2 * pair + 1]);
        for (unsigned y = 0; y < 13; ++y) {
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
    uint8_t pairs[menuCapacity][13 * 58];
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
        // A maximum of 47 five-pixel cells plus padding.
        uint8_t widths[47];
        const char *shapes[47];
        unsigned width = 0, visible = 0;
        for (unsigned j = 0; j < length; ++j) {
            char c = name[j];
            if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
            unsigned advance = 4;
            const char *shape = glyphFor(c);
            switch (c) {
                case 'I': shape = "4444444444444"; advance = 2; break;
                case 'L': shape = "4444444444466"; advance = 3; break;
                case '1': shape = "2622222222266"; advance = 3; break;
                case '.': shape = "0000000000044"; advance = 2; break;
                case ' ': advance = 2; break;
                case ',': case '(': advance = 3; break;
                case ')': shape = "4222222222224"; advance = 3; break;
            }
            const char *match = strchr(wideAlphabet, c);
            if (match) {
                shape = wide[match - wideAlphabet];
                advance = 5;
            }
            shapes[j] = shape;
            widths[j] = advance;
            width += advance;
            if (width <= 49) visible = width; // final spacer may fall outside
        }
        unsigned steps = width <= 49 ? 0 : (width - 49 + 3) / 4;
        page.info[i] = (directory ? 128 : 0) | steps;
        for (unsigned y = 0; y < 13; ++y) {
            uint8_t bits[30] = {};
            unsigned x = 0;
            for (unsigned j = 0; j < length; ++j) {
                char digit = shapes[j][y];
                unsigned ink = digit >= 'A' ? digit - 'A' + 10 : digit - '0';
                unsigned high = widths[j] == 5 ? 8 : 4;
                for (unsigned k = 0; k < 4; ++k)
                    if (ink & (high >> k))
                        bits[(x+k)/8] |= 128u >> ((x+k)%8);
                x += widths[j];
            }
            if (steps) {
                for (unsigned j = 0; j < 29; ++j) {
                    page.pairs[i][58*y+2*j] = bits[j];
                    page.pairs[i][58*y+2*j+1] = (bits[j]<<4) | (bits[j+1]>>4);
                }
            }
            // Do not show a partial letter while the row is at rest.
            for (unsigned k = visible; k < 48; ++k)
                bits[k/8] &= ~(128u >> (k%8));
            memcpy(page.rows[i]+6*y, bits, 6);
        }
    }
    renderName(page.rows[85], "PICO A10400 ");
    renderName(page.rows[86], "V.0.5 AHNL66");
    memset(page.rows[87], 0, rowBytes);
}

static uint32_t publishedBank;
static void publishMenu(uint8_t *rom, const char *names, const char *shortNames, unsigned count) {
    unsigned next = __atomic_load_n(&publishedBank, __ATOMIC_RELAXED) ^ 1;
    buildPage(*pageAt(rom, next), names, shortNames, count);
    __atomic_store_n(&publishedBank, next, __ATOMIC_RELEASE);
}
