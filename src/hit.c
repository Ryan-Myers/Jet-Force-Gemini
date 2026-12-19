#include "common.h"
#include "hit.h"
#include "level.h"
#include "memory.h"

#ifdef VERSION_kiosk
const char D_800AFDB0[] = "fragment killed squaddie\n";

extern s32 D_801054B0;
extern Object **D_801054B4;
extern MemoryPoolSlot *D_801054B8;
extern MemoryPoolSlot *D_801054BC;

extern MemoryPoolSlot *D_801054C4;
extern MemoryPoolSlot *D_801054C8;
extern MemoryPoolSlot *D_801054CC;
extern MemoryPoolSlot *D_801054D0;

#define HIT_D_47F8 D_801054C8
#define HIT_D_47FC D_801054CC
// #define HIT_D_4808 D_801054D8
// #define HIT_D_4C68 D_80105938
// #define HIT_D_4CA4 D_80105974
// #define HIT_D_4DF8 D_80105AC8
#define HIT_EDGE_BUFFER D_801054D0
// #define HIT_EDGE_COUNT D_801054D4
#define HIT_MODEL_COUNT D_801054B0
#define HIT_MODELS D_801054B4
// #define HIT_POLY_COUNT D_801054C0
#define HIT_POLYS D_801054C4
#define HIT_COLLIDE_OBJS D_801054B8
#define HIT_VECTOR_OBJS D_801054BC
#else
extern s32 D_801047E0_B1750;
extern Object **D_801047E4_B1754;
extern MemoryPoolSlot *D_801047E8_B1758;
extern MemoryPoolSlot *D_801047EC_B175C;

extern MemoryPoolSlot *D_801047F4_B1764;
extern MemoryPoolSlot *D_801047F8_B1768;
extern MemoryPoolSlot *D_801047FC_B176C;
extern MemoryPoolSlot *D_80104800_B1770;

#define HIT_D_47F8 D_801047F8_B1768
#define HIT_D_47FC D_801047FC_B176C
// #define HIT_D_4808 D_80104808_B1778
// #define HIT_D_4C68 D_80104C68_B1BD8
// #define HIT_D_4CA4 D_80104CA4_B1C14
// #define HIT_D_4DF8 D_80104DF8_B1D68
#define HIT_EDGE_BUFFER D_80104800_B1770
// #define HIT_EDGE_COUNT D_80104804_B1774
#define HIT_MODEL_COUNT D_801047E0_B1750
#define HIT_MODELS D_801047E4_B1754
// #define HIT_POLY_COUNT D_801047F0_B1760
#define HIT_POLYS D_801047F4_B1764
#define HIT_COLLIDE_OBJS D_801047E8_B1758
#define HIT_VECTOR_OBJS D_801047EC_B175C
#endif

void func_8007E5EC_7F1EC(Object *, s32);
void func_8007E794_7F394(Object *);

void hitInit(void) {
    HIT_MODELS = (Object **) mmAlloc(0x140, COLOUR_TAG_BLUE);
    HIT_COLLIDE_OBJS = mmAlloc(0x400, COLOUR_TAG_BLUE);
    HIT_VECTOR_OBJS = mmAlloc(0x400, COLOUR_TAG_BLUE);
}

void hitReset(void) {
    LevelHeader *sp1C;

    HIT_MODEL_COUNT = 0;
    sp1C = levelGetLevel();
    HIT_EDGE_BUFFER = mmAlloc(sp1C->unkF0 * 0x30, COLOUR_TAG_BLUE);
    HIT_POLYS = mmAlloc(sp1C->unkEE * 4, COLOUR_TAG_BLUE);
    HIT_D_47F8 = mmAlloc(sp1C->unkEE * 2, COLOUR_TAG_BLUE);
    HIT_D_47FC = mmAlloc(sp1C->unkEE * 2, COLOUR_TAG_BLUE);
}

