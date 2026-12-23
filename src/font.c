#include "font.h"
#include "camera.h"
#include "common.h"
#include "enums.h"
#include "gameVi.h"
#include "memory.h"
#include "pi.h"
#include "textures.h"

extern Gfx D_A6E98[];
extern s8 D_800A6EE0_A7AE0[];
extern CacheLine *cacheLine;

void fontSetWindow0(s32 width, s32 height) {
    Window->x2 = width - 1;
    Window->y2 = height - 1;
    Window->width = width;
    Window->height = height;
}

void fontSetButtonMode(s32 mode) {
    buttonMode = mode;
}

void fontSetWindowNoise(u8 arg0, u8 arg1, u8 arg2) {
    D_800A6EA8_A7AA8 = arg0;
    D_800A6EAC_A7AAC = arg1;
    D_800A6EB0_A7AB0 = arg2;
}

void fontUseFont(s32 font) {
    fontInUse = font;
    Window->font = font;
}

void fontColour(s32 red, s32 green, s32 blue, s32 alpha, s32 opacity) {
    Window->textColourR = red;
    Window->textColourG = green;
    Window->textColourB = blue;
    Window->textColourA = alpha;
    Window->opacity = opacity;
}

void fontBackground(s32 red, s32 green, s32 blue, s32 alpha) {
    Window->textBGColourR = red;
    Window->textBGColourG = green;
    Window->textBGColourB = blue;
    Window->textBGColourA = alpha;
}

void fontPrintXY(Gfx **displayList, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags) {
    fontPrintWindowXY(displayList, 0, xpos, ypos, text, alignmentFlags);
}

/**
 * Text draw function that draws text in the current window while overriding position.
 */
void fontPrintWindowXY(Gfx **displayList, s32 windowId, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags) {
    if (windowId >= 0 && windowId < WINDOW_COUNT) {
        DialogueBoxBackground *temp = &Window[windowId];
        temp->xpos = (xpos == POS_CENTRED) ? temp->width >> 1 : xpos;
        temp->ypos = (ypos == POS_CENTRED) ? temp->height >> 1 : ypos;
        func_8006FD98_70998(displayList, temp, text, alignmentFlags);
    }
}

