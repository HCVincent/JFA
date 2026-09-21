#pragma once
#include "CoreMinimal.h"
namespace JFA
{
constexpr float Unreachable = 1.e20f;
struct FSeed
{
    int32 X = -1, Y = -1, Id = -1, Pad = 0;
};
static_assert(sizeof(FSeed) == 16);
struct FExactField
{
    TArray<FSeed> Nearest;
    TArray<float> Distance;
};
bool ValidSize(FIntPoint Size);
bool ValidSeed(const FSeed &Seed, FIntPoint Size);
FExactField ExactNearest(FIntPoint Size, TConstArrayView<FSeed> Seeds);
// Independent Dijkstra reference with cardinal edges: diagonal corner cutting is impossible.
TArray<float> ExactArrival(FIntPoint Size, TConstArrayView<uint32> Obstacles, TConstArrayView<FSeed> Seeds);
} // namespace JFA
