#include "TanVienPreview.h"
#include "MuseumInput.h"
#include "MuseumPhase.h"
#include "MuseumSystems.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Modules/ModuleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationSystem.h"
#if WITH_EDITOR
#include "Builders/CubeBuilder.h"
#include "Model.h"
#include "Components/BrushComponent.h"
#include "Editor.h"
#include "PlayInEditorDataTypes.h"
#endif

IMPLEMENT_MODULE(FDefaultModuleImpl, TanVienPreview)
void UTVEditorTools::MuseumQAWalk(APlayerController* PC,FVector Destination){if(PC && PC->GetWorld()->WorldType==EWorldType::PIE)UAIBlueprintHelperLibrary::SimpleMoveToLocation(PC,Destination);}
bool UTVEditorTools::StartMuseumPIE(){
#if WITH_EDITOR
 if(!GEditor || GEditor->PlayWorld)return false;
 FRequestPlaySessionParams Params;Params.SessionDestination=EPlaySessionDestinationType::InProcess;Params.WorldType=EPlaySessionWorldType::PlayInEditor;Params.GlobalMapOverride=TEXT("/Game/TanVien_Museum/Maps/LV_TanVien_Museum");Params.bAllowOnlineSubsystem=false;GEditor->RequestPlaySession(Params);return true;
#else
 return false;
#endif
}
AActor* UTVEditorTools::CreateNavigationBounds(UObject* WorldContext,FVector Center,FVector HalfSize) {
#if WITH_EDITOR
 UWorld* World=WorldContext?WorldContext->GetWorld():nullptr;if(!World)return nullptr;
 ANavMeshBoundsVolume* Volume=World->SpawnActor<ANavMeshBoundsVolume>(Center,FRotator::ZeroRotator);
 Volume->Brush=NewObject<UModel>(Volume,NAME_None,RF_Transactional);Volume->Brush->Initialize(Volume,false);
 UCubeBuilder* Builder=NewObject<UCubeBuilder>(Volume);Builder->X=HalfSize.X*2;Builder->Y=HalfSize.Y*2;Builder->Z=HalfSize.Z*2;
 Volume->BrushBuilder=Builder;Builder->Build(World,Volume);
 // CubeBuilder resets the actor to the editor pivot. Restore the requested world bounds.
 Volume->SetActorLocation(Center);
 Volume->GetBrushComponent()->Brush=Volume->Brush;
 Volume->GetBrushComponent()->BuildSimpleBrushCollision();Volume->GetBrushComponent()->ReregisterComponent();
 bool HasData=false;for(TActorIterator<ARecastNavMesh> It(World);It;++It){HasData=true;break;}
 if(!HasData){FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;World->SpawnActor<ARecastNavMesh>(ARecastNavMesh::StaticClass(),FVector::ZeroVector,FRotator::ZeroRotator,Params);}
 if(UNavigationSystemV1* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World)){Nav->OnNavigationBoundsUpdated(Volume);Nav->ReleaseInitialBuildingLock();Nav->Build();}
 return Volume;
#else
 return nullptr;
#endif
}