void func_8006FD98_70998(Gfx **dList, DialogueBoxBackground *box, char *text, AlignmentFlags alignmentFlags) {
    s32 savedFont;
    s32 xpos;
    s32 ypos;
    s32 ulx;
    s32 uly;
    s32 lrx;
    s32 lry;
    s32 advance;
    s32 s;
    s32 t;
    s32 width;
    s32 coloured;
    FontCharDataAlt *font;
    CacheLine *line;
    Gfx *dl;
    char *str;
    Gfx *gfx;
    u8 character;

    if (text == NULL) {
        return;
    }
    gfx = *dList;
    fontConvertString(text, printBuffer);
    str = printBuffer;
    savedFont = fontInUse;
    fontInUse = box->font;
    font = &Font[fontInUse];
    gSPDisplayList((*dList)++, D_800A6E30_A7A30);
    if (box != Window) {
        ulx = box->x1;
        uly = box->y1;
        lrx = box->x2;
        lry = box->y2;
        if (ulx > Window->x2 || uly > Window->y2 || lrx < 0 || lry < 0) {
            return;
        }
        if (ulx < 0) {
            ulx = 0;
        }
        if (uly < 0) {
            uly = 0;
        }
        if (lrx > Window->x2) {
            lrx = Window->x2;
        }
        if (lry > Window->y2) {
            lry = Window->y2;
        }
        gDPSetScissor(gfx++, 0, ulx, uly, lrx, lry);
    }
    xpos = box->xpos;
    ypos = box->ypos;
    width = -1;
    if (alignmentFlags & (HORZ_ALIGN_RIGHT | HORZ_ALIGN_CENTER)) {
        width = fontStringWidth(str, box->font, 0);
        if (alignmentFlags & HORZ_ALIGN_RIGHT) {
            xpos = (xpos - width) + 1;
        } else {
            xpos -= width >> 1;
        }
    }
    if (alignmentFlags & VERT_ALIGN_BOTTOM) {
        ypos = (ypos - font->textureHeight) + 1;
    }
    if (alignmentFlags & VERT_ALIGN_MIDDLE) {
        ypos -= font->textureHeight >> 1;
    }
    if (box->textBGColourA != 0) {
        gDPSetEnvColor(gfx++, box->textBGColourR, box->textBGColourG, box->textBGColourB, box->textBGColourA);
        if (width == -1) {
            width = fontStringWidth(str, box->font, 0);
        }
        lrx = xpos + width;
        lry = ypos + font->textureHeight;
        gDPSetPrimColor(gfx++, 0, 0, D_800A6EA8_A7AA8, D_800A6EAC_A7AAC, D_800A6EB0_A7AB0, 0);
        gDkrDmaDisplayList(gfx++, D_A6E98, 2);
        gDPFillRectangle(gfx++, xpos + box->x1, ypos + box->y1, lrx + box->x1, lry + box->y1);
        gDPPipeSync(gfx++);
    }
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, box->opacity);
    gDPSetEnvColor(gfx++, box->textColourR, box->textColourG, box->textColourB, box->textColourA);
    coloured = FALSE;
    while (*str != 0 && ypos <= box->y2) {
        character = *str++;
        if (character & 0x80) {
            character = *str++;
            if (character == 0 || character == 0xF) {
                advance = font->defaultWidth;
            } else {
                if (buttonMode) {
                    if (character == 2) {
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, 0, 0, 255, 255);
                        coloured = TRUE;
                    } else if (character == 0xE) {
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, 0, 255, 0, 255);
                        coloured = TRUE;
                    } else if (character >= 0x41 && character < 0x45) {
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, 255, 255, 0, 255);
                        coloured = TRUE;
                    } else if (coloured) {
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, box->textColourR, box->textColourG, box->textColourB, box->textColourA);
                        coloured = FALSE;
                    }
                }
                ulx = box->x1 + xpos;
                uly = box->y1 + ypos;
                lrx = font->textureWidth + ulx;
                lry = font->textureHeight + uly;
                advance = dxTable[fontInUse][character];
                if (lrx > 0 && lry > 0 && ulx < box->x2 && uly < box->y2) {
                    line = func_80071388_71F88(character);
                    if (line) {
                        ulx *= 4;
                        uly = (uly + line->top) * 4;
                        advance = line->unkE;
                        lrx = (line->right - line->left) * 4 + ulx;
                        lry = (line->bottom - line->top) * 4 + uly;
                        if (lrx > 0 && lry > 0) {
                            s = line->left * 32;
                            t = line->top * 32;
                            if (ulx < 0) {
                                s -= ulx * 8;
                                ulx = 0;
                            }
                            if (uly < 0) {
                                t -= uly * 8;
                                uly = 0;
                            }
                            dl = font->dList;
                            gfx->words.w0 = dl->words.w0;
                            gfx->words.w1 = (u32) cache + line->image1Offset;
                            gfx++;
                            dl++;
                            if (font->textureFmt == 4) {
                                gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(dl), 6);
                                dl += 6;
                                gfx->words.w0 = dl->words.w0;
                                gfx->words.w1 = (u32) cache + line->image2Offset;
                                gfx++;
                                dl++;
                            }
                            gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(dl), 8);
                            gSPTextureRectangle(gfx++, ulx, uly, lrx, lry, 0, s, t, 1024, 1024);
                        }
                    }
                }
            }
            if (squash && advance) {
                advance--;
            }
            xpos += advance;
        } else {
            switch (character) {
                case '\n':
                    xpos = box->textOffsetX;
                    ypos += font->defaultHeight;
                    break;
                case '\t':
                    xpos += (font->defaultWidth * 4) - ((xpos - box->textOffsetX) % (font->defaultWidth * 4));
                    break;
                case '\v':
                    ypos += font->defaultHeight;
                    break;
                case '\r':
                    xpos = box->textOffsetX;
                    break;
                default:
                    xpos += font->defaultWidth;
                    break;
            }
        }
    }
    box->xpos = xpos - box->textOffsetX;
    box->ypos = ypos - box->textOffsetY;
    fontInUse = savedFont;
    *dList = gfx;
    texDPInit(dList);
    if (box != Window) {
        camSetScissor(dList);
    }
}

