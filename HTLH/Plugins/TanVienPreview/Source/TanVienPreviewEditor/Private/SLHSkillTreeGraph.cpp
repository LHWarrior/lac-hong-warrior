#include "SLHSkillTreeGraph.h"
#include "LHBuffAssets.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"

namespace LHTreeGraphPrivate
{
	static const float CellX = 180.f;
	static const float CellY = 84.f;
	static const float NodeW = 150.f;
	static const float NodeH = 58.f;

	static FLinearColor BranchColor(ELHSkillBranch Branch)
	{
		switch (Branch)
		{
		case ELHSkillBranch::Avian: return FLinearColor(0.95f, 0.8f, 0.2f);
		case ELHSkillBranch::Elephant: return FLinearColor(0.25f, 0.55f, 0.95f);
		case ELHSkillBranch::Rooster: return FLinearColor(0.35f, 0.85f, 0.35f);
		case ELHSkillBranch::Horse: return FLinearColor(0.92f, 0.28f, 0.25f);
		case ELHSkillBranch::Rotation: return FLinearColor(0.7f, 0.45f, 0.95f);
		default: return FLinearColor(0.92f, 0.92f, 0.92f);
		}
	}

	static FString GU8(const char* Utf8) { return FString(reinterpret_cast<const UTF8CHAR*>(Utf8)); }

	static FString ShortName(const FLHSkillNode& Node)
	{
		FString Name = Node.DisplayName.IsEmpty() ? Node.NodeId.ToString() : Node.DisplayName.ToString();
		if (Name.Len() > 20) Name = Name.Left(19) + TEXT("...");
		return Name;
	}
}
using namespace LHTreeGraphPrivate;

