#ifndef _FONT_H_
#define _FONT_H_

#include "common.h"
#include "enums.h"

enum WindowFlags {
    DIALOGUE_BOX_UNUSED_01 = 0x0001,
    DIALOGUE_BOX_VERTS = 0x4000,
    WINDOW_CLOSED = 0x7FFF,
    WINDOW_OPEN = 0x8000,
    DIALOGUE_BOX_UNK_02 = 0xBFFF,
    DIALOGUE_BOX_UNUSED_02 = 0xFFFE
};

typedef enum TextFonts { FONT_COLOURFUL, FONT_SMALL, FONT_LARGE, FONT_UNK_FF = 255 } TextFonts;

typedef struct Asset46 {
    s32 unk0;
    s32 unk4;
    u8 unk8;
} Asset46;

extern char *combineBuffer;
extern char *printBuffer;
extern char *convertBuffer;
extern DialogueBoxBackground Window[];
extern u8 fontInUse;
extern u8 buttonMode;
// Window noise
extern s32 D_800A6EA8_A7AA8;
extern s32 D_800A6EAC_A7AAC;
extern s32 D_800A6EB0_A7AB0;
// Descending powers of 10
extern s32 D_800A6EB4_A7AB4[9];
// s32 D_800A6EB4_A7AB4[9] = {
//     1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10,
// };

extern Gfx D_800A6E30_A7A30[7];
extern Gfx D_800A6E68_A7A68[];
extern Gfx D_800A6E78_A7A78[];
extern Gfx D_800A6E88_A7A88[];
extern u32 *cache;
extern u8 *dxTable[];
extern u8 squash;
extern DialogueTextElement String[]; // Sizeof(32)?
// conversion table for fontConvertString
extern char D_800A6F04_A7B04[100];

/* Size: 0x10 bytes */
typedef struct CacheLine {
    /* 0x00 */ u8 font;
    /* 0x01 */ u8 character;
    /* 0x02 */ u16 offset;
    /* 0x04 */ u8 state;
    /* 0x05 */ u8 blocksRemaining;
    /* 0x06 */ u16 image1Offset;
    /* 0x08 */ u16 image2Offset;
    /* 0x0A */ u8 left;
    /* 0x0B */ u8 top;
    /* 0x0C */ u8 right;
    /* 0x0D */ u8 bottom;
    /* 0x0E */ u8 advance;
    /* 0x0F */ u8 padF;
} CacheLine;

/* Size: 0x10 bytes */
typedef struct FontCharHeader {
    /* 0x00 */ u16 image1Offset;
    /* 0x02 */ u16 image2Offset;
    /* 0x04 */ u8 left;
    /* 0x05 */ u8 top;
    /* 0x06 */ u8 right;
    /* 0x07 */ u8 bottom;
    /* 0x08 */ u8 advance;
    /* 0x09 */ u8 pad9[0x7];
} FontCharHeader;

/* Size: 0x10 bytes */
typedef struct FontCharDataAlt {
    /* 0x00 */ u8 textureWidth;
    /* 0x01 */ u8 textureHeight;
    /* 0x02 */ u8 defaultWidth;  // used for spaces, tabs (4x), and unconverted characters
    /* 0x03 */ u8 defaultHeight; // line spacing, returned by fontYSpacing
    /* 0x04 */ s32 offset;       // where the font's data starts in asset 0x3B
    /* 0x08 */ s16 bytesPerChar; // size of each character's image, in bytes
    /* 0x0A */ u16 textureFmt;
    /* 0x0C */ Gfx *dList;
} FontCharDataAlt;
extern FontCharDataAlt *Font;

#define WINDOW_COUNT 8
#define POS_CENTRED -0x8000
#define DIALOGUE_NUM_NULL 0xFF

void fontSetWindow0(s32 width, s32 height);
void fontSetButtonMode(s32 mode);
void fontSetWindowNoise(u8 arg0, u8 arg1, u8 arg2);
void fontUseFont(s32 font);
void fontColour(s32 red, s32 green, s32 blue, s32 alpha, s32 opacity);
void fontBackground(s32 red, s32 green, s32 blue, s32 alpha);
void fontPrintXY(Gfx **displayList, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags);
void fontPrintWindowXY(Gfx **displayList, s32 windowId, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags);
s32 fontStringWidth(char *text, s32 font, s32 convertString);
void fontWindowSize(s32 windowId, s32 x1, s32 y1, s32 x2, s32 y2);
void fontWindowUseFont(s32 windowId, s32 font);
void fontWindowColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha);
void fontWindowColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha);
void fontWindowFontColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha, s32 opacity);
void fontWindowFontBackground(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha);
void *fontWindowAddStringXY(s32 windowId, s32 posX, s32 posY, char *text, s32 number, s32 flags);
void fontWindowFlushStrings(s32 windowId);
void fontWindowEnable(s32 windowId);
void fontWindowDisable(s32 windowId);
void fontStringAddNumber(char **outString, s32 number);
void fontWindowsDraw(Gfx **dList, Mtx **mat, Vertex **verts);
void func_80070DE4_719E4(Gfx **dList, s32 ulx, s32 uly, s32 lrx, s32 lry);
void fontWindowDraw(Gfx **dList, Mtx **mat, Vertex **verts, s32 dialogueBoxID);
void func_8007128C_71E8C(char *input, char *output, s32 number);
void fontCreateDisplayList(FontCharDataAlt *fontData);
void fontConvertString(char *inString, char *outString);
u8 *fontGetLine(s32 font, char *text, s32 arg2, u8 **outString);
u8 fontYSpacing(s32 font);

void func_8006FD98_70998(Gfx **dList, DialogueBoxBackground *box, char *text, AlignmentFlags alignmentFlags);
CacheLine *func_80071388_71F88(u8 character);

#define TEXT_COLOUR_BLUE COLOUR_RGBA32(0, 0, 255, 255)
#define TEXT_COLOUR_GREEN COLOUR_RGBA32(0, 255, 0, 255)
#define TEXT_COLOUR_YELLOW COLOUR_RGBA32(255, 255, 0, 255)

#define LOAD_FONT_TEXTURE(pkt, font, fmt, siz)                                                                       \
    gDPLoadTextureBlockS(pkt, cache, G_IM_FMT_##fmt, G_IM_SIZ_##siz, (font)->textureWidth, (font)->textureHeight, 0, \
                         G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD)

#define LOAD_FONT_TEXTURE_4B(pkt, font, fmt)                                                            \
    gDPLoadTextureBlock_4bS(pkt, cache, G_IM_FMT_##fmt, (font)->textureWidth, (font)->textureHeight, 0, \
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD)

#define SET_FONT_ENV_COLOR(pkt, box, clr) \
    gDPSetEnvColor(pkt, (box)->clr##ColourR, (box)->clr##ColourG, (box)->clr##ColourB, (box)->clr##ColourA)
#endif