s32 fontStringWidth(char *text, s32 font, s32 convertString) {
    s32 total;
    u8 width;
    s32 character;
    u8 *widthTable;
    u8 charWidth;
    FontCharDataAlt *fontData;

    fontData = &Font[font];
    widthTable = dxTable[font];
    if (convertString) {
        fontConvertString(text, convertBuffer);
        text = convertBuffer;
    }
    total = 0;
    width = fontData->defaultWidth;
    while (*text != 0) {
        character = *text;
        text++;
        charWidth = width;
        if (character &0x80) {
            character = *text;
            text++;
            if (character != 0 && character != 15) {
                charWidth = widthTable[character];
            }
        }
        total += charWidth;
    }
    return total;
}

/**
 * Sets the position and size of the current Window.
 */
void fontWindowSize(s32 windowId, s32 x1, s32 y1, s32 x2, s32 y2) {
    if (windowId > 0 && windowId < WINDOW_COUNT) {
        DialogueBoxBackground *temp = &Window[windowId];
        temp->xpos = 0;
        temp->ypos = 0;
        if (x1 < x2) {
            temp->x1 = (s16) x1;
            temp->x2 = (s16) x2;
        } else {
            temp->x2 = (s16) x1;
            temp->x1 = (s16) x2;
        }
        if (y1 < y2) {
            temp->y1 = (s16) y1;
            temp->y2 = (s16) y2;
        } else {
            temp->y2 = (s16) y1;
            temp->y1 = (s16) y2;
        }
        temp->width = (temp->x2 - temp->x1) + 1;
        temp->height = (temp->y2 - temp->y1) + 1;
    }
}

void fontWindowUseFont(s32 windowId, s32 font) {
    Window[windowId].font = font;
}

/**
 * Sets the background colour of the current dialogue box.
 */
void fontWindowColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha) {
    if (windowId > 0 && windowId < WINDOW_COUNT) {
        DialogueBoxBackground *temp = &Window[windowId];
        temp->backgroundColourR = red;
        temp->backgroundColourG = green;
        temp->backgroundColourB = blue;
        temp->backgroundColourA = alpha;
    }
}

void fontWindowFontColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha, s32 opacity) {
    if ((windowId > 0) && (windowId < WINDOW_COUNT)) {
        DialogueBoxBackground *temp;
        temp = &Window[windowId];
        temp->textColourR = red;
        temp->textColourG = green;
        temp->textColourB = blue;
        temp->textColourA = alpha;
        temp->opacity = opacity;
    }
}

void fontWindowFontBackground(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha) {
    if ((windowId > 0) && (windowId < WINDOW_COUNT)) {
        DialogueBoxBackground *temp;
        temp = &Window[windowId];
        temp->textBGColourR = red;
        temp->textBGColourG = green;
        temp->textBGColourB = blue;
        temp->textBGColourA = alpha;
    }
}

