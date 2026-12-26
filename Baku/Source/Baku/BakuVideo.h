#pragma once
#include "CoreMinimal.h"
/** Video memory of the graphics card as Windows sees it, in MB. Asked in the background twice a second; the engine gives nothing in the finished game. */
struct FBakuVideo { int32 Card = 0, All = 0, Mine = 0, Budget = 0; int32 Free() const { return FMath::Min(int32(Card * .92f) - All, Budget - Mine); /* Windows calls the card full at 92 % and starts moving things out */ } static FBakuVideo Get(); };
