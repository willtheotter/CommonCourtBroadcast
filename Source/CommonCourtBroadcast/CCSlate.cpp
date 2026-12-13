#include "CCSlate.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCSlate, Log, All);

namespace CCSlate
{
	constexpr float EdgeHeight = 4.f;
	constexpr float TagW = 220.f;
	constexpr float TagH = 56.f;
	constexpr float KickerSize = 40.f;
	constexpr float TitleSize = 92.f;
	constexpr float SubtitleSize = 40.f;
	constexpr float LineSize = 24.f;
	constexpr float LineStep = 38.f;
	constexpr float Pad = 80.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerText = 3;

	enum EMid { MidPanel, MidEdge, MidRule, MidTag, MidCount };
}

ACCSlate::ACCSlate()
{
	Slot = ECCSlot::Slate;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;
	bSwingIn3D = false;

	Panel = MakeBox(TEXT("Panel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	Rule = MakeBox(TEXT("Rule"));
	TagPlate = MakeBox(TEXT("TagPlate"));
	TagText = MakeText(TEXT("Tag"));
	KickerText = MakeText(TEXT("Kicker"));
	TitleText = MakeText(TEXT("Title"));
	SubtitleText = MakeText(TEXT("Subtitle"));
	for (int32 i = 0; i < MaxLines; ++i)
	{
		LineTexts.Add(MakeText(*FString::Printf(TEXT("CreditLine%d"), i)));
	}
}

void ACCSlate::UpdateSlate(const FString& Kicker, const FString& Title, const FString& Subtitle, const TArray<FString>& Lines, const FString& Tag)
{
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCSlate, Warning, TEXT("UpdateSlate refused: %s; keeping the current slate."), *Why);
	};
	const FString T = Title.TrimStartAndEnd();
	if (T.IsEmpty())
	{
		Refuse(TEXT("Title is empty"));
		return;
	}
	if (Lines.Num() > MaxLines)
	{
		Refuse(FString::Printf(TEXT("%d lines; at most %d"), Lines.Num(), MaxLines));
		return;
	}
	TArray<FString> Out;
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		const FString L = Lines[i].TrimStartAndEnd();
		if (L.IsEmpty())
		{
			Refuse(FString::Printf(TEXT("line %d is empty"), i + 1));
			return;
		}
		FString C;
		if (TrimToLength(L, MaxLineLength, C))
		{
			// Credits must appear in full: a line too long for the slate is refused, not cut.
			Refuse(FString::Printf(TEXT("line %d is %d characters (max %d); credits are never cut"), i + 1, L.Len(), MaxLineLength));
			return;
		}
		Out.Add(L);
	}
	FString TitleOut, SubOut;
	if (TrimToWord(T.ToUpper(), MaxTitleLength, TitleOut))
	{
		UE_LOG(LogCCSlate, Warning, TEXT("Title \"%s\" trimmed to \"%s\" (max %d)."), *T, *TitleOut, MaxTitleLength);
	}
	if (TrimToWord(Subtitle.TrimStartAndEnd().ToUpper(), MaxSubtitleLength, SubOut))
	{
		UE_LOG(LogCCSlate, Warning, TEXT("Subtitle \"%s\" trimmed to \"%s\" (max %d)."), *Subtitle, *SubOut, MaxSubtitleLength);
	}
	LatestKicker = Kicker.TrimStartAndEnd().ToUpper().Left(24);
	LatestTitle = TitleOut;
	LatestSubtitle = SubOut;
	LatestLines = MoveTemp(Out);
	LatestTag = Tag.TrimStartAndEnd().ToUpper().Left(10);
	if (bDataDelayed)
	{
		UE_LOG(LogCCSlate, Log, TEXT("UpdateSlate received while data is delayed: holding the shown slate until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCSlate::CommitLatestToShown()
{
	ShownKicker = LatestKicker;
	ShownTitle = LatestTitle;
	ShownSubtitle = LatestSubtitle;
	ShownLines = LatestLines;
	ShownTag = LatestTag;
	TArray<FString> Parts;
	for (const FString* P : { &ShownKicker, &ShownTitle, &ShownSubtitle })
	{
		if (!P->IsEmpty())
		{
			Parts.Add(*P);
		}
	}
	ShownLine = FString::Join(Parts, TEXT(" · "));
	bHasShown = true;
}

void ACCSlate::ApplyLook()
{
	using namespace CCSlate;
	const FCCPalette& Pal = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(Panel, MIDs[MidPanel], Pal.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? Pal.Delayed : Pal.Accent);
	ApplyShapeColor(Rule, MIDs[MidRule], Pal.Edge);
	ApplyShapeColor(TagPlate, MIDs[MidTag], Pal.Accent);
	ApplyTextStyle(TagText, CCColor::ReadableOn(Pal.Accent));
	ApplyTextStyle(KickerText, bDataDelayed ? Pal.Delayed : Pal.Accent);
	ApplyTextStyle(TitleText, Pal.Text);
	ApplyTextStyle(SubtitleText, Pal.TextDim);
	for (UTextRenderComponent* L : LineTexts)
	{
		ApplyTextStyle(L, Pal.Text);
	}
	TagText->SetHorizSpacingAdjust(3.f);
	KickerText->SetHorizSpacingAdjust(6.f);
	TitleText->SetHorizSpacingAdjust(2.f);
	SubtitleText->SetHorizSpacingAdjust(2.f);
}

void ACCSlate::RefreshContent()
{
	TagText->SetText(FText::FromString(ShownTag));
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText : ShownKicker));
	TitleText->SetText(FText::FromString(ShownTitle));
	SubtitleText->SetText(FText::FromString(ShownSubtitle));
	for (int32 i = 0; i < MaxLines; ++i)
	{
		LineTexts[i]->SetText(FText::FromString(i < ShownLines.Num() ? ShownLines[i] : FString()));
	}
	ApplyLook();
	ApplyLayout();
}

void ACCSlate::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size) const
{
	PlaceText(Text, X, Y, Size, CCSlate::LayerText);
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCSlate::ApplyLayout()
{
	using namespace CCSlate;
	const float W = SlateWidth;
	const float H = SlateHeight;
	const float CX = W * 0.5f;
	const bool bTag = !ShownTag.IsEmpty();
	const int32 NumLines = ShownLines.Num();

	PlaceBox(Panel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);

	// The block (tag, kicker, title, subtitle, then the lines) is centred on the slate.
	const float HeadH = (bTag ? TagH + 36.f : 0.f) + KickerSize + 30.f + TitleSize + (ShownSubtitle.IsEmpty() ? 0.f : 30.f + SubtitleSize);
	const float LinesH = NumLines > 0 ? 50.f + NumLines * LineStep : 0.f;
	float Y = (H - HeadH - LinesH) * 0.5f;

	PlaceBox(TagPlate, CX - TagW * 0.5f, Y, bTag ? TagW : 0.f, bTag ? TagH : 0.f, LayerBlocks);
	TagText->SetWorldSize(28.f);
	FitTextWidth(TagText, TagW - 24.f);
	PlaceLabel(TagText, CX, Y + TagH * 0.5f, 28.f);
	Y += bTag ? TagH + 36.f : 0.f;

	KickerText->SetWorldSize(KickerSize);
	FitTextWidth(KickerText, W - 2.f * Pad);
	PlaceLabel(KickerText, CX, Y + KickerSize * 0.5f, KickerSize);
	Y += KickerSize + 30.f;

	TitleText->SetWorldSize(TitleSize);
	FitTextWidth(TitleText, W - 2.f * Pad);
	PlaceLabel(TitleText, CX, Y + TitleSize * 0.5f, TitleSize);
	Y += TitleSize;

	if (!ShownSubtitle.IsEmpty())
	{
		Y += 30.f;
		SubtitleText->SetWorldSize(SubtitleSize);
		FitTextWidth(SubtitleText, W - 2.f * Pad);
		PlaceLabel(SubtitleText, CX, Y + SubtitleSize * 0.5f, SubtitleSize);
		Y += SubtitleSize;
	}
	else
	{
		SubtitleText->SetVisibility(false);
	}

	PlaceBox(Rule, Pad * 2.f, Y + 24.f, NumLines > 0 ? W - 4.f * Pad : 0.f, NumLines > 0 ? 2.f : 0.f, LayerBlocks);
	Y += 50.f;
	for (int32 i = 0; i < MaxLines; ++i)
	{
		UTextRenderComponent* L = LineTexts[i];
		L->SetWorldSize(LineSize);
		FitTextWidth(L, W - 2.f * Pad);
		PlaceLabel(L, CX, Y + LineStep * (i + 0.5f), LineSize);
	}
}
