#include "MuseumSystems.h"
#include "MuseumInput.h"
#include "LHForms.h"
#include "MuseumWorld.h"
#include "MuseumPhase.h"
#include "MuseumStealth.h"
#include "TanVienPreview.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "NavigationSystem.h"
#include "EngineUtils.h"
#include "Components/WidgetComponent.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/BehaviorTree.h"
#include "Components/CapsuleComponent.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#if WITH_EDITOR
#include "Editor.h"
#endif

ATVMuseumLift::ATVMuseumLift(){
 PrimaryActorTick.bCanEverTick=true;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("LiftRoot"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 Platform=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MovingPlatform"));Platform->SetupAttachment(RootComponent);Platform->SetStaticMesh(Cube.Object);Platform->SetRelativeScale3D(FVector(6,6,.4));Platform->SetCollisionProfileName(TEXT("BlockAll"));Platform->SetMobility(EComponentMobility::Movable);
 BottomGate=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BottomSafetyGate"));BottomGate->SetupAttachment(RootComponent);BottomGate->SetStaticMesh(Cube.Object);BottomGate->SetRelativeScale3D(FVector(.12,6,2.6));
 RearGate=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RearSafetyGate"));RearGate->SetupAttachment(RootComponent);RearGate->SetStaticMesh(Cube.Object);RearGate->SetRelativeScale3D(FVector(6,.12,2.6));
 TopGate=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TopSafetyGate"));TopGate->SetupAttachment(RootComponent);TopGate->SetStaticMesh(Cube.Object);TopGate->SetRelativeScale3D(FVector(.12,6,2.6));
}
void ATVMuseumLift::UpdateCar(){
 Platform->SetRelativeLocation(FVector(0,0,CurrentHeight-20));BottomGate->SetRelativeLocation(FVector(300,0,130));TopGate->SetRelativeLocation(FVector(300,0,TravelHeight+130));
 RearGate->SetRelativeLocation(FVector(0,300,130));bool Rear=RearGroundAccess && (IsMoving || CurrentHeight>5);RearGate->SetVisibility(Rear);RearGate->SetCollisionEnabled(Rear?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 bool B=IsMoving || CurrentHeight>5,T=IsMoving || FMath::Abs(CurrentHeight-TravelHeight)>5;
 BottomGate->SetVisibility(B);BottomGate->SetCollisionEnabled(B?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);TopGate->SetVisibility(T);TopGate->SetCollisionEnabled(T?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
}
void ATVMuseumLift::OnConstruction(const FTransform& T){Super::OnConstruction(T);UpdateCar();}
FVector ATVMuseumLift::InteractionPoint(FVector Position) const{
 const float Z=FMath::Abs(Position.Z-GetActorLocation().Z-TravelHeight-100)<250?TravelHeight:0;
 const bool Inside=FVector::Dist2D(Position,GetActorLocation())<240;
 if(RearGroundAccess && Z==0 && !Inside && Position.Y>GetActorLocation().Y+150)return GetActorLocation()+FVector(0,300,100);
 return GetActorLocation()+FVector(Inside?0:300,0,Z+100);
}
bool ATVMuseumLift::RequestRide(APlayerController* PC){
 if(IsMoving || !PC || !PC->GetPawn())return false;auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>();if(!GM || GM->ProgressStage<RequiredStage){if(GM)GM->Feedback=TEXT("Can khoi phuc dien o phong may.");return false;}
 auto P=PC->GetPawn();FVector Pos=P->GetActorLocation();const float At=FMath::Abs(Pos.Z-GetActorLocation().Z-TravelHeight-100)<250?TravelHeight:0;
 if(FVector::Dist(Pos,InteractionPoint(Pos))>260)return false;
 FromHeight=CurrentHeight;Elapsed=0;Rider.Reset();RiderPC.Reset();
 if(FMath::Abs(CurrentHeight-At)>5){ToHeight=At;IsMoving=true;GM->Feedback=TEXT("Thang dang tro lai. Cho thang roi buoc vao san.");UpdateCar();return true;}
 if(FVector::Dist2D(Pos,GetActorLocation())>235){GM->Feedback=TEXT("Buoc vao giua san thang roi nhan E.");return false;}
 ToHeight=At<TravelHeight*.5f?TravelHeight:0;Rider=P;RiderPC=PC;RiderStart=Pos;IsMoving=true;PC->StopMovement();PC->SetIgnoreMoveInput(true);
 if(auto C=Cast<ACharacter>(P)){C->GetCharacterMovement()->StopMovementImmediately();C->GetCharacterMovement()->SetMovementMode(MOVE_Flying);}
 GM->Feedback=TEXT("Thang dich vu dang di chuyen.");UpdateCar();UE_LOG(LogTemp,Display,TEXT("R6_LIFT_STARTED from=%.0f to=%.0f"),FromHeight,ToHeight);return true;
}
void ATVMuseumLift::Tick(float D){
 Super::Tick(D);if(!IsMoving)return;Elapsed+=D;float T=FMath::Clamp(Elapsed/FMath::Max(Duration,.1f),0.f,1.f);float Smooth=T*T*(3-2*T);CurrentHeight=FMath::Lerp(FromHeight,ToHeight,Smooth);UpdateCar();
 if(auto P=Rider.Get())P->SetActorLocation(RiderStart+FVector(0,0,CurrentHeight-FromHeight),false);
 if(T>=1){IsMoving=false;UpdateCar();if(auto C=Cast<ACharacter>(Rider.Get()))C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);if(auto PC=RiderPC.Get())PC->ResetIgnoreMoveInput();Rider.Reset();RiderPC.Reset();UE_LOG(LogTemp,Display,TEXT("R6_LIFT_ARRIVED height=%.0f"),CurrentHeight);}
}

// Only called by the new map's encounter coordinator. Reuse existing widget components
// and controller assets; do not alter shared Blueprint defaults or hide script errors.
static bool MuseumInitializeActorReferences(ACharacter* Actor){
 if(!IsValid(Actor))return true;
 bool Ready=true;
 if(Actor->GetClass()->GetName().Contains(TEXT("BP_Ghoul")) || Actor->GetClass()->GetName().Contains(TEXT("BladeGhoul"))){
  FObjectPropertyBase* UI=FindFProperty<FObjectPropertyBase>(Actor->GetClass(),TEXT("FloatingUI"));
  if(UI && !IsValid(UI->GetObjectPropertyValue_InContainer(Actor))){
   UUserWidget* Widget=nullptr;TInlineComponentArray<UWidgetComponent*> Components(Actor);
   for(auto C:Components){C->InitWidget();UUserWidget* Candidate=C->GetUserWidgetObject();if(Candidate && Candidate->IsA(UI->PropertyClass)){Widget=Candidate;break;}}
   if(Widget){UI->SetObjectPropertyValue_InContainer(Actor,Widget);UE_LOG(LogTemp,Display,TEXT("MUSEUM_UI_READY %s component_widget=%s"),*Actor->GetName(),*Widget->GetClass()->GetName());}
   else{Ready=false;}
  }
 }
 if(Actor->GetClass()->GetName().Contains(TEXT("AntBronze")) || Actor->GetClass()->GetName().Contains(TEXT("BladeGhoul"))){
  AAIController* Controller=Cast<AAIController>(Actor->GetController());
  if(!Controller){Actor->SpawnDefaultController();Controller=Cast<AAIController>(Actor->GetController());}
  if(Controller && !Controller->GetBlackboardComponent()){
   UBehaviorTree* Tree=Actor->GetClass()->GetName().Contains(TEXT("BladeGhoul"))?LoadObject<UBehaviorTree>(nullptr,TEXT("/Game/ThirdPerson/Blueprints/Monster/BladeGhoul/BT_BladeGhoul.BT_BladeGhoul")):nullptr;
   UBlackboardData* Data=Tree?Tree->BlackboardAsset.Get():LoadObject<UBlackboardData>(nullptr,TEXT("/Game/ThirdPerson/Blueprints/Monster/Cobra/BB_Cobra.BB_Cobra"));UBlackboardComponent* Board=nullptr;
   if(!Data || !Controller->UseBlackboard(Data,Board))Ready=false;
   else UE_LOG(LogTemp,Display,TEXT("MUSEUM_BLACKBOARD_READY %s"),*Actor->GetName());
  }else if(!Controller)Ready=false;
 }
 return Ready;
}
void ATVMuseumEncounter::InitializeMapReferences(){
 for(int32 I=ReferenceActors.Num()-1;I>=0;--I)if(MuseumInitializeActorReferences(ReferenceActors[I].Get()))ReferenceActors.RemoveAtSwap(I);
}

static float MuseumHealth(UObject* Object) {
 if(!Object)return -1;
 for(TFieldIterator<FNumericProperty> It(Object->GetClass());It;++It) {
  FString N=It->GetName().ToLower();
  if(N==TEXT("health") || N==TEXT("currenthealth") || N==TEXT("hp") || N==TEXT("currenthp")) {
   const void* P=It->ContainerPtrToValuePtr<void>(Object);
   return It->IsFloatingPoint()?float(It->GetFloatingPointPropertyValue(P)):float(It->GetSignedIntPropertyValue(P));
  }
 }
 if(AActor* A=Cast<AActor>(Object)){TInlineComponentArray<UActorComponent*> Components(A);for(auto C:Components){float H=MuseumHealth(C);if(H>=0)return H;}}
 return -1;
}
static bool MuseumDead(UObject* Object){
 if(!Object)return true;
 if(FBoolProperty* Dead=FindFProperty<FBoolProperty>(Object->GetClass(),TEXT("bIsDead")))if(Dead->GetPropertyValue_InContainer(Object))return true;
 if(MuseumHealth(Object)==0)return true;
 if(AActor* A=Cast<AActor>(Object)){TInlineComponentArray<UActorComponent*> Components(A);for(auto C:Components)if(MuseumDead(C))return true;}
 return false;
}
// Test input changes the same CurrentHP field the project's combat Stats component owns.
static bool MuseumSetTestHP(UObject* Object,float Value){
 if(!Object)return false;
 if(FNumericProperty* HP=FindFProperty<FNumericProperty>(Object->GetClass(),TEXT("CurrentHP"))){void* P=HP->ContainerPtrToValuePtr<void>(Object);if(HP->IsFloatingPoint())HP->SetFloatingPointPropertyValue(P,Value);else HP->SetIntPropertyValue(P,int64(Value));return true;}
 if(AActor* A=Cast<AActor>(Object)){TInlineComponentArray<UActorComponent*> Components(A);for(auto C:Components)if(MuseumSetTestHP(C,Value))return true;}return false;
}
void UTVEditorTools::MuseumQAInteract(APlayerController* PC,bool Pressed){if(PC && PC->GetWorld()->WorldType==EWorldType::PIE)PC->InputKey(FInputKeyParams(EKeys::E,Pressed?IE_Pressed:IE_Released,Pressed?1.f:0.f));}
void UTVEditorTools::MuseumQAKey(APlayerController* PC,FName Key,bool Pressed){if(PC && PC->GetWorld()->WorldType==EWorldType::PIE)PC->InputKey(FInputKeyParams(FKey(Key),Pressed?IE_Pressed:IE_Released,Pressed?1.f:0.f));}
bool UTVEditorTools::MuseumQASetHP(AActor* Actor,float Value){return Actor && Actor->GetWorld()->WorldType==EWorldType::PIE && MuseumSetTestHP(Actor,Value);}
static void MuseumRepairMissingStats(AActor* Actor){
 if(!Actor || MuseumHealth(Actor)<0 || MuseumHealth(Actor)>1.1f)return;
 const FString Name=Actor->GetClass()->GetName();
 const bool IsAnt=Name.Contains(TEXT("AntBronze")) || Name.Contains(TEXT("BladeGhoul")),IsQuan=Name.Contains(TEXT("BP_Quan")),IsGhoul=Name.Contains(TEXT("BP_Ghoul"));
 if(!IsAnt && !IsQuan && !IsGhoul)return;
 const float HP=IsAnt?1500.f:IsQuan?350.f:300.f,Strength=IsAnt?40.f:IsQuan?20.f:25.f;
 TInlineComponentArray<UActorComponent*> Components(Actor);
 for(auto C:Components){if(!C->GetClass()->GetName().Contains(TEXT("Stats")))continue;
  for(const TCHAR* Field:{TEXT("BaseStat"),TEXT("MaxStat")})if(FStructProperty* Stat=FindFProperty<FStructProperty>(C->GetClass(),Field)){
   void* Data=Stat->ContainerPtrToValuePtr<void>(C);
   for(TFieldIterator<FNumericProperty> It(Stat->Struct);It;++It){const FString N=It->GetName();float Value=-1;if(N.StartsWith(TEXT("Vitality_")))Value=HP;else if(N.StartsWith(TEXT("Strength_")))Value=Strength;else if(N.StartsWith(TEXT("Defense_")))Value=5;else if(N.StartsWith(TEXT("Stamina_")))Value=100;if(Value>=0){void* P=It->ContainerPtrToValuePtr<void>(Data);if(It->IsFloatingPoint())It->SetFloatingPointPropertyValue(P,Value);else It->SetIntPropertyValue(P,int64(Value));}}
  }
  MuseumSetTestHP(C,HP);
 }
 UE_LOG(LogTemp,Display,TEXT("MUSEUM_MISSING_STATS_REPAIRED %s HP=%.0f"),*Name,HP);
}
ATVMuseumLadder::ATVMuseumLadder() {PrimaryActorTick.bCanEverTick=true;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));Hatch=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SlidingLadderHatch"));Hatch->SetupAttachment(RootComponent);Hatch->SetMobility(EComponentMobility::Movable);static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));Hatch->SetStaticMesh(Cube.Object);Hatch->SetCollisionProfileName(TEXT("BlockAll"));}
bool ATVMuseumLadder::StartClimb(APlayerController* PC) {
 if(IsClimbing || !PC || !PC->GetPawn())return false;
 ATVGameMode* GM=GetWorld()->GetAuthGameMode<ATVGameMode>();if(!GM || GM->ProgressStage<RequiredStage)return false;
 APawn* P=PC->GetPawn();const bool Up=FVector::Dist(P->GetActorLocation(),BottomStand)<FVector::Dist(P->GetActorLocation(),TopStand);
 From=Up?BottomStand:TopStand;To=Up?TopStand:BottomStand;
 if(FVector::Dist(P->GetActorLocation(),From)>230)return false;
 Rider=P;RiderPC=PC;Elapsed=0;IsClimbing=true;ChangedAnimation=false;
 HatchClosedLocation=Hatch->GetRelativeLocation();Hatch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Hatch->SetRelativeLocation(HatchClosedLocation+FVector(0,450,0));
 PC->SetIgnoreMoveInput(true);P->SetActorEnableCollision(false);P->SetActorLocation(From);
 if(ACharacter* C=Cast<ACharacter>(P)) {
  C->GetCharacterMovement()->StopMovementImmediately();C->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
  if(ClimbAnimation && C->GetMesh()->GetSkeletalMeshAsset() && ClimbAnimation->GetSkeleton()==C->GetMesh()->GetSkeletalMeshAsset()->GetSkeleton()) {
   if(C->GetMesh()->GetAnimInstance())PreviousAnimClass=C->GetMesh()->GetAnimInstance()->GetClass();
   C->GetMesh()->PlayAnimation(ClimbAnimation,true);ChangedAnimation=true;
  }
 }
 return true;
}
void ATVMuseumLadder::Tick(float D) {
 Super::Tick(D);
 if(IsClimbing) {
  APawn* P=Rider.Get();if(!P){IsClimbing=false;Hatch->SetRelativeLocation(HatchClosedLocation);Hatch->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);return;}
  Elapsed+=D;const float A=FMath::Clamp(Elapsed/FMath::Max(Duration,.1f),0.f,1.f);FVector Position;
  if(To.Z>From.Z){Position=FMath::Lerp(From,To,FMath::Clamp((A-.7f)/.3f,0.f,1.f));Position.Z=FMath::Lerp(From.Z,To.Z,FMath::Clamp(A/.7f,0.f,1.f));}
  else{Position=FMath::Lerp(From,To,FMath::Clamp(A/.3f,0.f,1.f));Position.Z=FMath::Lerp(From.Z,To.Z,FMath::Clamp((A-.3f)/.7f,0.f,1.f));}P->SetActorLocation(Position);
  if(Elapsed>=Duration) {
   P->SetActorLocation(To);P->SetActorEnableCollision(true);
   if(ACharacter* C=Cast<ACharacter>(P)) {C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);if(ChangedAnimation && PreviousAnimClass)C->GetMesh()->SetAnimInstanceClass(PreviousAnimClass);}
   if(RiderPC.IsValid())RiderPC->ResetIgnoreMoveInput();IsClimbing=false;
   Hatch->SetRelativeLocation(HatchClosedLocation);Hatch->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
  }
  return;
 }
 APlayerController* PC=GetWorld()->GetFirstPlayerController();if(PC && PC->GetPawn() && TVInteractionPressed(PC))StartClimb(PC);
}
ATVMuseumEncounter::ATVMuseumEncounter(){PrimaryActorTick.bCanEverTick=true;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));}
void ATVMuseumEncounter::BeginPlay(){Super::BeginPlay();if(IsValid(Enemy)){EnemyClass=Enemy->GetClass();EnemyStart=Enemy->GetActorTransform();SeenAlive=true;}
 if(Awakening){for(TActorIterator<ACharacter> It(GetWorld());It;++It){const FString N=It->GetClass()->GetName();if(N.Contains(TEXT("BP_Ghoul")) || N.Contains(TEXT("AntBronze")) || N.Contains(TEXT("BladeGhoul"))){ReferenceActors.Add(*It);It->AddTickPrerequisiteActor(this);}}InitializeMapReferences();
  if(UNavigationSystemV1* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld())){
   Nav->GetDefaultNavDataInstance(FNavigationSystem::Create);
   for(TActorIterator<ANavMeshBoundsVolume> It(GetWorld());It;++It){
    FVector Center,Extent;It->GetActorBounds(false,Center,Extent);
    // Compatibility for already-open/saved copies created before the brush pivot fix.
    if(It->GetActorLocation().IsNearlyZero() && FMath::IsNearlyEqual(Extent.X,11500.f,1.f) && FMath::IsNearlyEqual(Extent.Y,6500.f,1.f)){
     It->GetRootComponent()->SetMobility(EComponentMobility::Movable);It->SetActorLocation(FVector(-6500,500,0));
    }
    Nav->OnNavigationBoundsUpdated(*It);
   }
   Nav->ReleaseInitialBuildingLock();Nav->Build();
  }
 }
}
void ATVMuseumEncounter::Tick(float D){
 Super::Tick(D);
 if(!ReferenceActors.IsEmpty())InitializeMapReferences();
 // Placed instances in this new map only. Preserve authored Stats values above the empty-row fallback.
 if(Awakening && !PreparedStats && GetWorld()->GetTimeSeconds()>1){for(TActorIterator<ACharacter> It(GetWorld());It;++It)MuseumRepairMissingStats(*It);PreparedStats=true;}
 if(Completed || !SeenAlive)return;
 ATVGameMode* GM=GetWorld()->GetAuthGameMode<ATVGameMode>();APlayerController* PC=GetWorld()->GetFirstPlayerController();
 if(!GM || !PC || GM->ProgressStage<RequiredStage)return;
 if(Awakening && !GM->HasAwakened && PC->GetPawn()) {
  float H=MuseumHealth(PC->GetPawn());if(H>0 && InitialPlayerHealth<=0)InitialPlayerHealth=H;
  auto Feet=[](AActor* A){if(ACharacter* C=Cast<ACharacter>(A))return float(A->GetActorLocation().Z-C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());return float(A->GetActorLocation().Z);};
  if(H>=0 && InitialPlayerHealth>0 && H<=InitialPlayerHealth*.5f && FVector::Dist2D(PC->GetPawn()->GetActorLocation(),EnemyStart.GetLocation())<900 && (!IsValid(Enemy) || FMath::Abs(Feet(PC->GetPawn())-Feet(Enemy))<120))GM->ActivateObjective(Awakening,PC);
 }
 if(IsValid(Enemy) && !Enemy->IsActorBeingDestroyed() && !MuseumDead(Enemy))return;
 if(Awakening && !GM->HasAwakened) {
  if(!GM->ActivateObjective(Awakening,PC))return;
  if(RespawnSecondPhase && !SecondPhase && EnemyClass) {
   FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
   Enemy=GetWorld()->SpawnActor<AActor>(EnemyClass,EnemyStart,Params);MuseumRepairMissingStats(Enemy);if(ACharacter* C=Cast<ACharacter>(Enemy))MuseumInitializeActorReferences(C);SecondPhase=true;return;
  }
 }
 GM->ProgressStage=FMath::Max(GM->ProgressStage,CompletesStage);Completed=true;
 UE_LOG(LogTemp,Display,TEXT("MUSEUM_ENCOUNTER_CLEARED stage=%d"),CompletesStage);
}
ATVMuseumCheckpoint::ATVMuseumCheckpoint(){
 Marker=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shrine"));RootComponent=Marker;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));Marker->SetStaticMesh(Cylinder.Object);Marker->SetRelativeScale3D(FVector(.8,.8,1.2));Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Sign=CreateDefaultSubobject<UTextRenderComponent>(TEXT("RestSign"));Sign->SetupAttachment(RootComponent);Sign->SetRelativeLocation(FVector(0,0,120));Sign->SetWorldSize(24);Sign->SetText(FText::FromString(TEXT("[E / Y] NGHI / CHECKPOINT")));Sign->SetTextRenderColor(FColor::Yellow);
}
ATVMuseumSession::ATVMuseumSession(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bTickEvenWhenPaused=true;}
bool ATVMuseumSession::ActivateCheckpoint(ATVMuseumCheckpoint* Point){
 auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>();auto PC=GetWorld()->GetFirstPlayerController();if(!GM || !PC || !PC->GetPawn() || !Point || GM->ProgressStage<Point->RequiredStage)return false;
 for(TActorIterator<ACharacter> It(GetWorld());It;++It){const FString N=It->GetClass()->GetName();if((N.Contains(TEXT("Ghoul")) || N.Contains(TEXT("AntBronze")) || N.Contains(TEXT("Cobra"))) && !MuseumDead(*It) && FVector::Dist2D(It->GetActorLocation(),Point->GetActorLocation())<750 && FMath::Abs(It->GetActorLocation().Z-Point->GetActorLocation().Z)<220)return false;}
 ActiveCheckpoint=Point;ActiveSpawn=Point->RespawnLocation;Point->Sign->SetText(FText::FromString(TEXT("CHECKPOINT DA KICH HOAT")));Point->Sign->SetTextRenderColor(FColor::Green);
 TInlineComponentArray<UActorComponent*> Components(PC->GetPawn());
 for(auto C:Components)if(FStructProperty* Stat=FindFProperty<FStructProperty>(C->GetClass(),TEXT("MaxStat"))){void* Data=Stat->ContainerPtrToValuePtr<void>(C);for(TFieldIterator<FNumericProperty> It(Stat->Struct);It;++It)if(It->GetName().StartsWith(TEXT("Vitality_")))MuseumSetTestHP(C,float(It->GetFloatingPointPropertyValue(It->ContainerPtrToValuePtr<void>(Data))));}
 UE_LOG(LogTemp,Display,TEXT("MUSEUM_CHECKPOINT_ACTIVATED stage=%d"),GM->ProgressStage);return true;
}
void ATVMuseumSession::Tick(float D){
 Super::Tick(D);auto GM=GetWorld()->GetAuthGameMode<ATVGameMode>();auto PC=GetWorld()->GetFirstPlayerController();if(!GM || !PC)return;APawn* P=PC->GetPawn();if(P)SeenPawn=true;
 if(P && P->GetActorLocation().X>-13095 && P->GetActorLocation().X<-11475 && P->GetActorLocation().Z<-650)MuseumSetTestHP(P,0);
 if(DeathDelay<0 && SeenPawn && (!P || MuseumDead(P)))DeathDelay=2.5f;
 if(DeathDelay>=0 && P && !MuseumDead(P))DeathDelay=-1;
 if(DeathDelay>=0){DeathDelay-=FMath::Max(D,1.f/60);if(DeathDelay>0)return;
  PC->SetPause(false);UWidgetLayoutLibrary::RemoveAllWidgets(PC);if(P){PC->UnPossess();P->Destroy();}
  FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  APawn* Next=GetWorld()->SpawnActor<APawn>(GM->HasAwakened?LacHongClass:QuanClass,ActiveSpawn,FRotator::ZeroRotator,Params);
  if(Next){PC->Possess(Next);MuseumRepairMissingStats(Next);PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;PC->ResetIgnoreMoveInput();PC->ResetIgnoreLookInput();UE_LOG(LogTemp,Display,TEXT("MUSEUM_CHECKPOINT_RESPAWN stage=%d key=%d awakened=%d"),GM->ProgressStage,GM->HasTechKey,GM->HasAwakened);}
  DeathDelay=-1;return;
 }
 if(P && TVInteractionPressed(PC))for(TActorIterator<ATVMuseumCheckpoint> It(GetWorld());It;++It)if(FVector::Dist(P->GetActorLocation(),It->GetActorLocation())<220){ActivateCheckpoint(*It);break;}
}
void ATVMuseumHUD::DrawHUD(){
 Super::DrawHUD();if(!Canvas || !PlayerOwner)return;
 ATVGameMode* GM=GetWorld()->GetAuthGameMode<ATVGameMode>();if(!GM)return;
 const TCHAR* Goals[]={TEXT("F2: Find the TECH KEY in the CONSERVATION STORE."),TEXT("F1: Use the key at TECHNICAL ACCESS. Restore power."),TEXT("Ride the service lift to F3. Reach F4 and survive BLADE GHOUL."),TEXT("Descend the escape stairs to F2. Speak to HAN."),TEXT("Use the TECH YARD exit. Find the RAVINE BRIDGE CONTROL."),TEXT("Cross the bridge. Release the RIDGE WINCH."),TEXT("Defeat XA TINH. The final door remains locked while the boss is alive."),TEXT("XA TINH defeated. Open the EXIT gate.")};
 FString IntroGoal;for(TActorIterator<ATVMuseumPhase> It(GetWorld());It;++It)if(!It->ReturnedFromCave){IntroGoal=!It->EarthquakeOccurred?(It->SawLockedDoor?TEXT("Cửa bảo trì bị chốt. Kiểm tra phòng lưu trữ bên cạnh."):TEXT("Khám phá khu di tích. Kiểm tra cửa bảo trì ở cuối khối văn phòng.")):(It->CaveEventSeen?TEXT("Tìm đường lên và mở chốt cửa từ phía hang."):TEXT("Bạn đã rơi xuống hang. Khám phá dấu tích phong ấn và tìm lối lên."));break;}
 DrawRect(FLinearColor(0,0,0,.65f),15,15,1000,130);
 DrawText(TEXT("TAN VIEN | WASD move | Mouse look | E / Y interact / climb | Ctrl / RB toggle crouch | Space jump"),FColor::White,28,25,nullptr,1.f);
 DrawText(IntroGoal.IsEmpty()?FString(Goals[FMath::Clamp(GM->ProgressStage,0,7)]):IntroGoal,FColor::Yellow,28,55,nullptr,1.05f);
 const ATVMuseumStealth* Stealth=nullptr;float BestScore=-1e9;
 if(IntroGoal.IsEmpty() && PlayerOwner->GetPawn())for(TActorIterator<ATVMuseumStealth> It(GetWorld());It;++It){
  if(!IsValid(It->Guard) || It->GuardDefeated || !It->Guard->ActorHasTag(TEXT("R7_RuntimeActive")))continue;
  const FVector Delta=PlayerOwner->GetPawn()->GetActorLocation()-It->Guard->GetActorLocation();const float Distance=Delta.Size2D();
  if(Distance>1500 || FMath::Abs(Delta.Z)>It->VerticalTolerance+60)continue;
  const float Score=It->Awareness*5000+(It->State==ETVStealthState::Chase?10000.f:0.f)-Distance;
  if(Score>BestScore){BestScore=Score;Stealth=*It;}
 }
 if(Stealth){
  DrawRect(FLinearColor(0,0,0,.6f),15,155,620,65);DrawText(FString(TEXT("LEN LUT | CTRL / RB: CUI / DUNG | "))+Stealth->StateLabel(),FColor::White,28,163,nullptr,1.f);DrawRect(FLinearColor(.15f,.15f,.15f,1),28,193,240,10);DrawRect(FLinearColor(1,.6f,.03f,1),28,193,240*Stealth->Awareness,10);
 }
 if(auto P=PlayerOwner->GetPawn())if(auto Forms=P->FindComponentByClass<UTVLHFormsComponent>()){
  const TCHAR* Names[]={TEXT("Avian"),TEXT("Elephant"),TEXT("Rooster"),TEXT("Horse")};
  DrawRect(FLinearColor(0,0,0,.6f),15,230,850,36);DrawText(FString::Printf(TEXT("LH: %s | 1 / UP: Avian | 2 / RIGHT: Elephant | 3 / DOWN: Rooster | 4 / LEFT: Horse"),Names[FMath::Clamp(int32(Forms->CurrentForm),0,3)]),FColor::White,28,239,nullptr,1.f);
 }
 DrawText(GM->Prompt,FColor::Cyan,28,85,nullptr,1.1f);DrawText(GM->Feedback,FColor::White,28,112,nullptr,1.f);
}
ATVMuseumQA::ATVMuseumQA(){PrimaryActorTick.bCanEverTick=true;}
static FVector MuseumFixture(FVector V){
 const float X=V.X,Y=V.Y;V.X*=1.35;V.Y*=1.35;
 if(X<-3600){auto Smooth=[](float T){T=FMath::Clamp(T,0.f,1.f);return T*T*(3-2*T);};float Old=X<-12500?100:X<-9100?100-300*Smooth((Y-3300)/1700):-200*Smooth((Y-3300)/1700);float Ground=ATVMuseumTerrain::SurfaceHeight(V.X,V.Y);if(FMath::Abs(X+9100)<600 && FMath::Abs(Y-5500)<500){Old=-200;Ground=200;}V.Z=Ground+V.Z-Old;}
 return V;
}
void ATVMuseumQA::Tick(float D){
 Super::Tick(D);if(!FParse::Param(FCommandLine::Get(),TEXT("MuseumQA")))return;
 ATVGameMode* GM=GetWorld()->GetAuthGameMode<ATVGameMode>();APlayerController* PC=GetWorld()->GetFirstPlayerController();APawn* P=PC?PC->GetPawn():nullptr;if(!GM || !P)return;Time+=D;
 auto Move=[P,PC](FVector V, float Yaw=90.f){P->SetActorLocation(V,false,nullptr,ETeleportType::TeleportPhysics);if(ACharacter* C=Cast<ACharacter>(P))C->GetCharacterMovement()->StopMovementImmediately();PC->SetControlRotation(FRotator(0,Yaw,0));};
 auto Press=[PC](){PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.0));};auto Release=[PC](){PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.0));};
 auto Test=[](const TCHAR* N,bool OK){UE_LOG(LogTemp,Display,TEXT("MUSEUM_QA_%s %s"),N,OK?TEXT("PASS"):TEXT("FAIL"));};
 if(Step==0 && Time>2){Move(MuseumFixture(FVector(-150,650,100)));Test(TEXT("NO_KEY_TECH"),TechnicalDoor && !TechnicalDoor->CanOpenFrom(P->GetActorLocation(),false));Test(TEXT("RETURN_WRONG_SIDE"),ReturnDoor && !ReturnDoor->CanOpenFrom(ReturnDoor->GetActorLocation()-FVector(0,150,0),true));WalkStart=P->GetActorLocation();PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));++Step;}
 else if(Step==1 && Time>5){PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));Test(TEXT("QUAN_MOVEMENT"),FVector::Dist2D(WalkStart,P->GetActorLocation())>100);FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MuseumQA/01_han_vista.png"),false,false);++Step;}
 else if(Step==2 && Time>6){Move(Key->GetActorLocation()+FVector(0,-150,0));Press();++Step;}
 else if(Step==3 && Time>7){Release();Test(TEXT("KEY"),GM->HasTechKey && GM->ProgressStage==1);Move(ReturnDoor->GetActorLocation()+FVector(0,150,100));++Step;}
 else if(Step==4 && Time>8){Move(ReturnDoor->GetActorLocation()+FVector(0,120,100));Press();++Step;}
 else if(Step==5 && Time>9){Release();Test(TEXT("RETURN_SHORTCUT"),ReturnDoor->IsOpen);UE_LOG(LogTemp,Display,TEXT("MUSEUM_RETURN_DEBUG pos=%s prompt=%s feedback=%s"),*P->GetActorLocation().ToString(),*GM->Prompt,*GM->Feedback);FVector Surface;ReturnDoor->Panel->GetClosestPointOnCollision(P->GetActorLocation(),Surface);FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(P);GetWorld()->LineTraceSingleByChannel(Hit,P->GetActorLocation()+FVector(0,0,30),Surface,ECC_Visibility,Params);UE_LOG(LogTemp,Display,TEXT("MUSEUM_RETURN_TRACE target=%s hit=%s"),*Surface.ToString(),*GetNameSafe(Hit.GetActor()));Move(Objectives[0]->GetActorLocation()+FVector(0,-150,0));++Step;}
 else if(Step==6 && Time>10){Press();++Step;}
 else if(Step==7 && Time>11){Release();Test(TEXT("POWER"),GM->ProgressStage==2);Move(Ladder->BottomStand);++Step;}
 else if(Step==8 && Time>12){Press();++Step;}
 else if(Step==9 && Time>13){Release();++Step;}
 else if(Step==10 && Time>17){Test(TEXT("LADDER"),!Ladder->IsClimbing && FMath::Abs(P->GetActorLocation().Z-Ladder->TopStand.Z)<100);Move(Ant->GetActorLocation()+FVector(-500,0,0),0);++Step;}
 else if(Step==11 && Time>19){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MuseumQA/06_blade_ghoul.png"),false,false);Test(TEXT("STATS_HP_INPUT"),MuseumSetTestHP(P,MuseumHealth(P)*.4f));++Step;}
 else if(Step==12 && Time>21){Test(TEXT("AWAKENING"),GM->HasAwakened && PC->GetPawn()->GetClass()->GetName().Contains(TEXT("BP_LH18")));Test(TEXT("BLADE_HP_INPUT"),Ant && MuseumSetTestHP(Ant->Enemy,0));++Step;}
 else if(Step==13 && Time>22){Test(TEXT("BLADE_GATE"),GM->ProgressStage==3);Move(Objectives[1]->GetActorLocation()+FVector(0,-150,0));Press();++Step;}
 else if(Step==14 && Time>23){Release();Test(TEXT("HAN"),GM->ProgressStage==4);Move(Objectives[2]->GetActorLocation()+FVector(0,-150,0));++Step;}
 else if(Step==15 && Time>24){Press();++Step;}
 else if(Step==16 && Time>25){Release();Test(TEXT("BRIDGE"),GM->ProgressStage==5);Move(Objectives[3]->GetActorLocation()+FVector(0,-150,0));++Step;}
 else if(Step==17 && Time>26){Press();++Step;}
 else if(Step==18 && Time>27){Release();Test(TEXT("WINCH"),GM->ProgressStage==6);Test(TEXT("BOSS_BLOCKS_EXIT"),!ExitDoor->CanOpenFrom(ExitDoor->GetActorLocation(),true));Test(TEXT("BOSS_HP_INPUT"),Cobra && MuseumSetTestHP(Cobra->Enemy,0));++Step;}
 else if(Step==19 && Time>29){Test(TEXT("BOSS_UNLOCKS_EXIT"),GM->ProgressStage==7 && ExitDoor->CanOpenFrom(ExitDoor->GetActorLocation(),true));Move(MuseumFixture(FVector(-10800,2400,210)),0);FNavLocation NavPoint;auto Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());Test(TEXT("NAVIGATION"),Nav && Nav->ProjectPointToNavigation(MuseumFixture(FVector(-7300,2400,80)),NavPoint,FVector(200,200,200)));UE_LOG(LogTemp,Display,TEXT("MUSEUM_NAV_STATE system=%s world=%s main=%s building=%d"),*GetNameSafe(Nav),Nav?*GetNameSafe(Nav->GetWorld()):TEXT("None"),Nav?*GetNameSafe(Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)):TEXT("None"),Nav?int(UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld())):-1);for(TActorIterator<ARecastNavMesh> It(GetWorld());It;++It)UE_LOG(LogTemp,Display,TEXT("MUSEUM_NAV_DATA %s bounds=%s tiles=%d generation=%d"),*It->GetName(),*It->GetNavMeshBounds().ToString(),It->GetNavMeshTilesCount(),int(It->GetRuntimeGenerationMode()));++Step;}
 else if(Step==20 && Time>31){FNavLocation Point;auto Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());Test(TEXT("BOSS_NAVIGATION"),Nav && Nav->ProjectPointToNavigation(MuseumFixture(FVector(-13900,1500,180)),Point,FVector(200,200,200)));Test(TEXT("EXIT_NAVIGATION"),Nav && Nav->ProjectPointToNavigation(MuseumFixture(FVector(-16600,2400,180)),Point,FVector(200,200,200)));FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MuseumQA/02_forest.png"),false,false);++Step;}
 else if(Step==21 && Time>33){WalkStart=P->GetActorLocation();PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));++Step;}
 else if(Step==22 && Time>35){PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));Test(TEXT("LH18_MOVEMENT"),FVector::Dist2D(WalkStart,P->GetActorLocation())>100);Move(MuseumFixture(FVector(2300,-800,100)));++Step;}
 else if(Step==23 && Time>37){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MuseumQA/03_exhibition.png"),false,false);++Step;}
 else if(Step==24 && Time>38){Move(MuseumFixture(FVector(-2300,-800,100)));++Step;}
 else if(Step==25 && Time>40){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MuseumQA/04_offices.png"),false,false);++Step;}
 else if(Step==26 && Time>42){for(TActorIterator<ATVMuseumBridge> It(GetWorld());It;++It)if(!It->GateControl)Test(TEXT("MAIN_BRIDGE_LOWERED"),It->IsLowered);for(TActorIterator<ATVGate> It(GetWorld());It;++It)if(It->GateName.Contains(TEXT("S3"))){Test(TEXT("S3_REJECTS_EAST"),!It->CanOpenFrom(It->GetActorLocation()+FVector(150,0,0),true));Test(TEXT("S3_ACCEPTS_WEST"),It->CanOpenFrom(It->GetActorLocation()-FVector(150,0,0),true));It->RequestOpen(It->GetActorLocation()-FVector(150,0,0),true);}Move(MuseumFixture(FVector(-1100,2400,500)),0);++Step;}
 else if(Step==27 && Time>45){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MuseumQA/05_upper_floor.png"),false,false);for(TActorIterator<ATVMuseumBridge> It(GetWorld());It;++It)if(It->GateControl)Test(TEXT("SHORTCUT_BRIDGE_LOWERED"),It->IsLowered);++Step;}
 else if(Step==28 && Time>46){Move(MuseumFixture(FVector(-400,-600,100)));Press();++Step;}
 else if(Step==29 && Time>47){Release();for(TActorIterator<ATVMuseumSession> It(GetWorld());It;++It)Test(TEXT("CHECKPOINT_ACTIVE"),It->ActiveCheckpoint!=nullptr);P->Destroy();++Step;}
 else if(Step==30 && Time>50){Test(TEXT("CHECKPOINT_RESPAWN"),GM->ProgressStage==7 && GM->HasTechKey && GM->HasAwakened && P->GetClass()->GetName().Contains(TEXT("BP_LH18")) && FVector::Dist2D(P->GetActorLocation(),MuseumFixture(FVector(-400,-350,100)))<200);WalkStart=P->GetActorLocation();PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));FNavLocation Point;auto Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());Test(TEXT("BRIDGE_NAVIGATION"),Nav && Nav->ProjectPointToNavigation(MuseumFixture(FVector(-9100,5500,-100)),Point,FVector(200,200,200)));++Step;}
 else if(Step==31 && Time>52){PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));Test(TEXT("RESPAWN_CONTROL"),FVector::Dist2D(WalkStart,P->GetActorLocation())>100);for(TActorIterator<ACharacter> It(GetWorld());It;++It)if(*It!=P){It->SetActorEnableCollision(false);It->SetActorTickEnabled(false);It->GetCharacterMovement()->DisableMovement();if(auto AI=Cast<AAIController>(It->GetController()))AI->StopMovement();}Move(MuseumFixture(FVector(0,1400,500)),-90);PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));++Step;}
 else if(Step==32 && Time>56){PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));Test(TEXT("BALCONY_RUN_BLOCKED"),P->GetActorLocation().Z>450 && P->GetActorLocation().Y>1380);if(ACharacter* C=Cast<ACharacter>(P))C->LaunchCharacter(FVector(0,-1800,0),true,true);++Step;}
 else if(Step==33 && Time>58){UE_LOG(LogTemp,Display,TEXT("CAMPUS_BALCONY_STATE %s"),*P->GetActorLocation().ToString());Test(TEXT("BALCONY_KNOCKBACK_BLOCKED"),P->GetActorLocation().Z>450 && P->GetActorLocation().Y>1380);Move(MuseumFixture(FVector(-2850,4500,140)),0);WalkStart.Z=Time;PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));++Step;}
 else if(Step==34 && (Time-WalkStart.Z>25 || (P->GetActorLocation().Z>450 && P->GetActorLocation().X>-2565))){PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));Test(TEXT("MAIN_STAIRS_WALK"),P->GetActorLocation().Z>450 && P->GetActorLocation().X>-2565);if(ACharacter* C=Cast<ACharacter>(P))UE_LOG(LogTemp,Display,TEXT("MUSEUM_STAIRS_STATE pos=%s speed=%.1f step=%.1f mode=%d"),*P->GetActorLocation().ToString(),C->GetCharacterMovement()->MaxWalkSpeed,C->GetCharacterMovement()->MaxStepHeight,int(C->GetCharacterMovement()->MovementMode));Move(MuseumFixture(FVector(1150,1930,500)),-90);WalkStart.Z=Time;PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));++Step;}
 else if(Step==35 && Time-WalkStart.Z>8){PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));Test(TEXT("HAN_STAIRS_DESCEND"),P->GetActorLocation().Z<160 && P->GetActorLocation().Z>60 && P->GetActorLocation().Y<2160);Move(MuseumFixture(FVector(1150,1350,100)),180);WalkStart.Z=Time;PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));++Step;}
 else if(Step==36 && Time-WalkStart.Z>4){PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));Test(TEXT("HAN_DOOR_WALK"),P->GetActorLocation().X<1080 && P->GetActorLocation().Z>60 && P->GetActorLocation().Z<160);UE_LOG(LogTemp,Display,TEXT("MUSEUM_QA_DONE"));++Step;
#if WITH_EDITOR
  if(GetWorld()->WorldType==EWorldType::PIE && GEditor){GEditor->RequestEndPlayMap();return;}
#endif
  FPlatformMisc::RequestExit(false);
 }
}