void *fontWindowAddStringXY(s32 windowId, s32 posX, s32 posY, char *text, s32 number, s32 flags) {
    s32 i;
    s32 width;
    DialogueTextElement *ret;
    s32 pad;
    DialogueBox *textBox;
    DialogueBox **textBoxPtr;
    FontCharDataAlt *fontData;

    if (text == NULL) {
        return NULL;
    }

    for (i = 0, ret = NULL; i < 32 && ret == NULL; i++) {
        if (String[i].number == 255) {
            ret = &String[i];
        }
    }

    if (ret != NULL) {
        if (posX == POS_CENTRED) {
            posX = Window[windowId].width >> 1;
        }
        if (posY == POS_CENTRED) {
            posY = Window[windowId].height >> 1;
        }
        if (Window[windowId].font != FONT_UNK_FF) {
            fontData = &Font[Window[windowId].font];
            if (flags & (HORZ_ALIGN_CENTER | HORZ_ALIGN_RIGHT)) {
                func_8007128C_71E8C(text, combineBuffer, number);
                width = fontStringWidth(combineBuffer, Window[windowId].font, 1);
                if (flags & HORZ_ALIGN_RIGHT) {
                    posX = (posX - width) + 1;
                } else {
                    posX = posX - (width >> 1);
                }
            }
            if (flags & VERT_ALIGN_BOTTOM) {
                posY = (posY - fontData->textureHeight) + 1;
            }
            if (flags & VERT_ALIGN_MIDDLE) {
                posY -= fontData->textureHeight >> 1;
            }
        }
        if (Window[windowId].textBox == NULL) {
            Window[windowId].textBox = (DialogueBox *) ret;
            ret->nextBox = NULL;
        } else {
            textBoxPtr = &Window[windowId].textBox;
            textBox = *textBoxPtr;
            while (textBox != NULL && number < textBox->textNum) {
                textBoxPtr = &textBox->nextBox;
                textBox = textBox->nextBox;
            }
            *textBoxPtr = (DialogueBox *) ret;
            ret->nextBox = textBox;
        }
        ret->number = number;
        ret->text = text;
        ret->posX = posX;
        ret->posY = posY;
        ret->offsetX = 0;
        ret->offsetY = 0;
        ret->textColourR = Window[windowId].textColourR;
        ret->textColourG = Window[windowId].textColourG;
        ret->textColourB = Window[windowId].textColourB;
        ret->textColourA = Window[windowId].textColourA;
        ret->textBGColourR = Window[windowId].textBGColourR;
        ret->textBGColourG = Window[windowId].textBGColourG;
        ret->textBGColourB = Window[windowId].textBGColourB;
        ret->textBGColourA = Window[windowId].textBGColourA;
        ret->opacity = Window[windowId].opacity;
        ret->font = Window[windowId].font;
        ret->flags = Window[windowId].flags;
    }

    return ret;
}

void fontWindowFlushStrings(s32 windowId) {
    DialogueBoxBackground *dialogueBox;
    DialogueBox *dialogueTextBox, *dialogueTextBoxTemp;

    dialogueBox = &Window[windowId];
    dialogueTextBox = dialogueBox->textBox;
    if (dialogueTextBox != NULL) {
        dialogueTextBoxTemp = dialogueTextBox; // This seems redundant.
        while (dialogueTextBoxTemp != NULL) {
            dialogueTextBoxTemp->textNum = DIALOGUE_NUM_NULL;
            dialogueTextBoxTemp = dialogueTextBoxTemp->nextBox;
        }
        dialogueBox->textBox = NULL;
    }
}

void fontWindowEnable(s32 windowId) {
    Window[windowId].flags |= WINDOW_OPEN;
}

void fontWindowDisable(s32 windowId) {
    Window[windowId].flags &= WINDOW_CLOSED;
}

/**
 * Convert an integer to a string.
 */
void fontStringAddNumber(char **outString, s32 number) {
    u8 digit;
    s32 i;
    s32 hasDigit; // boolean
    s32 div;
    s32 *pow;
    char *ret = *outString;

    // Check for a negative number
    if (number < 0) {
        *ret = '-';
        ret++;
        number = -number;
    }

    // Loop through digit places.
    hasDigit = FALSE;
    for (i = 0; D_800A6EB4_A7AB4[i] != 0; i++) {
        digit = '0';
        pow = &D_800A6EB4_A7AB4[i];
        if (number >= *pow) {
            div = number / *pow;
            number -= div * *pow;
            digit += div;
            hasDigit = TRUE;
        }
        if (hasDigit) {
            *ret = digit;
            ret++;
        }
    }

    // One's digit place
    *ret++ = '0' + number;
    *outString = ret;
}