ATVGate::ATVGate() {
 PrimaryActorTick.bCanEverTick=true;
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
 Panel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorPanel"));
 Panel->SetupAttachment(RootComponent);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 Panel->SetStaticMesh(Cube.Object);
 Panel->SetRelativeScale3D(FVector(.35f,4.8f,3.6f));
 Panel->SetRelativeLocation(FVector(0,0,180));
 Panel->SetCollisionProfileName(TEXT("BlockAll"));
 Panel->SetMobility(EComponentMobility::Movable);
 Sign=CreateDefaultSubobject<UTextRenderComponent>(TEXT("DoorSign"));
 Sign->SetupAttachment(RootComponent);
 Sign->SetRelativeLocation(FVector(30,-210,420));
 Sign->SetWorldSize(35);
}
void ATVGate::OnConstruction(const FTransform& Transform) {
 Super::OnConstruction(Transform);
 Sign->SetText(FText::FromString(GateName));
 Sign->SetTextRenderColor(NeedsKey ? FColor(255,180,35) : FColor(45,240,100));
 if(SwingDoor){Panel->SetRelativeLocation(FVector(0,0,Panel->GetRelativeScale3D().Z*50));Panel->SetRelativeRotation(FRotator::ZeroRotator);}
}
bool ATVGate::CanOpenFrom(FVector Position, bool HasKey) const {
 if(IsOpen) return true;
 const ATVGameMode* GM=GetWorld()?GetWorld()->GetAuthGameMode<ATVGameMode>():nullptr;
 if(RequiredStage>0 && (!GM || GM->ProgressStage<RequiredStage)) return false;
 if(NeedsKey && !HasKey) return false;
 if(BackSideOnly && FVector::DotProduct(Position-GetActorLocation(),UnlockSide.GetSafeNormal()) < 20.f) return false;
 return true;
}
FString ATVGate::RequestOpen(FVector Position, bool HasKey) {
 if(IsOpen) return TEXT("Already open - shortcut available both ways.");
 const ATVGameMode* GM=GetWorld()?GetWorld()->GetAuthGameMode<ATVGameMode>():nullptr;
 if(RequiredStage>0 && (!GM || GM->ProgressStage<RequiredStage)) return TEXT("Complete the current objective before opening this door.");
 if(NeedsKey && !HasKey) return GetWorld() && GetWorld()->GetMapName().Contains(TEXT("LV_TanVien_Museum")) ? TEXT("LOCKED: find the TECH KEY in the CONSERVATION STORE.") : TEXT("LOCKED: find the TECH KEY in the SECURITY ROOM.");
 if(!CanOpenFrom(Position,HasKey)) return TEXT("BARRED FROM THE OTHER SIDE. Find the route around.");
 IsOpen=true;
 return NeedsKey ? TEXT("Tech key used. Door opening.") : TEXT("Latch released. Shortcut unlocked for this play session.");
}
void ATVGate::AdvanceGate(float DeltaSeconds) {
 if(IsOpen) {
  Lift=FMath::Min(Lift+FMath::Max(0.f,DeltaSeconds)*220.f,LiftHeight);
  if(SwingDoor){const float A=FMath::DegreesToRadians(SwingAngle*Lift/FMath::Max(LiftHeight,1.f)),W=Panel->GetRelativeScale3D().Y*50;Panel->SetRelativeLocation(FVector(-W*FMath::Sin(A),-W+W*FMath::Cos(A),Panel->GetRelativeScale3D().Z*50));Panel->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(A),0));}
  else Panel->SetRelativeLocation(FVector(0,0,180.f+Lift));
  if(Lift>=LiftHeight) Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 }
}
void ATVGate::CloseGate(){IsOpen=false;Lift=0;Panel->SetRelativeLocation(FVector(0,0,SwingDoor?Panel->GetRelativeScale3D().Z*50:180));Panel->SetRelativeRotation(FRotator::ZeroRotator);Panel->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);}
void ATVGate::Tick(float DeltaSeconds) { Super::Tick(DeltaSeconds); AdvanceGate(DeltaSeconds); }

