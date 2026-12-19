#ifndef _HIT_H_
#define _HIT_H_

#include <PR/ultratypes.h>
#include "structs.h"

void hitFree(void);
void hitReset(void);

void hitPlayerKilledPlayer(s32, Object*);

Object **hitGetHitModels(s32 *count);
void hitModelInit(Object *obj);

#endif