void fontWindowsDraw(Gfx **dList, Mtx **mat, Vertex **verts) {
    s32 i;

    for (i = 1; i < WINDOW_COUNT; i++) {
        if (Window[i].flags & WINDOW_OPEN) {
            fontWindowDraw(dList, NULL, NULL, i);
        }
    }
}

// render_fill_rectangle
void func_80070DE4_719E4(Gfx **dList, s32 ulx, s32 uly, s32 lrx, s32 lry) {
    u32 width;
    u32 height;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    if (lrx >= 0 && ulx < width && lry >= 0 && uly < height) {
        if (ulx < 0) {
            ulx = 0;
        }
        if (uly < 0) {
            uly = 0;
        }
        gDPFillRectangle((*dList)++, ulx, uly, lrx, lry);
    }
}

void fontWindowDraw(Gfx **dList, Mtx **mat, Vertex **verts, s32 dialogueBoxID) {
    DialogueBoxBackground *window;
    s32 i;
    DialogueTextElement *textElement;
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;

    window = &Window[dialogueBoxID];
    if (window->backgroundColourA != 0) {
        gSPDisplayList((*dList)++, D_800A6E30_A7A30);
        gDPSetPrimColor((*dList)++, 0, 0, D_800A6EA8_A7AA8, D_800A6EAC_A7AAC, D_800A6EB0_A7AB0, 0);
        gDkrDmaDisplayList((*dList)++, D_A6E98, 2);
        gDPSetEnvColor((*dList)++, 0, 0, 0, 0);
        if (window->x2 - window->x1 < 10 || window->y2 - window->y1 < 10) {
            func_80070DE4_719E4(dList, window->x1 - 2, window->y1 - 2, window->x2 + 2, window->y2 + 2);
        } else {
            func_80070DE4_719E4(dList, window->x1 - 2, window->y1 + 2, window->x1 + 2, window->y2 - 2);
            func_80070DE4_719E4(dList, window->x1 - 2, window->y1 - 2, window->x2 + 2, window->y1 + 2);
            func_80070DE4_719E4(dList, window->x2 - 2, window->y1 + 2, window->x2 + 2, window->y2 - 2);
            func_80070DE4_719E4(dList, window->x1 - 2, window->y2 - 2, window->x2 + 2, window->y2 + 2);
        }
        gDPPipeSync((*dList)++);
        gDPSetEnvColor((*dList)++, window->backgroundColourR, window->backgroundColourG, window->backgroundColourB, window->backgroundColourA);

        for (i = 0; D_800A6EE0_A7AE0[i] >= 0; i += 5) {
            left = window->x1 + D_800A6EE0_A7AE0[i];
            top = D_800A6EE0_A7AE0[i + 1] ? D_800A6EE0_A7AE0[i + 2] + window->y2 : D_800A6EE0_A7AE0[i + 2] + window->y1;
            right = window->x2 - D_800A6EE0_A7AE0[i];
            bottom = D_800A6EE0_A7AE0[i + 3] ? D_800A6EE0_A7AE0[i + 4] + window->y2 : D_800A6EE0_A7AE0[i + 4] +window->y1;
            func_80070DE4_719E4(dList, left, top, right, bottom);
        }
        gDPPipeSync((*dList)++);
    }
    for (textElement = (DialogueTextElement *) window->textBox; textElement != NULL; textElement = (DialogueTextElement *) textElement->nextBox) {
        window->xpos = textElement->posX + textElement->offsetX;
        window->ypos = textElement->posY + textElement->offsetY;
        window->textColourR = textElement->textColourR;
        window->textColourG = textElement->textColourG;
        window->textColourB = textElement->textColourB;
        window->textColourA = textElement->textColourA;
        window->textBGColourR = textElement->textBGColourR;
        window->textBGColourG = textElement->textBGColourG;
        window->textBGColourB = textElement->textBGColourB;
        window->textBGColourA = textElement->textBGColourA;
        window->opacity = textElement->opacity;
        window->font = textElement->font;
        func_8007128C_71E8C(textElement->text, combineBuffer, textElement->number);
        func_8006FD98_70998(dList, window, combineBuffer, 0);
    }
}

