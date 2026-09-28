#pragma once
#include "JFAReference.h"
namespace JFA
{
LIVINGVINESRUNTIME_API int32 ArrivalIterationBound(FIntPoint Grid, const TArray<uint32>& Obstacles);
LIVINGVINESRUNTIME_API int32 BuildScene(FIntPoint Grid, int32 Scenario, TArray<FSeed> &Seeds, TArray<uint32> &Obstacles);
}
