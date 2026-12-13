#pragma once
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/game-interactable.h"
#include "unk/ndphys.h"
#include "unk/game-ai.h"

// INFERRED: UpdatePlayerCollisionShape is a PushObject method, represented with
// explicit this until it is declared by the shared PushObject class.
void UpdatePlayerCollisionShape(PushObject* object);
