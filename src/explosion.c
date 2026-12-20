#include "camera.h"
#include "camlight.h"
#include "charControl.h"
#include "common.h"
#include "hit.h"
#include "lights.h"
#include "main.h"
#include "math/math.h"
#include "objects.h"
#include "textures.h"

typedef struct ExplosionBlast {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 radius;
    /* 0x10 */ f32 falloffScale;
    /* 0x14 */ f32 damage;
    /* 0x18 */ f32 decay;
    /* 0x1C */ s16 lifetime;
    /* 0x1E */ u8 flags;
    /* 0x1F */ s8 weaponType;
    /* 0x20 */ Object *owner;
} ExplosionBlast;                // size = 0x24

typedef struct Object_Shockwave {
#ifdef VERSION_kiosk
    Triangle triangles[20];
#endif
    Vertex vtx[40];
    TextureHeader *texture;
    f32 innerRadius;
    f32 outerRadius;
    f32 innerGrowth;
    f32 outerGrowth;
    f32 innerAccel;
    f32 outerAccel;
    unkResetColourCycle colourCycle1;
    unkResetColourCycle colourCycle2;
    u32 texFlags;
    s32 texOffset;
    u16 alpha; /* alpha << 8 */
    u16 fadeRate;
    s16 lifetime;
    u8 bufferIndex;  /* double-buffer frame 0/1 */
} Object_Shockwave;

typedef struct LevelObjectEntrySpawn {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 spawnTime;
    /* 0x0C */ u8 pad0C[0x10];
} LevelObjectEntrySpawn; /* size = 0x1C */

typedef struct LevelObjectEntryShockwave {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 xRotation;
    /* fixed-point: real value * 327.67 */
    /* 0x0C */ s16 innerRadius;
    /* 0x0E */ s16 outerRadius;
    /* 0x10 */ s16 innerGrowth;
    /* 0x12 */ s16 outerGrowth;
    /* 0x14 */ s16 innerAccel;
    /* 0x16 */ s16 outerAccel;
    /* 0x18 */ s16 lifetime;
    /* 0x1A */ s16 textureId;
    /* 0x1C */ s16 fadeRate;
    /* 0x1E */ u8 colourCycle1; /* id for initColourCycle */
    /* 0x1F */ u8 colourCycle2; /* id for initColourCycle */
    /* 0x20 */ u8 alpha; /* 0-255; object stores << 8 */
    /* 0x21 */ u8 pad21;
} LevelObjectEntryShockwave; /* size = 0x22 */

typedef struct ExplosionStruct {
    /* 0x00 */ LevelObjectEntryCommon unk0;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ u8 *unkC;
    /* 0x10 */ s16 *unk10;
    /* 0x14 */ s16 *unk14;
    /* 0x18 */ u8 *unk18;
    /* 0x1C */ s16 *unk1C;
    /* 0x20 */ u8 *unk20;
    /* 0x24 */ u8 *unk24;
    /* 0x28 */ LevelObjectEntrySpawn *unk28;
    /* 0x2C */ u8 pad2C[4];
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 unk31;
    /* 0x32 */ u8 unk32;
    /* 0x33 */ u8 pad33;
    /* 0x34 */ s16 unk34;
    /* 0x36 */ s16 unk36;
    /* 0x38 */ s16 unk38;
    /* 0x3A */ s16 unk3A;
    /* 0x3C */ s16 unk3C;
    /* 0x3E */ s16 unk3E[3];
    /* 0x44 */ s16 unk44[3];
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ u8 unk4C;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ s8 unk50;
    /* 0x54 */ s32 unk54;
} ExplosionStruct;

typedef struct ExplosionLight {
    /* 0x00 */ u8 pad0[0x48];
    /* 0x48 */ unkResetColourCycle colourCycle;
} ExplosionLight;

