#include "camlight.h"
#include "common.h"
#include "lights.h"
#include "math/math.h"
#include "textures.h"

typedef struct {
    /* 0x00 */ f32 unk0;  // x
    /* 0x04 */ f32 unk4;  // y
    /* 0x08 */ f32 unk8;  // z
    /* 0x0C */ f32 unkC;  // radius
    /* 0x10 */ f32 unk10; // 16384 / radius (Cosf falloff)
    /* 0x14 */ f32 unk14; // damage / strength
    /* 0x18 */ f32 unk18; // unk14 / lifetime (per-frame decay)
    /* 0x1C */ s16 unk1C; // lifetime in frames
    /* 0x1E */ u8 unk1E;  // flags (bit 0 set here)
    /* 0x1F */ s8 unk1F;  // weapon type
    /* 0x20 */ s32 unk20; // source / owner
} Unk800F6B60;            // size = 0x24

typedef struct LevelObjectEntryCommon {
    u16 objectID;
    u8 size;
    s16 x, y, z; // Position in level
} LevelObjectEntryCommon;

typedef struct LevelObjectEntryShockwave {
    /* 0x00 */ LevelObjectEntryCommon common; /* x/y/z at 0x4/0x6/0x8 */
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;  /* initial scale; control 0x2D4 */
    /* 0x0E */ s16 unkE;  /* initial scale; control 0x2D8 */
    /* 0x10 */ s16 unk10; /* scale growth;  control 0x2DC */
    /* 0x12 */ s16 unk12; /* scale growth;  control 0x2E0 */
    /* 0x14 */ s16 unk14; /* growth accel;  control 0x2E4 */
    /* 0x16 */ s16 unk16; /* growth accel;  control 0x2E8 */
    /* 0x18 */ s16 unk18; /* lifetime;      control 0x318 */
    /* 0x1A */ s16 unk1A; /* texture id */
    /* 0x1C */ s16 unk1C; /* fade rate;     control 0x316 */
    /* 0x1E */ u8 unk1E;  /* colour cycle 1 */
    /* 0x1F */ u8 unk1F;  /* colour cycle 2 */
    /* 0x20 */ u8 unk20;  /* initial alpha << 8 → 0x314 */
    /* 0x21 */ u8 pad21;
} LevelObjectEntryShockwave; /* size = 0x22 */

typedef struct ExplosionStruct {
    /* 0x00 */ LevelObjectEntryCommon unk0;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ u8 *unkC;
    /* 0x10 */ u8 pad10[0x20];
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 unk31;
    /* 0x32 */ u8 pad32[4];
    /* 0x36 */ s16 unk36;
    /* 0x38 */ s16 unk38;
    /* 0x3A */ s16 unk3A;
    /* 0x3C */ s16 unk3C;
    /* 0x3E */ s16 unk3E;
    /* 0x40 */ u8 pad40[0xA];
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ u8 unk4C;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ s8 unk50;
    /* 0x54 */ s32 unk54;
} ExplosionStruct;

typedef struct Object_Explosion {
    /* 0x00 */ s16 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s32 unk8;       /* addObjectLight */
    /* 0x0C */ CamLight *unkC; /* camlightAdd */
    /* 0x10 */ unkResetColourCycle colourCycle;
    /* 0x20 */ ExplosionStruct *unk20;
    /* 0x24 */ u8 *unk24; /* → unk30 */
    /* 0x28 */ u8 pad28[8];
    /* 0x30 */ u8 unk30[1];
} Object_Explosion;

typedef struct LevelObjectEntryExpSprite {
    /* 0x00 */ LevelObjectEntryCommon common; /* x/y/z at 0x4/0x6/0x8 */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s16 lifetime; /* expspriteControl */
    /* 0x0E */ s16 spriteId;
    /* 0x10 */ u8 pad10[2];
    /* 0x12 */ u16 scale;      /* thousandths */
    /* 0x14 */ u8 fadeOutRate; /* control */
    /* 0x15 */ u8 fadeInRate;  /* control */
    /* 0x16 */ u8 animFlags;
    /* 0x17 */ u8 colourCycle1;
    /* 0x18 */ u8 colourCycle2;
    /* 0x19 */ u8 pad19;
    /* 0x1A */ u16 rotationSpeed; /* control */
} LevelObjectEntryExpSprite;

