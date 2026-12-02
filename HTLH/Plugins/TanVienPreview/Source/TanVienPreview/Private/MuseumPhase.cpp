#include "MuseumPhase.h"
#include "MuseumSystems.h"
#include "TanVienPreview.h"
#include "MuseumWorld.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Perception/PawnSensingComponent.h"
#include "UObject/UnrealType.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Editor.h"
#endif

ATVMuseumPhase::ATVMuseumPhase(){PrimaryActorTick.bCanEverTick=true;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));}
void ATVMuseumPhase::SetLayer(FName Tag,bool Visible){for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->ActorHasTag(Tag)){It->SetActorHiddenInGame(!Visible);It->SetActorEnableCollision(Visible && !It->ActorHasTag(TEXT("R4_DecorOnly")));TInlineComponentArray<ULightComponent*> Lights(*It);for(auto C:Lights)C->SetVisibility(Visible);}}
void ATVMuseumPhase::SetMonsters(bool Visible){
 const bool GeometryQA=!ActorHasTag(TEXT("R7_ActualCombatQA")) && (FParse::Param(FCommandLine::Get(),TEXT("MuseumIntroQA")) || FParse::Param(FCommandLine::Get(),TEXT("MuseumR6QuestQA")));
 for(auto Ref:Monsters)if(auto C=Ref.Get()){
  const bool Active=Visible && !GeometryQA && (!C->ActorHasTag(TEXT("R7_Gated")) || C->ActorHasTag(TEXT("R7_ZoneActive")));
  const bool WasActive=C->ActorHasTag(TEXT("R7_RuntimeActive"));
  // Another encounter becoming active must not cancel an existing patrol, attack or death.
  if(Active && WasActive)continue;
  C->SetActorHiddenInGame(!Visible);C->SetActorEnableCollision(Active);C->SetActorTickEnabled(Active);
  C->GetCharacterMovement()->SetComponentTickEnabled(Active);
  TInlineComponentArray<UPawnSensingComponent*> Senses(C);for(auto S:Senses)S->SetSensingUpdatesEnabled(Active && !C->ActorHasTag(TEXT("R8_StealthManaged")));
  if(Active){C->Tags.AddUnique(TEXT("R7_RuntimeActive"));C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);if(!C->GetController())C->SpawnDefaultController();}
  else{C->Tags.Remove(TEXT("R7_RuntimeActive"));C->GetCharacterMovement()->DisableMovement();}
  if(auto AI=Cast<AAIController>(C->GetController())){
   AI->SetActorTickEnabled(Active);
   if(!Active)AI->StopMovement();
   if(auto Brain=AI->GetBrainComponent()){if(Active)Brain->RestartLogic();else Brain->StopLogic(TEXT("Encounter inactive"));}
  }
  // BP_Ghoul's patrol is a latent MoveTo chain, not its controller's behavior tree.
  // Freezing cancels that chain, so restart its existing entry event once on activation.
  if(Active && !C->ActorHasTag(TEXT("R8_StealthManaged")) && C->GetClass()->GetName().Contains(TEXT("BP_Ghoul")))if(auto Fn=C->FindFunction(TEXT("UpdatePawnChase")))if(Fn->ParmsSize==0){C->ProcessEvent(Fn,nullptr);UE_LOG(LogTemp,Display,TEXT("R7_GHOUL_PATROL_RESUMED %s"),*C->GetName());}
 }
}
void ATVMuseumPhase::BeginPlay(){
 Super::BeginPlay();
 for(TActorIterator<ACharacter> It(GetWorld());It;++It){auto N=It->GetClass()->GetName();if(N.Contains(TEXT("Ghoul")) || N.Contains(TEXT("Cobra"))){It->Tags.AddUnique(TEXT("Enemy"));Monsters.Add(*It);}}
 for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("R4_CollapsePanel"))){Panels.Add(*It);PanelStarts.Add(It->GetActorLocation());}
 SetLayer(TEXT("R4_PostQuake"),false);SetLayer(TEXT("R4_PreQuake"),true);SetLayer(TEXT("R4_AfterReturn"),false);SetMonsters(false);
 if(OfficeDoor)OfficeDoor->IsOpen=true;
 if(FParse::Param(FCommandLine::Get(),TEXT("MuseumQA")) || FParse::Param(FCommandLine::Get(),TEXT("MuseumWalkQA")))ForceAfterForQA();
 UE_LOG(LogTemp,Display,TEXT("R4_STORY_READY monsters=%d state=%s"),Monsters.Num(),ReturnedFromCave?TEXT("QA_AFTER"):TEXT("BEFORE"));
}
void ATVMuseumPhase::TriggerEarthquake(){
 if(EarthquakeOccurred)return;EarthquakeOccurred=true;QuakeTime=0;
 auto PC=GetWorld()->GetFirstPlayerController();if(PC){SavedView=PC->GetControlRotation();PC->StopMovement();PC->SetIgnoreMoveInput(true);if(auto C=Cast<ACharacter>(PC->GetPawn())){C->GetCharacterMovement()->StopMovementImmediately();C->GetCharacterMovement()->DisableMovement();}}
 if(OfficeDoor)OfficeDoor->CloseGate();SetLayer(TEXT("R4_PostQuake"),true);SetLayer(TEXT("R4_PreQuake"),false);
 UE_LOG(LogTemp,Display,TEXT("R4_EARTHQUAKE_BEGIN physical_floor_collapse=1 monsters_still_hidden=1"));
}
void ATVMuseumPhase::ForceAfterForQA(){
 ForcedQA=true;EarthquakeOccurred=true;SawLockedDoor=true;CaveEventSeen=true;ReturnedFromCave=true;QuakeTime=3;
 SetLayer(TEXT("R4_PostQuake"),true);SetLayer(TEXT("R4_PreQuake"),false);SetLayer(TEXT("R4_AfterReturn"),true);
 for(auto Ref:Panels)if(auto A=Ref.Get()){A->SetActorEnableCollision(false);A->SetActorHiddenInGame(true);}
 if(ReturnDoor)ReturnDoor->RequestOpen(ReturnDoor->GetActorLocation()+ReturnDoor->UnlockSide*200,true);
 if(OfficeDoor)OfficeDoor->CloseGate();SetMonsters(true);
}
void ATVMuseumPhase::Tick(float D){
 Super::Tick(D);Time+=D;auto PC=GetWorld()->GetFirstPlayerController();auto P=PC?PC->GetPawn():nullptr;if(!P)return;
 if(!FreezeRefreshed && Time>1.6){FreezeRefreshed=true;SetMonsters(ReturnedFromCave);}
 if(auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>())if(GM->ProgressStage>=4)for(TActorIterator<ATVGate> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("R6_HanUnlock")))It->RequestOpen(It->GetActorLocation(),false);
 if(auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>())if(GM->ProgressStage>=3)for(TActorIterator<ATVGate> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("R7_BladeUnlock")))It->RequestOpen(It->GetActorLocation(),false);
 // BP_Ghoul stops its latent patrol when PawnSensing changes ChasingPawn.
 // Resume the same Blueprint entry event once per target change, without interrupting attacks.
 if(FMath::FloorToInt(Time*4)!=FMath::FloorToInt((Time-D)*4))for(auto Ref:Monsters)if(auto C=Ref.Get())if(!C->ActorHasTag(TEXT("R8_StealthManaged")) && C->ActorHasTag(TEXT("R7_RuntimeActive")) && C->IsActorTickEnabled() && C->GetClass()->GetName().Contains(TEXT("BP_Ghoul"))){
  auto AI=Cast<AAIController>(C->GetController());auto Prop=FindFProperty<FObjectPropertyBase>(C->GetClass(),TEXT("ChasingPawn"));if(!AI || !Prop)continue;
  auto Target=Cast<AActor>(Prop->GetObjectPropertyValue_InContainer(C));if(!IsValid(Target))Target=nullptr;
  if(AI->GetFocusActor()!=Target){
   if(Target)AI->SetFocus(Target);else AI->ClearFocus(EAIFocusPriority::Gameplay);
   if(auto Fn=C->FindFunction(TEXT("UpdatePawnChase")))if(Fn->ParmsSize==0){C->ProcessEvent(Fn,nullptr);UE_LOG(LogTemp,Display,TEXT("R7_GHOUL_TARGET_CHANGED %s target=%s"),*C->GetName(),Target?*Target->GetName():TEXT("patrol"));}
  }
 }
 if(ForcedQA)return;
 if(!EarthquakeOccurred){
  if(ReturnDoor && FVector::Dist2D(P->GetActorLocation(),ReturnDoor->GetActorLocation())<550 && FMath::Abs(P->GetActorLocation().Z-ReturnDoor->GetActorLocation().Z-100)<180)SawLockedDoor=true;
  FVector V=P->GetActorLocation()-CollapseCenter;
  if(SawLockedDoor && FMath::Abs(V.X)<CollapseHalfSize.X && FMath::Abs(V.Y)<CollapseHalfSize.Y && FMath::Abs(V.Z)<CollapseHalfSize.Z)TriggerEarthquake();
  return;
 }
 if(QuakeTime>=0 && QuakeTime<3){
  QuakeTime+=D;
  if(QuakeTime<1.3){FRotator R=SavedView;R.Roll=1.2f*FMath::Sin(QuakeTime*35);R.Pitch+=.7f*FMath::Sin(QuakeTime*43);PC->SetControlRotation(R);}
  else{
   PC->ResetIgnoreMoveInput();if(QuakeTime-D<1.3){PC->SetControlRotation(SavedView);if(auto C=Cast<ACharacter>(P))C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);}
   for(int I=0;I<Panels.Num();++I)if(auto A=Panels[I].Get()){A->SetActorEnableCollision(false);A->SetActorLocation(PanelStarts[I]+FVector(20*FMath::Sin(I+QuakeTime*4),0,-FMath::Min(FMath::Max(1000.f,float(PanelStarts[I].Z-CaveRespawn.Z+230)),650*FMath::Square(QuakeTime-1.3f))));}
  }
 }
 if(!ReturnedFromCave){
  if(P->GetActorLocation().Z<-500)for(TActorIterator<ATVMuseumSession> It(GetWorld());It;++It){It->ActiveSpawn=CaveRespawn;It->ActiveCheckpoint=nullptr;}
  if(!CaveEventSeen && FVector::Dist2D(P->GetActorLocation(),SealLocation)<600 && P->GetActorLocation().Z<-500){CaveEventSeen=true;UE_LOG(LogTemp,Display,TEXT("R4_CAVE_SEAL_DISCOVERED"));}
  if(ReturnDoor && ReturnDoor->IsOpen && FVector::DotProduct(P->GetActorLocation()-ReturnDoor->GetActorLocation(),ReturnDoor->UnlockSide)<-110 && FMath::Abs(P->GetActorLocation().Z-ReturnDoor->GetActorLocation().Z-100)<180){
   ReturnedFromCave=true;SetLayer(TEXT("R4_AfterReturn"),true);SetMonsters(true);
   for(TActorIterator<ATVMuseumSession> It(GetWorld());It;++It)It->ActiveSpawn=ReturnRespawn;
   UE_LOG(LogTemp,Display,TEXT("R4_RETURNED_TO_RUINS monsters_released=%d"),Monsters.Num());
  }
 }
}