void fontStringAddNumber(char **outString, s32 number);
// parse_string_with_number
void func_8007128C_71E8C(char *input, char *output, s32 number) {
    char currentChar;

    do {
        currentChar = *input++;
        if (currentChar & 0x80) {
            char nextChar = *input++;
            if (nextChar == 0xE) {
                fontStringAddNumber(&output, number);
            } else {
                *output++ = currentChar;
                *output++ = nextChar;
            }
        } else if (currentChar == '~') { // ~ is equivalent to a %d.
            fontStringAddNumber(&output, number);
        } else {
            *output++ = currentChar;
        }
    } while (currentChar);
}

CacheLine *func_80071388_71F88(u8 character) {
    FontCharDataAlt *font;
    CacheLine *line;
    s32 fontNumber;
    s32 i;
    u32 saved[8];
    FontCharHeader *header;
    s32 count;
    s32 blocksNeeded;
    s32 romOffset;
    CacheLine *found;
    u32 *data;

    fontNumber = fontInUse;
    font = &Font[fontNumber];
    found = NULL;
    line = cacheLine;
    
    for (i = 0; i < 256 && found == NULL; i++, line++) {
        if (line->font == fontNumber && line->character == character) {
            found = line;
        }
    }
    if (found) {
        line = found;
        do {
            i = line->blocksRemaining;
            line->state = 2;
            line++;
        } while (i != 0);
        return found;
    }
    line = cacheLine;
    blocksNeeded = (font->bytesPerChar + 0x6F) / 128U;
    for (i = 0, count = 0; i < 256 && count != blocksNeeded; i++, line++) {
        if (line->state == 0) {
            if (count == 0) {
                found = line;
            }
            count++;
        } else {
            count = 0;
        }
    }
    if (count == blocksNeeded) {
        line = found;
        for (i = blocksNeeded - 1; i >= 0; i--) {
            blocksNeeded = line->blocksRemaining;
            line->blocksRemaining = i;
            line->font = fontNumber;
            line->character = character;
            line->state = 2;
            line++;
        }
        while (blocksNeeded != 0) {
            blocksNeeded = line->blocksRemaining;
            line->font = 0xFF;
            line->blocksRemaining = 0;
            line++;
        }
        header = (FontCharHeader *) ((u8 *) cache + found->offset - 0x10);
        romOffset = font->offset + (character * font->bytesPerChar);
        data = (u32 *) header;
        for (i = 0; i < sizeof(*header) / sizeof(u32); i++) {
            saved[i] = data[i];
        }
        piRomLoadSection(0x3B, header, romOffset, font->bytesPerChar);
        found->image1Offset = found->offset + header->image1Offset - 0x10;
        found->image2Offset = found->offset + header->image2Offset - 0x10;
        found->left = header->left;
        found->top = header->top;
        found->right = header->right;
        found->bottom = header->bottom;
        found->unkE = header->unk8;
        for (i = 0; i < sizeof(FontCharHeader) / sizeof(u32); i++) {
            data[i] = saved[i];
        }
    } else {
        found = NULL;
    }
    return found;
}

