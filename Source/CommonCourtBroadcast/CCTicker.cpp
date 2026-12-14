#include "CCTicker.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCTicker, Log, All);

namespace CCTicker
{
	constexpr int32 SeparatorPoolSize = 24;

	// Layers along X, back to front: panel, crawl, the blocks that cover the crawl's ends, label text.
	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerCrawl = 2;
	constexpr int32 LayerCover = 4;
	constexpr int32 LayerLabel = 5;

	constexpr uint8 KindLeague = 0;
	constexpr uint8 KindTeam = 1;
	constexpr uint8 KindStatus = 2;
	constexpr uint8 KindCrawlText = 3;

	// Letter spacing, px, as the web (league 2, status 1, label 3, delayed caption 1.5).
	constexpr float LeagueSpacing = 2.f;
	constexpr float StatusSpacing = 1.f;

	constexpr float SeparatorWidth = 2.f;
	constexpr float SeparatorHeight = 24.f;

	enum EMid { MidPanel, MidLabel, MidCap, MidFirstSeparator };
}

ACCTicker::ACCTicker()
{
	Slot = ECCSlot::Ticker;
	// Web: slide-up, 400 ms, both ways.
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	Panel = MakeBox(TEXT("Panel"));
	LabelBlock = MakeBox(TEXT("LabelBlock"));
	EndCap = MakeBox(TEXT("EndCap"));
	LabelText = MakeText(TEXT("Label"));
	DelayedCaption = MakeText(TEXT("DelayedCaption"));
	Measure = MakeText(TEXT("Measure"));

	for (int32 Index = 0; Index < GlyphPoolSize; ++Index)
	{
		Glyphs.Add(MakeText(*FString::Printf(TEXT("Glyph%d"), Index)));
	}
	for (int32 Index = 0; Index < CCTicker::SeparatorPoolSize; ++Index)
	{
		Separators.Add(MakeBox(*FString::Printf(TEXT("Separator%d"), Index)));
	}
}

// ---------------------------------------------------------------------------
// Data

TArray<TArray<FString>> ACCTicker::ParseItems(const TArray<FString>& In, bool bLog) const
{
	TArray<TArray<FString>> Out;
	int32 Extra = 0;
	for (int32 Index = 0; Index < In.Num(); ++Index)
	{
		const FString Item = In[Index].TrimStartAndEnd();
		auto Drop = [&](const TCHAR* Why)
		{
			if (bLog)
			{
				UE_LOG(LogCCTicker, Warning, TEXT("Item %d \"%s\" %s; dropped (scores are never cut or guessed)."), Index + 1, *Item, Why);
			}
		};

		TArray<FString> Parts;
		Item.ParseIntoArray(Parts, TEXT("|"), /*bCullEmpty*/ false);
		if (Parts.Num() != 4)
		{
			Drop(TEXT("is not LEAGUE|away|home|status"));
			continue;
		}
		for (FString& Part : Parts)
		{
			Part.TrimStartAndEndInline();
		}
		if (Parts[0].IsEmpty() || Parts[1].IsEmpty() || Parts[2].IsEmpty())
		{
			Drop(TEXT("has an empty league or team"));
			continue;
		}
		if (Item.Len() > MaxItemLength)
		{
			Drop(*FString::Printf(TEXT("is %d characters, over %d"), Item.Len(), MaxItemLength));
			continue;
		}
		if (Out.Num() == MaxItems)
		{
			++Extra;
			continue;
		}
		Out.Add(MoveTemp(Parts));
	}
	if (bLog && Extra > 0)
	{
		UE_LOG(LogCCTicker, Warning, TEXT("%d more item(s) sent than fit; only the first %d crawl."), Extra, MaxItems);
	}
	return Out;
}

