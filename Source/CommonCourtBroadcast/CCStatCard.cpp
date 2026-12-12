#include "CCStatCard.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCStatCard, Log, All);

namespace CCStatCard
{
	// Layers along X, back to front.
	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBands = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerText = 3;

	// Web QC (stat-card.json): a team stripe under 1.5:1 against the panel only warns.
	constexpr float MinStripeContrast = 1.5f;

	// The change underline shrinks away over its last this-many seconds.
	constexpr float MarkShrinkSeconds = 0.2f;

	constexpr float MinScale = 0.001f;
}

ACCStatCard::ACCStatCard()
{
	Slot = ECCSlot::Card;
	// Web: fade 350 ms. Here: staged, card first and then rows 60 ms apart.
	TransitionStyle = ECCTransitionStyle::Staged;
	TransitionSeconds = 0.6f;

	CardPanel = MakeBox(TEXT("CardPanel"));
	TitleBar = MakeBox(TEXT("TitleBar"));
	TitleAccent = MakeBox(TEXT("TitleAccent"));
	AwayStripe = MakeBox(TEXT("AwayStripe"));
	HomeStripe = MakeBox(TEXT("HomeStripe"));

	TitleText = MakeText(TEXT("Title"));
	DelayedCaption = MakeText(TEXT("DelayedCaption"));
	AwayLabelText = MakeText(TEXT("AwayLabel"));
	AwaySubText = MakeText(TEXT("AwaySub"));
	HomeLabelText = MakeText(TEXT("HomeLabel"));
	HomeSubText = MakeText(TEXT("HomeSub"));

	for (int32 Row = 0; Row < MaxRows; ++Row)
	{
		RowBands.Add(MakeBox(*FString::Printf(TEXT("Row%dBand"), Row)));
		RowAwayMarks.Add(MakeBox(*FString::Printf(TEXT("Row%dAwayMark"), Row)));
		RowHomeMarks.Add(MakeBox(*FString::Printf(TEXT("Row%dHomeMark"), Row)));
		RowLabels.Add(MakeText(*FString::Printf(TEXT("Row%dLabel"), Row)));
		RowAwayValues.Add(MakeText(*FString::Printf(TEXT("Row%dAway"), Row)));
		RowHomeValues.Add(MakeText(*FString::Printf(TEXT("Row%dHome"), Row)));
	}
}

// ---------------------------------------------------------------------------
// Data