typedef struct Object_Explosion {
    /* 0x00 */ s16 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ ExplosionLight *unk8;       /* addObjectLight */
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
extern u8 D_800A1A40;
extern s32 D_800A1A44;
extern f32 D_800F75D0[20];
extern ExplosionBlast D_800F7620[16];
extern s32 D_800A3B9C;
extern Object *D_800A3BA0;
extern u8 *D_800A3BA4;
extern s32 D_800A3BA8;
#define EXPLOSION_BLAST_COUNT D_800A1A44
#define EXPLOSION_BLASTS D_800F7620
#define SHOCKWAVE_LUT_FLAG D_800A1A40
#define SHOCKWAVE_SINCOS D_800F75D0
#define EXPLOSION_D_333C D_800A3B9C
#define EXPLOSION_D_3340 D_800A3BA0
#define EXPLOSION_D_3344 D_800A3BA4
#define EXPLOSION_D_3348 D_800A3BA8
#else
extern u8 D_800A11B0_A1DB0;
extern s32 D_800A11B4_A1DB4;
extern f32 D_800F6B10_B1760[20];
extern ExplosionBlast D_800F6B60_B17B0[16];
extern Triangle swpolygons[];
extern s32 D_800A333C_A3F3C;
extern Object *D_800A3340_A3F40;
extern u8 *D_800A3344_A3F44;
extern s32 D_800A3348_A3F48;
#define EXPLOSION_BLAST_COUNT D_800A11B4_A1DB4
#define EXPLOSION_BLASTS D_800F6B60_B17B0
#define SHOCKWAVE_LUT_FLAG D_800A11B0_A1DB0
#define SHOCKWAVE_SINCOS D_800F6B10_B1760
#define EXPLOSION_D_333C D_800A333C_A3F3C
#define EXPLOSION_D_3340 D_800A3340_A3F40
#define EXPLOSION_D_3344 D_800A3344_A3F44
#define EXPLOSION_D_3348 D_800A3348_A3F48
#endif
extern s32 explosionNoTypes;
extern ExplosionStruct **explosionTypes;

const char D_800AC3F0[] = "explosion %d out of range\n";

void func_8002A7D8_2B3D8(ExplosionBlast *blast, f32 dist, f32 dx, f32 dy, f32 dz, f32 *outX, f32 *outY, f32 *outZ);
f32 func_8002A954_2B554(ExplosionBlast *blast, ObjectHit *hit, f32 dist);
#ifndef VERSION_kiosk
s32 func_8002AA7C_2B67C(ObjectHit *hit, s32 damage);
#else
void func_8002AA7C_2B67C(ObjectHit *hit, s32 damage);
#endif
s32 func_8002AC3C_2B83C(CamLight_inner *obj, ExplosionBlast *blast, f32 *outDistSq);
void mizarExplosionCallBack(Object *obj, ExplosionBlast *blast, f32 dist);

void partInitTrigger(void *trigger, s32 triggerType, s32 particleType);
void objFreeObject(Object *obj);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void partUpdateTriggers(Object *obj, s32 updateRate);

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
    objSetupObject((LevelObjectEntryCommon *) temp_a0, 1);
}