#ifdef VERSION_kiosk
typedef struct Object_ExpSprite {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
    /* 0x06 */ s16 timer;
    /* 0x08 */ u8 alpha;
    /* 0x09 */ u8 pad09[7];
    /* 0x10 */ u8 animFlags;
    /* 0x11 */ u8 pad11[3];
    /* 0x14 */ unkResetColourCycle colourCycle1;
    /* 0x24 */ unkResetColourCycle colourCycle2;
    /* 0x34 */ LevelObjectEntryExpSprite *entry;
} Object_ExpSprite;
#else
typedef struct Object_ExpSprite {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
    /* 0x06 */ s16 timer;
    /* 0x08 */ u8 alpha;
    /* 0x09 */ u8 animFlags;
    /* 0x0A */ u8 pad0A[6];
    /* 0x10 */ unkResetColourCycle colourCycle1;
    /* 0x20 */ unkResetColourCycle colourCycle2;
    /* 0x30 */ LevelObjectEntryExpSprite *entry;
} Object_ExpSprite;
#endif

#ifdef VERSION_kiosk
extern s32 D_800A1A44;
extern Unk800F6B60 D_800F7620[16];
#define EXPLOSION_BLAST_COUNT D_800A1A44
#define EXPLOSION_BLASTS D_800F7620
#else
extern s32 D_800A11B4_A1DB4;
extern Unk800F6B60 D_800F6B60_B17B0[16];
#define EXPLOSION_BLAST_COUNT D_800A11B4_A1DB4
#define EXPLOSION_BLASTS D_800F6B60_B17B0
#endif
extern s32 explosionNoTypes;
extern ExplosionStruct **explosionTypes;

const char D_800AC3F0[] = "explosion %d out of range\n";

Object *objSetupObject(LevelObjectEntryCommon *, s32);
void partInitTrigger(void *trigger, s32 triggerType, s32 particleType);
void objFreeObject(Object *obj);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);

void explosionAddBlast(f32, f32, f32, f32, f32, f32, s32, s32);

void explosionStart(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4, s32 arg5) {
    ExplosionStruct *temp_a0;

    if (arg0 >= explosionNoTypes) {
        return;
    }
    temp_a0 = explosionTypes[arg0];
    temp_a0->unk0.x = arg1;
    temp_a0->unk0.y = arg2;
    temp_a0->unk0.z = arg3;
    temp_a0->unk50 = arg4;
    temp_a0->unk54 = arg5;
    objSetupObject(temp_a0, 1);
}

s32 objExplosionSetupTriggers(Object *arg0, u8 *arg1, ExplosionStruct *arg2) {
    s32 var_s0;
    s32 var_s1;
    s32 var_s2;
    u8 var_v1;

    arg0->unk70 = arg1;
    var_v1 = arg2->unk30;
    var_s0 = 0;
    if (var_v1 > 0) {
        var_s1 = 0;
        var_s2 = 0;
        do {
            partInitTrigger(arg0->unk70 + var_s1, (*(s16 *) (arg2->unkC + var_s2) >> 8) & 0xFF,
                            *(s16 *) (arg2->unkC + var_s2) & 0xFF);
            var_v1 = arg2->unk30;
            var_s0 += 1;
            var_s1 += 0x24;
            var_s2 += 2;
        } while (var_s0 < var_v1);
    }
    return ((var_v1 * 0x24) + 3) & ~3;
}