void ACCStatCard::UpdateStatCard(const FString& Title, const FString& AwayLabel, const FString& AwaySub, const FString& AwayColor,
	const FString& HomeLabel, const FString& HomeSub, const FString& HomeColor, const TArray<FString>& Stats)
{
	const FString CleanTitle = Title.TrimStartAndEnd();
	const FString CleanAway = AwayLabel.TrimStartAndEnd();
	const FString CleanHome = HomeLabel.TrimStartAndEnd();
	const TCHAR* Missing = CleanTitle.IsEmpty() ? TEXT("Title") : CleanAway.IsEmpty() ? TEXT("AwayLabel") : CleanHome.IsEmpty() ? TEXT("HomeLabel") : nullptr;
	if (Missing)
	{
		UE_LOG(LogCCStatCard, Warning, TEXT("UpdateStatCard refused: %s is empty; keeping the current values."), Missing);
		return;
	}

	const TArray<FCCStatRow> Rows = ParseStats(Stats, /*bLog*/ true);
	if (Rows.Num() == 0)
	{
		UE_LOG(LogCCStatCard, Warning, TEXT("UpdateStatCard refused: no usable stats (need \"LABEL|away|home\"); keeping the current values."));
		return;
	}
	if (Rows.Num() < MinStats)
	{
		UE_LOG(LogCCStatCard, Warning, TEXT("Only %d stat row(s); the card is designed for at least %d."), Rows.Num(), MinStats);
	}

	TitleValue = TrimField(CleanTitle, MaxTitleLength, TEXT("Title"));
	AwayLabelValue = TrimField(CleanAway, MaxNameLength, TEXT("AwayLabel"));
	AwaySubValue = TrimField(AwaySub.TrimStartAndEnd(), MaxSubLength, TEXT("AwaySub"));
	HomeLabelValue = TrimField(CleanHome, MaxNameLength, TEXT("HomeLabel"));
	HomeSubValue = TrimField(HomeSub.TrimStartAndEnd(), MaxSubLength, TEXT("HomeSub"));
	AwayColorValue = AwayColor.TrimStartAndEnd();
	HomeColorValue = HomeColor.TrimStartAndEnd();
	ResolveStripe(AwayColorValue, TEXT("AwayColor"), /*bLog*/ true);
	ResolveStripe(HomeColorValue, TEXT("HomeColor"), /*bLog*/ true);

	// Store the rows as accepted, so the Details panel and read-backs show what will be drawn.
	StatsValue.Reset();
	for (const FCCStatRow& Row : Rows)
	{
		StatsValue.Add(FString::Printf(TEXT("%s|%s|%s"), *Row.Label, *Row.Away, *Row.Home));
	}

	if (bDataDelayed)
	{
		UE_LOG(LogCCStatCard, Log, TEXT("UpdateStatCard received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}

	RefreshContent();
}

void ACCStatCard::ApplyDataFromDetails()
{
	UpdateStatCard(TitleValue, AwayLabelValue, AwaySubValue, AwayColorValue, HomeLabelValue, HomeSubValue, HomeColorValue, StatsValue);
}

FString ACCStatCard::TrimField(const FString& Value, int32 MaxLen, const TCHAR* Field) const
{
	FString Trimmed;
	if (TrimToLength(Value, MaxLen, Trimmed))
	{
		Trimmed.TrimEndInline();
		UE_LOG(LogCCStatCard, Warning, TEXT("%s \"%s\" is %d characters; trimmed to \"%s\" (max %d)."),
			Field, *Value, Value.Len(), *Trimmed, FMath::Max(1, MaxLen));
	}
	return Trimmed;
}

FColor ACCStatCard::ResolveStripe(const FString& Hex, const TCHAR* Side, bool bLog) const
{
	const FCCPalette& P = Palette();
	if (Hex.IsEmpty())
	{
		return P.NeutralTeam;
	}

	FColor Color;
	if (!CCColor::ParseHex(Hex, Color))
	{
		if (bLog)
		{
			UE_LOG(LogCCStatCard, Warning, TEXT("%s \"%s\" is not a hex colour (#RRGGBB); using the neutral stripe %s."), Side, *Hex, *CCColor::ToHex(P.NeutralTeam));
		}
		return P.NeutralTeam;
	}

	const float Contrast = CCColor::ContrastRatio(Color, P.Panel);
	if (bLog && Contrast < CCStatCard::MinStripeContrast)
	{
		UE_LOG(LogCCStatCard, Warning, TEXT("%s \"%s\": stripe contrast %.2f:1 against the panel is below %.1f:1; it may be hard to see."),
			Side, *Hex, Contrast, CCStatCard::MinStripeContrast);
	}
	return Color;
}

TArray<FCCStatRow> ACCStatCard::ParseStats(const TArray<FString>& In, bool bLog) const
{
	TArray<FCCStatRow> Rows;
	int32 Extra = 0;

	for (int32 Index = 0; Index < In.Num(); ++Index)
	{
		const FString& Item = In[Index];
		TArray<FString> Parts;
		Item.ParseIntoArray(Parts, TEXT("|"), /*bCullEmpty*/ false);
		for (FString& Part : Parts)
		{
			Part.TrimStartAndEndInline();
		}

		if (Parts.Num() != 3 || Parts[0].IsEmpty() || Parts[1].IsEmpty() || Parts[2].IsEmpty())
		{
			if (bLog)
			{
				UE_LOG(LogCCStatCard, Warning, TEXT("Stat %d \"%s\" is not LABEL|away|home with all three filled in; row dropped."), Index + 1, *Item);
			}
			continue;
		}

		if (Parts[1].Len() > MaxValueLength || Parts[2].Len() > MaxValueLength)
		{
			if (bLog)
			{
				UE_LOG(LogCCStatCard, Warning, TEXT("Stat %d \"%s\": a value is longer than %d characters; row dropped (values are never cut)."), Index + 1, *Item, MaxValueLength);
			}
			continue;
		}

		if (Rows.Num() == MaxRows)
		{
			++Extra;
			continue;
		}

		FCCStatRow Row;
		if (TrimToLength(Parts[0], MaxStatLabelLength, Row.Label))
		{
			Row.Label.TrimEndInline();
			if (bLog)
			{
				UE_LOG(LogCCStatCard, Warning, TEXT("Stat label \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), *Parts[0], Parts[0].Len(), *Row.Label, FMath::Max(1, MaxStatLabelLength));
			}
		}
		Row.Away = Parts[1];
		Row.Home = Parts[2];
		Rows.Add(Row);
	}

	if (bLog && Extra > 0)
	{
		UE_LOG(LogCCStatCard, Warning, TEXT("%d more stat row(s) sent than fit; only the first %d are shown."), Extra, MaxRows);
	}
	return Rows;
}

void ACCStatCard::CommitLatestToShown()
{
	const TArray<FCCStatRow> NewRows = ParseStats(StatsValue, /*bLog*/ false);

	// Underline values that changed in a row that is still there (same place, same label).
	LastChangedRows.Reset();
	if (bHasShown)
	{
		for (int32 Row = 0; Row < NewRows.Num(); ++Row)
		{
			if (!ShownRows.IsValidIndex(Row) || ShownRows[Row].Label != NewRows[Row].Label)
			{
				continue;
			}
			const bool bAway = ShownRows[Row].Away != NewRows[Row].Away;
			const bool bHome = ShownRows[Row].Home != NewRows[Row].Home;
			MarkTime[Row * 2 + 0] = bAway ? ChangeMarkSeconds : 0.f;
			MarkTime[Row * 2 + 1] = bHome ? ChangeMarkSeconds : 0.f;
			if (bAway || bHome)
			{
				LastChangedRows.Add(NewRows[Row].Label);
			}
		}
	}
	if (LastChangedRows.Num() > 0 && ChangeMarkSeconds > 0.f)
	{
		StartAnimation();
	}

	ShownRows = NewRows;
	ShownStats.Reset();
	for (const FCCStatRow& Row : ShownRows)
	{
		ShownStats.Add(FString::Printf(TEXT("%s|%s|%s"), *Row.Label, *Row.Away, *Row.Home));
	}

	ShownTitle = TitleValue.Left(FMath::Max(1, MaxTitleLength));
	ShownAwayLabel = AwayLabelValue.Left(FMath::Max(1, MaxNameLength));
	ShownAwaySub = AwaySubValue.Left(FMath::Max(1, MaxSubLength));
	ShownHomeLabel = HomeLabelValue.Left(FMath::Max(1, MaxNameLength));
	ShownHomeSub = HomeSubValue.Left(FMath::Max(1, MaxSubLength));
	AwayStripeColor = ResolveStripe(AwayColorValue, TEXT("AwayColor"), /*bLog*/ false);
	HomeStripeColor = ResolveStripe(HomeColorValue, TEXT("HomeColor"), /*bLog*/ false);
	ShownAwayStripe = CCColor::ToHex(AwayStripeColor);
	ShownHomeStripe = CCColor::ToHex(HomeStripeColor);
	bHasShown = true;
}

void ACCStatCard::RefreshContent()
{
	const FCCPalette& P = Palette();

	TitleText->SetText(FText::FromString(ShownTitle));
	DelayedCaption->SetText(FText::FromString(DelayedText));
	AwayLabelText->SetText(FText::FromString(ShownAwayLabel));
	AwaySubText->SetText(FText::FromString(ShownAwaySub));
	HomeLabelText->SetText(FText::FromString(ShownHomeLabel));
	HomeSubText->SetText(FText::FromString(ShownHomeSub));

	// Held values are dimmed while the data is delayed, as on the web.
	const FColor ValueColor = bDataDelayed ? P.TextDim : P.Text;
	for (int32 Row = 0; Row < MaxRows; ++Row)
	{
		const bool bHasRow = ShownRows.IsValidIndex(Row);
		RowLabels[Row]->SetText(FText::FromString(bHasRow ? ShownRows[Row].Label : FString()));
		RowAwayValues[Row]->SetText(FText::FromString(bHasRow ? ShownRows[Row].Away : FString()));
		RowHomeValues[Row]->SetText(FText::FromString(bHasRow ? ShownRows[Row].Home : FString()));
		ApplyTextStyle(RowAwayValues[Row], ValueColor);
		ApplyTextStyle(RowHomeValues[Row], ValueColor);
	}

	ApplyShapeColor(AwayStripe, AwayStripeMID, AwayStripeColor);
	ApplyShapeColor(HomeStripe, HomeStripeMID, HomeStripeColor);

	ApplyLayout();
}

bool ACCStatCard::TickAnimation(float DeltaSeconds)
{
	bool bAny = false;
	for (float& T : MarkTime)
	{
		T = FMath::Max(0.f, T - DeltaSeconds);
		bAny |= T > 0.f;
	}
	ApplyLayout();
	return bAny;
}

// ---------------------------------------------------------------------------
// Look

void ACCStatCard::ApplyLook()
{
	const FCCPalette& P = Palette();

	ApplyShapeColor(CardPanel, CardPanelMID, P.Panel);
	ApplyShapeColor(TitleBar, TitleBarMID, P.PanelDeep);
	ApplyShapeColor(TitleAccent, TitleAccentMID, P.Accent);
	ApplyShapeColor(AwayStripe, AwayStripeMID, AwayStripeColor);
	ApplyShapeColor(HomeStripe, HomeStripeMID, HomeStripeColor);

	RowBandMIDs.SetNum(MaxRows);
	RowMarkMIDs.SetNum(MaxRows * 2);
	for (int32 Row = 0; Row < MaxRows; ++Row)
	{
		ApplyShapeColor(RowBands[Row], RowBandMIDs[Row], P.PanelAlt);
		ApplyShapeColor(RowAwayMarks[Row], RowMarkMIDs[Row * 2 + 0], P.Accent);
		ApplyShapeColor(RowHomeMarks[Row], RowMarkMIDs[Row * 2 + 1], P.Accent);
		ApplyTextStyle(RowLabels[Row], P.TextDim);
		ApplyTextStyle(RowAwayValues[Row], bDataDelayed ? P.TextDim : P.Text);
		ApplyTextStyle(RowHomeValues[Row], bDataDelayed ? P.TextDim : P.Text);
		RowLabels[Row]->SetHorizSpacingAdjust(LabelSpacing);
	}

	ApplyTextStyle(TitleText, P.Text);
	ApplyTextStyle(DelayedCaption, P.Delayed);
	ApplyTextStyle(AwayLabelText, P.Text);
	ApplyTextStyle(HomeLabelText, P.Text);
	ApplyTextStyle(AwaySubText, P.TextDim);
	ApplyTextStyle(HomeSubText, P.TextDim);
	TitleText->SetHorizSpacingAdjust(LabelSpacing);
	DelayedCaption->SetHorizSpacingAdjust(LabelSpacing * 0.5f);
	AwaySubText->SetHorizSpacingAdjust(LabelSpacing);
	HomeSubText->SetHorizSpacingAdjust(LabelSpacing);
}

// ---------------------------------------------------------------------------
// Layout

void ACCStatCard::PlaceTextStaged(UTextRenderComponent* Text, float X, float Y, float Size, float Amount, bool bVisible) const
{
	PlaceText(Text, X, Y, Size, CCStatCard::LayerText);
	// Opaque text can't fade, so it unfolds vertically about its centre line.
	Text->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(Amount, CCStatCard::MinScale)));
	Text->SetVisibility(bVisible && Amount > 0.f && IsShowing());
}

void ACCStatCard::ApplyLayout()
{
	using namespace CCStatCard;

	const float W = CardWidth;
	const int32 NumRows = FMath::Min(ShownRows.Num(), MaxRows);
	const float CardH = TitleHeight + HeaderHeight + NumRows * RowHeight;

	const float CardAmt = StageAmount(0.f, CardEnd);
	const float TitleAmt = StageAmount(TitleStart, TitleEnd);
	const float HeaderAmt = StageAmount(HeaderStart, HeaderEnd);

	// Card and title bar grow down from the top edge.
	const float VisibleH = CardH * CardAmt;
	PlaceBox(CardPanel, 0.f, 0.f, W, VisibleH, LayerPanel);
	const float TitleH = FMath::Min(TitleHeight, VisibleH);
	PlaceBox(TitleBar, 0.f, 0.f, W, TitleH, LayerBands);
	PlaceBox(TitleAccent, 0.f, 0.f, AccentWidth, TitleH, LayerMarks);

	// Title bar: TITLE ........ DATA DELAYED
	const float TitleCentreY = TitleHeight * 0.5f;
	const float TitleX = AccentWidth + 22.f;
	DelayedCaption->SetWorldSize(DelayedTextSize);
	const float DelayedW = bDataDelayed ? FitTextWidth(DelayedCaption, W * 0.4f) : 0.f;
	TitleText->SetWorldSize(TitleTextSize);
	FitTextWidth(TitleText, W - TitleX - 24.f - (bDataDelayed ? DelayedW + 16.f : 0.f));
	PlaceTextStaged(TitleText, TitleX, TitleCentreY, TitleTextSize, TitleAmt, true);
	TitleText->SetHorizontalAlignment(EHTA_Left);
	PlaceTextStaged(DelayedCaption, W - 24.f, TitleCentreY, DelayedTextSize, TitleAmt, bDataDelayed);
	DelayedCaption->SetHorizontalAlignment(EHTA_Right);

	// Headers: colour stripes grow out from the outer edges, names below.
	const float Half = W * 0.5f;
	const float StripeW = Half * HeaderAmt;
	PlaceBox(AwayStripe, 0.f, TitleHeight, StripeW, StripeHeight, LayerMarks);
	PlaceBox(HomeStripe, W - StripeW, TitleHeight, StripeW, StripeHeight, LayerMarks);

	const float HeadTop = TitleHeight + StripeHeight;
	const float NameY = HeadTop + 30.f;
	const float SubY = HeadTop + 66.f;
	const float NameRoom = Half - PadX - 8.f;
	for (UTextRenderComponent* Text : { AwayLabelText.Get(), HomeLabelText.Get() })
	{
		Text->SetWorldSize(NameTextSize);
		FitTextWidth(Text, NameRoom);
	}
	for (UTextRenderComponent* Text : { AwaySubText.Get(), HomeSubText.Get() })
	{
		Text->SetWorldSize(SubTextSize);
		FitTextWidth(Text, NameRoom);
	}
	PlaceTextStaged(AwayLabelText, PadX, NameY, NameTextSize, HeaderAmt, true);
	PlaceTextStaged(AwaySubText, PadX, SubY, SubTextSize, HeaderAmt, !ShownAwaySub.IsEmpty());
	PlaceTextStaged(HomeLabelText, W - PadX, NameY, NameTextSize, HeaderAmt, true);
	PlaceTextStaged(HomeSubText, W - PadX, SubY, SubTextSize, HeaderAmt, !ShownHomeSub.IsEmpty());
	AwayLabelText->SetHorizontalAlignment(EHTA_Left);
	AwaySubText->SetHorizontalAlignment(EHTA_Left);
	HomeLabelText->SetHorizontalAlignment(EHTA_Right);
	HomeSubText->SetHorizontalAlignment(EHTA_Right);

	// Rows: away value | LABEL | home value, values anchored to the label column so digits line up.
	const float ColLeft = (W - LabelColumnWidth) * 0.5f;
	const float ColRight = (W + LabelColumnWidth) * 0.5f;
	const float AwayRight = ColLeft - ValueGap;
	const float HomeLeft = ColRight + ValueGap;
	const float AwayRoom = AwayRight - PadX;
	const float HomeRoom = W - PadX - HomeLeft;

	for (int32 Row = 0; Row < MaxRows; ++Row)
	{
		const bool bHasRow = Row < NumRows;
		const float RowStartAt = FMath::Min(RowStart + Row * RowStagger, 0.99f);
		const float RowAmt = StageAmount(RowStartAt, FMath::Min(RowStartAt + RowDuration, 1.f));
		const float Top = TitleHeight + HeaderHeight + Row * RowHeight;
		const float CentreY = Top + RowHeight * 0.5f;

		// Alternate rows get a band; it grows from the row's centre line.
		const float BandH = (bHasRow && Row % 2 == 1) ? RowHeight * RowAmt : 0.f;
		PlaceBox(RowBands[Row], 0.f, CentreY - BandH * 0.5f, W, BandH, LayerBands);

		RowLabels[Row]->SetWorldSize(LabelTextSize);
		RowAwayValues[Row]->SetWorldSize(ValueTextSize);
		RowHomeValues[Row]->SetWorldSize(ValueTextSize);
		FitTextWidth(RowLabels[Row], LabelColumnWidth - 8.f);
		const float AwayW = FitTextWidth(RowAwayValues[Row], AwayRoom);
		const float HomeW = FitTextWidth(RowHomeValues[Row], HomeRoom);

		PlaceTextStaged(RowLabels[Row], W * 0.5f, CentreY, LabelTextSize, RowAmt, bHasRow);
		RowLabels[Row]->SetHorizontalAlignment(EHTA_Center);
		PlaceTextStaged(RowAwayValues[Row], AwayRight, CentreY, ValueTextSize, RowAmt, bHasRow);
		RowAwayValues[Row]->SetHorizontalAlignment(EHTA_Right);
		PlaceTextStaged(RowHomeValues[Row], HomeLeft, CentreY, ValueTextSize, RowAmt, bHasRow);
		RowHomeValues[Row]->SetHorizontalAlignment(EHTA_Left);

		// Change underlines: full width while fresh, shrinking toward the label column at the end.
		const float MarkY = CentreY + ValueTextSize * 0.45f;
		const float AwayMark = bHasRow ? FMath::Clamp(MarkTime[Row * 2 + 0] / MarkShrinkSeconds, 0.f, 1.f) : 0.f;
		const float HomeMark = bHasRow ? FMath::Clamp(MarkTime[Row * 2 + 1] / MarkShrinkSeconds, 0.f, 1.f) : 0.f;
		PlaceBox(RowAwayMarks[Row], AwayRight - AwayW * AwayMark, MarkY, AwayW * AwayMark, MarkHeight * RowAmt, LayerMarks);
		PlaceBox(RowHomeMarks[Row], HomeLeft, MarkY, HomeW * HomeMark, MarkHeight * RowAmt, LayerMarks);
	}
}
