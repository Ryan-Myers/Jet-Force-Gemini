#include "hit.h"
#include "charControl.h"
#include "common.h"
#include "level.h"
#include "math/math.h"
#include "memory.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "track.h"

#ifdef VERSION_kiosk
const char D_800AFDB0[] = "fragment killed squaddie\n";

extern s32 D_801054B0;
extern Object **D_801054B4;
extern MemoryPoolSlot *D_801054B8;
extern Object **D_801054BC;

extern MemoryPoolSlot *D_801054C4;
extern MemoryPoolSlot *D_801054C8;
extern MemoryPoolSlot *D_801054CC;
extern MemoryPoolSlot *D_801054D0;

#define HIT_D_47F8 D_801054C8
#define HIT_D_47FC D_801054CC
#define HIT_EDGE_BUFFER D_801054D0
#define HIT_MODEL_COUNT D_801054B0
#define HIT_MODELS D_801054B4
#define HIT_POLYS D_801054C4
#define HIT_COLLIDE_OBJS D_801054B8
#define HIT_VECTOR_OBJS D_801054BC
#else
extern s32 D_801047E0_B1750;
extern Object **D_801047E4_B1754;
extern MemoryPoolSlot *D_801047E8_B1758;
extern Object **D_801047EC_B175C;

extern MemoryPoolSlot *D_801047F4_B1764;
extern MemoryPoolSlot *D_801047F8_B1768;
extern MemoryPoolSlot *D_801047FC_B176C;
extern MemoryPoolSlot *D_80104800_B1770;

#define HIT_D_47F8 D_801047F8_B1768
#define HIT_D_47FC D_801047FC_B176C
#define HIT_EDGE_BUFFER D_80104800_B1770
#define HIT_MODEL_COUNT D_801047E0_B1750
#define HIT_MODELS D_801047E4_B1754
#define HIT_POLYS D_801047F4_B1764
#define HIT_COLLIDE_OBJS D_801047E8_B1758
#define HIT_VECTOR_OBJS D_801047EC_B175C
#endif

void func_8007E5EC_7F1EC(Object *, s32);
void func_8007E794_7F394(Object *);
void matrix_XYZ_YPR_SCL(ObjectTransform *, Matrix);
void squadsDecapitateSquaddie(Object_Racer *, s32);
Object **objGetPlayerlist(s32 *count);
s32 hitVectorCheck(Object *source, HitVector *vec, s32 count, Object **list, void **results, Object *ignore);

void hitInit(void) {
    HIT_MODELS = (Object **) mmAlloc(0x140, COLOUR_TAG_BLUE);
    HIT_COLLIDE_OBJS = mmAlloc(0x400, COLOUR_TAG_BLUE);
    HIT_VECTOR_OBJS = (Object **) mmAlloc(0x400, COLOUR_TAG_BLUE);
}

void hitReset(void) {
    LevelHeader *level;

    HIT_MODEL_COUNT = 0;
    level = levelGetLevel();
    HIT_EDGE_BUFFER = mmAlloc(level->unkF0 * 0x30, COLOUR_TAG_BLUE);
    HIT_POLYS = mmAlloc(level->unkEE * 4, COLOUR_TAG_BLUE);
    HIT_D_47F8 = mmAlloc(level->unkEE * 2, COLOUR_TAG_BLUE);
    HIT_D_47FC = mmAlloc(level->unkEE * 2, COLOUR_TAG_BLUE);
}

