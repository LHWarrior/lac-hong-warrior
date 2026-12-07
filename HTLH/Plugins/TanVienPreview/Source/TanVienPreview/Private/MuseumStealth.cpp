#include "MuseumStealth.h"
#include "MuseumPhase.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"
#include "Perception/PawnSensingComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/UnrealType.h"
#include "LatentActions.h"
ATVMuseumStealth::ATVMuseumStealth(){
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostPhysics;InputPriority=100;
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));AlertSign=CreateDefaultSubobject<UTextRenderComponent>(TEXT("GuardAwareness"));AlertSign->SetupAttachment(RootComponent);AlertSign->SetWorldSize(45);AlertSign->SetHorizontalAlignment(EHTA_Center);AlertSign->SetVisibility(false);
 PatrolPoints={FVector(-4020,675,0),FVector(-3400,675,0)};
}
void ATVMuseumStealth::BeginPlay(){
 Super::BeginPlay();for(TActorIterator<ATVMuseumPhase> It(GetWorld());It;++It){Phase=*It;break;}
 if(Guard){Guard->Tags.AddUnique(TEXT("R8_StealthManaged"));TInlineComponentArray<UPawnSensingComponent*> Senses(Guard);for(auto S:Senses)S->SetSensingUpdatesEnabled(false);}
}
void ATVMuseumStealth::ToggleCrouch(){if(auto PC=GetWorld()->GetFirstPlayerController())if(!PC->IsPaused())CrouchRequested=!CrouchRequested;}
void ATVMuseumStealth::UpdatePlayer(float D){
 auto PC=GetWorld()->GetFirstPlayerController();auto C=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;if(!C)return;
 if(!ManagePlayer){if(Hero.Get()!=C){Hero=C;if(Initialized && State==ETVStealthState::Chase)StartBlueprintChase(C);}return;}
 if(Hero.Get()!=C){
  if(auto Old=Hero.Get())if(Old->GetMesh())Old->GetMesh()->SetVisibility(true,false);
  if(IsValid(PoseMesh))PoseMesh->DestroyComponent();PoseMesh=nullptr;PoseAlpha=0;CrouchRequested=false;Hero=C;if(Initialized && State==ETVStealthState::Chase)StartBlueprintChase(C);
  auto M=C->GetCharacterMovement();M->GetNavAgentPropertiesRef().bCanCrouch=true;M->SetCrouchedHalfHeight(68);M->MaxWalkSpeedCrouched=130;C->CrouchedEyeHeight=52;
 }
 if(!InputBound){EnableInput(PC);if(InputComponent){InputComponent->BindKey(EKeys::LeftControl,IE_Pressed,this,&ATVMuseumStealth::ToggleCrouch).bConsumeInput=true;InputComponent->BindKey(EKeys::Gamepad_RightShoulder,IE_Pressed,this,&ATVMuseumStealth::ToggleCrouch).bConsumeInput=true;InputBound=true;}}
 if(!PC->IsPaused()){if(CrouchRequested)C->Crouch();else C->UnCrouch();}
 UpdatePose(C,D);
}
void ATVMuseumStealth::UpdatePose(ACharacter* C,float D){
 auto Source=C->GetMesh();if(!Source || Source->GetBoneIndex(TEXT("pelvis"))<0)return;
 PoseAlpha=FMath::FInterpTo(PoseAlpha,C->IsCrouched()?1.f:0.f,D,12);
 CrouchPoseActive=PoseAlpha>.015f;
 if(!CrouchPoseActive){Source->SetVisibility(true,false);if(IsValid(PoseMesh))PoseMesh->SetVisibility(false);return;}
 if(IsValid(PoseMesh) && PoseMesh->GetSkinnedAsset()!=Source->GetSkinnedAsset()){PoseMesh->DestroyComponent();PoseMesh=nullptr;}
 if(!IsValid(PoseMesh)){
  PoseMesh=NewObject<UPoseableMeshComponent>(C,TEXT("MuseumCrouchPose"));C->AddInstanceComponent(PoseMesh);PoseMesh->SetupAttachment(C->GetRootComponent());PoseMesh->SetSkinnedAssetAndUpdate(Source->GetSkinnedAsset());PoseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);PoseMesh->SetCanEverAffectNavigation(false);PoseMesh->RegisterComponent();PoseMesh->SetComponentTickEnabled(false);
  for(int32 I=0;I<Source->GetNumMaterials();++I)PoseMesh->SetMaterial(I,Source->GetMaterial(I));
 }
 Source->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;Source->SetVisibility(false,false);PoseMesh->SetVisibility(true);PoseMesh->SetRelativeTransform(Source->GetRelativeTransform());PoseMesh->CopyPoseFromSkeletalComponent(Source);PoseMesh->RefreshBoneTransforms(nullptr);
 const auto Space=EBoneSpaces::ComponentSpace;
 FVector Pelvis=PoseMesh->GetBoneLocationByName(TEXT("pelvis"),Space);Pelvis.Z-=40*PoseAlpha;PoseMesh->SetBoneLocationByName(TEXT("pelvis"),Pelvis,Space);PoseMesh->RefreshBoneTransforms(nullptr);
 FVector Forward=Source->GetComponentTransform().InverseTransformVectorNoScale(C->GetActorForwardVector()).GetSafeNormal();
 for(int32 Side=0;Side<2;++Side){
  FName Hip=Side?TEXT("thigh_r"):TEXT("thigh_l"),KneeBone=Side?TEXT("calf_r"):TEXT("calf_l"),Foot=Side?TEXT("foot_r"):TEXT("foot_l");
  if(Source->GetBoneIndex(Hip)<0 || Source->GetBoneIndex(KneeBone)<0 || Source->GetBoneIndex(Foot)<0)continue;
  const FVector Goal=Source->GetBoneLocation(Foot,Space);const float L1=FVector::Dist(Source->GetBoneLocation(Hip,Space),Source->GetBoneLocation(KneeBone,Space)),L2=FVector::Dist(Source->GetBoneLocation(KneeBone,Space),Goal);
  FVector R=PoseMesh->GetBoneLocationByName(Hip,Space),K=PoseMesh->GetBoneLocationByName(KneeBone,Space);float Dist=FMath::Clamp(float(FVector::Dist(R,Goal)),1.f,L1+L2-.01f);FVector Axis=(Goal-R).GetSafeNormal();float Along=(L1*L1-L2*L2+Dist*Dist)/(2*Dist),Bend=FMath::Sqrt(FMath::Max(0.f,L1*L1-Along*Along));FVector BendDir=(Forward-Axis*FVector::DotProduct(Forward,Axis)).GetSafeNormal();FVector NewK=R+Axis*Along+BendDir*Bend;
  FQuat Q=FQuat::FindBetweenVectors(K-R,NewK-R)*PoseMesh->GetBoneTransformByName(Hip,Space).GetRotation();PoseMesh->SetBoneRotationByName(Hip,Q.Rotator(),Space);PoseMesh->RefreshBoneTransforms(nullptr);
  K=PoseMesh->GetBoneLocationByName(KneeBone,Space);FVector F=PoseMesh->GetBoneLocationByName(Foot,Space);Q=FQuat::FindBetweenVectors(F-K,Goal-K)*PoseMesh->GetBoneTransformByName(KneeBone,Space).GetRotation();PoseMesh->SetBoneRotationByName(KneeBone,Q.Rotator(),Space);PoseMesh->RefreshBoneTransforms(nullptr);PoseMesh->SetBoneRotationByName(Foot,Source->GetBoneQuaternion(Foot,Space).Rotator(),Space);PoseMesh->RefreshBoneTransforms(nullptr);
 }
 FVector Right=Source->GetComponentTransform().InverseTransformVectorNoScale(C->GetActorRightVector()).GetSafeNormal();FQuat Lean(Right,FMath::DegreesToRadians(20*PoseAlpha));FQuat Spine=PoseMesh->GetBoneTransformByName(TEXT("spine_01"),Space).GetRotation();PoseMesh->SetBoneRotationByName(TEXT("spine_01"),(Lean*Spine).Rotator(),Space);PoseMesh->RefreshBoneTransforms(nullptr);
}
bool ATVMuseumStealth::Visible(ACharacter* P) const{
 if(!Guard || !P)return false;FVector Feet=P->GetActorLocation()-FVector(0,0,P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());FVector GFeet=Guard->GetActorLocation()-FVector(0,0,Guard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());if(FMath::Abs(Feet.Z-GFeet.Z)>VerticalTolerance)return false;
 FVector To=Feet-GFeet;float Dist=To.Size2D();if(Dist>SightRange)return false;To.Z=0;
 if(Dist>100 && FVector::DotProduct(Guard->GetActorForwardVector(),To.GetSafeNormal())<FMath::Cos(FMath::DegreesToRadians(SightHalfAngle)))return false;
 FVector Eye=GFeet+FVector(0,0,155);FCollisionQueryParams Params;Params.AddIgnoredActor(Guard);Params.AddIgnoredActor(P);
 for(float Height:{P->IsCrouched()?130.f:165.f,P->IsCrouched()?85.f:110.f}){FHitResult Hit;FVector Target=Feet+FVector(0,0,Height);if(!GetWorld()->LineTraceSingleByChannel(Hit,Eye,Target,ECC_Visibility,Params))return true;}
 return false;
}
void ATVMuseumStealth::MoveGuard(FVector Goal,float Speed){
 if(!Guard)return;Guard->GetCharacterMovement()->MaxWalkSpeed=Speed;
 if(MoveClock<.55f && FVector::Dist2D(Goal,LastMoveGoal)<30)return;MoveClock=0;LastMoveGoal=Goal;if(auto AI=Cast<AAIController>(Guard->GetController()))AI->MoveToLocation(Goal,35,false,true,true,false,nullptr,true);
}
void ATVMuseumStealth::StopBlueprintChase(){
 if(!Guard)return;if(auto AI=Cast<AAIController>(Guard->GetController())){AI->StopMovement();AI->ClearFocus(EAIFocusPriority::Gameplay);}
 GetWorld()->GetLatentActionManager().RemoveActionsForObject(Guard);Guard->StopAnimMontage();
 if(auto Prop=FindFProperty<FObjectPropertyBase>(Guard->GetClass(),TEXT("ChasingPawn")))Prop->SetObjectPropertyValue_InContainer(Guard,nullptr);
 if(auto Prop=FindFProperty<FBoolProperty>(Guard->GetClass(),TEXT("IsAttacking")))Prop->SetPropertyValue_InContainer(Guard,false);
 Guard->GetCharacterMovement()->SetMovementMode(MOVE_Walking);LastMoveGoal=FVector(1e8);MoveClock=1;
}
void ATVMuseumStealth::StartBlueprintChase(ACharacter* P){
 StopBlueprintChase();if(!Guard || !P)return;Guard->GetCharacterMovement()->MaxWalkSpeed=280;
 if(auto Prop=FindFProperty<FObjectPropertyBase>(Guard->GetClass(),TEXT("ChasingPawn")))Prop->SetObjectPropertyValue_InContainer(Guard,P);
 if(auto AI=Cast<AAIController>(Guard->GetController()))AI->SetFocus(P);
 if(auto Fn=Guard->FindFunction(TEXT("UpdatePawnChase")))if(Fn->ParmsSize==0)Guard->ProcessEvent(Fn,nullptr);
}
void ATVMuseumStealth::ChangeState(ETVStealthState Next){
 if(State==Next)return;const auto Previous=State;State=Next;StateTime=0;LostTime=0;MoveClock=1;
 if(Previous==ETVStealthState::Chase || Next==ETVStealthState::Patrol || Next==ETVStealthState::Return)StopBlueprintChase();
 if(Next==ETVStealthState::Chase){++DetectionCount;StartBlueprintChase(Hero.Get());}
 if(Next==ETVStealthState::Suspicious)SuspicionPeak=Awareness;
 if(Next==ETVStealthState::Suspicious)if(auto AI=Cast<AAIController>(Guard->GetController()))AI->StopMovement();
 UE_LOG(LogTemp,Display,TEXT("R8_STEALTH_STATE %d detection=%d last=%s"),int32(State),DetectionCount,*LastKnownPosition.ToString());
}
FString ATVMuseumStealth::StateLabel() const{
 switch(State){case ETVStealthState::Patrol:return TEXT("TUAN TRA");case ETVStealthState::Suspicious:return TEXT("NGHI NGO");case ETVStealthState::Chase:return TEXT("TRUY DUOI");case ETVStealthState::Search:return TEXT("TIM KIEM");default:return TEXT("TRO VE");}
}
void ATVMuseumStealth::Tick(float D){
 Super::Tick(D);Clock+=D;StateTime+=D;MoveClock+=D;NoiseClock+=D;UpdatePlayer(D);auto P=Hero.Get();auto Story=Phase.Get();
 if(!IsValid(Guard) || !P || !Story || !Story->ReturnedFromCave || !Guard->ActorHasTag(TEXT("R7_RuntimeActive"))){AlertSign->SetVisibility(false);return;}
 if(!Initialized){Initialized=true;StopBlueprintChase();Guard->GetCharacterMovement()->bOrientRotationToMovement=true;Guard->bUseControllerRotationYaw=false;Guard->GetCharacterMovement()->RotationRate=FRotator(0,360,0);}
 // Stop controlling a defeated guard. Its existing Blueprint owns death and combat damage.
 bool Dead=false;
 for(auto C:Guard->GetComponents()){
  if(auto Prop=FindFProperty<FBoolProperty>(C->GetClass(),TEXT("bIsDead")))Dead|=Prop->GetPropertyValue_InContainer(C);
  if(auto HP=FindFProperty<FNumericProperty>(C->GetClass(),TEXT("CurrentHP"))){const void* Data=HP->ContainerPtrToValuePtr<void>(C);Dead|=(HP->IsFloatingPoint()?HP->GetFloatingPointPropertyValue(Data):double(HP->GetSignedIntPropertyValue(Data)))<=0;}
 }
 if(Dead){
  if(!GuardDefeated){if(auto AI=Cast<AAIController>(Guard->GetController())){AI->StopMovement();AI->ClearFocus(EAIFocusPriority::Gameplay);}GetWorld()->GetLatentActionManager().RemoveActionsForObject(Guard);if(auto Target=FindFProperty<FObjectPropertyBase>(Guard->GetClass(),TEXT("ChasingPawn")))Target->SetObjectPropertyValue_InContainer(Guard,nullptr);}
  GuardDefeated=true;CanSeePlayer=false;HeardPlayer=false;Awareness=0;State=ETVStealthState::Patrol;AlertSign->SetVisibility(false);return;
 }
 GuardDefeated=false;
 CanSeePlayer=Visible(P);HeardPlayer=false;
 float Range=FVector::Dist2D(Guard->GetActorLocation(),P->GetActorLocation());
 if(!P->IsCrouched() && P->GetVelocity().Size2D()>180 && Range<600 && FMath::Abs(P->GetActorLocation().Z-Guard->GetActorLocation().Z)<VerticalTolerance && NoiseClock>.7f){NoiseClock=0;HeardPlayer=true;}
 if(CanSeePlayer){LastKnownPosition=P->GetActorLocation();LostTime=0;if(State!=ETVStealthState::Chase){Awareness=FMath::Min(1.f,Awareness+D*(Range<200?1.6f:P->IsCrouched()?.5f:.85f));if(State!=ETVStealthState::Suspicious)ChangeState(ETVStealthState::Suspicious);SuspicionPeak=FMath::Max(SuspicionPeak,Awareness);if(Awareness>=1)ChangeState(ETVStealthState::Chase);}}
 else{
  LostTime+=D;
  if(State==ETVStealthState::Chase && LostTime>.8f){ChangeState(ETVStealthState::Search);Awareness=.5f;}
  else if(State==ETVStealthState::Suspicious){Awareness=FMath::Max(0.f,Awareness-D*.6f);if(Awareness<=.02f){if(SuspicionPeak>=.4f)ChangeState(ETVStealthState::Search);else{Awareness=0;ChangeState(ETVStealthState::Return);}}}
  if(HeardPlayer && State!=ETVStealthState::Chase){LastKnownPosition=FVector(FMath::GridSnap(P->GetActorLocation().X,150.),FMath::GridSnap(P->GetActorLocation().Y,150.),P->GetActorLocation().Z);if(State!=ETVStealthState::Search){StopBlueprintChase();ChangeState(ETVStealthState::Search);}StateTime=0;}
 }
 if(State==ETVStealthState::Suspicious){if(auto AI=Cast<AAIController>(Guard->GetController()))AI->SetFocalPoint(LastKnownPosition);Guard->SetActorRotation(FMath::RInterpTo(Guard->GetActorRotation(),(LastKnownPosition-Guard->GetActorLocation()).Rotation(),D,3));}
 if(State==ETVStealthState::Search){MoveGuard(LastKnownPosition,160);if(FVector::Dist2D(Guard->GetActorLocation(),LastKnownPosition)<90){if(auto AI=Cast<AAIController>(Guard->GetController()))AI->StopMovement();Guard->AddActorWorldRotation(FRotator(0,D*35,0));}if(StateTime>8){Awareness=0;ChangeState(ETVStealthState::Return);}}
 if(State==ETVStealthState::Patrol || State==ETVStealthState::Return){
  if(PatrolPoints.Num()>0){FVector Goal=PatrolPoints[PatrolIndex%PatrolPoints.Num()];if(FVector::Dist2D(Guard->GetActorLocation(),Goal)<65){if(auto AI=Cast<AAIController>(Guard->GetController()))AI->StopMovement();Pause+=D;if(State==ETVStealthState::Return)ChangeState(ETVStealthState::Patrol);if(Pause>3){Pause=0;PatrolIndex=(PatrolIndex+1)%PatrolPoints.Num();LastMoveGoal=FVector(1e8);}}
   else{Pause=0;MoveGuard(Goal,110);}}
 }
 bool Alert=State!=ETVStealthState::Patrol && State!=ETVStealthState::Return;AlertSign->SetVisibility(Alert);AlertSign->SetText(FText::FromString(State==ETVStealthState::Chase?TEXT("!"):TEXT("?")));AlertSign->SetTextRenderColor(State==ETVStealthState::Chase?FColor::Red:FColor(255,195,30));AlertSign->SetWorldLocation(Guard->GetActorLocation()+FVector(0,0,140));if(auto PC=GetWorld()->GetFirstPlayerController()){FVector Cam;FRotator Rot;PC->GetPlayerViewPoint(Cam,Rot);AlertSign->SetWorldRotation((Cam-AlertSign->GetComponentLocation()).Rotation());}
}
