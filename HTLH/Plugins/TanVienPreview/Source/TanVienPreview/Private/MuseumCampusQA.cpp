#include "MuseumCampusQA.h"
#include "MuseumSystems.h"
#include "TanVienPreview.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
ATVMuseumCampusQA::ATVMuseumCampusQA(){PrimaryActorTick.bCanEverTick=true;}
void ATVMuseumCampusQA::Tick(float D){
 Super::Tick(D);if(!FParse::Param(FCommandLine::Get(),TEXT("MuseumWalkQA")))return;
 auto PC=GetWorld()->GetFirstPlayerController();auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>();auto P=PC?PC->GetPawn():nullptr;if(!P || !GM || Route.Num()==0)return;Time+=D;
 auto End=[this](){
#if WITH_EDITOR
 if(GetWorld()->WorldType==EWorldType::PIE && GEditor){GEditor->RequestEndPlayMap();return;}
#endif
 FPlatformMisc::RequestExit(false);
 };
 if(!Prepared){if(Time<2)return;Prepared=true;GM->ProgressStage=7;GM->HasTechKey=true;GM->HasAwakened=true;
  for(TActorIterator<ATVMuseumEncounter> It(GetWorld());It;++It)It->Completed=true;
  for(TActorIterator<ACharacter> It(GetWorld());It;++It)if(*It!=P){It->SetActorEnableCollision(false);It->SetActorTickEnabled(false);It->GetCharacterMovement()->DisableMovement();if(auto AI=Cast<AAIController>(It->GetController())){AI->StopMovement();if(AI->GetBrainComponent())AI->GetBrainComponent()->StopLogic(TEXT("Traversal geometry test"));}}
  for(TActorIterator<ATVObjective> It(GetWorld());It;++It)It->IsCompleted=true;
  for(TActorIterator<ATVGate> It(GetWorld());It;++It)It->RequestOpen(It->GetActorLocation()+It->UnlockSide.GetSafeNormal()*200,true);
  P->SetActorLocation(Route[0],false,nullptr,ETeleportType::TeleportPhysics);P->CustomTimeDilation=3;Previous=P->GetActorLocation();PC->SetControlRotation(FRotator(0,90,0));UE_LOG(LogTemp,Display,TEXT("CAMPUS_WALK_STARTED combat_disabled=1 initial_placement_only=1"));return;
 }
 if(Time<7)return;
 if(Finishing){if(Time-WaypointTime>2){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(FParse::Param(FCommandLine::Get(),TEXT("MuseumForestQA"))?TEXT("MuseumQA/08_forest_exit.png"):TEXT("MuseumQA/07_building_from_forest.png")),false,false);Finishing=false;WaypointTime=Time;Index=Route.Num()+1;}return;}
 if(Index==Route.Num()+1){if(Time-WaypointTime>2){UE_LOG(LogTemp,Display,TEXT("CAMPUS_WALK_DONE waypoints=%d unexpected_jumps=%d"),Route.Num(),Jumps);End();}return;}
 if(FVector::Dist(P->GetActorLocation(),Previous)>1200){++Jumps;UE_LOG(LogTemp,Error,TEXT("CAMPUS_WALK_UNEXPECTED_JUMP"));}Previous=P->GetActorLocation();
 if(Index<0){Index=1;WaypointTime=Time;UAIBlueprintHelperLibrary::SimpleMoveToLocation(PC,Route[Index]);}
 if(Index>=Route.Num())return;
 if(FVector::Dist2D(P->GetActorLocation(),Route[Index])<130 && FMath::Abs(P->GetActorLocation().Z-Route[Index].Z)<220){UE_LOG(LogTemp,Display,TEXT("CAMPUS_WALK_REACHED %d %s pos=%s"),Index,Labels.IsValidIndex(Index)?*Labels[Index]:TEXT(""),*P->GetActorLocation().ToString());++Index;WaypointTime=Time;
  if(Index>=Route.Num()){PC->StopMovement();P->CustomTimeDilation=1;auto Camera=GetWorld()->SpawnActor<ACameraActor>(P->GetActorLocation()+FVector(0,0,100),(LookTarget-P->GetActorLocation()).Rotation());Camera->GetCameraComponent()->SetFieldOfView(90);PC->SetViewTarget(Camera);Finishing=true;return;}
  UAIBlueprintHelperLibrary::SimpleMoveToLocation(PC,Route[Index]);
 }
 if(Time-WaypointTime>40){UE_LOG(LogTemp,Error,TEXT("CAMPUS_WALK_BLOCKED %d %s pos=%s target=%s"),Index,Labels.IsValidIndex(Index)?*Labels[Index]:TEXT(""),*P->GetActorLocation().ToString(),*Route[Index].ToString());End();}
}