void SLHSkillTreeGraph::Construct(const FArguments& InArgs)
{
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SLHSkillTreeGraph::SetTree(ULHSkillTreeDefinition* InTree)
{
	if (Tree.Get() != InTree)
	{
		Tree = InTree;
		SelectedNode = NAME_None;
		FrameAll();
	}
}

void SLHSkillTreeGraph::FrameAll()
{
	Zoom = 1.f;
	Pan = FVector2D(20.0, 20.0);
	const ULHSkillTreeDefinition* T = Tree.Get();
	if (!T || T->Nodes.Num() == 0) return;
	FVector2D Min(1e9, 1e9);
	for (const FLHSkillNode& N : T->Nodes)
	{
		Min.X = FMath::Min(Min.X, N.Position.X);
		Min.Y = FMath::Min(Min.Y, N.Position.Y);
	}
	Pan = FVector2D(20.0 - Min.X * CellX, 20.0 - Min.Y * CellY);
}

FVector2D SLHSkillTreeGraph::NodeTopLeft(const FVector2D& GridPos) const
{
	return FVector2D(GridPos.X * CellX * Zoom + Pan.X, GridPos.Y * CellY * Zoom + Pan.Y);
}

FVector2D SLHSkillTreeGraph::NodeSize() const
{
	return FVector2D(NodeW * Zoom, NodeH * Zoom);
}

int32 SLHSkillTreeGraph::NodeAt(const FVector2D& Local) const
{
	const ULHSkillTreeDefinition* T = Tree.Get();
	if (!T) return INDEX_NONE;
	const FVector2D Size = NodeSize();
	for (int32 I = T->Nodes.Num() - 1; I >= 0; --I)
	{
		const FVector2D P = NodeTopLeft(T->Nodes[I].Position);
		if (Local.X >= P.X && Local.Y >= P.Y && Local.X <= P.X + Size.X && Local.Y <= P.Y + Size.Y)
		{
			return I;
		}
	}
	return INDEX_NONE;
}

FVector2D SLHSkillTreeGraph::ComputeDesiredSize(float) const
{
	return FVector2D(500.0, 320.0);
}

int32 SLHSkillTreeGraph::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FSlateBrush* White = FAppStyle::GetBrush(TEXT("WhiteBrush"));
	const FVector2D Local = AllottedGeometry.GetLocalSize();
	const_cast<SLHSkillTreeGraph*>(this)->LastSize = Local;

	// Background + grid.
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), White, ESlateDrawEffect::None, FLinearColor(0.012f, 0.012f, 0.014f));
	{
		const FLinearColor GridColor(0.04f, 0.04f, 0.045f);
		const float StepX = CellX * Zoom;
		const float StepY = CellY * Zoom;
		for (float X = FMath::Fmod(float(Pan.X), StepX); X < Local.X; X += StepX)
		{
			TArray<FVector2f> Pts = {FVector2f(X, 0.f), FVector2f(X, float(Local.Y))};
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Pts, ESlateDrawEffect::None, GridColor, false, 1.f);
		}
		for (float Y = FMath::Fmod(float(Pan.Y), StepY); Y < Local.Y; Y += StepY)
		{
			TArray<FVector2f> Pts = {FVector2f(0.f, Y), FVector2f(float(Local.X), Y)};
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Pts, ESlateDrawEffect::None, GridColor, false, 1.f);
		}
	}

	const ULHSkillTreeDefinition* T = Tree.Get();
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), FMath::Max(6, FMath::RoundToInt(10.f * Zoom)));
	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), FMath::Max(5, FMath::RoundToInt(8.f * Zoom)));
	if (!T)
	{
		return LayerId + 2;
	}
	if (T->Nodes.Num() == 0)
	{
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2f(400.f, 20.f), FSlateLayoutTransform(FVector2f(12.f, 12.f))),
			GU8("C\303\242y ch\306\260a c\303\263 node. B\341\272\245m \"+ Node\" \304\221\341\273\203 th\303\252m."), SmallFont, ESlateDrawEffect::None, FLinearColor(0.6f, 0.6f, 0.6f));
		return LayerId + 3;
	}

	auto RankOf = [this](FName Id) { return GetSimRank ? GetSimRank(Id) : 0; };
	const FVector2D Size = NodeSize();

	// Prerequisite arrows.
	for (const FLHSkillNode& N : T->Nodes)
	{
		const FVector2D To = NodeTopLeft(N.Position) + FVector2D(0.0, Size.Y * 0.5);
		for (const FName& PreId : N.Prerequisites)
		{
			const FLHSkillNode* Pre = T->FindNodePtr(PreId);
			if (!Pre) continue;
			const FVector2D From = NodeTopLeft(Pre->Position) + FVector2D(Size.X, Size.Y * 0.5);
			const bool bMet = RankOf(PreId) > 0;
			const FLinearColor Color = bMet ? FLinearColor(0.9f, 0.9f, 0.9f) : FLinearColor(0.3f, 0.3f, 0.33f);
			const float Tangent = FMath::Max(40.f, float(FMath::Abs(To.X - From.X)) * 0.5f);
			FSlateDrawElement::MakeSpline(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(),
				FVector2f(From), FVector2f(Tangent, 0.f), FVector2f(To), FVector2f(Tangent, 0.f), 2.f * Zoom, ESlateDrawEffect::None, Color);
			// Arrow head.
			const float A = 7.f * Zoom;
			TArray<FVector2f> Head = {FVector2f(float(To.X) - A, float(To.Y) - A * 0.6f), FVector2f(To), FVector2f(float(To.X) - A, float(To.Y) + A * 0.6f)};
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), Head, ESlateDrawEffect::None, Color, true, 2.f * Zoom);
		}
	}

	// Nodes.
	for (const FLHSkillNode& N : T->Nodes)
	{
		const FVector2D P = NodeTopLeft(N.Position);
		const FLinearColor Branch = BranchColor(N.Branch);
		const int32 Rank = RankOf(N.NodeId);
		bool bLocked = false;
		if (N.Prerequisites.Num() > 0)
		{
			int32 Met = 0;
			for (const FName& Pre : N.Prerequisites) if (RankOf(Pre) > 0) ++Met;
			bLocked = N.bRequireAllPrerequisites ? Met < N.Prerequisites.Num() : Met == 0;
		}
		const bool bSelected = N.NodeId == SelectedNode;

		// Outline (selection / unlocked) then body.
		const float Border = (bSelected ? 3.5f : 2.f) * Zoom;
		const FLinearColor Outline = bSelected ? FLinearColor(1.f, 1.f, 1.f) : (Rank > 0 ? Branch : (Branch * 0.4f).CopyWithNewOpacity(1.f));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(FVector2f(P))), White, ESlateDrawEffect::None, Outline);
		const FLinearColor Body = (Branch * (Rank > 0 ? 0.42f : 0.22f)).CopyWithNewOpacity(1.f) * (bLocked && Rank == 0 ? 0.6f : 1.f);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 4,
			AllottedGeometry.ToPaintGeometry(FVector2f(float(Size.X) - 2.f * Border, float(Size.Y) - 2.f * Border), FSlateLayoutTransform(FVector2f(float(P.X) + Border, float(P.Y) + Border))),
			White, ESlateDrawEffect::None, Body.CopyWithNewOpacity(1.f));
		// Branch stripe.
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 5,
			AllottedGeometry.ToPaintGeometry(FVector2f(4.f * Zoom, float(Size.Y) - 2.f * Border), FSlateLayoutTransform(FVector2f(float(P.X) + Border, float(P.Y) + Border))),
			White, ESlateDrawEffect::None, Branch);

		const FLinearColor TextColor = bLocked && Rank == 0 ? FLinearColor(0.55f, 0.55f, 0.55f) : FLinearColor(0.95f, 0.95f, 0.95f);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 6,
			AllottedGeometry.ToPaintGeometry(FVector2f(float(Size.X) - 14.f * Zoom, 16.f * Zoom), FSlateLayoutTransform(FVector2f(float(P.X) + 10.f * Zoom, float(P.Y) + 6.f * Zoom))),
			ShortName(N), TitleFont, ESlateDrawEffect::None, TextColor);
		const FString Info = FString::Printf(TEXT("%s %d/%d   %s %d"), *GU8("c\341\272\245p"), Rank, N.MaxRank, *GU8("gi\303\241"), N.Cost) + (bLocked && Rank == 0 ? GU8("   (kh\303\263a)") : FString());
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 6,
			AllottedGeometry.ToPaintGeometry(FVector2f(float(Size.X) - 14.f * Zoom, 14.f * Zoom), FSlateLayoutTransform(FVector2f(float(P.X) + 10.f * Zoom, float(P.Y) + 26.f * Zoom))),
			Info, SmallFont, ESlateDrawEffect::None, TextColor * 0.85f);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 6,
			AllottedGeometry.ToPaintGeometry(FVector2f(float(Size.X) - 14.f * Zoom, 14.f * Zoom), FSlateLayoutTransform(FVector2f(float(P.X) + 10.f * Zoom, float(P.Y) + 40.f * Zoom))),
			N.NodeId.ToString(), SmallFont, ESlateDrawEffect::None, FLinearColor(0.5f, 0.5f, 0.55f));
	}
	return LayerId + 7;
}

