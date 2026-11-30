#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class ULHSkillTreeDefinition;

// Visual skill tree: nodes at FLHSkillNode::Position, arrows from prerequisites.
// Left click: select. Left drag: move node. Double click: +1 simulated rank (wraps). Right drag: pan. Wheel: zoom.
class SLHSkillTreeGraph : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLHSkillTreeGraph) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetTree(ULHSkillTreeDefinition* InTree);
	ULHSkillTreeDefinition* GetTree() const { return Tree.Get(); }
	FName GetSelectedNode() const { return SelectedNode; }
	void SetSelectedNode(FName NodeId) { SelectedNode = NodeId; }
	void FrameAll();

	// Callbacks set by the owner.
	TFunction<void(FName)> OnNodeSelected;
	TFunction<int32(FName)> GetSimRank;
	TFunction<void(FName)> OnNodeDoubleClicked;
	TFunction<void()> OnTreeEdited;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	TWeakObjectPtr<ULHSkillTreeDefinition> Tree;
	FName SelectedNode;
	FVector2D Pan = FVector2D(20.0, 20.0);
	float Zoom = 1.f;
	FVector2D LastSize = FVector2D(600.0, 320.0);

	int32 DraggingNode = INDEX_NONE;
	FVector2D DragGrabOffset = FVector2D::ZeroVector;
	bool bDragMoved = false;
	bool bPanning = false;

	FVector2D NodeTopLeft(const FVector2D& GridPos) const;
	FVector2D NodeSize() const;
	int32 NodeAt(const FVector2D& Local) const;
};
