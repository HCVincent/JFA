#include "LivingVinesAuthoring.h"
#if WITH_EDITOR
#include "LivingVineField.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_CallFunction.h"
#include "EdGraphSchema_K2.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#endif
bool ULivingVinesAuthoring::CreateExampleBlueprint()
{
#if WITH_EDITOR
 const FString Path=TEXT("/LivingVines/Blueprints/BP_LivingVineField");
 UPackage* Package=CreatePackage(*Path);
 UBlueprint* BP=LoadObject<UBlueprint>(nullptr,*(Path+TEXT(".BP_LivingVineField")));
 if(!BP){BP=FKismetEditorUtilities::CreateBlueprint(ALivingVineField::StaticClass(),Package,TEXT("BP_LivingVineField"),BPTYPE_Normal);FAssetRegistryModule::AssetCreated(BP);}
 // These compiled Blueprint functions are exercised by the fresh-project runtime audit.
 for(FName Function:{FName(TEXT("PlantAtWorldPosition")),FName(TEXT("ClearAtWorldPosition"))})
 {
  FName Name(*FString::Printf(TEXT("Example_%s"),*Function.ToString()));
  UEdGraph* Existing=nullptr;for(auto G:BP->FunctionGraphs)if(G->GetFName()==Name)Existing=G;
  if(Existing)FBlueprintEditorUtils::RemoveGraph(BP,Existing);
  auto G=FBlueprintEditorUtils::CreateNewGraph(BP,Name,UEdGraph::StaticClass(),UEdGraphSchema_K2::StaticClass());
  FBlueprintEditorUtils::AddFunctionGraph<UFunction>(BP,G,true,nullptr);
  TArray<UK2Node_FunctionEntry*> Entries;G->GetNodesOfClass(Entries);check(Entries.Num()==1);
  auto Entry=Entries[0];FEdGraphPinType VectorType;VectorType.PinCategory=UEdGraphSchema_K2::PC_Struct;VectorType.PinSubCategoryObject=TBaseStructure<FVector>::Get();
  auto Position=Entry->CreateUserDefinedPin(TEXT("WorldPosition"),VectorType,EGPD_Output);
  auto Call=NewObject<UK2Node_CallFunction>(G);G->AddNode(Call);Call->CreateNewGuid();Call->FunctionReference.SetSelfMember(Function);Call->AllocateDefaultPins();Call->NodePosX=320;
  auto Schema=GetDefault<UEdGraphSchema_K2>();
  check(Schema->TryCreateConnection(Entry->FindPinChecked(UEdGraphSchema_K2::PN_Then),Call->FindPinChecked(UEdGraphSchema_K2::PN_Execute)));
  check(Schema->TryCreateConnection(Position,Call->FindPinChecked(TEXT("WorldPosition"))));
 }
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
 if(BP->Status==BS_Error)return false;
 FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;Args.SaveFlags=SAVE_NoError;
 return UPackage::SavePackage(Package,BP,*FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension()),Args);
#else
 return false;
#endif
}