ATVMuseumCave::ATVMuseumCave(){Shell=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ContinuousRockShell"));RootComponent=Shell;Shell->SetMobility(EComponentMobility::Static);Shell->SetCollisionProfileName(TEXT("BlockAll"));Shell->bUseComplexAsSimpleCollision=true;Shell->SetCanEverAffectNavigation(true);Rocks=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("RockClusters"));Rocks->SetupAttachment(RootComponent);Rocks->SetMobility(EComponentMobility::Static);Rocks->SetCollisionProfileName(TEXT("BlockAll"));Rocks->SetCanEverAffectNavigation(true);}
void ATVMuseumCave::OnConstruction(const FTransform& T){Super::OnConstruction(T);BuildCave();}
void ATVMuseumCave::BuildCave(){
 if(FloorPath.Num()<2 || HalfWidths.Num()!=FloorPath.Num() || Heights.Num()!=FloorPath.Num())return;
 constexpr int Sides=32;TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Tri;TArray<FVector> Samples;TArray<float> Width,High;
 for(int I=0;I<FloorPath.Num()-1;++I){int Count=FMath::Max(2,FMath::CeilToInt(FVector::Dist2D(FloorPath[I],FloorPath[I+1])/120));for(int J=0;J<Count;++J){float T=float(J)/Count;auto A=FloorPath[FMath::Max(0,I-1)],B=FloorPath[I],C=FloorPath[I+1],E=FloorPath[FMath::Min(FloorPath.Num()-1,I+2)];Samples.Add(.5*((2*B)+(-A+C)*T+(2*A-5*B+4*C-E)*T*T+(-A+3*B-3*C+E)*T*T*T));Width.Add(FMath::Lerp(HalfWidths[I],HalfWidths[I+1],T));High.Add(FMath::Lerp(Heights[I],Heights[I+1],T));}}
 Samples.Add(FloorPath.Last());Width.Add(HalfWidths.Last());High.Add(Heights.Last());float Along=0;
 for(int I=0;I<Samples.Num();++I){FVector D=(Samples[FMath::Min(I+1,Samples.Num()-1)]-Samples[FMath::Max(0,I-1)]);D.Z=0;FVector Side=FVector(-D.Y,D.X,0).GetSafeNormal();if(I)Along+=FVector::Dist(Samples[I],Samples[I-1]);
  for(int J=0;J<Sides;++J){float A=2*PI*J/Sides,C=FMath::Cos(A),S=FMath::Sin(A);float Noise=FMath::PerlinNoise2D(FVector2D(I*.31f,J*.39f));FVector P=Samples[I]+Side*(S*Width[I]*(1+.08f*Noise));P.Z=Samples[I].Z+(C<-.65f?0:High[I]*.5f*(1+C)*(1+.10f*Noise));V.Add(P);N.Add((Side*(-S)+FVector(0,0,-C)).GetSafeNormal());UV.Add(FVector2D(Along/240.f,J*Width[I]*2*PI/Sides/240.f));}
 }
 for(int I=0;I<Samples.Num()-1;++I)for(int J=0;J<Sides;++J){int A=I*Sides+J,B=I*Sides+(J+1)%Sides,C=A+Sides,E=B+Sides;FVector Mid=(V[A]+V[B]+V[C]+V[E])*.25;bool Open=false;
  if(FMath::Cos(2*PI*(J+.5f)/Sides)>0)for(auto R:CeilingOpenings){float X0=FMath::Min(FMath::Min(V[A].X,V[B].X),FMath::Min(V[C].X,V[E].X)),X1=FMath::Max(FMath::Max(V[A].X,V[B].X),FMath::Max(V[C].X,V[E].X)),Y0=FMath::Min(FMath::Min(V[A].Y,V[B].Y),FMath::Min(V[C].Y,V[E].Y)),Y1=FMath::Max(FMath::Max(V[A].Y,V[B].Y),FMath::Max(V[C].Y,V[E].Y));if(X0<R.Z && X1>R.X && Y0<R.W && Y1>R.Y){Open=true;break;}}
  if(!Open)Tri.Append({A,B,C,B,E,C,C,B,A,C,E,B});
 }
 // The far end connects into the enclosed maintenance annex; do not cap the walkable exit.
 for(int End:{0}){int Center=V.Num();FVector P=Samples[End]+FVector(0,0,High[End]*.5);V.Add(P);N.Add(FVector::ForwardVector);UV.Add(FVector2D::ZeroVector);for(int J=0;J<Sides;++J){int A=End*Sides+J,B=End*Sides+(J+1)%Sides;Tri.Append({Center,A,B,Center,B,A});}}
 Shell->CreateMeshSection(0,V,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),true);
}