void hitFree(void) {
    mmFree(HIT_EDGE_BUFFER);
    mmFree(HIT_POLYS);
    mmFree(HIT_D_47F8);
    mmFree(HIT_D_47FC);
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitInitObjectHit.s")

/* TODO: replace with matched function below */
void func_8007A018_7AC18(Object *obj, ObjectHit *hit);
#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007A018_7AC18.s")

void func_8007A324_7AF24(Object *obj, ObjectHit *hit) {
    ObjectHitSphere *sphere;
    f32 *pos;
    Vec3f v;
    ModelHitSphere *sphereDef;
    s32 count;
    ModelInstance_JFG *instance;
    ObjectModel_JFG *model;
    Vertex *vert;
    f32 radius;

    if (hit->unk32 != 0) {
        count = hit->unk32;
        if (obj->unk4A == 0xE6) {
            return;
        }
        sphere = hit->unk40;
        instance = obj->models[0];
        model = instance->objModel;
        pos = instance->unk70;
        sphereDef = model->hitSpheres;
        do {
            sphere->unkA = (u16) (sphere->unkA & ~0x60);
            sphere->unk18 = (f32) sphere->unkC;
            sphere->unk1C = (f32) sphere->unk10;
            sphere->unk20 = (f32) sphere->unk14;
            if (model->unk4E != 0) {
                sphere->unkC = pos[0];
                sphere->unk10 = pos[1];
                sphere->unk14 = pos[2];
                pos += 3;
            } else {
                vert = &instance->vtx[sphereDef->vertexIndex];
                v.f[0] = (f32) vert->x;
                v.f[1] = (f32) vert->y;
                v.f[2] = (f32) vert->z;
                mathOneFloatRPY(&obj->segment.trans.rotation, &v);
                sphere->unkC = (f32) (v.f[0] + obj->segment.trans.x_position);
                sphere->unk10 = (f32) (v.f[1] + obj->segment.trans.y_position);
                sphere->unk14 = (f32) (v.f[2] + obj->segment.trans.z_position);
            }
            count--;
            if (sphere->unk30_31) {
                radius = sphereDef->radius * obj->segment.trans.scale;
                sphere->unk24 = radius;
                sphere->unk28 = radius;
                sphere->unk30_31 = 0;
                sphere->unk18 = (f32) sphere->unkC;
                sphere->unk1C = (f32) sphere->unk10;
                sphere->unk20 = (f32) sphere->unk14;
            }
            sphere++;
            sphereDef++;
        } while (count > 0);
        if (obj->behaviorId == 1) {
            func_8007A018_7AC18(obj, hit);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitUpdate.s")

s32 hitsCheckLineOfSight(Object *source, Object *target, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    u8 buf[0x2C];
    s32 first;
    s32 last;
    HitVector vec;
    void *results;
    Object **objList;
    Object *obj;
    Object **hitList;
    s32 count;

    count = 0;
    vec.unk24 = 1.0f;
    vec.unk28 = 1.0f;
    vec.start.x = x1;
    vec.start.y = y1;
    vec.start.z = z1;
    vec.end.x = x2;
    vec.end.y = y2;
    vec.end.z = z2;

    if (trackNearestIntersection(0, &vec.start, &vec.end, buf, 0x2000, 0) != 0) {
        return 1;
    }
    objList = objGetObjList(&first, &last);
    hitList = HIT_VECTOR_OBJS;
    if (first < last) {
        do {
            obj = objList[first];
            first++;
            if (obj != source) {
                if ((obj != target) && (obj->unk4C != NULL) && (obj->segment.header->unk14 & 0x40)) {
                    hitList[count] = obj;
                    count++;
                }
            }
        } while (first < last);
    }
    if (count > 0) {
        count = hitVectorCheck(0, &vec, count, hitList, &results, source);
    }
    return count;
}

s32 hitVectorHitCheck(Object *source, Vec3f *start, Vec3f *end, f32 *outDist, s32 skipA, s32 skipB) {
    s32 first;
    s32 last;
    Vec3f delta;
    HitVector vec;
    Object **objList;
    HitVectorResult *results;
    Object *obj;
    ObjectHit *hit;
    Object **hitList;
    s32 count;

    count = 0;
    vec.start.x = start->x;
    vec.start.y = start->y;
    vec.start.z = start->z;
    vec.end.x = end->x;
    vec.end.y = end->y;
    vec.end.z = end->z;
    vec.unk24 = 1.0f;
    vec.unk28 = 1.0f;
    objList = objGetObjList(&first, &last);
    hitList = HIT_VECTOR_OBJS;
    while (first < last) {
        obj = objList[first];
        first++;
        hit = obj->unk4C;
        if ((hit != NULL) && (obj->segment.header->unk14 & 0x40) && (hit->pad30 == 1 || hit->pad30 == 2)) {
            if (skipA != obj->behaviorId && skipB != obj->behaviorId) {
                hitList[count] = obj;
                count++;
            }
        }
    }
    if (count > 0) {
        count = hitVectorCheck(0, &vec, count, hitList, (void **) &results, source);
        if (count > 0) {
            if (outDist != NULL) {
                delta.x = vec.start.x - results->position.x;
                delta.y = vec.start.y - results->position.y;
                delta.z = vec.start.z - results->position.z;
                *outDist = sqrtf(SQ(delta.x) + SQ(delta.y) + SQ(delta.z));
            }
        }
    }
    return count;
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPlayerAimCheck.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitVectorCheck.s")

void func_8007CCF0_7D8F0(Object *player, ObjectHit *playerHit, Object *other, ObjectHit *otherHit) {
    ControlPlayer *control;
    Object_Racer *otherRacer;
    ObjectHitSphere *playerSphere;
    ObjectHitSphere *otherSphere;
    s32 i;
    s32 j;
    s32 pushFlag;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 r;
    f32 dist;
    f32 scale;

    control = (ControlPlayer *) player->racer;
    pushFlag = 0;
    if (other->behaviorId == 0x18) {
        otherRacer = other->racer;
        if (!(otherRacer->unk2 & 1)) {
            pushFlag = 0x80;
        }
    } else if ((other->behaviorId == 0x5A) && (control->unk1F9 != 0)) {
        return;
    }
    for (i = 0, playerSphere = playerHit->unk40; i < playerHit->unk32; i++, playerSphere++) {
        for (j = 0, otherSphere = otherHit->unk40; j < otherHit->unk32; j++, otherSphere++) {
            dx = (playerSphere->unkC + control->unk354) - otherSphere->unkC;
            dy = playerSphere->unk10 - otherSphere->unk10;
            dz = (playerSphere->unk14 + control->unk35C) - otherSphere->unk14;
            r = playerSphere->unk24 + otherSphere->unk24;
            dist = sqrtf(SQ(dx) + SQ(dz));
            if ((-r < dy) && (dy < r) && (dist < r)) {
                if (dist != 0.0f) {
                    scale = (r - dist) / dist;
                    control->unk354 = (f32) (control->unk354 + (dx * scale));
                    control->unk35C = (f32) (control->unk35C + (dz * scale));
                } else {
                    control->unk35C = (f32) (control->unk35C - dist);
                }
                control->unk190 = (u8) (control->unk190 | pushFlag);
            }
        }
    }
}

void func_8007CF28_7DB28(f32 *xPtr, f32 *yPtr, f32 *zPtr, f32 radius, ObjectHit *hit) {
    f32 x;
    f32 y;
    f32 dx;
    f32 z;
    f32 dy;
    f32 dz;
    f32 r;
    f32 distSq;
    f32 dist;
    f32 scale;
    ObjectHitSphere *sphere;
    s32 i;

    i = hit->unk32;
    x = *xPtr;
    y = *yPtr;
    z = *zPtr;
    sphere = hit->unk40;
    for (; i--; sphere++) {
        dx = x - sphere->unkC;
        dy = y - sphere->unk10;
        dz = z - sphere->unk14;
        r = sphere->unk24 + radius;
        distSq = SQ(dx) + SQ(dy) + SQ(dz);
        if (distSq < SQ(r)) {
            if (distSq != 0.0f) {
                dist = sqrtf(distSq);
                scale = (r - dist) / dist;
                x += dx * scale;
                y += dy * scale;
                z += dz * scale;
            }
        }
    }
    *xPtr = x;
    *yPtr = y;
    *zPtr = z;
}

s32 func_8007D0B4_7DCB4(ObjectHit *hitA, ObjectHit *hitB) {
    f32 x;
    f32 y;
    f32 z;
    f32 rSq;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 radius;
    s32 i;
    ObjectHitSphere *sphere;

    i = hitB->unk32;
    sphere = hitB->unk40;
    x = hitA->unkC;
    y = hitA->unk10;
    z = hitA->unk14;
    radius = hitA->unk24;

    for (; i--; sphere++) {
        dx = sphere->unkC - x;
        dy = sphere->unk10 - y;
        dz = sphere->unk14 - z;
        rSq = sphere->unk24 + radius;
        rSq *= rSq;
        if ((SQ(dx) + SQ(dy) + SQ(dz)) < rSq) {
            return 1;
        }
    }

    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007D168_7DD68.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007DE98_7EA98.s")

s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 ignoreY, Object **out) {
    f32 dists[8];
    Object **players;
    Object *player;
    Object_Racer *racer;
    s32 numFound;
    s8 index;
    s32 i;
    s32 j;
    f32 dx;
    s32 count;
    f32 dy;
    f32 dz;
    f32 distSq;
    f32 swapDist;

    radius *= radius;
    numFound = 0;
    players = objGetPlayerlist(&count);
    if (count > 0) {
        /* do-while: already guarded by count > 0; a for loop doesn't match */
        do {
            player = *players;
            players++;
            racer = player->racer;
            index = (s8) racer->unk0;
            if (index >= 0) {
                if (index < 4) {
                    dx = player->segment.trans.x_position - x;
                    dz = player->segment.trans.z_position - z;
                    distSq = SQ(dx) + SQ(dz);
                    if (ignoreY == FALSE) {
                        dy = player->segment.trans.y_position - y;
                        distSq += SQ(dy);
                    }
                    if (distSq < radius) {
                        dists[numFound] = sqrtf(distSq);
                        out[numFound] = player;
                        numFound++;
                    }
                }
            }
            count--;
        } while (count > 0);
        for (i = numFound - 1; i > 0; i--) {
            j = 0;
            /* do-while: i > 0 guarantees one pass; IDO unrolls a for loop (doesn't match) */
            do {
                if (dists[j + 1] < dists[j]) {
                    swapDist = dists[j];
                    player = out[j];
                    dists[j] = dists[j + 1];
                    out[j] = out[j + 1];
                    dists[j + 1] = swapDist;
                    out[j + 1] = player;
                }
                j++;
            } while (j < i);
        }
    }
    return numFound;
}

s32 hitPlayerKilledPlayer(Object *killer, Object *victim) {
    Object_Racer *killerRacer;
    Object_Racer *victimRacer;

    if ((multiPlayerGame != 0) && (killer->behaviorId == 1) && (victim->behaviorId == 1)) {
        killerRacer = killer->racer;
        victimRacer = victim->racer;
        multiPlayer[(s8) killerRacer->unk0].unk0[(s8) victimRacer->unk0]++;
        multiPlayer[(s8) victimRacer->unk0].unk8[(s8) killerRacer->unk0]++;
        /* multiGameType option bits 0x10|0x20, purpose unknown; maybe limited lives (unk13) */
        if ((multiGameType & 0x30) == 0x30) {
            multiPlayer[(s8) victimRacer->unk0].unk13--;
        }
        if (killer != victim) {
            multiPlayer[(s8) killerRacer->unk0].unk10++;
        } else {
            multiPlayer[(s8) killerRacer->unk0].unk10--;
        }
        /* Name from the overlay reloc table, but that function takes (Object *, Object *); 0x9F unknown */
        squadsDecapitateSquaddie(killerRacer, 0x9F);
        return TRUE;
    }
    return FALSE;
}

Object **hitGetHitModels(s32 *count) {
    *count = HIT_MODEL_COUNT;
    return HIT_MODELS;
}

void hitModelInit(Object *obj) {
    s8 index;
    Object5C *model;

    model = obj->unk5C;
    index = obj->segment.header->unk71;
    if (index >= 0) {
        model->unk133 = index;
    } else {
        model->unk133 = (s8) obj->segment.unk3A;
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

void func_8007E5EC_7F1EC(Object *obj, s32 force) {
    Object5C *model;
    ObjectTransform transform;

    model = obj->unk5C;
    if ((obj->segment.trans.position.f[0] != model->unk118) || (obj->segment.trans.position.f[1] != model->unk11C) ||
        (obj->segment.trans.position.f[2] != model->unk120) || (model->unk128 != obj->segment.trans.rotation.s[0]) ||
        (model->unk126 != obj->segment.trans.rotation.s[1]) || (model->unk124 != obj->segment.trans.rotation.s[2])) {
        model->unk12C = 1;
    } else {
        model->unk12C = 0;
    }
    if ((model->unk12C != 0) || (force != 0)) {
        model->unk12B ^= 1;
        obj->segment.trans.rotation.s[0] &= 0xFFF0;
        obj->segment.trans.rotation.s[1] &= 0xFFF0;
        obj->segment.trans.rotation.s[2] &= 0xFFF0;
        transform.x_position = -obj->segment.trans.position.f[0];
        transform.y_position = -obj->segment.trans.position.f[1];
        transform.z_position = -obj->segment.trans.position.f[2];
        transform.scale = 1.0f / obj->segment.trans.scale;
        transform.rotation.s[2] = -obj->segment.trans.rotation.s[2];
        transform.rotation.s[1] = -obj->segment.trans.rotation.s[1];
        transform.rotation.s[0] = -obj->segment.trans.rotation.s[0];
        matrix_XYZ_YPR_SCL(&transform, model->unk00[model->unk12B]);
        matrix_SCL_RPY_XYZ(&obj->segment.trans, model->unk80[model->unk12B]);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/hit/func_8007E794_7F394.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitTransformBox.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitMakePolylist.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPolyPlaneTest.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPolyEdgeTest.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitPolyEdgeBuffer.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitNearestIntersection.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitGetLedgeCrossed.s")

#pragma GLOBAL_ASM("asm/nonmatchings/hit/hitGetAdjacentLedge.s")

void hitCrateCheck(f32 *segStart, f32 *segEnd, Object *self) {
    s32 i;
    Object *obj;
    Object5C *model;
    Object_DamageCrate *crate;
    s32 overlap;
    s32 axis;
    f32 dy;

    for (i = 0; i < HIT_MODEL_COUNT; i++) {
        obj = HIT_MODELS[i];
        model = obj->unk5C;

        if (obj->behaviorId == 0x5B && obj != self && model->unk12C != 0 && obj->unk4C->unkA & 1) {
            dy = obj->segment.trans.y_position - model->unk11C;
            if (dy < 0.0f) {
                axis = 0;
                overlap = TRUE;
                /* IDO: emits different loop setup for a "for" (does not match) */
                do {
                    if (segStart[axis] < model->unk100[axis] && segEnd[axis] < model->unk100[axis]) {
                        overlap = FALSE;
                    } else if (model->unk10C[axis] < segStart[axis] && model->unk10C[axis] < segEnd[axis]) {
                        overlap = FALSE;
                    }
                    axis++;
                } while (axis < 3 && overlap);

                if (overlap) {
                    crate = (Object_DamageCrate *) obj->racer;
                    crate->unk1C = 1;
                    crate->health = -32000;
                    obj->unk4C->unkA &= ~1;
                }
            }
        }
    }
}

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