ATVKey::ATVKey() {
 KeyMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Key"));
 RootComponent=KeyMesh;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 KeyMesh->SetStaticMesh(Mesh.Object);
 KeyMesh->SetRelativeScale3D(FVector(.65f));
 KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
ATVObjective::ATVObjective() {
 Marker=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ObjectiveMarker")); RootComponent=Marker;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
 Marker->SetStaticMesh(Shape.Object); Marker->SetRelativeScale3D(FVector(.8,.8,1.1));
 Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
ATVProgressRegion::ATVProgressRegion() { RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

ATVWalker::ATVWalker() {
 PrimaryActorTick.bCanEverTick=true;
 GetCapsuleComponent()->InitCapsuleSize(38,90);
 GetCharacterMovement()->MaxWalkSpeed=420;
 GetCharacterMovement()->MaxStepHeight=40;
 GetCharacterMovement()->JumpZVelocity=440;
 GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch=true;
 GetCharacterMovement()->MaxWalkSpeedCrouched=180;
 bUseControllerRotationYaw=false;
 GetCharacterMovement()->bOrientRotationToMovement=true;
 Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
 Boom->SetupAttachment(RootComponent); Boom->TargetArmLength=320;
 Boom->SetRelativeLocation(FVector(0,0,55)); Boom->bUsePawnControlRotation=true;
 Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
 Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);
 UStaticMeshComponent* Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PreviewBody"));
 Body->SetupAttachment(RootComponent);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyShape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 Body->SetStaticMesh(BodyShape.Object); Body->SetRelativeScale3D(FVector(.55,.55,1.45));
 Body->SetRelativeLocation(FVector(0,0,-15)); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void ATVWalker::BeginPlay() { Super::BeginPlay(); SpawnPoint=GetActorLocation(); }
void ATVWalker::SetupPlayerInputComponent(UInputComponent* Input) {
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxisKey(EKeys::W,this,&ATVWalker::Forward);
 Input->BindAxisKey(EKeys::S,this,&ATVWalker::Backward);
 Input->BindAxisKey(EKeys::D,this,&ATVWalker::Right);
 Input->BindAxisKey(EKeys::A,this,&ATVWalker::Left);
 Input->BindAxisKey(EKeys::MouseX,this,&ATVWalker::Turn);
 Input->BindAxisKey(EKeys::MouseY,this,&ATVWalker::Look);
 Input->BindKey(EKeys::SpaceBar,IE_Pressed,this,&ACharacter::Jump);
 Input->BindKey(EKeys::SpaceBar,IE_Released,this,&ACharacter::StopJumping);
 Input->BindKey(EKeys::E,IE_Pressed,this,&ATVWalker::Interact);
 Input->BindKey(EKeys::LeftControl,IE_Pressed,this,&ATVWalker::StartCrouch);
 Input->BindKey(EKeys::LeftControl,IE_Released,this,&ATVWalker::EndCrouch);
}
void ATVWalker::Forward(float V) { AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::X),V); }
void ATVWalker::Backward(float V) { Forward(-V); }
void ATVWalker::Right(float V) { AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::Y),V); }
void ATVWalker::Left(float V) { Right(-V); }
void ATVWalker::Turn(float V) { AddControllerYawInput(V); }
void ATVWalker::Look(float V) { AddControllerPitchInput(-V); }
void ATVWalker::StartCrouch() { Crouch(); }
void ATVWalker::EndCrouch() { UnCrouch(); }
void ATVWalker::Tick(float DeltaSeconds) {
 Super::Tick(DeltaSeconds);
 MessageTime-=DeltaSeconds;
 if(MessageTime<=0) Feedback.Empty();
 Focus.Reset(); Prompt.Empty(); float Best=230.f;
 for(TActorIterator<AActor> It(GetWorld());It;++It) {
  AActor* A=*It;
  ATVGate* Gate=Cast<ATVGate>(A); ATVKey* Key=Cast<ATVKey>(A);
  if(!Gate && !Key) continue;
  if(Gate && Gate->IsOpen) continue;
  FVector Target=A->GetActorLocation()+FVector(0,0,Gate?120:0);
  if(Gate) { FVector Surface; if(Gate->Panel->GetClosestPointOnCollision(GetActorLocation(),Surface)>=0.f)Target=Surface; }
  float Dist=FVector::Dist(GetActorLocation(),Target);
  if(Dist>=Best) continue;
  FHitResult Hit;
  FCollisionQueryParams Params; Params.AddIgnoredActor(this);
  bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation()+FVector(0,0,30),Target,ECC_Visibility,Params);
  if(Blocked && Hit.GetActor()!=A) continue;
  Best=Dist; Focus=A;
  Prompt=Key ? TEXT("[E / Y] Pick up TECH KEY") : FString::Printf(TEXT("[E / Y] %s"),*Gate->GateName);
 }
 if(GetActorLocation().Z < -2500) { SetActorLocation(SpawnPoint); GetCharacterMovement()->StopMovementImmediately(); }
 if(FParse::Param(FCommandLine::Get(),TEXT("TVPreviewQA"))) {
  QATime+=DeltaSeconds;
  auto MoveQA=[this](FVector Location, FRotator Rotation) {
   SetActorLocation(Location); GetCharacterMovement()->StopMovementImmediately();
   if(Controller) Controller->SetControlRotation(Rotation);
  };
  auto Shot=[](const TCHAR* Name) {
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("TanVienQA")/Name,false,false);
  };
  if(QAStage==0 && QATime>2) { MoveQA(FVector(2600,2330,100),FRotator(0,90,0)); ++QAStage; }
  else if(QAStage==1 && QATime>3) { Interact(); UE_LOG(LogTemp,Display,TEXT("TV_QA_KEY: %s"),HasTechKey?TEXT("PASS"):TEXT("FAIL")); ++QAStage; }
  else if(QAStage==2 && QATime>4) { MoveQA(FVector(-900,0,100),FRotator(0,180,0)); ++QAStage; }
  else if(QAStage==3 && QATime>5) { Interact(); UE_LOG(LogTemp,Display,TEXT("TV_QA_DOOR: %s"),*Feedback); ++QAStage; }
  else if(QAStage==4 && QATime>8) { MoveQA(FVector(-200,0,100),FRotator(-10,0,0)); ++QAStage; }
  else if(QAStage==5 && QATime>12) { Shot(TEXT("01_hub.png")); ++QAStage; }
  else if(QAStage==6 && QATime>15) { MoveQA(FVector(6650,-5400,700),FRotator(-8,0,0)); ++QAStage; }
  else if(QAStage==7 && QATime>19) { Shot(TEXT("02_forest.png")); ++QAStage; }
  else if(QAStage==8 && QATime>22) { MoveQA(FVector(-4800,-450,-700),FRotator(-5,90,0)); ++QAStage; }
  else if(QAStage==9 && QATime>26) { Shot(TEXT("03_cave.png")); ++QAStage; }
  else if(QAStage==10 && QATime>30) { UE_LOG(LogTemp,Display,TEXT("TV_QA_DONE")); FPlatformMisc::RequestExit(false); ++QAStage; }
 }
}
void ATVWalker::Interact() {
 AActor* A=Focus.Get(); if(!A) return;
 if(ATVKey* Key=Cast<ATVKey>(A)) {
  HasTechKey=true; Key->Destroy(); Feedback=TEXT("TECH KEY collected. Return to the hub -> TECH ROOM.");
 } else if(ATVGate* Gate=Cast<ATVGate>(A)) Feedback=Gate->RequestOpen(GetActorLocation(),HasTechKey);
 MessageTime=4.f;
}
void ATVHUD::DrawHUD() {
 Super::DrawHUD(); if(!Canvas || !PlayerOwner) return;
 ATVWalker* P=Cast<ATVWalker>(PlayerOwner->GetPawn());
 ATVGameMode* GM=GetWorld()->GetAuthGameMode<ATVGameMode>();
 if(!P && !GM) return;
 DrawRect(FLinearColor(0,0,0,.65),15,15,850,130);
 DrawText(TEXT("TAN VIEN | WASD move | Mouse look | E interact | Ctrl crouch | Space jump"),FColor::White,28,25,nullptr,1.1);
 FString Goal=TEXT("Objective 1/3: search SECURITY ARCHIVE for the TECH KEY.");
 if(GM && GM->ProgressStage==1) Goal=TEXT("Objective 2/3: TECH KEY -> maintenance wing -> restore POWER.");
 if(GM && GM->ProgressStage==2) Goal=TEXT("Objective 3/3: reach CAMERA ROOM and speak to HAN.");
 if(GM && GM->ProgressStage>=3) Goal=TEXT("HAN rescued. Follow the LONG FOREST ROUTE to the boss clearing.");
 if(GM && GM->ProgressStage==3) Goal=TEXT("Objective 4/5: find the RAVINE BRIDGE CONTROL in the forest.");
 if(GM && GM->ProgressStage==4) Goal=TEXT("Objective 5/5: reach the ridge and release the GATE WINCH.");
 DrawText(Goal,FColor::Yellow,28,55,nullptr,1.05f);
 DrawText(P?P->Prompt:GM->Prompt,FColor::Cyan,28,85,nullptr,1.2);
 DrawText(P?P->Feedback:GM->Feedback,FColor::White,28,112,nullptr,1.1);
}
ATVGameMode::ATVGameMode() { PrimaryActorTick.bCanEverTick=true; DefaultPawnClass=ATVWalker::StaticClass(); HUDClass=ATVHUD::StaticClass(); }
bool ATVGameMode::ActivateObjective(ATVObjective* Objective,APlayerController* PC) {
 if(!Objective || !PC || Objective->IsCompleted) return false;
 if(ProgressStage<Objective->RequiredStage) { Feedback=TEXT("Complete the previous objective first.");return false; }
 if(Objective->RequiresAwakening && !HasAwakened) { Feedback=TEXT("Return to the ANT ARENA and awaken LAC HONG first.");return false; }
 if(Objective->TransformPawnClass) {
  APawn* Old=PC->GetPawn(); if(!Old) return false;
  Old->SetActorEnableCollision(false);
  FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  APawn* Next=GetWorld()->SpawnActor<APawn>(Objective->TransformPawnClass,Old->GetActorTransform(),Params);
  if(!Next) { Old->SetActorEnableCollision(true);Feedback=TEXT("Transformation failed; try again.");return false; }
  PC->Possess(Next);Old->Destroy();HasAwakened=true;
  UE_LOG(LogTemp,Display,TEXT("TV_AWAKENED possessed=%s"),*Next->GetClass()->GetPathName());
 }
 ProgressStage=FMath::Max(ProgressStage,Objective->CompletesStage);Objective->IsCompleted=true;
 Feedback=Objective->ObjectiveName+TEXT(" - completed.");return true;
}
void ATVGameMode::Tick(float DeltaSeconds) {
 Super::Tick(DeltaSeconds);
 APlayerController* PC=GetWorld()->GetFirstPlayerController();
 APawn* Pawn=PC?PC->GetPawn():nullptr;
 if(!Pawn || Cast<ATVWalker>(Pawn)) return;
 ATVMuseumPhase* Story=nullptr;for(TActorIterator<ATVMuseumPhase> It(GetWorld());It;++It){Story=*It;break;}
 for(TActorIterator<ATVProgressRegion> It(GetWorld());It;++It) {
  const FVector Local=Pawn->GetActorLocation()-It->GetActorLocation();
  if((!Story || Story->ReturnedFromCave || (!Story->EarthquakeOccurred && It->RequiredStage>=4)) && ProgressStage<It->RequiredStage && FMath::Abs(Local.X)<It->HalfSize.X && FMath::Abs(Local.Y)<It->HalfSize.Y && FMath::Abs(Local.Z)<It->HalfSize.Z) {
   Pawn->SetActorLocation(It->SafeReturn,false,nullptr,ETeleportType::TeleportPhysics);
   if(ACharacter* C=Cast<ACharacter>(Pawn)) C->GetCharacterMovement()->StopMovementImmediately();
   Feedback=TEXT("Route locked: complete the current objective first."); FeedbackTime=4;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("TVLH18InputQA"))) {
  InputQATime+=DeltaSeconds;
  if(InputQAStage==0 && InputQATime>3) {
   InputQAStart=Pawn->GetActorLocation();
   PC->SetIgnoreMoveInput(false); PC->SetControlRotation(FRotator(0,0,0));
   PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));
   UE_LOG(LogTemp,Display,TEXT("LH18_QA_START pawn=%s controller=%s"),*Pawn->GetClass()->GetPathName(),*PC->GetClass()->GetPathName());
   ++InputQAStage;
  } else if(InputQAStage==1 && InputQATime>6) {
   PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));
   const float Dist=FVector::Dist2D(InputQAStart,Pawn->GetActorLocation());
   UE_LOG(LogTemp,Display,TEXT("LH18_QA_MOVEMENT %s distance=%.1fcm"),Dist>100?TEXT("PASS"):TEXT("FAIL"),Dist);
   ++InputQAStage;
  } else if(InputQAStage==2 && InputQATime>8) { FPlatformMisc::RequestExit(false); ++InputQAStage; }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("TVCastQA"))) {
  InputQATime+=DeltaSeconds;
  if(InputQAStage==0 && InputQATime>2) {
   InputQAStart=Pawn->GetActorLocation();PC->SetControlRotation(FRotator(0,0,0));PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.0));
   UE_LOG(LogTemp,Display,TEXT("CAST_QA_START %s"),*Pawn->GetClass()->GetPathName());++InputQAStage;
  } else if(InputQAStage==1 && InputQATime>3) {
   PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.0));
   UE_LOG(LogTemp,Display,TEXT("CAST_QA_QUAN_MOVEMENT %s distance=%.1f"),FVector::Dist2D(InputQAStart,Pawn->GetActorLocation())>100?TEXT("PASS"):TEXT("FAIL"),FVector::Dist2D(InputQAStart,Pawn->GetActorLocation()));
   ProgressStage=2;HasTechKey=true;Pawn->SetActorLocation(FVector(2600,-3500,710),false,nullptr,ETeleportType::TeleportPhysics);++InputQAStage;
  } else if(InputQAStage==2 && InputQATime>4) {PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.0));++InputQAStage;}
  else if(InputQAStage==3 && InputQATime>5) {PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.0));++InputQAStage;}
  else if(InputQAStage==4 && InputQATime>7) {
   UE_LOG(LogTemp,Display,TEXT("CAST_QA_TRANSFORM %s pawn=%s"),HasAwakened && Pawn->GetClass()->GetName().Contains(TEXT("BP_LH18"))?TEXT("PASS"):TEXT("FAIL"),*Pawn->GetClass()->GetPathName());
   FPlatformMisc::RequestExit(false);++InputQAStage;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("TVSoulsQA"))) {
  InputQATime+=DeltaSeconds;
  auto Place=[Pawn,PC](FVector P,FRotator R){Pawn->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);if(ACharacter* C=Cast<ACharacter>(Pawn))C->GetCharacterMovement()->StopMovementImmediately();PC->SetControlRotation(R);};
  if(InputQAStage==0 && InputQATime>2) {Place(FVector(0,2850,400),FRotator(18,90,0));++InputQAStage;}
  else if(InputQAStage==1 && InputQATime>6) {FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("TanVienQA/Han_Observation.png"),false,false);++InputQAStage;}
  else if(InputQAStage==2 && InputQATime>8) {Place(FVector(0,-120,-1490),FRotator(0,90,0));++InputQAStage;}
  else if(InputQAStage==3 && InputQATime>9) {PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.0));++InputQAStage;}
  else if(InputQAStage==4 && InputQATime>10) {PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.0));UE_LOG(LogTemp,Display,TEXT("SOULS_QA_KEY %s"),HasTechKey?TEXT("PASS"):TEXT("FAIL"));Place(FVector(0,-1130,-1490),FRotator(0,-90,0));++InputQAStage;}
  else if(InputQAStage==5 && InputQATime>11) {UE_LOG(LogTemp,Display,TEXT("SOULS_QA_INTERACT pawn=%s prompt=%s feedback=%s"),*Pawn->GetActorLocation().ToString(),*Prompt,*Feedback);PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.0));++InputQAStage;}
  else if(InputQAStage==6 && InputQATime>12) {PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.0));for(TActorIterator<ATVGate> It(GetWorld());It;++It)if(It->GateName==TEXT("UNBAR RETURN TO LOBBY"))UE_LOG(LogTemp,Display,TEXT("SOULS_QA_SHORTCUT %s feedback=%s"),It->IsOpen?TEXT("PASS"):TEXT("FAIL"),*Feedback);++InputQAStage;}
  else if(InputQAStage==7 && InputQATime>15) {FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("TanVienQA/Key_Return_Shortcut.png"),false,false);++InputQAStage;}
  else if(InputQAStage==8 && InputQATime>18) {FPlatformMisc::RequestExit(false);++InputQAStage;}
 }
 FeedbackTime-=DeltaSeconds; if(FeedbackTime<=0) Feedback.Empty();
 if(FParse::Param(FCommandLine::Get(),TEXT("TVProgressQA"))) {
  InputQATime+=DeltaSeconds;
  auto Move=[Pawn](FVector P){Pawn->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics); if(ACharacter* C=Cast<ACharacter>(Pawn))C->GetCharacterMovement()->StopMovementImmediately();};
  auto Press=[PC](){PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.0));};
  auto Release=[PC](){PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.0));};
  if(InputQAStage==0 && InputQATime>2) {Move(FVector(13000,-2600,710));++InputQAStage;}
  else if(InputQAStage==1 && InputQATime>3) {UE_LOG(LogTemp,Display,TEXT("PROGRESS_QA_NO_KEY_EXIT %s"),FVector::Dist2D(Pawn->GetActorLocation(),FVector(13000,-2600,710))>1000?TEXT("PASS"):TEXT("FAIL"));Move(FVector(2600,14850,110));++InputQAStage;}
  else if(InputQAStage==2 && InputQATime>4) {Press();++InputQAStage;}
  else if(InputQAStage==3 && InputQATime>5) {Release();UE_LOG(LogTemp,Display,TEXT("PROGRESS_QA_KEY %s"),ProgressStage==1?TEXT("PASS"):TEXT("FAIL"));Move(FVector(-10000,150,110));++InputQAStage;}
  else if(InputQAStage==4 && InputQATime>6) {Press();++InputQAStage;}
  else if(InputQAStage==5 && InputQATime>7) {Release();UE_LOG(LogTemp,Display,TEXT("PROGRESS_QA_POWER %s"),ProgressStage==2?TEXT("PASS"):TEXT("FAIL"));Move(FVector(2900,-5650,710));++InputQAStage;}
  else if(InputQAStage==6 && InputQATime>8) {Press();++InputQAStage;}
  else if(InputQAStage==7 && InputQATime>9) {Release();UE_LOG(LogTemp,Display,TEXT("PROGRESS_QA_HAN %s"),ProgressStage==3?TEXT("PASS"):TEXT("FAIL"));Move(FVector(12000,-9150,710));++InputQAStage;}
  else if(InputQAStage==8 && InputQATime>10) {Press();++InputQAStage;}
  else if(InputQAStage==9 && InputQATime>11) {Release();UE_LOG(LogTemp,Display,TEXT("PROGRESS_QA_BRIDGE %s"),ProgressStage==4?TEXT("PASS"):TEXT("FAIL"));Move(FVector(16000,-150,710));++InputQAStage;}
  else if(InputQAStage==10 && InputQATime>12) {Press();++InputQAStage;}
  else if(InputQAStage==11 && InputQATime>13) {Release();UE_LOG(LogTemp,Display,TEXT("PROGRESS_QA_WINCH %s"),ProgressStage==5?TEXT("PASS"):TEXT("FAIL"));Move(FVector(13000,-2600,710));++InputQAStage;}
  else if(InputQAStage==12 && InputQATime>14) {UE_LOG(LogTemp,Display,TEXT("PROGRESS_QA_COMPLETED_EXIT %s"),FVector::Dist2D(Pawn->GetActorLocation(),FVector(13000,-2600,710))<300?TEXT("PASS"):TEXT("FAIL"));FPlatformMisc::RequestExit(false);++InputQAStage;}
 }
 Prompt.Empty(); AActor* Closest=nullptr; float Best=250.f;
 for(TActorIterator<AActor> It(GetWorld());It;++It) {
  AActor* A=*It; ATVGate* Gate=Cast<ATVGate>(A); ATVKey* Key=Cast<ATVKey>(A); ATVObjective* Obj=Cast<ATVObjective>(A);ATVMuseumLift* Lift=Cast<ATVMuseumLift>(A);
  if(A->IsHidden() || (Story && !Story->ReturnedFromCave && (Key || Obj)))continue;
  if((!Gate && !Key && !Obj && !Lift) || (Gate && Gate->IsOpen) || (Obj && Obj->IsCompleted) || (Lift && Lift->IsMoving)) continue;
  FVector Target=A->GetActorLocation()+FVector(0,0,Gate?120:0);
  if(Lift)Target=Lift->InteractionPoint(Pawn->GetActorLocation());
  if(Gate) { FVector Surface; if(Gate->Panel->GetClosestPointOnCollision(Pawn->GetActorLocation(),Surface)>=0.f)Target=Surface; }
  float Dist=FVector::Dist(Pawn->GetActorLocation(),Target);
  if(Dist>=Best) continue;
  FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(Pawn);
  if(GetWorld()->LineTraceSingleByChannel(Hit,Pawn->GetActorLocation()+FVector(0,0,30),Target,ECC_Visibility,Params) && Hit.GetActor()!=A) continue;
  Best=Dist; Closest=A;
  Prompt=Lift?TEXT("[E / Y] THANG DICH VU / GOI THANG"):Key?TEXT("[E / Y] Pick up TECH KEY"):FString::Printf(TEXT("[E / Y] %s"),Obj?*Obj->ObjectiveName:*Gate->GateName);
 }
 if(Closest && TVInteractionPressed(PC)) {
  if(ATVKey* Key=Cast<ATVKey>(Closest)) {
   HasTechKey=true; ProgressStage=FMath::Max(ProgressStage,1); Key->Destroy(); Feedback=TEXT("TECH KEY collected. Return to the TECH ROOM.");
  } else if(ATVObjective* Obj=Cast<ATVObjective>(Closest)) {
   ActivateObjective(Obj,PC);
  } else if(ATVGate* Gate=Cast<ATVGate>(Closest)) Feedback=Gate->RequestOpen(Pawn->GetActorLocation(),HasTechKey);
  else if(ATVMuseumLift* Lift=Cast<ATVMuseumLift>(Closest)){Lift->RequestRide(PC);}
  FeedbackTime=4;
  PC->SetInputMode(FInputModeGameOnly());
  PC->bShowMouseCursor=false;
  if(!Cast<ATVMuseumLift>(Closest))PC->ResetIgnoreMoveInput();PC->ResetIgnoreLookInput();
 }
}