ATVMuseumIntroQA::ATVMuseumIntroQA(){PrimaryActorTick.bCanEverTick=true;}
void ATVMuseumIntroQA::Tick(float D){
 Super::Tick(D);if(!FParse::Param(FCommandLine::Get(),TEXT("MuseumIntroQA")))return;Time+=D;auto PC=GetWorld()->GetFirstPlayerController();auto P=PC?PC->GetPawn():nullptr;if(!P)return;ATVMuseumPhase* Story=nullptr;for(TActorIterator<ATVMuseumPhase> It(GetWorld());It;++It){Story=*It;break;}if(!Story)return;
 auto End=[this](){
#if WITH_EDITOR
 if(GEditor){GEditor->RequestEndPlayMap();return;}
#endif
 FPlatformMisc::RequestExit(false);
 };
 auto Test=[](const TCHAR* N,bool OK){UE_LOG(LogTemp,Display,TEXT("R4_INTRO_%s %s"),N,OK?TEXT("PASS"):TEXT("FAIL"));};
 auto MonstersVisible=[this](){int Count=0;for(TActorIterator<ACharacter> It(GetWorld());It;++It){auto N=It->GetClass()->GetName();if((N.Contains(TEXT("Ghoul")) || N.Contains(TEXT("Cobra"))) && !It->IsHidden())++Count;}return Count;};
 auto Walk=[this,PC,P](const TArray<FVector>& Route){if(Index>=Route.Num())return true;if(FVector::Dist2D(P->GetActorLocation(),Route[Index])<110 && FMath::Abs(P->GetActorLocation().Z-Route[Index].Z)<220){UE_LOG(LogTemp,Display,TEXT("R4_INTRO_WAYPOINT stage=%d index=%d pos=%s"),Stage,Index,*P->GetActorLocation().ToString());++Index;Since=Time;}if(Index<Route.Num())UAIBlueprintHelperLibrary::SimpleMoveToLocation(PC,Route[Index]);return Index>=Route.Num();};
 if(Time<8)return;
 if(Stage==0){Test(TEXT("STARTS_IN_INTACT_MUSEUM"),P->GetActorLocation().Z>0 && !Story->EarthquakeOccurred);Test(TEXT("NO_MONSTERS_BEFORE"),MonstersVisible()==0);P->CustomTimeDilation=2;Previous=P->GetActorLocation();Since=Time;Stage=1;Index=0;}
 if(FVector::Dist(P->GetActorLocation(),Previous)>1400){++Jumps;UE_LOG(LogTemp,Error,TEXT("R4_INTRO_UNEXPECTED_JUMP pos=%s"),*P->GetActorLocation().ToString());}Previous=P->GetActorLocation();
 if(Stage==1 && Walk(BeforeRoute)){PC->StopMovement();Test(TEXT("DOOR_LOCKED_FROM_OFFICES"),Story->ReturnDoor && !Story->ReturnDoor->CanOpenFrom(P->GetActorLocation(),true));PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1));Stage=2;Since=Time;}
 else if(Stage==2 && Time-Since>1){PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0));Test(TEXT("OFFICE_INTERACTION_CANNOT_OPEN"),!Story->ReturnDoor->IsOpen);UAIBlueprintHelperLibrary::SimpleMoveToLocation(PC,Story->CollapseCenter);Stage=3;Since=Time;}
 else if(Stage==3 && Story->EarthquakeOccurred){PC->StopMovement();Stage=4;Since=Time;}
 else if(Stage==4 && P->GetActorLocation().Z<-650 && Time-Since>4){Test(TEXT("PHYSICAL_FALL"),P->GetActorLocation().Z<-650);Test(TEXT("MONSTERS_HIDDEN_IN_CAVE"),MonstersVisible()==0);Index=0;Stage=5;Since=Time;}
 else if(Stage==5 && Walk(CaveRoute)){PC->StopMovement();Test(TEXT("SEAL_DISCOVERED"),Story->CaveEventSeen);Test(TEXT("DOOR_OPENS_FROM_CAVE"),Story->ReturnDoor->CanOpenFrom(P->GetActorLocation(),false));PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1));Stage=6;Since=Time;}
 else if(Stage==6){
  // Inject edges on several frames: the controller's input flush can precede this test actor tick.
  if(!Story->ReturnDoor->IsOpen && Time-Since<5){
   float Prev=Time-Since-D,Now=Time-Since;
   if(FMath::FloorToInt(Prev*3)!=FMath::FloorToInt(Now*3)){
    PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0));
    FVector Surface;Story->ReturnDoor->Panel->GetClosestPointOnCollision(P->GetActorLocation(),Surface);FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(P);GetWorld()->LineTraceSingleByChannel(Hit,P->GetActorLocation()+FVector(0,0,30),Surface,ECC_Visibility,Params);
    auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>();UE_LOG(LogTemp,Display,TEXT("R4_DOOR_DEBUG pos=%s target=%s hit=%s prompt=%s feedback=%s"),*P->GetActorLocation().ToString(),*Surface.ToString(),Hit.GetActor()?*Hit.GetActor()->GetActorNameOrLabel():TEXT("none"),GM?*GM->Prompt:TEXT("none"),GM?*GM->Feedback:TEXT("none"));
   }else PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1));
  }
  if((Story->ReturnDoor->IsOpen && Time-Since>2) || Time-Since>6){PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0));Test(TEXT("CAVE_UNLOCK_INTERACTION"),Story->ReturnDoor->IsOpen);if(!Story->ReturnDoor->IsOpen){End();return;}Stage=7;Index=0;Since=Time;}
 }
 else if(Stage==7 && Walk(ReturnRoute)){PC->StopMovement();Test(TEXT("RETURNED_AFTER_QUAKE"),Story->ReturnedFromCave);Test(TEXT("MONSTERS_APPEAR_AFTER_RETURN"),MonstersVisible()>0);Test(TEXT("SHORTCUT_BOTH_WAYS"),Story->ReturnDoor->CanOpenFrom(Story->ReturnDoor->GetActorLocation()+FVector(200,0,100),false) && Story->ReturnDoor->CanOpenFrom(Story->ReturnDoor->GetActorLocation()-FVector(200,0,100),false));Test(TEXT("NO_TELEPORTS"),Jumps==0);UE_LOG(LogTemp,Display,TEXT("R4_INTRO_DONE"));P->CustomTimeDilation=1;Stage=8;Since=Time;}
 else if(Stage==8 && Time-Since>2){End();return;}
 if(Stage<8 && Time-Since>65){UE_LOG(LogTemp,Error,TEXT("R4_INTRO_BLOCKED stage=%d index=%d pos=%s"),Stage,Index,*P->GetActorLocation().ToString());End();}
}


