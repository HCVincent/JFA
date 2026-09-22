#pragma once
#include "JFAReference.h"
namespace JFA
{
int32 ArrivalIterationBound(FIntPoint Grid, const TArray<uint32>& Obstacles);
int32 BuildScene(FIntPoint Grid, int32 Scenario, TArray<FSeed> &Seeds, TArray<uint32> &Obstacles);
}