s32 objExplosionSetupTriggers(Object *arg0, u8 *arg1, ExplosionStruct *arg2) {
    s32 var_s0;
    u8 var_v1;

    arg0->unk70 = arg1;
    var_v1 = arg2->unk30;
    var_s0 = 0;
    for (var_s0 = 0; var_s0 < var_v1; var_s0++) {
        partInitTrigger(arg0->unk70 + var_s0 * 0x24, (((s16 *) arg2->unkC)[var_s0] >> 8) & 0xFF,
                        ((s16 *) arg2->unkC)[var_s0] & 0xFF);
        var_v1 = arg2->unk30;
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
    exp->unk8 = NULL;
    exp->unk24 = exp->unk30;
    exp->unk0 = 0;
    exp->unk20 = entry;
    exp->unk4 = 0.0;
    obj->segment.unk3C = 0;
    obj->segment.trans.flags |= 0x400;

    if (entry->unk3E[0] == 0) {
        exp->unk4 = entry->unk3E[0] * 0.003051851f;
    }

    for (i = 0; i < entry->unk31; i++) {
        exp->unk24[i] = 0;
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
        exp->unk8 = (ExplosionLight *) addObjectLight(obj, &light);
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

void explosionControl(Object *obj, s32 updateRate) {
    s32 hole;
    struct {
        u8 pad[0xA];
        s16 oldTimer;
    } t;
    Object_Explosion *exp;
    ExplosionStruct *entry;
    LevelObjectEntrySpawn *spawn;
    LevelObjectEntryShockwave *shockSpawn;
    CamLight *cam;
    CamLight *cam2;
    unkResetColourCycle *cycle;
    ExplosionLight *light;
    void *light2;
    s32 spawnTime;
    s32 i;

    exp = (Object_Explosion *) obj->racer;
    entry = exp->unk20;
    t.oldTimer = exp->unk0;
    exp->unk0 += updateRate;
    obj->unk84 = 0;

    for (i = 0; i < entry->unk30; i++) {
        if ((exp->unk0 >= entry->unk10[i]) && (exp->unk0 < entry->unk14[i])) {
            obj->unk84 |= 1 << i;
        }
    }

    partUpdateTriggers(obj, updateRate);

    for (i = 0; i < entry->unk31; i++) {
        if ((exp->unk0 >= entry->unk20[i]) && (exp->unk0 < entry->unk1C[i])) {
            if (exp->unk24[i] < updateRate) {
                shockSpawn = &((LevelObjectEntryShockwave *) entry->unk18)[i];
                shockSpawn->common.x = obj->segment.trans.x_position;
                shockSpawn->common.y = obj->segment.trans.y_position;
                shockSpawn->common.z = obj->segment.trans.z_position;
                exp->unk24[i] += (entry->unk24[i] - updateRate);
                objSetupObject(&shockSpawn->common, 1);
            } else {
                exp->unk24[i] -= updateRate;
            }
        }
    }

    for (i = 0, spawn = entry->unk28; i < entry->unk32; i++, spawn++) {
        spawnTime = spawn->spawnTime;
        if ((spawnTime >= t.oldTimer) && (exp->unk0 >= spawnTime)) {
            spawn->common.x = obj->segment.trans.x_position;
            spawn->common.y = obj->segment.trans.y_position;
            spawn->common.z = obj->segment.trans.z_position;
            objSetupObject(&spawn->common, 1);
        }
    }

    for (i = 0; entry->unk3E[i] < exp->unk0 && i < 2; i++) {}

    cam = exp->unkC;
    cycle = &exp->colourCycle;
    exp->unk4 += (f32) updateRate * (f32) entry->unk44[i] * 0.003051851f;
    if (cam != NULL) {
        updateColourCycle(cycle, updateRate);
        if (cycle->unk0 < (cycle->unkC->unk0 - 1)) {
            cam->unk38 = cycle->unk8;
            cam->unk39 = cycle->unk9;
            cam->unk3A = cycle->unkA;
            cam->unk3B = cycle->unkB;
        } else {
            camlightDelete(exp->unkC);
            exp->unkC = NULL;
        }
    }

    if (exp->unk8 != NULL) {
        updateColourCycle(&exp->colourCycle, updateRate);
        light = exp->unk8;
        cycle = &exp->unk8->colourCycle;
        if ((cycle->unk0 + 1) == cycle->unkC->unk0) {
            killLight(light);
            exp->unk8 = NULL;
        }
    }

    if (exp->unk0 >= entry->unk34) {
        camIgnoreShake();
        light2 = exp->unk8;
        if (light2 != NULL) {
            killLight(light2);
        }
        cam2 = exp->unkC;
        if (cam2 != NULL) {
            camlightDelete(cam2);
        }
        objFreeObject(obj);
    } else if (exp->unk4 > 2.0f) {
        camUseShake();
        camScreenShake(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                       1000.0f, (f32) mathRnd(0, (s32) exp->unk4));
    }
}

void shockwaveStart(s16 arg0, s16 arg1, s16 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, s16 arg7, u8 arg8) {
    u8 temp;
    LevelObjectEntryShockwave spawn;

    spawn.common.size = sizeof(LevelObjectEntryShockwave);
    spawn.common.objectID = 0x73;
    spawn.innerRadius = arg3 * 327.67f;
    spawn.outerRadius = arg4 * 327.67f;
    spawn.innerGrowth = arg5 * 327.67f;
    spawn.outerGrowth = arg6 * 327.67f;
    spawn.common.x = arg0;
    spawn.lifetime = arg7;
    temp = arg8;
    spawn.fadeRate = temp;
    spawn.common.y = arg1;
    spawn.common.z = arg2;

    objSetupObject(&spawn.common, 1);
}

void shockwaveInit(Object *obj, LevelObjectEntryShockwave *entry) {
    Object_Shockwave *shock;
#ifndef VERSION_kiosk
    Vertex *vtx;
#endif
    f32 *table;
    f32 temp;
    s32 i;
    s32 angle;

#ifdef VERSION_kiosk
    Triangle *tri;
    s32 u0, u1;
    s32 width, height;
#endif

    if (SHOCKWAVE_LUT_FLAG) {
        table = SHOCKWAVE_SINCOS;
        for (i = 0, angle = 0; i != 10; i++, angle += 0x1999) {
            *table++ = Sinf(angle);
            *table++ = Cosf(angle);
        }
        SHOCKWAVE_LUT_FLAG = 0;
    }
    i = 0;
    shock = (Object_Shockwave *) obj->racer;

#ifndef VERSION_kiosk
    vtx = shock->vtx;
    for (i = 0; i < ARRAY_COUNT(shock->vtx); i++, vtx++) {
        vtx->y = 0;
        vtx->r = 0xFF;
        vtx->g = 0xFF;
        vtx->b = 0xFF;
        vtx->a = 0xFF;
    }
#else
    for (i = 0; i < ARRAY_COUNT(shock->vtx); i++) {
        shock->vtx[i].y = 0;
        shock->vtx[i].r = 0xFF;
        shock->vtx[i].g = 0xFF;
        shock->vtx[i].b = 0xFF;
        shock->vtx[i].a = 0xFF;
    }
#endif

    obj->segment.trans.rotation.x_rotation = entry->xRotation;
    shock->outerRadius = entry->outerRadius * 0.003051851f;
    shock->innerRadius = entry->innerRadius * 0.003051851f;
    shock->innerGrowth = entry->innerGrowth * 0.003051851f;
    shock->outerGrowth = entry->outerGrowth * 0.003051851f;
    shock->innerAccel = entry->innerAccel * 0.003051851f;
    shock->outerAccel = entry->outerAccel * 0.003051851f;
    shock->lifetime = entry->lifetime;
    shock->fadeRate = *(u16 *) &entry->fadeRate;
    shock->texture = texLoadTexture(entry->textureId);
    shock->bufferIndex = 0;
    shock->alpha = entry->alpha << 8;
    shock->texFlags = 0;
    shock->texOffset = 0;
#ifdef VERSION_kiosk
    width = shock->texture->width;
    height = shock->texture->height;
    width = (s16) ((width - 1) << 5);
    angle = (s16) ((height - 1) << 5);
    tri = shock->triangles;
    height = (s16) angle;
    u0 = 0;
    u1 = (s16) width;

    for (i = 0; i != 18; i += 2) {
        tri[0].uv0.u = u0;
        tri[0].vi0 = i;
        tri[0].vi1 = i + 3;
        tri[0].vi2 = i + 1;
        tri[0].uv0.v = height;
        tri[0].uv1.v = 0;
        tri[0].uv2.v = 0;
        tri[0].flags = BACKFACE_DRAW;

        tri[1].uv0.u = u0;
        tri[1].uv1.u = u1;
        tri[1].vi0 = i;
        tri[1].vi1 = i + 2;
        tri[1].vi2 = i + 3;
        tri[1].uv0.v = height;
        tri[1].uv1.v = height;
        tri[1].uv2.v = 0;
        tri[1].flags = BACKFACE_DRAW;

        tri += 2;
        angle = (s16) u0;
        u0 = (s16) u1;
        u1 = (s16) angle;
    }

    tri[0].vi0 = i;
    tri[0].vi1 = 1;
    tri[0].vi2 = i + 1;
    tri[0].uv0.u = 0;
    tri[0].uv0.v = height;
    tri[0].uv1.v = 0;
    tri[0].uv2.v = 0;
    tri[0].flags = BACKFACE_DRAW;

    tri++;
    tri[0].vi0 = i;
    tri[0].vi1 = 0;
    tri[0].vi2 = 1;
    tri[0].uv0.u = 0;
    tri[0].uv0.v = height;
    tri[0].uv1.u = width;
    tri[0].uv1.v = height;
    tri[0].uv2.v = 0;
    tri[0].flags = BACKFACE_DRAW;

    initColourCycle(&shock->colourCycle1, entry->colourCycle1);
    initColourCycle(&shock->colourCycle2, entry->colourCycle2);
    obj->segment.unk3C = 0;
#else
    initColourCycle(&shock->colourCycle1, entry->colourCycle1);
    initColourCycle(&shock->colourCycle2, entry->colourCycle2);
    obj->segment.unk3C = 0;
#endif
}

void shockwaveControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 fade;
    s32 width;
    Object_Shockwave *shock;
    f32 delta;
    Triangle *tri;
    Vertex *vtx_outer;
    Vertex *vtx_inner;
    f32 *table;
    f32 inner;
    s16 hi;
    s16 lo;

    shock = (Object_Shockwave *) obj->racer;

    shock->innerRadius += shock->innerGrowth * (f32) updateRate;
    shock->outerRadius += shock->outerGrowth * (f32) updateRate;

    for (i = 0; i < updateRate; i++) {
        shock->innerGrowth *= shock->innerAccel;
        shock->outerGrowth *= shock->outerAccel;
    }

    if (shock->lifetime > 0) {
        shock->lifetime -= updateRate;
    } else {
        fade = shock->fadeRate * updateRate;
        if (fade < shock->alpha) {
            shock->alpha -= fade;
        } else {
            objFreeObject(obj);
            return;
        }
    }

    updateColourCycle(&shock->colourCycle1, updateRate);
    updateColourCycle(&shock->colourCycle2, updateRate);

    vtx_outer = &shock->vtx[shock->bufferIndex * 20];
    vtx_inner = vtx_outer + 1;
    table = SHOCKWAVE_SINCOS;

    inner = shock->innerRadius;
    if (inner < 0.0f) {
        inner = 0.0f;
    }

    for (i = 0; i < 10; i++) {
        table += 2;
        vtx_inner[0].x = table[-2] * inner;
        vtx_outer[0].x = table[-2] * shock->outerRadius;
        vtx_inner[0].z = table[-1] * inner;
        vtx_outer[0].z = table[-1] * shock->outerRadius;

        vtx_inner += 2;
        vtx_outer += 2;
    }

    width = shock->texture->width - 1;
    delta = (shock->innerRadius / shock->outerRadius);
    delta *= (f32) (width * 8);
    hi = ((f32) (width * 0x10)) + delta;
    lo = ((f32) (width * 0x10)) - delta;

#ifdef VERSION_kiosk
    tri = shock->triangles;
#else
    tri = swpolygons;
#endif
    for (i = 0; i != 10; i++) {
        fade = hi;
        tri[0].uv1.u = fade;
        tri[0].uv2.u = lo;
        tri++;
        tri[0].uv2.u = fade;
        tri++;
        width = (s16) fade;
        hi = (s16) lo;
        lo = width;
    }

    texAnimateTexture(shock->texture, &shock->texFlags, &shock->texOffset, updateRate);
    shock->bufferIndex ^= 1;
}

void objDrawShockWave(Gfx **dList, Mtx **mtx, Object *obj) {
    Gfx *gfx;
    Mtx *m;
    Object_Shockwave *shock;
    u32 prim; /* unused, needed for stack */

    gfx = *dList;
    m = *mtx;

    gDPPipeSync(gfx++);

    if (obj->segment.trans.rotation.x_rotation != 0) {
        obj->segment.trans.rotation.y_rotation = -camGetPtr()->trans.rotation.y_rotation;
    }

    shock = (Object_Shockwave *) obj->racer;

    if (shock->texture->flags & 0x40) {
        gDPSetEnvColor(gfx++, shock->colourCycle1.unk8, shock->colourCycle1.unk9, shock->colourCycle1.unkA,
                       shock->texOffset & 0xFF);
    } else {
        gDPSetEnvColor(gfx++, shock->colourCycle1.unk8, shock->colourCycle1.unk9, shock->colourCycle1.unkA, 0xFF);
    }

    gDPSetPrimColor(gfx++, 0, 0, shock->colourCycle2.unk8, shock->colourCycle2.unk9, shock->colourCycle2.unkA,
                shock->alpha >> 8);

    camPushModelMtx(&gfx, &m, &obj->segment.trans, 1.0f, 0.0f);
    texDPTextureX(&gfx, shock->texture, 0x20E, shock->texOffset << 8);

    gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(&shock->vtx[shock->bufferIndex * 20]), 20, 0);
#ifdef VERSION_kiosk
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(shock->triangles), 16, 1);
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(&shock->triangles[16]), 4, 1);
#else
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(swpolygons), 16, 1);
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(&swpolygons[16]), 4, 1);
#endif
    camPopModelMtx(&gfx);

    gDPSetEnvColor(gfx++, 255, 255, 255, 255);
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);

    *dList = gfx;
    *mtx = m;
}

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
    ExplosionBlast *var_v0;
    s32 i;

    var_v0 = EXPLOSION_BLASTS;
    i = ARRAY_COUNT(EXPLOSION_BLASTS);
    while (i--) {
        var_v0->lifetime = 0;
        var_v0++;
    }
    EXPLOSION_BLAST_COUNT = 0;
}