void fontCreateDisplayList(FontCharDataAlt *fontData) {
    Gfx *write;
    Gfx *draw;

    write = (Gfx *) mmAlloc(sizeof(Gfx) * 16, COLOUR_TAG_RED);
    fontData->dList = write;

    if (write != NULL) {
        draw = D_800A6E68_A7A68;
        switch (fontData->textureFmt) {
            case 4:
                gDPLoadTextureBlockS(write++, cache, G_IM_FMT_RGBA, G_IM_SIZ_16b, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                gDPLoadMultiBlock_4bS(write++, cache, 0x100, 1, G_IM_FMT_I, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                draw = D_800A6E78_A7A78;
                break;
            case 2:
                gDPLoadTextureBlockS(write++, cache, G_IM_FMT_RGBA, G_IM_SIZ_32b, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                break;
            case 3:
                gDPLoadTextureBlockS(write++, cache, G_IM_FMT_RGBA, G_IM_SIZ_16b, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                break;
            case 1:
                gDPLoadTextureBlockS(write++, cache, G_IM_FMT_IA, G_IM_SIZ_8b, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                break;
            case 0:
                gDPLoadTextureBlock_4bS(write++, cache, G_IM_FMT_IA, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                break;
            case 5:
                gDPLoadTextureBlock_4bS(write++, cache, G_IM_FMT_I, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                break;
            case 6:
                gDPLoadTextureBlockS(write++, cache, G_IM_FMT_I, G_IM_SIZ_8b, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                break;
            case 7:
                gDPLoadTextureBlock_4bS(write++, cache, G_IM_FMT_I, fontData->textureWidth, fontData->textureHeight, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 8, 8, G_TX_NOLOD, G_TX_NOLOD);
                draw = D_800A6E88_A7A88;
                break;
        }
        write->words.w0 = draw[0].words.w0;
        write->words.w1 = draw[0].words.w1;
        write++;
        write->words.w0 = draw[1].words.w0;
        write->words.w1 = draw[1].words.w1;
    }
}

// char D_800A6F04_A7B04[] = {
//     0x0F, 0x34, 0x0A, 0x36, 0x02, 0x06, 0x0D, 0x37, 0x03, 0x04, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D,
//     0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x3E, 0x05, 0x0B, 0x3F, 0x0C, 0x40,
//     0x41, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28,
//     0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x07, 0x0F, 0x08, 0x0F, 0x0F,
//     0x09, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3,
//     0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0x03, 0x0F, 0x04, 0x0E, 0x0F,
// };
void fontConvertString(char *inString, char *outString) {
    char currentChar;
    char *conversionTable = D_800A6F04_A7B04;

    do {
        currentChar = *inString++;
        if (currentChar & 0x80) {
            *outString++ = currentChar;
            *outString++ = *inString++;
        } else if (currentChar < 32) {
            *outString++ = currentChar;
        } else {
            *outString++ = 0x80;
            *outString++ = conversionTable[currentChar - 32];
        }
    } while (currentChar);
}

u8 *fontGetLine(s32 font, char *text, s32 arg2, u8 **outString) {
    s32 width;
    s32 firstWord;
    s32 lineFull;
    s32 isEnd;
    s32 wordFound;
    s32 wordWidth;
    char *wordStart;
    u8 character;

    width = 0;
    firstWord = TRUE;
    lineFull = FALSE;
    isEnd = FALSE;
    while (!lineFull && !isEnd) {
        wordFound = FALSE;
        wordWidth = 0;
        wordStart = text;
        do {
            character = *text;
            if (character == 0x80 && text[1] == 15) {
                text += 2;
                if (!firstWord) {
                    wordWidth += Font[font].defaultWidth;
                }
            } else if (!character) {
                isEnd = TRUE;
            } else if (character != 0x80) {
                text++;
            } else {
                wordFound = TRUE;
            }
        } while (!wordFound && !isEnd);
        if (firstWord) {
            firstWord = FALSE;
            if (isEnd) {
                return NULL;
            }
            *outString = text;
        }
        while (*text == 0x80 && text[1] != 15) {
            wordWidth += dxTable[font][text[1]];
            text += 2;
        }
        width += wordWidth;
        if (width > arg2) {
            lineFull = TRUE;
            width -= wordWidth;
            text = wordStart;
        }
        if (*text == 0) {
            isEnd = TRUE;
        }
    }
    if (text == *outString) {
        return NULL;
    } else {
        return text;
    }
}

u8 fontYSpacing(s32 font) {
    return Font[font].defaultHeight;
}
