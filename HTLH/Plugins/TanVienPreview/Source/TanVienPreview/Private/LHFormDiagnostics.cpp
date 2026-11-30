#include "TanVienPreview.h"
#include "UObject/UnrealType.h"
#include "LHForms.h"
#include "Engine/BlueprintGeneratedClass.h"
#if WITH_EDITOR
#include "Engine/Blueprint.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "K2Node_CallFunction.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_Self.h"
#include "K2Node_VariableGet.h"
#include "EdGraphSchema_K2.h"
#endif
FString UTVEditorTools::MuseumQAState(UObject* Object){
 FString Out;if(!Object)return Out;
 for(TFieldIterator<FProperty> It(Object->GetClass());It;++It){
  auto P=*It;if(!Cast<UBlueprintGeneratedClass>(P->GetOwnerClass()))continue;
  if(P->IsA<FMulticastDelegateProperty>() || P->IsA<FDelegateProperty>())continue;
  FString Value;P->ExportTextItem_Direct(Value,P->ContainerPtrToValuePtr<void>(Object),nullptr,Object,PPF_None);
  Out+=P->GetName()+TEXT("=")+Value+TEXT("\n");
 }
 return Out;
}
int32 UTVEditorTools::RepairLHFormInput(UObject* BlueprintAsset){
#if WITH_EDITOR
 auto BP=Cast<UBlueprint>(BlueprintAsset);
 if(!BP || BP->GetPathName()!=TEXT("/Game/ThirdPerson/Blueprints/Playable/BP_LH18.BP_LH18"))return -1;
 TArray<UEdGraph*> Graphs;BP->GetAllGraphs(Graphs);
 auto Find=[&](const TCHAR* Id)->UEdGraphNode*{for(auto G:Graphs)for(auto N:G->Nodes)if(N && N->NodeGuid.ToString()==Id)return N;return nullptr;};
 auto FreeDodge=[&]()->int32{
  auto Gate=Find(TEXT("8A5A058848C0E7AC63F95EA279759A12"));if(!Gate)return 0;
  auto In=Gate->FindPin(TEXT("execute"));auto Out=Gate->FindPin(TEXT("then"));auto Invalid=Gate->FindPin(TEXT("else"));
  if(!In || !Out || !Invalid || In->LinkedTo.IsEmpty() || Out->LinkedTo.IsEmpty() || !Invalid->LinkedTo.IsEmpty())return -6;
  BP->Modify();Gate->GetGraph()->Modify();auto Inputs=In->LinkedTo;auto Outputs=Out->LinkedTo;In->BreakAllPinLinks();Out->BreakAllPinLinks();bool OK=true;
  for(auto Source:Inputs)for(auto Destination:Outputs)OK&=GetDefault<UEdGraphSchema_K2>()->TryCreateConnection(Source,Destination);
  FBlueprintEditorUtils::RemoveNode(BP,Gate,true);FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
  return OK && BP->Status!=BS_Error?1:-7;
 };
 auto TargetFilter=[&]()->int32{
  auto OldDead=Find(TEXT("5AEFEC6C4C5B77EF1AA532B1FC2031FF"));if(!OldDead)return 0;
  auto GetComponent=Cast<UK2Node_CallFunction>(Find(TEXT("4F6D276A4F7AD0DD258DD8A31D38F603")));
  auto Stats=LoadClass<UActorComponent>(nullptr,TEXT("/Game/Characters/LacHong/Mesh/System/Stats/BP_StatsComponent.BP_StatsComponent_C"));
  if(!GetComponent || !Stats || !FindFProperty<FBoolProperty>(Stats,TEXT("bIsDead")))return -8;
  auto G=OldDead->GetGraph();BP->Modify();G->Modify();auto Destinations=OldDead->FindPinChecked(TEXT("IsDead"))->LinkedTo;OldDead->BreakAllNodeLinks();
  auto ClassPin=GetComponent->FindPinChecked(TEXT("ComponentClass"));ClassPin->DefaultObject=Stats;GetComponent->PinDefaultValueChanged(ClassPin);GetComponent->ReconstructNode();
  FGraphNodeCreator<UK2Node_VariableGet> Creator(*G);auto Dead=Creator.CreateNode();Dead->VariableReference.SetExternalMember(TEXT("bIsDead"),Stats);Dead->NodePosX=OldDead->NodePosX;Dead->NodePosY=OldDead->NodePosY;Creator.Finalize();
  const auto Schema=GetDefault<UEdGraphSchema_K2>();bool OK=Schema->TryCreateConnection(GetComponent->FindPinChecked(UEdGraphSchema_K2::PN_ReturnValue),Dead->FindPinChecked(UEdGraphSchema_K2::PN_Self));
  for(auto Destination:Destinations)OK&=Schema->TryCreateConnection(Dead->FindPinChecked(TEXT("bIsDead")),Destination);
  FBlueprintEditorUtils::RemoveNode(BP,OldDead,true);FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
  return OK && BP->Status!=BS_Error?1:-9;
 };
 auto HorseCast=Find(TEXT("6FD4767B41738A3142DB588AAD817407"));
 if(!HorseCast){for(auto G:Graphs)for(auto N:G->Nodes)if(auto Call=Cast<UK2Node_CallFunction>(N))if(Call->FunctionReference.GetMemberName()==TEXT("IsLHCharacterFalling")){int32 Dodge=FreeDodge();return Dodge==0?TargetFilter():Dodge;}return -2;}
 auto FallingGet=Find(TEXT("37B3793247A724E4E502048B8962E90B"));
 auto LegacyCast=Find(TEXT("A8A9A2664C58A35D5D99F7ABF0A5E16C"));
 auto BlendOn=Find(TEXT("36CDB20441FED7F84ADD6E9BD05696ED"));
 auto BlendOff=Find(TEXT("B3B718FB4A0E7F0FF7D3A08EBA61ECA3"));
 if(!FallingGet || !LegacyCast || !BlendOn || !BlendOff)return -3;
 auto G=HorseCast->GetGraph();if(FallingGet->GetGraph()!=G || LegacyCast->GetGraph()!=G || BlendOn->GetGraph()!=G || BlendOff->GetGraph()!=G)return -4;
 BP->Modify();G->Modify();
 FGraphNodeCreator<UK2Node_Self> SelfCreator(*G);auto Self=SelfCreator.CreateNode();Self->NodePosX=HorseCast->NodePosX-250;Self->NodePosY=HorseCast->NodePosY+250;SelfCreator.Finalize();
 const auto Schema=GetDefault<UEdGraphSchema_K2>();bool OK=true;
 auto MakeCall=[&](FName Function,UEdGraphNode* At){
  FGraphNodeCreator<UK2Node_CallFunction> Creator(*G);auto Call=Creator.CreateNode();Call->SetFromFunction(UTVLHInputLibrary::StaticClass()->FindFunctionByName(Function));Call->NodePosX=At->NodePosX;Call->NodePosY=At->NodePosY+120;Creator.Finalize();
  OK&=Schema->TryCreateConnection(Self->FindPinChecked(UEdGraphSchema_K2::PN_Self),Call->FindPinChecked(TEXT("Character")));return Call;
 };
 auto Rewire=[&](UEdGraphPin* From,UEdGraphPin* To){if(!From || !To){OK=false;return;}auto Links=From->LinkedTo;From->BreakAllPinLinks();for(auto Link:Links)OK&=Schema->TryCreateConnection(To,Link);};
 auto Falling=MakeCall(TEXT("IsLHCharacterFalling"),HorseCast);
 FGraphNodeCreator<UK2Node_IfThenElse> BranchCreator(*G);auto Branch=BranchCreator.CreateNode();Branch->NodePosX=FallingGet->NodePosX;Branch->NodePosY=FallingGet->NodePosY;BranchCreator.Finalize();
 OK&=Schema->TryCreateConnection(Falling->FindPinChecked(UEdGraphSchema_K2::PN_ReturnValue),Branch->GetConditionPin());
 Rewire(HorseCast->FindPin(TEXT("execute")),Branch->GetExecPin());Rewire(FallingGet->FindPin(TEXT("then")),Branch->GetThenPin());Rewire(FallingGet->FindPin(TEXT("else")),Branch->GetElsePin());
 auto SetOn=MakeCall(TEXT("SetLHUpperBodyBlend"),BlendOn);SetOn->FindPinChecked(TEXT("Weight"))->DefaultValue=TEXT("1.0");
 Rewire(LegacyCast->FindPin(TEXT("execute")),SetOn->FindPin(TEXT("execute")));Rewire(BlendOn->FindPin(TEXT("then")),SetOn->FindPin(TEXT("then")));
 auto SetOff=MakeCall(TEXT("SetLHUpperBodyBlend"),BlendOff);SetOff->FindPinChecked(TEXT("Weight"))->DefaultValue=TEXT("0.0");
 Rewire(BlendOff->FindPin(TEXT("execute")),SetOff->FindPin(TEXT("execute")));Rewire(BlendOff->FindPin(TEXT("then")),SetOff->FindPin(TEXT("then")));
 for(auto N:{HorseCast,FallingGet,LegacyCast,BlendOn,BlendOff})FBlueprintEditorUtils::RemoveNode(BP,N,true);
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
 return OK && BP->Status!=BS_Error?5:-5;
#else
 return -1;
#endif
}
FString UTVEditorTools::MuseumQABlueprintGraph(UObject* BlueprintAsset){
 FString Out;
#if WITH_EDITOR
 if(auto BP=Cast<UBlueprint>(BlueprintAsset)){
  TArray<UEdGraph*> Graphs;BP->GetAllGraphs(Graphs);
  for(auto G:Graphs){Out+=TEXT("GRAPH ")+G->GetName()+TEXT("\n");for(auto N:G->Nodes){if(!N)continue;
   Out+=TEXT("NODE ")+N->NodeGuid.ToString()+TEXT(" ")+N->GetNodeTitle(ENodeTitleType::FullTitle).ToString().Replace(TEXT("\n"),TEXT(" "))+TEXT("\n");
   for(auto P:N->Pins){if(!P)continue;Out+=TEXT(" PIN ")+P->PinName.ToString()+TEXT(" ")+(P->Direction==EGPD_Input?TEXT("IN"):TEXT("OUT"))+TEXT(" ")+P->PinType.PinCategory.ToString()+TEXT(" ")+P->DefaultValue;
    if(P->DefaultObject)Out+=TEXT(" OBJECT=")+P->DefaultObject->GetPathName();
    for(auto Link:P->LinkedTo)if(Link && Link->GetOwningNode())Out+=TEXT(" -> ")+Link->GetOwningNode()->NodeGuid.ToString()+TEXT(".")+Link->PinName.ToString();
    Out+=TEXT("\n");
   }
  }}
 }
#endif
 return Out;
}