TArray<TArray<FString>> ACCTicker::ParseCrawlItems(const TArray<FString>& In, bool bLog) const
{
	TArray<TArray<FString>> Out;
	int32 Extra = 0;
	for (int32 Index = 0; Index < In.Num(); ++Index)
	{
		const FString Item = In[Index].TrimStartAndEnd();
		auto Drop = [&](const FString& Why)
		{
			if (bLog)
			{
				UE_LOG(LogCCTicker, Warning, TEXT("Crawl item %d \"%s\" %s; dropped (crawl text is never cut)."), Index + 1, *Item, *Why);
			}
		};

		int32 Bar;
		if (!Item.FindChar(TEXT('|'), Bar))
		{
			Drop(TEXT("is not TAG|text"));
			continue;
		}
		const FString Tag = Item.Left(Bar).TrimStartAndEnd();
		const FString Text = Item.Mid(Bar + 1).TrimStartAndEnd();
		if (Tag.IsEmpty() || Text.IsEmpty() || Text.Contains(TEXT("|")))
		{
			Drop(TEXT("is not TAG|text"));
			continue;
		}
		if (Tag.Len() > MaxCrawlTagLength)
		{
			Drop(FString::Printf(TEXT("has a %d-character tag, over %d"), Tag.Len(), MaxCrawlTagLength));
			continue;
		}
		if (Text.Len() > MaxCrawlTextLength)
		{
			Drop(FString::Printf(TEXT("has %d characters of text, over %d"), Text.Len(), MaxCrawlTextLength));
			continue;
		}
		if (Out.Num() == MaxCrawlItems)
		{
			++Extra;
			continue;
		}
		Out.Add({Tag, Text});
	}
	if (bLog && Extra > 0)
	{
		UE_LOG(LogCCTicker, Warning, TEXT("%d more crawl item(s) sent than fit; only the first %d crawl."), Extra, MaxCrawlItems);
	}
	return Out;
}

void ACCTicker::SetLabelValue(const FString& CleanLabel, int32 MaxLen, const TCHAR* LimitName)
{
	FString Trimmed;
	if (TrimToLength(CleanLabel, MaxLen, Trimmed))
	{
		Trimmed.TrimEndInline();
		UE_LOG(LogCCTicker, Warning, TEXT("Label \"%s\" is %d characters; trimmed to \"%s\" (%s = %d)."),
			*CleanLabel, CleanLabel.Len(), *Trimmed, LimitName, FMath::Max(1, MaxLen));
	}
	LabelValue = Trimmed;
}

