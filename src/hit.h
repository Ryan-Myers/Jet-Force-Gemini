#ifndef _HIT_H_
#define _HIT_H_

#include <PR/ultratypes.h>
#include "structs.h"

typedef struct HitVectorResult {
  /* 0x00 */ Object *obj;
  /* 0x04 */ ObjectHit *hit;
  /* 0x08 */ ObjectHitSphere *sphere;
  /* 0x0C */ f32 distance;
  /* 0x10 */ Vec3f position;
} HitVectorResult; // size = 0x1C

/* line segment: start → end, as used by hitVectorCheck */
typedef struct HitVector {
  /* 0x00 */ u8 pad00[0x0C];
  /* 0x0C */ Vec3f end;
  /* 0x18 */ Vec3f start;
  /* 0x24 */ f32 unk24;
  /* 0x28 */ f32 unk28;
  /* 0x2C */ u8 pad2C[0x48 - 0x2C];
} HitVector; // size = 0x48

void hitFree(void);
void hitReset(void);

s32 hitPlayerKilledPlayer(Object *killer, Object *victim);

Object **hitGetHitModels(s32 *count);
void hitModelInit(Object *obj);

#endif