FReply SLHSkillTreeGraph::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2D Local = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		bPanning = true;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		ULHSkillTreeDefinition* T = Tree.Get();
		const int32 Hit = NodeAt(Local);
		if (T && Hit != INDEX_NONE)
		{
			SelectedNode = T->Nodes[Hit].NodeId;
			DraggingNode = Hit;
			DragGrabOffset = Local - NodeTopLeft(T->Nodes[Hit].Position);
			bDragMoved = false;
			if (OnNodeSelected) OnNodeSelected(SelectedNode);
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		SelectedNode = NAME_None;
		if (OnNodeSelected) OnNodeSelected(NAME_None);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SLHSkillTreeGraph::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bPanning)
	{
		Pan += FVector2D(MouseEvent.GetCursorDelta());
		return FReply::Handled();
	}
	ULHSkillTreeDefinition* T = Tree.Get();
	if (T && T->Nodes.IsValidIndex(DraggingNode) && HasMouseCapture())
	{
		const FVector2D Local = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
		const FVector2D TopLeft = Local - DragGrabOffset;
		// Snap to half grid cells.
		FVector2D Grid((TopLeft.X - Pan.X) / (CellX * Zoom), (TopLeft.Y - Pan.Y) / (CellY * Zoom));
		Grid.X = FMath::RoundToDouble(Grid.X * 2.0) / 2.0;
		Grid.Y = FMath::RoundToDouble(Grid.Y * 2.0) / 2.0;
		if (!Grid.Equals(T->Nodes[DraggingNode].Position))
		{
			if (!bDragMoved) T->Modify();
			T->Nodes[DraggingNode].Position = Grid;
			bDragMoved = true;
		}
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SLHSkillTreeGraph::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bPanning && MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		bPanning = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	if (DraggingNode != INDEX_NONE && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		DraggingNode = INDEX_NONE;
		if (bDragMoved)
		{
			if (ULHSkillTreeDefinition* T = Tree.Get()) T->MarkPackageDirty();
			if (OnTreeEdited) OnTreeEdited();
		}
		bDragMoved = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply SLHSkillTreeGraph::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2D Local = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	const float OldZoom = Zoom;
	Zoom = FMath::Clamp(Zoom * (MouseEvent.GetWheelDelta() > 0.f ? 1.1f : 1.f / 1.1f), 0.4f, 2.f);
	// Keep the point under the cursor fixed.
	Pan = Local - (Local - Pan) * (Zoom / OldZoom);
	return FReply::Handled();
}

FReply SLHSkillTreeGraph::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const ULHSkillTreeDefinition* T = Tree.Get();
	const int32 Hit = NodeAt(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	if (T && Hit != INDEX_NONE && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (OnNodeDoubleClicked) OnNodeDoubleClicked(T->Nodes[Hit].NodeId);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}