void ACCTicker::CommitOrHold(const TCHAR* Function)
{
	if (bDataDelayed)
	{
		UE_LOG(LogCCTicker, Log, TEXT("%s received while data is delayed: holding the shown values until SetDataDelayed(false)."), Function);
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCTicker::UpdateCrawl(const FString& Label, const TArray<FString>& Items, const FString& Credit)
{
	const FString CleanLabel = Label.TrimStartAndEnd();
	const FString CleanCredit = Credit.TrimStartAndEnd();
	if (CleanLabel.IsEmpty() || CleanCredit.IsEmpty())
	{
		UE_LOG(LogCCTicker, Warning, TEXT("UpdateCrawl refused: %s is empty; keeping the current values."), CleanLabel.IsEmpty() ? TEXT("Label") : TEXT("Credit"));
		return;
	}
	if (CleanCredit.Len() > MaxCreditLength)
	{
		UE_LOG(LogCCTicker, Warning, TEXT("UpdateCrawl refused: Credit is %d characters, over %d (a credit is never cut); keeping the current values."),
			CleanCredit.Len(), MaxCreditLength);
		return;
	}
	const TArray<TArray<FString>> Parsed = ParseCrawlItems(Items, /*bLog*/ true);
	if (Parsed.IsEmpty())
	{
		UE_LOG(LogCCTicker, Warning, TEXT("UpdateCrawl refused: none of the %d item(s) is usable; keeping the current values."), Items.Num());
		return;
	}

	SetLabelValue(CleanLabel, MaxCrawlLabelLength, TEXT("MaxCrawlLabelLength"));
	bCrawlValue = true;
	CreditValue = CleanCredit;
	ItemsValue.Reset();
	for (const TArray<FString>& Parts : Parsed)
	{
		ItemsValue.Add(FString::Join(Parts, TEXT("|")));
	}
	CommitOrHold(TEXT("UpdateCrawl"));
}

void ACCTicker::UpdateTicker(const FString& Label, const TArray<FString>& Items)
{
	const FString CleanLabel = Label.TrimStartAndEnd();
	if (CleanLabel.IsEmpty())
	{
		UE_LOG(LogCCTicker, Warning, TEXT("UpdateTicker refused: Label is empty; keeping the current values."));
		return;
	}

	const TArray<TArray<FString>> Parsed = ParseItems(Items, /*bLog*/ true);
	if (Parsed.IsEmpty())
	{
		UE_LOG(LogCCTicker, Warning, TEXT("UpdateTicker refused: none of the %d item(s) is usable; keeping the current values."), Items.Num());
		return;
	}

	SetLabelValue(CleanLabel, MaxLabelLength, TEXT("MaxLabelLength"));
	bCrawlValue = false;
	CreditValue.Reset();
	ItemsValue.Reset();
	for (const TArray<FString>& Parts : Parsed)
	{
		ItemsValue.Add(FString::Join(Parts, TEXT("|")));
	}
	CommitOrHold(TEXT("UpdateTicker"));
}

void ACCTicker::ApplyDataFromDetails()
{
	if (bCrawlValue)
	{
		UpdateCrawl(LabelValue, ItemsValue, CreditValue);
	}
	else
	{
		UpdateTicker(LabelValue, ItemsValue);
	}
}

void ACCTicker::CommitLatestToShown()
{
	ShownLabel = LabelValue.TrimStartAndEnd().Left(FMath::Max(1, LabelLimit()));
	ShownItems.Reset();
	bShownCrawl = bCrawlValue;
	ShownCredit = bCrawlValue ? CreditValue : FString();
	for (const TArray<FString>& Parts : bCrawlValue ? ParseCrawlItems(ItemsValue, /*bLog*/ false) : ParseItems(ItemsValue, /*bLog*/ false))
	{
		ShownItems.Add(FString::Join(Parts, TEXT("|")));
	}
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// The run: every letter of one pass through the items, at its place

FString ACCTicker::FontSignature() const
{
	// Changes when the font object, its glyph table or its pages change (a reimport in a running editor).
	const UFont* F = ResolvedFont;
	if (!F)
	{
		return FString();
	}
	return FString::Printf(TEXT("%p|%d|%.2f|%p"), F, F->Characters.Num(), F->GetMaxCharHeight(), F->Textures.Num() > 0 ? F->Textures[0].Get() : nullptr);
}

float ACCTicker::MeasureAdvance(const FString& Char, float Size, float Spacing)
{
	const FString Key = FString::Printf(TEXT("%s|%.2f"), *Char, Size);
	float Width;
	if (const float* Found = AdvanceCache.Find(Key))
	{
		Width = *Found;
	}
	else if (UFont* F = ResolvedFont; F && F->FontCacheType == EFontCacheType::Offline && F->GetMaxCharHeight() > 0 && Char.Len() == 1)
	{
		// The advance exactly as a Text Render component lays out a string: the glyph cell's width scaled by
		// WorldSize / the font's tallest glyph, plus the font's kerning before the next non-blank letter.
		const float Scale = Size / F->GetMaxCharHeight();
		const TCHAR C = F->RemapChar(Char[0]);
		const float Cell = F->Characters.IsValidIndex(C) ? F->Characters[C].USize * Scale : 0.f;
		Width = Cell + (Char == TEXT(" ") ? 0.f : F->Kerning * Scale);
		AdvanceCache.Add(Key, Width);
	}
	else
	{
		Measure->SetWorldSize(Size);
		Measure->SetXScale(1.f);
		Measure->SetHorizSpacingAdjust(0.f);
		if (Char == TEXT(" "))
		{
			// A lone space measures as nothing: take it from "x x" minus "xx".
			Measure->SetText(FText::FromString(TEXT("x x")));
			const float WithSpace = TextWidth(Measure);
			Measure->SetText(FText::FromString(TEXT("xx")));
			Width = WithSpace - TextWidth(Measure);
		}
		else
		{
			Measure->SetText(FText::FromString(Char));
			Width = TextWidth(Measure);
		}
		Measure->SetText(FText::GetEmpty());
		AdvanceCache.Add(Key, Width);
	}
	return Width + Spacing;
}

void ACCTicker::RebuildRun()
{
	using namespace CCTicker;

	Run.Reset();
	SeparatorX.Reset();
	float X = 0.f;
	float Widest = 0.f;

	auto AddPart = [&](const FString& InText, float InSize, float Spacing, uint8 Kind)
	{
		// House style: 24 px or more, all caps (league tags and statuses were 18 px).
		const float Size = FMath::Max(InSize, MinTextPx);
		const FString Text = InText.ToUpper();
		for (int32 Index = 0; Index < Text.Len(); ++Index)
		{
			const FString Char = Text.Mid(Index, 1);
			const float Advance = MeasureAdvance(Char, Size, Spacing);
			if (Char != TEXT(" "))
			{
				FCCTickerGlyph& Glyph = Run.AddDefaulted_GetRef();
				Glyph.Char = Char;
				Glyph.X = X;
				Glyph.Width = Advance;
				Glyph.Size = Size;
				Glyph.Kind = Kind;
				Widest = FMath::Max(Widest, Advance);
			}
			X += Advance;
		}
	};

	auto AddSeparator = [&]()
	{
		X += SeparatorMargin;
		SeparatorX.Add(X);
		X += SeparatorWidth;
	};

	if (bShownCrawl)
	{
		// "TAG  text  │ … │  credit  │"
		for (const FString& Item : ShownItems)
		{
			int32 Bar;
			if (!Item.FindChar(TEXT('|'), Bar))
			{
				continue;
			}
			X += ItemPadding;
			AddPart(Item.Left(Bar), LeagueTextSize, LeagueSpacing, KindLeague);
			X += PartGap;
			AddPart(Item.Mid(Bar + 1), CrawlTextSize, 0.f, KindCrawlText);
			X += PartGap;
			AddSeparator();
		}
		// The crawl's credit is listed in the credit strip above the ticker.
	}

	FString PreviousLeague;
	for (int32 Index = 0; !bShownCrawl && Index < ShownItems.Num(); ++Index)
	{
		TArray<FString> Parts;
		ShownItems[Index].ParseIntoArray(Parts, TEXT("|"), /*bCullEmpty*/ false);
		if (Parts.Num() != 4)
		{
			continue;
		}
		X += ItemPadding;
		// The league tag only where it changes (the first item always has one).
		if (Index == 0 || Parts[0] != PreviousLeague)
		{
			AddPart(Parts[0], LeagueTextSize, LeagueSpacing, KindLeague);
			X += PartGap;
		}
		PreviousLeague = Parts[0];
		AddPart(Parts[1], TeamTextSize, 0.f, KindTeam);
		X += PartGap;
		AddPart(Parts[2], TeamTextSize, 0.f, KindTeam);
		X += PartGap;
		if (!Parts[3].IsEmpty())
		{
			AddPart(Parts[3], StatusTextSize, StatusSpacing, KindStatus);
			X += PartGap;
		}
		X += SeparatorMargin;
		SeparatorX.Add(X);
		X += SeparatorWidth;
	}

	LoopWidth = X;
	// The right cap hides letters entering the window, so it must be as wide as the widest letter.
	RightCapWidth = FMath::CeilToFloat(FMath::Max(Widest, 8.f)) + 4.f;
	// Keep the position: an update never sends the crawl back to the start.
	CrawlOffset = LoopWidth > 0.f ? FMath::Fmod(CrawlOffset, LoopWidth) : 0.f;
	SlotKeys.Init(FString(), GlyphPoolSize);
	bWarnedPool = false;
}

FColor ACCTicker::GlyphColor(uint8 Kind) const
{
	const FCCPalette& P = Palette();
	switch (Kind)
	{
	case CCTicker::KindLeague:
		return P.Accent;
	case CCTicker::KindTeam:
	case CCTicker::KindCrawlText:
		return P.Text;
	default:
		if (!bDataDelayed)
		{
			return P.TextDim;
		}
		// Dimmed toward the panel, the web's 60% opacity.
		const FLinearColor Dim = FMath::Lerp(FLinearColor::FromSRGBColor(P.TextDim), FLinearColor::FromSRGBColor(P.Panel), DelayedDim);
		return Dim.ToFColorSRGB();
	}
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCTicker::ApplyLook()
{
	using namespace CCTicker;
	const FCCPalette& P = Palette();

	MIDs.SetNum(MidFirstSeparator + SeparatorPoolSize);
	ApplyShapeColor(Panel, MIDs[MidPanel], P.Panel);
	ApplyShapeColor(LabelBlock, MIDs[MidLabel], P.Accent);
	ApplyShapeColor(EndCap, MIDs[MidCap], P.Panel);
	for (int32 Index = 0; Index < Separators.Num(); ++Index)
	{
		ApplyShapeColor(Separators[Index], MIDs[MidFirstSeparator + Index], P.Edge);
	}

	// Label ink: dark on the accent unless the accent is dark (the web uses #0B0D10).
	const FColor Ink = CCColor::ReadableOn(P.Accent);
	ApplyTextStyle(LabelText, Ink);
	ApplyTextStyle(DelayedCaption, Ink);
	LabelText->SetHorizSpacingAdjust(3.f);
	DelayedCaption->SetHorizSpacingAdjust(1.5f);
	ApplyTextStyle(Measure, P.Text);
	Measure->SetVisibility(false);

	// Font or colours may have changed: measure and dress every letter again.
	AdvanceCache.Reset();
	MeasuredFont = FontSignature();
	for (UTextRenderComponent* Glyph : Glyphs)
	{
		ApplyTextStyle(Glyph, P.Text);
		Glyph->SetHorizontalAlignment(EHTA_Left);
	}
	RebuildRun();
}

void ACCTicker::RefreshContent()
{
	LabelText->SetText(FText::FromString(ShownLabel));
	DelayedCaption->SetText(FText::FromString(DelayedText));
	RebuildRun();
	ApplyLayout();
}

bool ACCTicker::TickAnimation(float DeltaSeconds)
{
	// A font rebuilt while the ticker runs: measure every letter again.
	if (FontSignature() != MeasuredFont)
	{
		ApplyLook();
	}
	if (!IsShowing() || LoopWidth <= 0.f)
	{
		return false; // stops; ApplyLayout starts it again when the ticker shows
	}
	CrawlOffset += CrawlSpeed * DeltaSeconds;
	while (CrawlOffset >= LoopWidth)
	{
		CrawlOffset -= LoopWidth;
		++Wraps;
	}
	LayoutCrawl();
	return true;
}

void ACCTicker::ApplyLayout()
{
	using namespace CCTicker;

	const float W = TickerWidth;
	const float H = TickerHeight;
	const bool bShow = IsShowing();

	PlaceBox(Panel, 0.f, 0.f, W, H, LayerPanel);

	// Label block: fits the label (and the delayed caption), at least MinLabelWidth.
	LabelText->SetWorldSize(LabelTextSize);
	DelayedCaption->SetWorldSize(FMath::Max(DelayedTextSize, MinTextPx));
	LabelText->SetXScale(1.f);
	const float LabelW = FitTextWidth(LabelText, W * 0.3f);
	const float CaptionW = bDataDelayed ? TextWidth(DelayedCaption) : 0.f;
	LabelBlockWidth = FMath::Max(MinLabelWidth, FMath::Max(LabelW, CaptionW) + 2.f * LabelPadding);
	PlaceBox(LabelBlock, 0.f, 0.f, LabelBlockWidth, H, LayerCover);

	const float CentreY = H * 0.5f;
	const float LabelY = bDataDelayed ? CentreY - DelayedTextSize * 0.6f : CentreY;
	PlaceText(LabelText, LabelBlockWidth * 0.5f, LabelY, LabelTextSize, LayerLabel);
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVisibility(bShow);
	PlaceText(DelayedCaption, LabelBlockWidth * 0.5f, LabelY + LabelTextSize * 0.5f + DelayedTextSize * 0.7f, DelayedTextSize, LayerLabel);
	DelayedCaption->SetHorizontalAlignment(EHTA_Center);
	DelayedCaption->SetVisibility(bShow && bDataDelayed);

	PlaceBox(EndCap, W - RightCapWidth, 0.f, RightCapWidth, H, LayerCover);
	Measure->SetVisibility(false);

	LayoutCrawl();

	if (bShow && LoopWidth > 0.f)
	{
		StartAnimation();
	}
}

void ACCTicker::LayoutCrawl()
{
	using namespace CCTicker;

	const float W = TickerWidth;
	const float CentreY = TickerHeight * 0.5f;
	const bool bShow = IsShowing();
	// The crawl window: from the label block's right edge to the ticker's right edge. The label block
	// covers letters on their way out on the left, the end cap letters on their way in on the right.
	const float WindowLeft = LabelBlockWidth;
	const float CapLeft = W - RightCapWidth;

	TBitArray<> Used(false, GlyphPoolSize);
	int32 Visible = 0;
	int32 Dropped = 0;
	float MinX = TNumericLimits<float>::Max();
	float MaxX = TNumericLimits<float>::Lowest();
	int32 SeparatorsUsed = 0;

	if (bShow && LoopWidth > 0.f && Run.Num() > 0)
	{
		const int32 Copies = FMath::Max(2, FMath::CeilToInt((W - WindowLeft) / LoopWidth) + 1);
		for (int32 Copy = 0; Copy < Copies; ++Copy)
		{
			// The run moves in whole canvas pixels (1 px = 1 output pixel at 1080p), so letters never land between
			// pixels and soften as they crawl; each letter keeps its exact place within the run, so spacing is even.
			const float Base = FMath::RoundToFloat(WindowLeft + Copy * LoopWidth - CrawlOffset);
			for (int32 Index = 0; Index < Run.Num(); ++Index)
			{
				const FCCTickerGlyph& G = Run[Index];
				const float Left = Base + G.X;
				const float Right = Left + G.Width;
				// Part of it inside the window, and nothing past the ticker's right edge.
				if (Right <= WindowLeft || Left >= CapLeft || Right > W)
				{
					continue;
				}
				// The same letter keeps the same slot while it crosses the window, so its text is set once.
				const int64 Global = (Wraps + Copy) * int64(Run.Num()) + Index;
				const int32 Slot = int32(Global % GlyphPoolSize);
				if (Used[Slot])
				{
					++Dropped;
					continue;
				}
				Used[Slot] = true;

				UTextRenderComponent* Glyph = Glyphs[Slot];
				const FString Key = FString::Printf(TEXT("%s|%.1f|%d|%d"), *G.Char, G.Size, G.Kind, bDataDelayed ? 1 : 0);
				if (SlotKeys[Slot] != Key)
				{
					Glyph->SetText(FText::FromString(G.Char));
					Glyph->SetWorldSize(G.Size);
					Glyph->SetTextRenderColor(ToTextColor(GlyphColor(G.Kind)));
					SlotKeys[Slot] = Key;
				}
				Glyph->SetRelativeLocation(ToLocal(Left, CentreY + TextVerticalOffset, LayerCrawl));
				Glyph->SetRelativeRotation(FRotator::ZeroRotator);
				Glyph->SetVerticalAlignment(EVRTA_TextCenter);
				if (!Glyph->IsVisible())
				{
					Glyph->SetVisibility(true);
				}
				++Visible;
				MinX = FMath::Min(MinX, Left);
				MaxX = FMath::Max(MaxX, Right);
			}

			for (const float SX : SeparatorX)
			{
				const float Left = FMath::Max(Base + SX, WindowLeft);
				const float Right = FMath::Min(Base + SX + SeparatorWidth, W);
				if (Right > Left && SeparatorsUsed < Separators.Num())
				{
					PlaceBox(Separators[SeparatorsUsed++], Left, CentreY - SeparatorHeight * 0.5f, Right - Left, SeparatorHeight, LayerCrawl);
				}
			}
		}
	}

	for (int32 Slot = 0; Slot < GlyphPoolSize; ++Slot)
	{
		if (!Used[Slot] && Glyphs[Slot]->IsVisible())
		{
			Glyphs[Slot]->SetVisibility(false);
		}
	}
	for (int32 Index = SeparatorsUsed; Index < Separators.Num(); ++Index)
	{
		PlaceBox(Separators[Index], 0.f, 0.f, 0.f, 0.f, LayerCrawl);
	}

	VisibleGlyphs = Visible;
	CrawlMinX = Visible > 0 ? MinX : 0.f;
	CrawlMaxX = Visible > 0 ? MaxX : 0.f;
	GlyphsDropped = Dropped;
	if (Dropped > 0 && !bWarnedPool)
	{
		bWarnedPool = true;
		UE_LOG(LogCCTicker, Warning, TEXT("%d letter(s) didn't fit the pool of %d; raise GlyphPoolSize or use smaller text."), Dropped, GlyphPoolSize);
	}
}

bool ACCTicker::MayOverhang(const UTextRenderComponent* Text) const
{
	// The crawl's glyphs run in from the right edge and out at the left (clipped there by design); Measure is never drawn.
	return Glyphs.Contains(Text) || Text == Measure;
}
