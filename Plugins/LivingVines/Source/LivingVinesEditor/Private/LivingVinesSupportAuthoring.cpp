#include "LivingVinesSupportAuthoring.h"
#include "LivingVineField.h"
#include "LivingVineSupportData.h"
#include "LivingVinesSupportBaker.h"
ALivingVinesSupportAuthoring::ALivingVinesSupportAuthoring()
{
    bIsEditorOnlyActor = true;
}
void ALivingVinesSupportAuthoring::BakeSupport()
{
    BakedData = ULivingVinesSupportBaker::BakeStaticMesh(SourceMesh, TargetEdgeLength, WeldCoincidentVertices,
                                                         AssetPath, Result);
    if (!BakedData)
    {
        UE_LOG(LogTemp, Warning, TEXT("SUPPORT_BAKE_FAILED %s"), *Result);
        return;
    }
    Result = FString::Printf(TEXT("Saved %s (%d graph nodes)."), *AssetPath, BakedData->ActiveNodes);
    if (TargetField)
    {
        TargetField->Modify();
        TargetField->SupportData = BakedData;
        TargetField->PreviewGarden();
        TargetField->MarkPackageDirty();
    }
}
