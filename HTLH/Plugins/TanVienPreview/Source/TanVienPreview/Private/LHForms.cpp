#include "LHForms.h"
#include "LHBuffComponent.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SCS_Node.h"
#include "UObject/UnrealType.h"
#include "TimerManager.h"
#include "Engine/World.h"
bool UTVLHInputLibrary::IsLHCharacterFalling(ACharacter* Character){return Character && Character->GetCharacterMovement()->IsFalling();}
void UTVLHInputLibrary::SetLHUpperBodyBlend(ACharacter* Character,float Weight){
 if(!Character || !Character->GetMesh())return;
 if(auto Anim=Character->GetMesh()->GetAnimInstance())if(auto Property=FindFProperty<FNumericProperty>(Anim->GetClass(),TEXT("Blend Weights 0")))if(Property->IsFloatingPoint())Property->SetFloatingPointPropertyValue(Property->ContainerPtrToValuePtr<void>(Anim),FMath::Clamp(Weight,0.f,1.f));
}
UTVLHFormsComponent::UTVLHFormsComponent(){PrimaryComponentTick.bCanEverTick=true;Forms.SetNum(4);FormBlueprints.SetNum(4);}
void UTVLHFormsComponent::ApplyWeapon(ETVLHForm Form,ACharacter* Character){
 const int32 Index=int32(Form);if(!Character || !FormBlueprints.IsValidIndex(Index))return;
 auto Profile=Cast<UBlueprintGeneratedClass>(FormBlueprints[Index].LoadSynchronous());if(!Profile)return;
 UStaticMeshComponent* Weapon=nullptr;TInlineComponentArray<UStaticMeshComponent*> Components(Character);
 for(auto Component:Components)if(Component->GetFName()==TEXT("LHCKlow")){Weapon=Component;break;}
 if(!Weapon)return;
 // Native CDO component queries omit SCS components; resolve the inherited component override explicitly.
 for(UClass* Owner=Profile;Owner;Owner=Owner->GetSuperClass())if(auto BP=Cast<UBlueprintGeneratedClass>(Owner))if(BP->SimpleConstructionScript){
  for(auto Node:BP->SimpleConstructionScript->GetAllNodes())if(Node && Node->GetVariableName()==TEXT("LHCKlow")){
   auto Template=Cast<UStaticMeshComponent>(Node->GetActualComponentTemplate(Profile));if(!Template)return;
   auto Socket=Template->GetAttachSocketName();if(Socket.IsNone())Socket=Node->AttachToName;
   Weapon->SetStaticMesh(Template->GetStaticMesh());Weapon->EmptyOverrideMaterials();
   for(int32 I=0;I<Template->GetNumMaterials();++I)Weapon->SetMaterial(I,Template->GetMaterial(I));
   Weapon->AttachToComponent(Character->GetMesh(),FAttachmentTransformRules::KeepRelativeTransform,Socket);Weapon->SetRelativeTransform(Template->GetRelativeTransform());
   Weapon->SetVisibility(Template->IsVisible(),true);Weapon->SetHiddenInGame(Template->bHiddenInGame,true);
   Weapon->SetCollisionEnabled(Template->GetStaticMesh()?Template->GetCollisionEnabled():ECollisionEnabled::NoCollision);Weapon->SetCanEverAffectNavigation(false);return;
  }
 }
}
void UTVLHFormsComponent::ApplyHitboxes(ETVLHForm Form,ACharacter* Character){
 const int32 Index=int32(Form);if(!Character || !FormBlueprints.IsValidIndex(Index))return;
 auto Profile=Cast<UBlueprintGeneratedClass>(FormBlueprints[Index].LoadSynchronous());if(!Profile)return;
 // Hitboxes tuned in a form BP's Components panel must reach the live hero, or they keep the base BP's size under the form's weapon scale.
 TInlineComponentArray<UBoxComponent*> Boxes(Character);
 for(UClass* Owner=Profile;Owner;Owner=Owner->GetSuperClass())if(auto BP=Cast<UBlueprintGeneratedClass>(Owner))if(BP->SimpleConstructionScript){
  for(auto Node:BP->SimpleConstructionScript->GetAllNodes()){
   if(!Node)continue;
   auto Template=Cast<UBoxComponent>(Node->GetActualComponentTemplate(Profile));if(!Template)continue;
   for(auto Box:Boxes)if(Box && Box->GetFName()==Node->GetVariableName()){
    Box->SetRelativeTransform(Template->GetRelativeTransform());Box->SetBoxExtent(Template->GetUnscaledBoxExtent(),true);
    // Debug display set in the form BP (Hidden in Game, Visible, colour) must follow the form too,
    // otherwise the live box keeps the base BP's flags and looks like the base hitbox.
    Box->ShapeColor=Template->ShapeColor;Box->SetVisibility(Template->IsVisible());Box->SetHiddenInGame(Template->bHiddenInGame);
    Box->MarkRenderStateDirty();
    break;
   }
  }
 }
}
bool UTVLHFormsComponent::SelectForm(ETVLHForm Form){
 auto C=Cast<ACharacter>(GetOwner());auto PC=C?Cast<APlayerController>(C->GetController()):nullptr;
 const int32 Index=int32(Form);
 if(!C || (PC && PC->IsPaused()) || !Forms.IsValidIndex(Index))return false;
 const auto& Def=Forms[Index];auto M=C->GetMesh();if(!M || !Def.Mesh || !Def.Animation)return false;
 // Do not let changing form cancel an attack, stagger, dodge or death animation.
 if(Initialized){
  if(auto Anim=M->GetAnimInstance())if(Anim->IsAnyMontagePlaying())return false;
  TInlineComponentArray<UActorComponent*> Components(C);
  for(auto Comp:Components)if(auto Dead=FindFProperty<FBoolProperty>(Comp->GetClass(),TEXT("bIsDead")))if(Dead->GetPropertyValue_InContainer(Comp))return false;
 }
 if(Initialized && CurrentForm==Form)return true;
 if(Initialized && GetSwitchCooldownRemaining()>0.f)return false;
 M->SetSkeletalMesh(Def.Mesh,true);M->EmptyOverrideMaterials();M->SetAnimInstanceClass(Def.Animation);
 ApplyWeapon(Form,C);
 ApplyHitboxes(Form,C);
 const bool bWasInitialized=Initialized;
 CurrentForm=Form;Initialized=true;
 if(bWasInitialized){
  LastSwitchTime=GetWorld()?GetWorld()->GetTimeSeconds():0.f;
  // Let the new AnimInstance initialize before the switch attack plays a montage on it.
  TWeakObjectPtr<ACharacter> WeakC=C;const int32 FormIndex=Index;
  if(auto W=GetWorld())W->GetTimerManager().SetTimerForNextTick([WeakC,FormIndex](){
   if(auto Hero=WeakC.Get())if(auto Fn=Hero->FindFunction(TEXT("FC_FormSwitchAttack"))){
    struct{int32 Form;} Params{FormIndex};
    if(Fn->ParmsSize==sizeof(Params))Hero->ProcessEvent(Fn,&Params);
   }
  });
 }
 return true;
}
float UTVLHFormsComponent::GetEffectiveSwitchCooldown() const{
 return FMath::Max(0.f,ULHBuffLibrary::GetBuffedStat(GetOwner(),ELHBuffStat::FormSwitchCooldown,SwitchCooldown));
}
float UTVLHFormsComponent::GetSwitchCooldownRemaining() const{
 const UWorld* W=GetWorld();if(!W)return 0.f;
 return FMath::Max(0.f,GetEffectiveSwitchCooldown()-float(W->GetTimeSeconds()-LastSwitchTime));
}
void UTVLHFormsComponent::ReduceSwitchCooldown(float Seconds){LastSwitchTime-=FMath::Max(0.f,Seconds);}
void UTVLHFormsComponent::ResetSwitchCooldown(){LastSwitchTime=-1000.f;}
bool UTVLHFormsComponent::ReadIsDodge(ACharacter* Character) const{
 if(!Character)return false;
 TInlineComponentArray<UActorComponent*> Components(Character);
 for(auto Comp:Components)if(Comp && Comp->GetClass()->GetName().StartsWith(TEXT("BP_StatsComponent")))
  if(auto Prop=FindFProperty<FBoolProperty>(Comp->GetClass(),TEXT("IsDodge")))return Prop->GetPropertyValue_InContainer(Comp);
 return false;
}
void UTVLHFormsComponent::BeginDodgeRedirect(UAnimMontage* Montage){
 DodgeMontage=nullptr;DodgeDir=FVector::ZeroVector;
 auto C=Cast<ACharacter>(GetOwner());if(!bDodgeFollowsInput || !C || !Montage)return;
 FVector Input=C->GetLastMovementInputVector();Input.Z=0.f;
 // No direction held: keep the animation's own direction (back dodge).
 if(Input.SizeSquared()<0.01f)return;
 DodgeDir=Input.GetSafeNormal();DodgeMontage=Montage;
 if(!bRootMotionBound)if(auto Move=C->GetCharacterMovement())if(!Move->ProcessRootMotionPostConvertToWorld.IsBound()){
  Move->ProcessRootMotionPostConvertToWorld.BindUObject(this,&UTVLHFormsComponent::RedirectRootMotion);bRootMotionBound=true;
 }
}
FTransform UTVLHFormsComponent::RedirectRootMotion(const FTransform& InRootMotion,UCharacterMovementComponent* Movement,float DeltaSeconds){
 UAnimMontage* M=DodgeMontage.Get();if(!M)return InRootMotion;
 auto C=Cast<ACharacter>(GetOwner());auto Anim=(C && C->GetMesh())?C->GetMesh()->GetAnimInstance():nullptr;
 if(!Anim || !Anim->Montage_IsPlaying(M)){DodgeMontage=nullptr;return InRootMotion;}
 // Keep the animation's horizontal distance, point it along the held direction.
 const FVector T=InRootMotion.GetTranslation();
 const float Horizontal=FVector(T.X,T.Y,0.f).Size();
 if(Horizontal<KINDA_SMALL_NUMBER)return InRootMotion;
 FTransform Out=InRootMotion;Out.SetTranslation(DodgeDir*Horizontal+FVector(0.f,0.f,T.Z));
 return Out;
}
void UTVLHFormsComponent::TickComponent(float D,ELevelTick Tick,FActorComponentTickFunction* Fn){
 Super::TickComponent(D,Tick,Fn);Age+=D;auto C=Cast<ACharacter>(GetOwner());if(!C)return;
 // Blueprint BeginPlay initializes the original character before the form is applied.
 if(!Initialized && Age>.25f)SelectForm(InitialForm);
 // Start redirecting the dodge montage the frame IsDodge turns on.
 const bool bDodging=ReadIsDodge(C);
 if(bDodging && !bWasDodging && bDodgeFollowsInput)if(auto Anim=C->GetMesh()?C->GetMesh()->GetAnimInstance():nullptr)BeginDodgeRedirect(Anim->GetCurrentActiveMontage());
 bWasDodging=bDodging;
 // No key bindings here: every form-switch input (keyboard 1-4, gamepad RT + D-pad) lives in IMC_Default
 // as IA_Form* mappings and is handled in BP_LH18, which calls SelectForm.
}
void UTVLHFormsComponent::EndPlay(const EEndPlayReason::Type Reason){
 if(bRootMotionBound)if(auto C=Cast<ACharacter>(GetOwner()))if(auto Move=C->GetCharacterMovement())Move->ProcessRootMotionPostConvertToWorld.Unbind();
 bRootMotionBound=false;Super::EndPlay(Reason);}