void explosionInit(Object *obj, ExplosionStruct *entry) {
    s32 i;
    Object_Explosion *exp;
    ObjectHeader48 light;
    UnkStruct_Arg1 cam;

    exp = (Object_Explosion *) obj->racer;
    exp->unkC = NULL;
    exp->unk8 = 0;
    exp->unk24 = exp->unk30;
    exp->unk0 = 0;
    exp->unk20 = entry;
    exp->unk4 = 0.0;
    obj->segment.unk3C = 0;
    obj->segment.trans.flags |= 0x400;

    if (entry->unk3E == 0) {
        exp->unk4 = entry->unk3E * 0.003051851f;
    }

    i = 0;
    if (entry->unk31 > 0) {
        do {
            exp->unk24[i] = 0;
            i++;
        } while (i < entry->unk31);
    }

    if (entry->unk36 != 0) {
        light.unk0 = 1;
        light.unk1 = 3;
        light.unk2 = 0x21;
        light.unk3 = -1;
        light.unk4 = 0;
        light.unk6 = 0;
        light.unk8 = 0;
        light.unkA = 0;
        light.unk13 = 0xFF;
        light.unkC = entry->unk36;
        light.unkE = entry->unk36;
        light.unk14 = entry->unk38;
        light.unk16 = 0;
        light.unk17 = 0;
        exp->unk8 = addObjectLight(obj, &light);
    }

    if (entry->unk3A != 0) {
        initColourCycle(&exp->colourCycle, entry->unk3C);
        cam.unk0 = 1;
        cam.unk18 = -1;
        cam.unk1 = 0;
        cam.unk2 = 0;
        cam.unk4 = 0;
        cam.unk6 = 0;
        cam.unk8 = 0.0f;
        cam.unkC = 0.0f;
        cam.unk10 = 0.0f;
        cam.unk14 = exp->colourCycle.unk8;
        cam.unk15 = exp->colourCycle.unk9;
        cam.unk16 = exp->colourCycle.unkA;
        cam.unk17 = exp->colourCycle.unkB;
        cam.unk1A = entry->unk3A;
        cam.unk1C = entry->unk3A;
        cam.unk1E = -1;
        exp->unkC = camlightAdd((CamLight_inner *) obj, &cam);
    }

    if (entry->unk4A != 0) {
        if (entry->unk4E != 0) {
            if (entry->unk4C != 0) {
                explosionAddBlast(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                  obj->segment.trans.z_position, (f32) entry->unk4A, (f32) entry->unk4C,
                                  (f32) entry->unk4E / 60.0f, entry->unk50, entry->unk54);
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/explosion/explosionControl.s")

void shockwaveStart(s16 arg0, s16 arg1, s16 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, s16 arg7, u8 arg8) {
    u8 temp;
    LevelObjectEntryShockwave spawn;

    spawn.common.size = sizeof(LevelObjectEntryShockwave);
    spawn.common.objectID = 0x73;
    spawn.unkC = arg3 * 327.67f;
    spawn.unkE = arg4 * 327.67f;
    spawn.unk10 = arg5 * 327.67f;
    spawn.unk12 = arg6 * 327.67f;
    spawn.common.x = arg0;
    spawn.unk18 = arg7;
    temp = arg8;
    spawn.unk1C = temp;
    spawn.common.y = arg1;
    spawn.common.z = arg2;

    objSetupObject(&spawn.common, 1);
}

#pragma GLOBAL_ASM("asm/nonmatchings/explosion/shockwaveInit.s")

#pragma GLOBAL_ASM("asm/nonmatchings/explosion/shockwaveControl.s")

#pragma GLOBAL_ASM("asm/nonmatchings/explosion/objDrawShockWave.s")

void expspriteInit(Object *obj, LevelObjectEntryExpSprite *entry) {
    Object_ExpSprite *exp;

    exp = (Object_ExpSprite *) obj->racer;

    texFreeSprite(obj->sprites[0]);
    obj->sprites[0] = texLoadSprite(entry->spriteId, 0);
    obj->segment.trans.scale = entry->scale * 0.001f;

    exp->x = entry->common.x;
    exp->y = entry->common.y;
    exp->z = entry->common.z;
    exp->alpha = 0;
    exp->timer = 0;
    exp->animFlags = entry->animFlags;
    exp->entry = entry;
    obj->segment.unk3C = 0;

    initColourCycle(&exp->colourCycle1, entry->colourCycle1);
    initColourCycle(&exp->colourCycle2, entry->colourCycle2);
}

void expspriteControl(Object *obj, s32 updateRate) {
    Object_ExpSprite *exp;
    LevelObjectEntryExpSprite *entry;
    TextureSprite *sprite;
    s32 flags;

    flags = 1;
    exp = (Object_ExpSprite *) obj->racer;
    sprite = obj->sprites[0];
    entry = exp->entry;

    if (sprite == NULL) {
        objFreeObject(obj);
        return;
    }

    exp->timer += updateRate;
    if (exp->timer >= entry->lifetime) {
        if (exp->alpha > (updateRate * entry->fadeOutRate)) {
            exp->alpha -= updateRate * entry->fadeOutRate;
        } else {
            objFreeObject(obj);
            return;
        }
    } else if (exp->alpha < 0xFF) {
        u16 temp = exp->alpha + (updateRate * entry->fadeInRate);
        if (temp >= 0x100) {
            temp = 0xFF;
        }
        exp->alpha = temp;
    }

    obj->segment.trans.rotation.z_rotation += updateRate * entry->rotationSpeed;
    obj->segment.opacity = exp->alpha;
    updateColourCycle(&exp->colourCycle1, updateRate);
    updateColourCycle(&exp->colourCycle2, updateRate);
    texAnimateSprite(sprite, &flags, exp->animFlags, &obj->segment.unk28, updateRate);
}

void explosionFlushBlasts(void) {
    Unk800F6B60 *var_v0;
    s32 i;

    var_v0 = EXPLOSION_BLASTS;
    i = 16;
    while (i--) {
        var_v0->unk1C = 0;
        var_v0++;
    }
    EXPLOSION_BLAST_COUNT = 0;
}

void explosionAddBlast(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, s32 arg6, s32 arg7) {
    Unk800F6B60 *var_a0;
    Unk800F6B60 *var_v0;
    s32 i;

    var_v0 = EXPLOSION_BLASTS;
    i = 15;
    if (EXPLOSION_BLAST_COUNT < 16) {
        while (i-- && (var_v0->unk1C != 0)) {
            var_v0++;
        }
        EXPLOSION_BLAST_COUNT += 1;
    } else {
        var_a0 = &EXPLOSION_BLASTS[1];
        while (i--) {
            if (var_a0->unk14 < var_v0->unk14) {
                var_v0 = var_a0;
            }
            var_a0++;
        }
    }

    var_v0->unk0 = arg0;
    var_v0->unk4 = arg1;
    var_v0->unk8 = arg2;
    var_v0->unkC = arg3;
    var_v0->unk10 = 16384.0f / arg3;
    var_v0->unk1C = arg5 * 60.0f;
    var_v0->unk18 = arg4 / var_v0->unk1C;
    var_v0->unk1E = 1;
    var_v0->unk14 = arg4;
    var_v0->unk1F = arg6;
    var_v0->unk20 = arg7;
}

#pragma GLOBAL_ASM("asm/nonmatchings/explosion/explosionHitTick.s")

s32 explosionBlastHit(f32 arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4) {
    Unk800F6B60 *var_v0;
    f32 temp;
    f32 diffX;
    f32 diffY;
    f32 diffZ;
    s32 i;
    s32 var_v1;

    var_v1 = 0;
    if (EXPLOSION_BLAST_COUNT != 0) {
        var_v0 = EXPLOSION_BLASTS;
        i = 16;
        while (i--) {
            if (var_v0->unk1C != 0) {
                diffX = var_v0->unk0 - arg0;
                diffY = var_v0->unk4 - arg1;
                diffZ = var_v0->unk8 - arg2;
                temp = arg3;
                if (arg4 == 0) {
                    temp += var_v0->unkC;
                }
                temp = temp * temp;
                if (((diffX * diffX) + (diffY * diffY) + (diffZ * diffZ)) < temp) {
                    i = 0;
                    var_v1 = 1;
                }
            }
            var_v0++;
        }
    }
    return var_v1;
}

void func_8002A7D8_2B3D8(Unk800F6B60 *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 *arg5, f32 *arg6, f32 *arg7) {
    f32 var_f2;
    f32 temp_f12;
    temp_f12 = (arg2 * arg2) + (arg3 * arg3) + (arg4 * arg4);
    var_f2 = temp_f12;
    if (temp_f12 != 0.0f) {
        var_f2 = 1.0f / sqrtf(temp_f12);
        temp_f12 = Cosf(arg0->unk10 * arg1) * (0.1f * arg0->unk14);
        if (temp_f12 < 1.0f) {
            temp_f12 = 1.0f;
        }
        var_f2 *= temp_f12;
    }
    *arg5 = arg2 * var_f2;
    *arg6 = arg3 * var_f2;
    *arg7 = arg4 * var_f2;
    if (*arg6 >= 0.0f) {
        if (*arg6 < 1.5f) {
            *arg6 = 1.5f;
        }
    } else if (*arg6 > -1.5f) {
        *arg6 = -1.5f;
    }
}

#ifndef VERSION_kiosk
f32 func_8002A954_2B554(Unk800F6B60 *arg0, ObjectHit *arg1, f32 arg2) {
    ObjectHitSphere *var_s0;
    f32 temp_f0;
    f32 temp_f2;
    f32 temp_f14;
    f32 temp_f20;
    f32 var_f22;
    s32 temp_v0;
    s32 var_s2;

    temp_v0 = arg1->unk32;
    var_f22 = arg2;
    if (temp_v0 == 0) {
        var_s2 = 1;
        var_s0 = NULL;
    } else {
        var_s0 = arg1->unk40;
        var_s2 = temp_v0;
    }
    while (var_s2--) {
        if (var_s0 == NULL) {
            temp_f0 = arg1->unkC;
            temp_f2 = arg1->unk10;
            temp_f14 = arg1->unk14;
            temp_f20 = arg1->unk24;
        } else {
            temp_f0 = var_s0->unkC;
            temp_f2 = var_s0->unk10;
            temp_f14 = var_s0->unk14;
            temp_f20 = var_s0->unk24;
            var_s0++;
        }
        temp_f0 -= arg0->unk0;
        temp_f2 -= arg0->unk4;
        temp_f14 -= arg0->unk8;
        temp_f20 = sqrtf((temp_f0 * temp_f0) + (temp_f2 * temp_f2) + (temp_f14 * temp_f14)) - temp_f20;
        if (temp_f20 < var_f22) {
            var_f22 = temp_f20;
        }
    }
    if (var_f22 < 0.0f) {
        var_f22 = 0.0f;
    }
    return var_f22;
}
#else
f32 func_8002A954_2B554(Unk800F6B60 *arg0, ObjectHit *arg1, f32 arg2) {
    ObjectHitSphere *var_s0;
    f32 temp_f0;
    f32 temp_f2;
    f32 temp_f12;
    f32 temp_f14;
    s32 var_s1;

    var_s1 = arg1->unk32;
    var_s0 = arg1->unk40;
    while (var_s1--) {
        temp_f0 = arg0->unk0 - var_s0->unkC;
        temp_f2 = arg0->unk4 - var_s0->unk10;
        temp_f14 = arg0->unk8 - var_s0->unk14;
        temp_f0 = sqrtf((temp_f0 * temp_f0) + (temp_f2 * temp_f2) + (temp_f14 * temp_f14));
        temp_f12 = temp_f0 - var_s0->unk24;
        var_s0++;
        if (temp_f12 < arg2) {
            arg2 = temp_f12;
        }
    }
    if (arg2 < 0.0f) {
        arg2 = 0.0f;
    }
    return arg2;
}
#endif

#ifndef VERSION_kiosk
s32 func_8002AA7C_2B67C(ObjectHit *arg0, s32 arg1) {
    s32 temp_v0;
    s32 var_a3;
    s32 var_t1;
    s32 var_v0;
    ObjectHitSphere *var_a2;

    if (arg1 <= 0) {
        return 0;
    }
    var_v0 = 0;
    if (arg0->unk32 == 0) {
        if (!arg0->unk8_30) {
            if (arg0->unk2F != 0x64) {
                arg1 = (arg0->unk2F * arg1 * 0xA4) >> 0xE;
            }
            var_v0 = arg1;
            arg0->unk2C += arg1;
            arg0->unk6 -= arg1;
        }
    } else {
        var_a2 = arg0->unk40;
        var_a3 = arg1 / arg0->unk32;
        temp_v0 = arg0->unk32;
        while (temp_v0--) {
            if (temp_v0 == 0) {
                var_a3 = arg1;
            }
            if (var_a2->unk30_29 == 0) {
                if (var_a2->unk30_30 == 0) {
                    var_t1 = var_a3;
                    if (var_a2->unk2F != 0x64) {
                        var_t1 = (var_a2->unk2F * var_a3 * 0xA4) >> 0xE;
                    }
                    var_v0 += var_t1;
                    arg0->unk31 = (s32)((u8 *) var_a2 - (u8 *) arg0->unk40) / 52;
                    arg1 -= var_a3;
                    var_a2->unk2C += var_t1;
                    arg0->unk6 -= var_t1;
                }
            }
            var_a2++;
        }
        if (var_v0 != 0) {
            var_v0 += arg1;
            arg0->unk6 -= arg1;
        }
    }
    return var_v0;
}
#else
void func_8002AA7C_2B67C(ObjectHit *arg0, s32 arg1) {
    s32 temp_v0;
    s32 var_a3;
    s16 var_t1;
    s32 var_v0;
    ObjectHitSphere *var_a2;

    var_v0 = 0;
    temp_v0 = arg0->unk32;
    var_a2 = arg0->unk40;
    if (arg0->unk32 != 0) {
        var_a3 = arg1 / arg0->unk32;
    }
    while (temp_v0--) {
        if (temp_v0 == 0) {
            var_a3 = arg1;
        }
        if (var_a2->unk30_29 == 0) {
            if (var_a2->unk30_30 == 0) {
                if (var_a2->unk2F != 0x64) {
                    var_t1 = (var_a2->unk2F * var_a3 * 0xA4) >> 0xE;
                } else {
                    var_t1 = var_a3;
                }
                var_v0 = 1;
                arg0->unk31 = var_a2 - arg0->unk40;
                arg1 -= var_a3;
                var_a2->unk2C += var_t1;
                arg0->unk6 -= var_t1;
            }
        }
        var_a2++;
    }
    if (var_v0 != 0) {
        arg0->unk6 -= arg1;
    }
}
#endif

#pragma GLOBAL_ASM("asm/nonmatchings/explosion/func_8002AC3C_2B83C.s")
