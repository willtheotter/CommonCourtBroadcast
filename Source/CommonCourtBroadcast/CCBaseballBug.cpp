#include "CCBaseballBug.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCBaseballBug, Log, All);

namespace CCBaseballBug
{
	constexpr float MinStripeContrast = 1.5f;
	constexpr float StripeWidth = 10.f;
	constexpr float NamePad = 18.f;
	constexpr float DividerWidth = 2.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float DelayedDim = 0.55f; // as the football bug's clock: a frozen count shouldn't look live

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerHoles = 3;
	constexpr int32 LayerText = 4;

	// One MID per colour role; a MID can be shared by several boxes.
	enum EMid { MidPanel, MidEdge, MidStrip, MidAwayStripe, MidHomeStripe, MidBox, MidDivider, MidArrow, MidBaseOn, MidBaseOff, MidOutOn, MidOutOff, MidHolePanel, MidHoleStrip, MidTag, MidCount };
}

ACCBaseballBug::ACCBaseballBug()
{
	Slot = ECCSlot::Bug;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	Panel = MakeBox(TEXT("Panel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	Strip = MakeBox(TEXT("Strip"));
	AwayStripe = MakeBox(TEXT("AwayStripe"));
	HomeStripe = MakeBox(TEXT("HomeStripe"));
	AwayRunsBox = MakeBox(TEXT("AwayRunsBox"));
	HomeRunsBox = MakeBox(TEXT("HomeRunsBox"));
	Divider = MakeBox(TEXT("Divider"));
	InningArrow = MakeBox(TEXT("InningArrow"));
	ArrowCover = MakeBox(TEXT("ArrowCover"));
	for (int32 i = 1; i <= 3; ++i)
	{
		BaseMarks.Add(MakeBox(*FString::Printf(TEXT("Base%d"), i)));
		BaseHoles.Add(MakeBox(*FString::Printf(TEXT("BaseHole%d"), i)));
		OutMarks.Add(MakeBox(*FString::Printf(TEXT("Out%d"), i)));
		OutHoles.Add(MakeBox(*FString::Printf(TEXT("OutHole%d"), i)));
	}
	TagBlock = MakeBox(TEXT("TagBlock"));

	AwayNameText = MakeText(TEXT("AwayName"));
	HomeNameText = MakeText(TEXT("HomeName"));
	AwayRunsText = MakeText(TEXT("AwayRuns"));
	HomeRunsText = MakeText(TEXT("HomeRuns"));
	InningText = MakeText(TEXT("Inning"));
	StatusText = MakeText(TEXT("Status"));
	CountText = MakeText(TEXT("Count"));
	OutsText = MakeText(TEXT("Outs"));
	DelayedCaption = MakeText(TEXT("DelayedCaption"));
	TagText = MakeText(TEXT("Tag"));
}

// ---------------------------------------------------------------------------
// Data

FString ACCBaseballBug::TrimField(const FString& Value, int32 MaxLen, const TCHAR* Field, bool bLog, bool bAtWord) const
{
	FString Trimmed;
	if (bAtWord ? TrimToWord(Value, MaxLen, Trimmed) : TrimToLength(Value, MaxLen, Trimmed))
	{
		Trimmed.TrimEndInline();
		if (bLog)
		{
			UE_LOG(LogCCBaseballBug, Warning, TEXT("%s \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), Field, *Value, Value.Len(), *Trimmed, FMath::Max(1, MaxLen));
		}
	}
	return Trimmed;
}

FColor ACCBaseballBug::ResolveStripe(const FString& Hex, const TCHAR* Side, bool bLog) const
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
			UE_LOG(LogCCBaseballBug, Warning, TEXT("%s \"%s\" is not a hex colour (#RRGGBB); using the neutral stripe %s."), Side, *Hex, *CCColor::ToHex(P.NeutralTeam));
		}
		return P.NeutralTeam;
	}
	const float Contrast = CCColor::ContrastRatio(Color, P.Panel);
	if (bLog && Contrast < CCBaseballBug::MinStripeContrast)
	{
		UE_LOG(LogCCBaseballBug, Warning, TEXT("%s \"%s\": stripe contrast %.2f:1 against the panel is below %.1f:1; it may be hard to see."),
			Side, *Hex, Contrast, CCBaseballBug::MinStripeContrast);
	}
	return Color;
}

bool ACCBaseballBug::IsRuns(const FString& Runs)
{
	if (Runs.IsEmpty())
	{
		return true; // before the first pitch
	}
	if (Runs.Len() > 2)
	{
		return false;
	}
	for (const TCHAR C : Runs)
	{
		if (!FChar::IsDigit(C))
		{
			return false;
		}
	}
	return true;
}

void ACCBaseballBug::UpdateBaseballBug(const FString& AwayName, const FString& AwayRuns, const FString& AwayColor,
	const FString& HomeName, const FString& HomeRuns, const FString& HomeColor,
	int32 Inning, const FString& Half, const FString& Status,
	int32 Outs, int32 Balls, int32 Strikes, bool bOnFirst, bool bOnSecond, bool bOnThird, const FString& Tag)
{
	const FString Away = AwayName.TrimStartAndEnd();
	const FString Home = HomeName.TrimStartAndEnd();
	const FString ARuns = AwayRuns.TrimStartAndEnd();
	const FString HRuns = HomeRuns.TrimStartAndEnd();
	const FString H = Half.TrimStartAndEnd().ToLower();

	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCBaseballBug, Warning, TEXT("UpdateBaseballBug refused: %s; keeping the current values."), *Why);
	};
	if (Away.IsEmpty() || Home.IsEmpty())
	{
		Refuse(Away.IsEmpty() ? TEXT("AwayName is empty") : TEXT("HomeName is empty"));
		return;
	}
	if (!IsRuns(ARuns) || !IsRuns(HRuns))
	{
		Refuse(FString::Printf(TEXT("runs \"%s\" is not a whole number 0-99"), !IsRuns(ARuns) ? *ARuns : *HRuns));
		return;
	}
	if (Inning < 0 || Inning > 99)
	{
		Refuse(FString::Printf(TEXT("Inning %d is not 0-99"), Inning));
		return;
	}
	if (Inning > 0 && H != TEXT("top") && H != TEXT("bottom"))
	{
		Refuse(FString::Printf(TEXT("inning %d has Half \"%s\" (needs top or bottom)"), Inning, *Half));
		return;
	}
	if (Outs < 0 || Outs > 2)
	{
		Refuse(FString::Printf(TEXT("Outs %d is not 0-2 (after the third out, send the next half inning)"), Outs));
		return;
	}
	if (Balls < 0 || Balls > 3 || Strikes < 0 || Strikes > 2)
	{
		Refuse(FString::Printf(TEXT("count %d-%d is not balls 0-3, strikes 0-2"), Balls, Strikes));
		return;
	}

	// Trims are warnings, not refusals; logged once, here.
	AwayNameValue = TrimField(Away, MaxNameLength, TEXT("AwayName"), true, /*bAtWord*/ true);
	HomeNameValue = TrimField(Home, MaxNameLength, TEXT("HomeName"), true, /*bAtWord*/ true);
	StatusValue = TrimField(Status.TrimStartAndEnd(), MaxStatusLength, TEXT("Status"), true);
	TagValue = TrimField(Tag.TrimStartAndEnd(), MaxTagLength, TEXT("Tag"), true);
	AwayRunsValue = ARuns;
	HomeRunsValue = HRuns;
	AwayColorValue = AwayColor.TrimStartAndEnd();
	HomeColorValue = HomeColor.TrimStartAndEnd();
	ResolveStripe(AwayColorValue, TEXT("AwayColor"), /*bLog*/ true);
	ResolveStripe(HomeColorValue, TEXT("HomeColor"), /*bLog*/ true);
	InningValue = Inning;
	HalfValue = Inning > 0 ? H : FString();
	OutsValue = Outs;
	BallsValue = Balls;
	StrikesValue = Strikes;
	bOnFirstValue = bOnFirst;
	bOnSecondValue = bOnSecond;
	bOnThirdValue = bOnThird;
	if (Inning == 0 && StatusValue.IsEmpty())
	{
		UE_LOG(LogCCBaseballBug, Warning, TEXT("No Inning and no Status: the inning corner will be empty."));
	}

	if (bDataDelayed)
	{
		UE_LOG(LogCCBaseballBug, Log, TEXT("UpdateBaseballBug received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCBaseballBug::CommitLatestToShown()
{
	ShownAway = AwayNameValue;
	ShownHome = HomeNameValue;
	ShownAwayRuns = AwayRunsValue;
	ShownHomeRuns = HomeRunsValue;
	AwayStripeColor = ResolveStripe(AwayColorValue, TEXT("AwayColor"), /*bLog*/ false);
	HomeStripeColor = ResolveStripe(HomeColorValue, TEXT("HomeColor"), /*bLog*/ false);
	ShownAwayStripe = CCColor::ToHex(AwayStripeColor);
	ShownHomeStripe = CCColor::ToHex(HomeStripeColor);

	bShownSituation = StatusValue.IsEmpty() && InningValue > 0;
	bShownTop = HalfValue != TEXT("bottom");
	ShownInningNumber = InningValue > 0 ? FString::FromInt(InningValue) : FString();
	ShownInningLine = !StatusValue.IsEmpty() ? StatusValue
		: InningValue > 0 ? FString::Printf(TEXT("%s %d"), bShownTop ? TEXT("TOP") : TEXT("BOT"), InningValue) : FString();
	ShownOutCount = OutsValue;
	bShownOn[0] = bOnFirstValue;
	bShownOn[1] = bOnSecondValue;
	bShownOn[2] = bOnThirdValue;
	ShownCount = bShownSituation ? FString::Printf(TEXT("%d-%d"), BallsValue, StrikesValue) : FString();
	ShownOuts = bShownSituation ? FString::Printf(TEXT("%d OUT%s"), OutsValue, OutsValue == 1 ? TEXT("") : TEXT("S")) : FString();
	TArray<FString> On;
	for (int32 i = 0; i < 3; ++i)
	{
		if (bShownSituation && bShownOn[i])
		{
			On.Add(FString::FromInt(i + 1));
		}
	}
	ShownBases = FString::Join(On, TEXT(","));
	ShownTag = TagValue;
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCBaseballBug::ApplyLook()
{
	using namespace CCBaseballBug;
	const FCCPalette& P = Palette();

	MIDs.SetNum(MidCount);
	ApplyShapeColor(Panel, MIDs[MidPanel], P.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? P.Delayed : P.Edge);
	ApplyShapeColor(Strip, MIDs[MidStrip], P.PanelDeep);
	ApplyShapeColor(AwayStripe, MIDs[MidAwayStripe], AwayStripeColor);
	ApplyShapeColor(HomeStripe, MIDs[MidHomeStripe], HomeStripeColor);
	ApplyShapeColor(AwayRunsBox, MIDs[MidBox], P.PanelDeep);
	ApplyShapeColor(HomeRunsBox, MIDs[MidBox], P.PanelDeep);
	ApplyShapeColor(Divider, MIDs[MidDivider], P.Edge);
	ApplyShapeColor(InningArrow, MIDs[MidArrow], P.Accent);
	ApplyShapeColor(ArrowCover, MIDs[MidHolePanel], P.Panel);
	for (int32 i = 0; i < 3; ++i)
	{
		// Occupied base: filled accent diamond. Empty: a dim outline (the hole covers the middle).
		ApplyShapeColor(BaseMarks[i], bShownOn[i] ? MIDs[MidBaseOn] : MIDs[MidBaseOff], bShownOn[i] ? P.Accent : P.TextDim);
		ApplyShapeColor(BaseHoles[i], MIDs[MidHolePanel], P.Panel);
		const bool bOut = i < ShownOutCount;
		ApplyShapeColor(OutMarks[i], bOut ? MIDs[MidOutOn] : MIDs[MidOutOff], bOut ? P.Text : P.TextDim);
		ApplyShapeColor(OutHoles[i], MIDs[MidHoleStrip], P.PanelDeep);
	}
	ApplyShapeColor(TagBlock, MIDs[MidTag], P.Accent);

	for (UTextRenderComponent* Text : { AwayNameText.Get(), HomeNameText.Get(), AwayRunsText.Get(), HomeRunsText.Get(), InningText.Get(), StatusText.Get() })
	{
		ApplyTextStyle(Text, P.Text);
	}
	// A frozen count that looks live is what viewers would notice: dim it while delayed.
	const FColor Live = bDataDelayed
		? FMath::Lerp(FLinearColor::FromSRGBColor(P.Text), FLinearColor::FromSRGBColor(P.PanelDeep), DelayedDim).ToFColorSRGB()
		: P.Text;
	ApplyTextStyle(CountText, Live);
	ApplyTextStyle(OutsText, bDataDelayed ? Live : P.TextDim);
	ApplyTextStyle(DelayedCaption, P.Delayed);
	ApplyTextStyle(TagText, CCColor::ReadableOn(P.Accent));

	AwayNameText->SetHorizSpacingAdjust(2.f);
	HomeNameText->SetHorizSpacingAdjust(2.f);
	StatusText->SetHorizSpacingAdjust(1.5f);
	CountText->SetHorizSpacingAdjust(1.f);
	OutsText->SetHorizSpacingAdjust(1.5f);
	DelayedCaption->SetHorizSpacingAdjust(2.f);
	TagText->SetHorizSpacingAdjust(3.f);
}

void ACCBaseballBug::RefreshContent()
{
	const FString OldAway = AwayRunsText->Text.ToString();
	const FString OldHome = HomeRunsText->Text.ToString();
	AwayNameText->SetText(FText::FromString(ShownAway));
	HomeNameText->SetText(FText::FromString(ShownHome));
	AwayRunsText->SetText(FText::FromString(ShownAwayRuns));
	HomeRunsText->SetText(FText::FromString(ShownHomeRuns));
	InningText->SetText(FText::FromString(bShownSituation ? ShownInningNumber : FString()));
	StatusText->SetText(FText::FromString(bShownSituation ? FString() : ShownInningLine));
	CountText->SetText(FText::FromString(ShownCount));
	OutsText->SetText(FText::FromString(ShownOuts));
	DelayedCaption->SetText(FText::FromString(DelayedText));
	TagText->SetText(FText::FromString(ShownTag));
	ApplyLook(); // stripes, bases, outs and the delayed count follow the data
	ApplyLayout();
	RollText(AwayRunsText, OldAway, AwayRunsBox);
	RollText(HomeRunsText, OldHome, HomeRunsBox);
}

void ACCBaseballBug::PlaceDiamond(UStaticMeshComponent* Box, float CX, float CY, float Across, int32 Layer) const
{
	const float Side = Across / UE_SQRT_2;
	PlaceBox(Box, CX - Side * 0.5f, CY - Side * 0.5f, Side, Side, Layer);
	Box->SetRelativeRotation(FRotator(0.f, 0.f, 45.f));
}

void ACCBaseballBug::ApplyLayout()
{
	using namespace CCBaseballBug;

	const float W = BugWidth;
	const float H = RowHeight;
	const bool bShow = IsShowing();
	const float RowCentre = EdgeHeight + (H - EdgeHeight) * 0.5f;

	PlaceBox(Panel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);
	PlaceBox(Strip, 0.f, H, W, StripHeight, LayerPanel);

	// Team cells: stripe | name | runs box (as the football bug, without the possession mark).
	auto TeamCell = [&](float X0, UStaticMeshComponent* Stripe, UTextRenderComponent* Name, UStaticMeshComponent* Box, UTextRenderComponent* Runs)
	{
		PlaceBox(Stripe, X0, EdgeHeight, StripeWidth, H - EdgeHeight, LayerBlocks);
		const float NameX = X0 + StripeWidth + NamePad;
		const float BoxX = X0 + TeamCellWidth - RunsBoxWidth;
		Name->SetWorldSize(NameTextSize);
		FitTextWidth(Name, BoxX - NameX - 10.f);
		PlaceText(Name, NameX, RowCentre, NameTextSize, LayerText);
		Name->SetHorizontalAlignment(EHTA_Left);
		Name->SetVisibility(bShow);

		PlaceBox(Box, BoxX, EdgeHeight, RunsBoxWidth, H - EdgeHeight, LayerBlocks);
		Runs->SetWorldSize(RunsTextSize);
		FitTextWidth(Runs, RunsBoxWidth - 12.f);
		PlaceText(Runs, BoxX + RunsBoxWidth * 0.5f, RowCentre, RunsTextSize, LayerText);
		Runs->SetHorizontalAlignment(EHTA_Center);
		Runs->SetVisibility(bShow && !Runs->Text.IsEmpty());
	};
	TeamCell(0.f, AwayStripe, AwayNameText, AwayRunsBox, AwayRunsText);
	PlaceBox(Divider, TeamCellWidth, EdgeHeight, DividerWidth, H - EdgeHeight, LayerBlocks);
	TeamCell(TeamCellWidth + DividerWidth, HomeStripe, HomeNameText, HomeRunsBox, HomeRunsText);

	// Situation column: inning (arrow + number) on the left, bases on the right; or the status, centred.
	const float ColX = 2.f * TeamCellWidth + DividerWidth;
	const float ColW = W - ColX;
	const bool bSit = bShownSituation;

	// Inning: arrow (a half-covered diamond) and the number, centred together in the left 45%.
	InningText->SetWorldSize(InningTextSize);
	const float NumW = bSit ? FitTextWidth(InningText, ColW * 0.45f - ArrowSize - 20.f) : 0.f;
	const float GroupW = ArrowSize + 8.f + NumW;
	const float GroupX = ColX + ColW * 0.225f - GroupW * 0.5f;
	const float ArrowCX = GroupX + ArrowSize * 0.5f;
	const float Tri = ArrowSize * 0.5f; // the triangle's height
	const float BaseY = bShownTop ? RowCentre + Tri * 0.5f : RowCentre - Tri * 0.5f; // the triangle's flat side
	PlaceDiamond(InningArrow, ArrowCX, BaseY, ArrowSize, LayerMarks);
	PlaceBox(ArrowCover, ArrowCX - ArrowSize * 0.5f - 1.f, bShownTop ? BaseY : BaseY - Tri - 1.f, ArrowSize + 2.f, Tri + 1.f, LayerHoles);
	InningArrow->SetVisibility(bShow && bSit);
	ArrowCover->SetVisibility(bShow && bSit);
	PlaceText(InningText, GroupX + ArrowSize + 8.f, RowCentre, InningTextSize, LayerText);
	InningText->SetHorizontalAlignment(EHTA_Left);
	InningText->SetVisibility(bShow && bSit);

	// Bases: second at the top, first right, third left, as seen from home plate.
	const float BX = ColX + ColW * 0.7f;
	const float Step = BaseSize * 0.62f;
	const FVector2D Spots[3] = { { BX + Step, RowCentre + Step * 0.5f }, { BX, RowCentre - Step * 0.5f }, { BX - Step, RowCentre + Step * 0.5f } };
	for (int32 i = 0; i < 3; ++i)
	{
		PlaceDiamond(BaseMarks[i], Spots[i].X, Spots[i].Y, BaseSize, LayerMarks);
		PlaceDiamond(BaseHoles[i], Spots[i].X, Spots[i].Y, BaseSize - 2.f * UE_SQRT_2 * OutlineWidth, LayerHoles);
		BaseMarks[i]->SetVisibility(bShow && bSit);
		BaseHoles[i]->SetVisibility(bShow && bSit && !bShownOn[i]);
	}

	StatusText->SetWorldSize(StatusTextSize);
	FitTextWidth(StatusText, ColW - 24.f);
	PlaceText(StatusText, ColX + ColW * 0.5f, RowCentre, StatusTextSize, LayerText);
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetVisibility(bShow && !bSit && !ShownInningLine.IsEmpty());

	// Strip: count, out squares and "n OUTS" on the left; DATA DELAYED; the tag block on the right.
	const float StripCentre = H + StripHeight * 0.5f;
	const float CountX = StripeWidth + NamePad;
	CountText->SetWorldSize(CountTextSize);
	const float CountW = TextWidth(CountText);
	PlaceText(CountText, CountX, StripCentre, CountTextSize, LayerText);
	CountText->SetHorizontalAlignment(EHTA_Left);
	CountText->SetVisibility(bShow && bSit);

	const float OutX0 = CountX + FMath::Max(CountW, 40.f) + 24.f;
	for (int32 i = 0; i < 3; ++i)
	{
		const float X = OutX0 + i * (OutSize + 8.f);
		PlaceBox(OutMarks[i], X, StripCentre - OutSize * 0.5f, OutSize, OutSize, LayerMarks);
		PlaceBox(OutHoles[i], X + OutlineWidth, StripCentre - OutSize * 0.5f + OutlineWidth, OutSize - 2.f * OutlineWidth, OutSize - 2.f * OutlineWidth, LayerHoles);
		OutMarks[i]->SetVisibility(bShow && bSit);
		OutHoles[i]->SetVisibility(bShow && bSit && i >= ShownOutCount);
	}
	OutsText->SetWorldSize(OutsTextSize);
	const float OutsX = OutX0 + 3.f * (OutSize + 8.f) + 6.f;
	PlaceText(OutsText, OutsX, StripCentre, OutsTextSize, LayerText);
	OutsText->SetHorizontalAlignment(EHTA_Left);
	OutsText->SetVisibility(bShow && bSit);

	TagText->SetWorldSize(TagTextSize);
	const float TagW = ShownTag.IsEmpty() ? 0.f : TextWidth(TagText) + 32.f;
	PlaceBox(TagBlock, W - TagW, H, TagW, StripHeight, LayerBlocks);
	PlaceText(TagText, W - TagW * 0.5f, StripCentre, TagTextSize, LayerText);
	TagText->SetHorizontalAlignment(EHTA_Center);
	TagText->SetVisibility(bShow && !ShownTag.IsEmpty());

	DelayedCaption->SetWorldSize(DelayedTextSize);
	const float OutsEnd = OutsX + TextWidth(OutsText) + 20.f;
	PlaceText(DelayedCaption, (OutsEnd + (W - TagW)) * 0.5f, StripCentre, DelayedTextSize, LayerText);
	DelayedCaption->SetHorizontalAlignment(EHTA_Center);
	DelayedCaption->SetVisibility(bShow && bDataDelayed);
}