void hitFree(void) {
    mmFree(HIT_EDGE_BUFFER);
    mmFree(HIT_POLYS);
    mmFree(HIT_D_47F8);
    mmFree(HIT_D_47FC);
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitInitObjectHit.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007A018_7AC18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007A324_7AF24.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitUpdate.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitsCheckLineOfSight.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitVectorHitCheck.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPlayerAimCheck.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitVectorCheck.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007CCF0_7D8F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007CF28_7DB28.s")

s32 func_8007D0B4_7DCB4(ObjectHit *arg0, ObjectHit *arg1) {
    f32 x;
    f32 y;
    f32 z;
    f32 r;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 radius;
    s32 i;
    ObjectHitSphere *sphere;

    i = arg1->unk32;
    sphere = arg1->unk40;
    x = arg0->unkC;
    y = arg0->unk10;
    z = arg0->unk14;
    radius = arg0->unk24;

    for (; i--; sphere++) {
        dx = sphere->unkC - x;
        dy = sphere->unk10 - y;
        dz = sphere->unk14 - z;
        r = sphere->unk24 + radius;
        r *= r;
        if ((SQ(dx) + SQ(dy) + SQ(dz)) < r) {
            return 1;
        }
    }

    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007D168_7DD68.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007DE98_7EA98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPlayer.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPlayerKilledPlayer.s")

Object **hitGetHitModels(s32 *count) {
    *count = HIT_MODEL_COUNT;
    return HIT_MODELS;
}

void hitModelInit(Object *obj) {
    s8 temp_v1;
    Object5C *temp_v0;

    temp_v0 = obj->unk5C;
    temp_v1 = obj->segment.header->unk71;
    if (temp_v1 >= 0) {
        temp_v0->unk133 = temp_v1;
    } else {
        temp_v0->unk133 = (s8) obj->segment.unk3A;
    }
    func_8007E5EC_7F1EC(obj, 1);
    func_8007E5EC_7F1EC(obj, 1);
    func_8007E794_7F394(obj);
}

void hitModelsTick(void) {
    s32 i;
    Object *obj;
    Object5C *model;
    s8 index;

    for (i = 0; i < HIT_MODEL_COUNT; i++) {
        obj = HIT_MODELS[i];
        model = obj->unk5C;
        index = obj->segment.header->unk71;
        if (index >= 0) {
            model->unk133 = index;
        } else {
            model->unk133 = (s8) obj->segment.unk3A;
        }
        func_8007E5EC_7F1EC(obj, 0);
        if (model->unk12C != 0) {
            func_8007E794_7F394(obj);
        }
        model->unk12E = 0;
        model->unk132 = 0;
        model->unk130 = 0;
        model->unk12A = 0;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007E5EC_7F1EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007E794_7F394.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitTransformBox.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitMakePolylist.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPolyPlaneTest.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPolyEdgeTest.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPolyEdgeBuffer.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitNearestIntersection.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitGetLedgeCrossed.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitGetAdjacentLedge.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitCrateCheck.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitSquashCheck.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitGetHeights.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitGetModCompareMask.s")

void hitGetInelasticVelocity(Object *objA, Object *objB, f32 *outX, f32 *outY, f32 *outZ) {
    f32 massA;
    f32 massB;
    f32 totalMass;
    f32 weightA;
    f32 weightB;

    if ((objA != NULL) && (objB != NULL)) {
        massA = objA->unk4C->mass;
        massB = objB->unk4C->mass;
        if (massA <= 0.0f) {
            if (massB <= 0.0f) {
                weightA = 0.5f;
                weightB = 0.5f;
            } else {
                weightA = 1.0f;
                weightB = 0.0f;
            }
        } else if (massB <= 0.0f) {
            weightA = 0.0f;
            weightB = 1.0f;
        } else {
            totalMass = massA + massB;
            weightA = massA / totalMass;
            weightB = massB / totalMass;
        }
        *outX = (objA->segment.x_velocity * weightA) + (objB->segment.x_velocity * weightB);
        *outY = (objA->segment.y_velocity * weightA) + (objB->segment.y_velocity * weightB);
        *outZ = (objA->segment.z_velocity * weightA) + (objB->segment.z_velocity * weightB);
        return;
    }
    if ((objA == NULL) && (objB == NULL)) {
        *outX = 0.0f;
        *outY = 0.0f;
        *outZ = 0.0f;
        return;
    }
    if (objA == NULL) {
        *outX = objB->segment.x_velocity;
        *outY = objB->segment.y_velocity;
        *outZ = objB->segment.z_velocity;
        return;
    }
    *outX = objA->segment.x_velocity;
    *outY = objA->segment.y_velocity;
    *outZ = objA->segment.z_velocity;
}