void ATVMuseumPhase::RefreshMonsterState(){SetMonsters(ReturnedFromCave);}
ATVMuseumEnemyZone::ATVMuseumEnemyZone(){PrimaryActorTick.bCanEverTick=true;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));}
void ATVMuseumEnemyZone::Tick(float D){
 Super::Tick(D);if(Activated)return;auto PC=GetWorld()->GetFirstPlayerController();auto P=PC?PC->GetPawn():nullptr;auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>();if(!P || !GM || GM->ProgressStage<RequiredStage)return;
 ATVMuseumPhase* Phase=nullptr;for(TActorIterator<ATVMuseumPhase> It(GetWorld());It;++It){Phase=*It;break;}if(!Phase || !Phase->ReturnedFromCave)return;
 auto Delta=P->GetActorLocation()-GetActorLocation();if(FMath::Abs(Delta.X)>HalfSize.X || FMath::Abs(Delta.Y)>HalfSize.Y || FMath::Abs(Delta.Z)>HalfSize.Z)return;
 Activated=true;for(auto C:Enemies)if(IsValid(C))C->Tags.AddUnique(TEXT("R7_ZoneActive"));Phase->RefreshMonsterState();UE_LOG(LogTemp,Display,TEXT("R7_ENCOUNTER_ACTIVATED %s enemies=%d"),*GetName(),Enemies.Num());
}