void explosionAddBlast(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, s32 arg6, s32 arg7) {
    ExplosionBlast *var_a0;
    ExplosionBlast *var_v0;
    s32 i;

    var_v0 = EXPLOSION_BLASTS;
    i = ARRAY_COUNT(EXPLOSION_BLASTS) - 1;
    if (EXPLOSION_BLAST_COUNT < ARRAY_COUNT(EXPLOSION_BLASTS)) {
        while (i-- && (var_v0->lifetime != 0)) {
            var_v0++;
        }
        EXPLOSION_BLAST_COUNT += 1;
    } else {
        var_a0 = &EXPLOSION_BLASTS[1];
        while (i--) {
            if (var_a0->damage < var_v0->damage) {
                var_v0 = var_a0;
            }
            var_a0++;
        }
    }

    var_v0->x = arg0;
    var_v0->y = arg1;
    var_v0->z = arg2;
    var_v0->radius = arg3;
    var_v0->falloffScale = 16384.0f / arg3;
    var_v0->lifetime = arg5 * 60.0f;
    var_v0->decay = arg4 / var_v0->lifetime;
    var_v0->flags = 1;
    var_v0->damage = arg4;
    var_v0->weaponType = arg6;
    var_v0->owner = arg7;
}

void explosionHitTick(s32 updateRate) {
    f32 temp_f20;
    s32 sp100;
    s32 spFC;
    ExplosionBlast *var_s1;
#ifdef VERSION_kiosk
    s32 var_s7;
#endif
    s32 var_s5;
#ifndef VERSION_kiosk
    s32 var_v1;
#endif
    f32 var_f24;
    f32 var_f22;
    f32 var_f26;
    f32 spE0;
    f32 spDC;
    f32 spD8;
    f32 spD4;
    f32 var_f28;
#ifndef VERSION_kiosk
    f32 spCC;
    ControlPlayer *temp_s0;
#endif
    f32 var_f30;
    Object_Racer *racer;
#ifdef VERSION_kiosk
    s32 var_v1;
#endif
    f32 spBC;
    Vec3f *var_fp;
    Object *temp_s2;
    ObjectHit *temp_s3;
    u8 *var_s4;
#ifndef VERSION_kiosk
    s32 var_s7;
#else
    /* kiosk matches only if 1 is assigned
    to a variable before the Cosf call */
    s32 flag;
#endif
    Object **spA4;
    f32 temp_f0;
    Object_Racer *var_s6;
    s16 temp_v0_2;

    if (EXPLOSION_BLAST_COUNT > 0) {
        spA4 = objGetObjList(&sp100, &spFC);
        spBC = (f32) updateRate;
        EXPLOSION_D_333C = 4;
        EXPLOSION_D_3348 = 1;
        EXPLOSION_D_3340 = NULL;
        EXPLOSION_D_3344 = NULL;
        while (sp100 < spFC) {
            temp_s2 = spA4[sp100];
            sp100 += 1;
            temp_s3 = temp_s2->unk4C;
            if (temp_s2->segment.header->unk14 & 0x2000) {
                EXPLOSION_D_3340 = temp_s2;
                EXPLOSION_D_3344 = &temp_s2->segment.header->pad0[4];
                EXPLOSION_D_3348 = 1;
                var_s7 = -1U;
                var_s4 = NULL;
                switch (temp_s2->behaviorId) { /* switch 1; irregular */
                    case 0xA6:                 /* switch 1 */
                    case 0xA7:                 /* switch 1 */
                        if (temp_s3 != NULL) {
                            var_f28 = temp_s3->unk24;
                            var_fp = &temp_s2->segment.trans.position;
                            var_s7 = 1;
                        }
                        break;
                    case 0x14: /* switch 1 */
                        var_s6 = temp_s2->racer;
                        if (var_s6 != NULL) {
                            var_f28 = var_s6->unk4f;
                            var_fp = &temp_s2->segment.trans.position;
                            var_s7 = 1;
                        }
                        break;
                    case 0x1:  /* switch 1 */
                    case 0x18: /* switch 1 */
                        if (temp_s3 != NULL) {
                            var_f28 = temp_s3->unk24;
#ifndef VERSION_kiosk
                            spCC = temp_s3->unk28;
#else
                            var_f30 = temp_s3->unk28;
#endif
                            var_s7 = temp_s3->pad30;
                            var_fp = (Vec3f *) &temp_s3->unkC;
                        }
                        break;
                    case 0x4E: /* switch 1 */
                    case 0x5B: /* switch 1 */
                    case 0x74: /* switch 1 */
                    case 0x84: /* switch 1 */
                        var_s7 = 0xFF;
                        break;
                    case 0x6C: /* switch 1 */
                        var_f28 = temp_s3->unk24;
#ifndef VERSION_kiosk
                        spCC = temp_s3->unk28;
#else
                        var_f30 = temp_s3->unk28;
#endif
                        var_s7 = temp_s3->pad30;
                        var_fp = (Vec3f *) &temp_s3->unkC;
                        break;
                    default: /* switch 1 */
                        var_s4 = temp_s2->unk7C;
                        if (var_s4 != NULL) {
                            var_f28 = 0;
                            var_fp = &temp_s2->segment.trans.position;
                            var_s7 = 1;
                        }
                        break;
                }
                if (var_s7 != -1U) {
                    var_s1 = EXPLOSION_BLASTS;
                    for (var_s5 = ARRAY_COUNT(EXPLOSION_BLASTS); var_s5--;) {
                        if ((var_s1->lifetime > 0) && ((var_s4 == NULL) || (var_s1->flags & 1))) {
                            if (var_s7 == 0xFF) {
                                var_f28 = 0;
                                var_v1 = func_8002AC3C_2B83C((CamLight_inner *) temp_s2, var_s1, &spD4);
                            } else {
                                var_f24 = var_fp->f[0] - var_s1->x;
                                var_f22 = var_fp->f[1] - var_s1->y;
                                var_v1 = 0;
                                var_f26 = var_fp->f[2] - var_s1->z;
                                temp_f0 = var_s1->radius + var_f28;
#ifndef VERSION_kiosk
                                if (var_s7 == 2) {
                                    var_f30 = var_s1->radius + spCC;
                                }
#endif
                                temp_f0 *= temp_f0;
                                spD4 = SQ(var_f24) + SQ(var_f26);
                                if (spD4 < temp_f0) {
                                    spD4 += SQ(var_f22);
#ifndef VERSION_kiosk
                                    if (var_s7 != 2) {
#else
                                    if (var_s7 == 1) {
#endif
                                        if (spD4 < temp_f0) {
                                            var_v1 = 1;
                                        }
                                    } else if ((-var_f30 < var_f22) && (var_f22 < var_f30)) {
                                        var_v1 = 1;
                                    }
                                }
                            }
                            if (var_v1 != 0) {
                                if (temp_s3 != NULL) {
                                    temp_s3->unk3C = 0;
                                }
                                spD4 = sqrtf(spD4) - var_f28;
                                if (spD4 < 0.0f) {
                                    spD4 = 0.0f;
                                }
                                temp_f20 = var_s1->damage * spBC;
                                switch (temp_s2->behaviorId) { /* switch 2; irregular */
                                    case 0xA6:                 /* switch 2 */
                                    case 0xA7:                 /* switch 2 */
                                        temp_f20 *= Cosf((s32) (var_s1->falloffScale * spD4));
                                        temp_s3->unk6 -= (s32) temp_f20;
                                        break;
                                    case 0x14: /* switch 2 */
                                        temp_f20 *= Cosf((s32) (var_s1->falloffScale * spD4));
                                        var_s6->animPathId[1] -= (s32) temp_f20;
                                        if (var_s6->animPathId[1] < 0) {
                                            var_s6->animPathId[1] = 0;
                                        }
                                        break;
                                    case 0x1: /* switch 2 */
                                        spD4 = func_8002A954_2B554(var_s1, temp_s3, spD4);
                                        temp_f20 *= Cosf((s32) (var_s1->falloffScale * spD4));
                                        if (temp_s3->unk6 >= 0x100) {
#ifndef VERSION_kiosk
                                            temp_s0 = (ControlPlayer *) temp_s2->racer;
                                            temp_s0->unk536 += func_8002AA7C_2B67C(temp_s3, (s32) temp_f20);
#else
                                            func_8002AA7C_2B67C(temp_s3, (s32) temp_f20);
#endif
                                            if (temp_s3->unk6 < 0x100) {
                                                if (var_s1->owner != 0) {
                                                    hitPlayerKilledPlayer(var_s1->owner, temp_s2);
                                                }
                                            }
                                        }
                                        break;
                                    case 0x18: /* switch 2 */
                                        spD4 = func_8002A954_2B554(var_s1, temp_s3, spD4);
                                        temp_f20 *= Cosf((s32) (var_s1->falloffScale * spD4));
                                        temp_v0_2 = mathDiffAngle(temp_s2->segment.trans.rotation.s[0],
                                                                  Arctanf(var_f24, var_f26));
                                        temp_s3->unk8_29 = (temp_v0_2 >= 0x4000) || (temp_v0_2 < -0x3FFF);
                                        temp_v0_2 = temp_s3->unk6;
                                        func_8002AA7C_2B67C(temp_s3, (s32) temp_f20);
                                        if (temp_s3->unk6 <= 0) {
                                            racer = temp_s2->racer;
                                            if ((var_s1->weaponType != 0x64) && (temp_v0_2 > 0) && !(racer->bit3)) {
                                                mainIncreaseWeaponKills(var_s1->weaponType);
                                            }
                                        }
                                        break;
                                    case 0x4E: /* switch 2 */
                                    case 0x74: /* switch 2 */
                                        if (temp_s2->unk5C != NULL) {
#ifdef VERSION_kiosk
                                            flag = 1;
#endif
                                            temp_f20 *= Cosf((s32) (var_s1->falloffScale * spD4));
#ifndef VERSION_kiosk
                                            temp_s2->unk5C->unk12A = 1;
#else
                                            temp_s2->unk5C->unk12A = flag;
#endif
                                            temp_s2->unk5C->unk130 = (s16) (temp_s2->unk5C->unk130 + (s32) temp_f20);
                                        }
                                        break;
                                    case 0x5B: /* switch 2 */
                                    case 0x84: /* switch 2 */
                                        temp_f20 *= Cosf((s32) (var_s1->falloffScale * spD4));
                                        temp_s2->unk88 = (s32) (temp_s2->unk88 + (s32) temp_f20);
                                        break;
                                    case 0x6C: /* switch 2 */
                                        mizarExplosionCallBack(temp_s2, var_s1, temp_f20);
                                        break;
                                    default: /* switch 2 */
                                        if (var_s4 != NULL) {
                                            func_8002A7D8_2B3D8(var_s1, spD4, var_f24, var_f22, var_f26, &spE0, &spDC,
                                                                &spD8);
                                            temp_s2->segment.x_velocity = (f32) (temp_s2->segment.x_velocity + spE0);
                                            temp_s2->segment.y_velocity = (f32) (temp_s2->segment.y_velocity + spDC);
                                            temp_s2->segment.z_velocity = (f32) (temp_s2->segment.z_velocity + spD8);
                                            *var_s4 &= 0xFFFD;
                                        }
                                        break;
                                }
                            }
                            var_s1++;
                        }
                    }
                }
                EXPLOSION_D_3348 = 4;
            }
        }
        var_s1 = EXPLOSION_BLASTS;
         for (var_s5 = ARRAY_COUNT(EXPLOSION_BLASTS); var_s5--; var_s1++) {
            if (var_s1->lifetime != 0) {
                var_s1->lifetime = (s16) (var_s1->lifetime - updateRate);
                var_s1->flags = (u8) (var_s1->flags & ~1);
                if (var_s1->lifetime <= 0) {
                    var_s1->lifetime = 0;
                    EXPLOSION_BLAST_COUNT--;
                } else {
                    var_s1->damage = (f32) (var_s1->damage - (var_s1->decay * spBC));
                }
            }
        }
    }
}

s32 explosionBlastHit(f32 arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4) {
    ExplosionBlast *var_v0;
    f32 temp;
    f32 diffX;
    f32 diffY;
    f32 diffZ;
    s32 i;
    s32 var_v1;

    var_v1 = 0;
    if (EXPLOSION_BLAST_COUNT != 0) {
        var_v0 = EXPLOSION_BLASTS;
        i = ARRAY_COUNT(EXPLOSION_BLASTS);
        while (i--) {
            if (var_v0->lifetime != 0) {
                diffX = var_v0->x - arg0;
                diffY = var_v0->y - arg1;
                diffZ = var_v0->z - arg2;
                temp = arg3;
                if (arg4 == 0) {
                    temp += var_v0->radius;
                }
                temp = SQ(temp);
                if ((SQ(diffX) + SQ(diffY) + SQ(diffZ)) < temp) {
                    i = 0;
                    var_v1 = 1;
                }
            }
            var_v0++;
        }
    }
    return var_v1;
}

void func_8002A7D8_2B3D8(ExplosionBlast *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 *arg5, f32 *arg6,
                         f32 *arg7) {
    f32 var_f2;
    f32 temp_f12;
    temp_f12 = SQ(arg2) + SQ(arg3) + SQ(arg4);
    var_f2 = temp_f12;
    if (temp_f12 != 0.0f) {
        var_f2 = 1.0f / sqrtf(temp_f12);
        temp_f12 = Cosf(arg0->falloffScale * arg1) * (0.1f * arg0->damage);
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
f32 func_8002A954_2B554(ExplosionBlast *arg0, ObjectHit *arg1, f32 arg2) {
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
        temp_f0 -= arg0->x;
        temp_f2 -= arg0->y;
        temp_f14 -= arg0->z;
        temp_f20 = sqrtf(SQ(temp_f0) + SQ(temp_f2) + SQ(temp_f14)) - temp_f20;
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
f32 func_8002A954_2B554(ExplosionBlast *arg0, ObjectHit *arg1, f32 arg2) {
    ObjectHitSphere *var_s0;
    f32 temp_f0;
    f32 temp_f2;
    f32 temp_f12;
    f32 temp_f14;
    s32 var_s1;

    var_s1 = arg1->unk32;
    var_s0 = arg1->unk40;
    while (var_s1--) {
        temp_f0 = arg0->x - var_s0->unkC;
        temp_f2 = arg0->y - var_s0->unk10;
        temp_f14 = arg0->z - var_s0->unk14;
        temp_f0 = sqrtf(SQ(temp_f0) + SQ(temp_f2) + SQ(temp_f14));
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
                    arg0->unk31 = (s32) ((u8 *) var_a2 - (u8 *) arg0->unk40) / 52;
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

s32 func_8002AC3C_2B83C(CamLight_inner *arg0, ExplosionBlast *arg1, f32 *arg2) {
    struct {
        s32 hole;
        s32 v1;
    } flag;
    f32 sp54;
    f32 sp50;
    void *sp24;
    f32 temp_f0;
    f32 temp_f2;
    f32 temp_f12;
    f32 temp_f14;
    f32 temp_f16;
    f32 temp_f18;
    f32 temp_sin;
    f32 var_f20;
    s32 var_v0;
    CamLight_inner1 *temp_t0;
    Unk8002AC3CBbox *temp_v0;

    temp_t0 = arg0->unk6C[arg0->unk3A];
    if (temp_t0 == NULL) {
        return 0;
    }
    temp_f18 = arg0->unk8;
    flag.v1 = 0;
    temp_sin = Sinf(-arg0->unk0.x);
    temp_v0 = &temp_t0->bbox;
    temp_f0 = Cosf(-arg0->unk0.x);
    var_f20 = arg1->x - arg0->unkC;
    temp_f14 = arg1->z - arg0->unk14;
    temp_f16 = (var_f20 * temp_f0) + (temp_f14 * temp_sin);
    sp54 = arg1->y - arg0->unk10;
    sp50 = (temp_f14 * temp_f0) - (var_f20 * temp_sin);
    var_f20 = 0.0f;
    temp_f2 = (f32) temp_v0->unk0 * temp_f18;
    temp_f12 = (f32) temp_v0->unk6 * temp_f18;
    if (temp_f16 < temp_f2) {
        var_f20 = temp_f2 - temp_f16;
        flag.v1 = 1;
    } else if (temp_f12 < temp_f16) {
        var_f20 = temp_f16 - temp_f12;
        flag.v1 = 1;
    }
    temp_f16 = 0.0f;
    temp_f2 = (f32) temp_v0->unk2 * temp_f18;
    temp_f12 = (f32) temp_v0->unk8 * temp_f18;
    if (sp54 < temp_f2) {
        temp_f16 = temp_f2 - sp54;
        flag.v1 = 1;
    } else if (temp_f12 < sp54) {
        temp_f16 = sp54 - temp_f12;
        flag.v1 = 1;
    }
    temp_f14 = 0.0f;
    temp_f2 = (f32) temp_v0->unk4 * temp_f18;
    temp_f12 = (f32) temp_v0->unkA * temp_f18;
    if (sp50 < temp_f2) {
        temp_f14 = temp_f2 - sp50;
        flag.v1 = 1;
    } else if (temp_f12 < sp50) {
        temp_f14 = sp50 - temp_f12;
        flag.v1 = 1;
    }
    if (flag.v1 == 0) {
        *arg2 = 0.0f;
        return 1;
    }
    var_v0 = 0;
    temp_f0 = SQ(var_f20) + SQ(temp_f16) + SQ(temp_f14);
    *arg2 = temp_f0;
    temp_f12 = SQ(arg1->radius);
    if (temp_f0 < temp_f12) {
        return 1;
    }
    return var_v0;
}
