// AnimNotifyState_FaceTarget.h
// Kéo vào montage, phủ đoạn lấy đà của mỗi đòn. Trong khoảng đó, nhân vật sở hữu montage
// (Cobra hoặc bất kỳ Pawn nào) sẽ tự xoay (Yaw) về phía target.
// Notify không lưu trạng thái, nên một montage đặt bao nhiêu notify cũng được,
// và nhiều quái dùng chung một montage cũng không ảnh hưởng nhau.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_FaceTarget.generated.h"

class APawn;

UCLASS(meta = (DisplayName = "Face Target"))
class TANVIENPREVIEW_API UAnimNotifyState_FaceTarget : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	/** Tốc độ quay (RInterpTo). 0 = quay tức thì về hướng target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Face Target", meta = (ClampMin = "0"))
	float InterpSpeed = 10.f;

	/** Giới hạn góc quay tối đa mỗi giây (độ). 0 = không giới hạn. Dùng cho đòn nặng, quay chậm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Face Target", meta = (ClampMin = "0"))
	float MaxTurnRateDegPerSec = 0.f;

	/** Key trên Blackboard chứa target (Object/Actor). Để None nếu không dùng Blackboard. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Face Target")
	FName BlackboardTargetKey = TEXT("TargetActor");

	/** Không tìm được target từ AI thì quay về phía Player 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Face Target")
	bool bFallbackToPlayer = true;

	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

private:
	AActor* FindTarget(APawn* OwnerPawn) const;
};
