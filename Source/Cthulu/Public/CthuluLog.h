// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Our own log category. Every UE_LOG(LogCthulu, ...) line shows up in the Output Log
 * prefixed with "LogCthulu:", so our messages are easy to filter from the engine's noise.
 *
 * DECLARE_..._EXTERN here (the header) says "this exists"; DEFINE_LOG_CATEGORY in
 * Cthulu.cpp actually creates it. Same split as a normal C++ global variable.
 *
 * Lives in Public/ (not next to Cthulu.h) because only Public/ and Private/ are on the
 * compiler's include path — a header in the module's root folder can't be found.
 */
CTHULU_API DECLARE_LOG_CATEGORY_EXTERN(LogCthulu, Log, All);
