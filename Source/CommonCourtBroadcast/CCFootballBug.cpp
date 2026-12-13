#include "CCFootballBug.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCFootballBug, Log, All);

namespace CCFootballBug
{
	constexpr float MinStripeContrast = 1.5f;
	constexpr float StripeWidth = 10.f;
	constexpr float NamePad = 18.f;
	constexpr float DividerWidth = 2.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float DelayedDim = 0.55f; // web: clock at 45% opacity while delayed

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerText = 3;

	enum EMid { MidPanel, MidEdge, MidStrip, MidAwayStripe, MidHomeStripe, MidAwayBox, MidHomeBox, MidDivider, MidAwayBall, MidHomeBall, MidTag, MidCount };
}

ACCFootballBug::ACCFootballBug()
{
	Slot = ECCSlot::Bug;
	// Web: slide-up, 400 ms.
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	Panel = MakeBox(TEXT("Panel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	Strip = MakeBox(TEXT("Strip"));
	AwayStripe = MakeBox(TEXT("AwayStripe"));
	HomeStripe = MakeBox(TEXT("HomeStripe"));
	AwayScoreBox = MakeBox(TEXT("AwayScoreBox"));
	HomeScoreBox = MakeBox(TEXT("HomeScoreBox"));
	Divider = MakeBox(TEXT("Divider"));
	AwayBall = MakeBox(TEXT("AwayBall"));
	HomeBall = MakeBox(TEXT("HomeBall"));
	TagBlock = MakeBox(TEXT("TagBlock"));

	AwayNameText = MakeText(TEXT("AwayName"));
	HomeNameText = MakeText(TEXT("HomeName"));
	AwayScoreText = MakeText(TEXT("AwayScore"));
	HomeScoreText = MakeText(TEXT("HomeScore"));
	QuarterText = MakeText(TEXT("Quarter"));
	ClockText = MakeText(TEXT("Clock"));
	StatusText = MakeText(TEXT("Status"));
	DelayedCaption = MakeText(TEXT("DelayedCaption"));
	DownText = MakeText(TEXT("DownDistance"));
	TagText = MakeText(TEXT("Tag"));
}

// ---------------------------------------------------------------------------
// Data

FString ACCFootballBug::TrimField(const FString& Value, int32 MaxLen, const TCHAR* Field, bool bLog, bool bAtWord) const
{
	FString Trimmed;
	if (bAtWord ? TrimToWord(Value, MaxLen, Trimmed) : TrimToLength(Value, MaxLen, Trimmed))
	{
		Trimmed.TrimEndInline();
		if (bLog)
		{
			UE_LOG(LogCCFootballBug, Warning, TEXT("%s \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), Field, *Value, Value.Len(), *Trimmed, FMath::Max(1, MaxLen));
		}
	}
	return Trimmed;
}

FColor ACCFootballBug::ResolveStripe(const FString& Hex, const TCHAR* Side, bool bLog) const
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
			UE_LOG(LogCCFootballBug, Warning, TEXT("%s \"%s\" is not a hex colour (#RRGGBB); using the neutral stripe %s."), Side, *Hex, *CCColor::ToHex(P.NeutralTeam));
		}
		return P.NeutralTeam;
	}
	const float Contrast = CCColor::ContrastRatio(Color, P.Panel);
	if (bLog && Contrast < CCFootballBug::MinStripeContrast)
	{
		UE_LOG(LogCCFootballBug, Warning, TEXT("%s \"%s\": stripe contrast %.2f:1 against the panel is below %.1f:1; it may be hard to see."),
			Side, *Hex, Contrast, CCFootballBug::MinStripeContrast);
	}
	return Color;
}

bool ACCFootballBug::IsScore(const FString& Score)
{
	if (Score.IsEmpty())
	{
		return true; // before kickoff
	}
	if (Score.Len() > 3)
	{
		return false;
	}
	for (const TCHAR C : Score)
	{
		if (!FChar::IsDigit(C))
		{
			return false;
		}
	}
	return true;
}

FString ACCFootballBug::OrdinalDown(int32 Down)
{
	static const TCHAR* Names[] = { TEXT(""), TEXT("1ST"), TEXT("2ND"), TEXT("3RD"), TEXT("4TH") };
	return Names[FMath::Clamp(Down, 0, 4)];
}

void ACCFootballBug::UpdateFootballBug(const FString& AwayName, const FString& AwayScore, const FString& AwayColor,
	const FString& HomeName, const FString& HomeScore, const FString& HomeColor,
	const FString& Quarter, const FString& Clock, const FString& Status,
	int32 Down, int32 Distance, bool bGoalToGo, const FString& Possession, const FString& Tag)
{
	const FString Away = AwayName.TrimStartAndEnd();
	const FString Home = HomeName.TrimStartAndEnd();
	const FString AScore = AwayScore.TrimStartAndEnd();
	const FString HScore = HomeScore.TrimStartAndEnd();
	const FString Poss = Possession.TrimStartAndEnd().ToLower();

	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCFootballBug, Warning, TEXT("UpdateFootballBug refused: %s; keeping the current values."), *Why);
	};
	if (Away.IsEmpty() || Home.IsEmpty())
	{
		Refuse(Away.IsEmpty() ? TEXT("AwayName is empty") : TEXT("HomeName is empty"));
		return;
	}
	if (!IsScore(AScore) || !IsScore(HScore))
	{
		Refuse(FString::Printf(TEXT("score \"%s\" is not a whole number 0-999"), !IsScore(AScore) ? *AScore : *HScore));
		return;
	}
	if (Down < 0 || Down > 4)
	{
		Refuse(FString::Printf(TEXT("Down %d is not 0-4"), Down));
		return;
	}
	if (Down > 0 && !bGoalToGo && (Distance < 1 || Distance > 99))
	{
		Refuse(FString::Printf(TEXT("%s down has distance %d (needs 1-99, or goal to go)"), *OrdinalDown(Down), Distance));
		return;
	}
	if (!Poss.IsEmpty() && Poss != TEXT("away") && Poss != TEXT("home"))
	{
		Refuse(FString::Printf(TEXT("Possession \"%s\" is not away, home or empty"), *Possession));
		return;
	}

	// Trims are warnings, not refusals; logged once, here.
	AwayNameValue = TrimField(Away, MaxNameLength, TEXT("AwayName"), true, /*bAtWord*/ true);
	HomeNameValue = TrimField(Home, MaxNameLength, TEXT("HomeName"), true, /*bAtWord*/ true);
	QuarterValue = TrimField(Quarter.TrimStartAndEnd(), MaxQuarterLength, TEXT("Quarter"), true);
	ClockValue = TrimField(Clock.TrimStartAndEnd(), MaxClockLength, TEXT("Clock"), true);
	StatusValue = TrimField(Status.TrimStartAndEnd(), MaxStatusLength, TEXT("Status"), true);
	TagValue = TrimField(Tag.TrimStartAndEnd(), MaxTagLength, TEXT("Tag"), true);
	AwayScoreValue = AScore;
	HomeScoreValue = HScore;
	AwayColorValue = AwayColor.TrimStartAndEnd();
	HomeColorValue = HomeColor.TrimStartAndEnd();
	ResolveStripe(AwayColorValue, TEXT("AwayColor"), /*bLog*/ true);
	ResolveStripe(HomeColorValue, TEXT("HomeColor"), /*bLog*/ true);
	DownDistanceValue = Down == 0 ? FString()
		: FString::Printf(TEXT("%s & %s"), *OrdinalDown(Down), bGoalToGo ? TEXT("GOAL") : *FString::FromInt(Distance));
	PossessionValue = Poss;
	if (QuarterValue.IsEmpty() && StatusValue.IsEmpty())
	{
		UE_LOG(LogCCFootballBug, Warning, TEXT("No Quarter and no Status: the clock corner will be empty."));
	}

	if (bDataDelayed)
	{
		UE_LOG(LogCCFootballBug, Log, TEXT("UpdateFootballBug received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCFootballBug::CommitLatestToShown()
{
	ShownAway = AwayNameValue;
	ShownHome = HomeNameValue;
	ShownAwayScore = AwayScoreValue;
	ShownHomeScore = HomeScoreValue;
	AwayStripeColor = ResolveStripe(AwayColorValue, TEXT("AwayColor"), /*bLog*/ false);
	HomeStripeColor = ResolveStripe(HomeColorValue, TEXT("HomeColor"), /*bLog*/ false);
	ShownAwayStripe = CCColor::ToHex(AwayStripeColor);
	ShownHomeStripe = CCColor::ToHex(HomeStripeColor);
	ShownQuarter = QuarterValue;
	ShownClock = QuarterValue.IsEmpty() ? FString() : ClockValue;
	ShownClockLine = !ShownQuarter.IsEmpty() ? (ShownClock.IsEmpty() ? ShownQuarter : ShownQuarter + TEXT(" ") + ShownClock) : StatusValue;
	ShownDownDistance = DownDistanceValue;
	ShownPossession = PossessionValue;
	ShownTag = TagValue;
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCFootballBug::ApplyLook()
{
	using namespace CCFootballBug;
	const FCCPalette& P = Palette();

	MIDs.SetNum(MidCount);
	ApplyShapeColor(Panel, MIDs[MidPanel], P.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? P.Delayed : P.Edge);
	ApplyShapeColor(Strip, MIDs[MidStrip], P.PanelDeep);
	ApplyShapeColor(AwayStripe, MIDs[MidAwayStripe], AwayStripeColor);
	ApplyShapeColor(HomeStripe, MIDs[MidHomeStripe], HomeStripeColor);
	ApplyShapeColor(AwayScoreBox, MIDs[MidAwayBox], P.PanelDeep);
	ApplyShapeColor(HomeScoreBox, MIDs[MidHomeBox], P.PanelDeep);
	ApplyShapeColor(Divider, MIDs[MidDivider], P.Edge);
	// The possession marker in the team's colour when the bug has one (its stripe), else the accent.
	ApplyShapeColor(AwayBall, MIDs[MidAwayBall], AwayStripeColor == P.NeutralTeam ? P.Accent : AwayStripeColor);
	ApplyShapeColor(HomeBall, MIDs[MidHomeBall], HomeStripeColor == P.NeutralTeam ? P.Accent : HomeStripeColor);
	ApplyShapeColor(TagBlock, MIDs[MidTag], P.Accent);

	for (UTextRenderComponent* Text : { AwayNameText.Get(), HomeNameText.Get(), AwayScoreText.Get(), HomeScoreText.Get(), StatusText.Get(), DownText.Get() })
	{
		ApplyTextStyle(Text, P.Text);
	}
	ApplyTextStyle(QuarterText, P.TextDim);
	// A frozen clock that looks live is what viewers would notice: dim it while delayed (web: 45% opacity).
	const FColor ClockColor = bDataDelayed
		? FMath::Lerp(FLinearColor::FromSRGBColor(P.Text), FLinearColor::FromSRGBColor(P.Panel), DelayedDim).ToFColorSRGB()
		: P.Text;
	ApplyTextStyle(ClockText, ClockColor);
	ApplyTextStyle(DelayedCaption, P.Delayed);
	ApplyTextStyle(TagText, CCColor::ReadableOn(P.Accent));

	AwayNameText->SetHorizSpacingAdjust(2.f);
	HomeNameText->SetHorizSpacingAdjust(2.f);
	QuarterText->SetHorizSpacingAdjust(1.f);
	StatusText->SetHorizSpacingAdjust(1.5f);
	DelayedCaption->SetHorizSpacingAdjust(2.f);
	DownText->SetHorizSpacingAdjust(1.5f);
	TagText->SetHorizSpacingAdjust(3.f);
}

void ACCFootballBug::RefreshContent()
{
	const FString OldAway = AwayScoreText->Text.ToString();
	const FString OldHome = HomeScoreText->Text.ToString();
	AwayNameText->SetText(FText::FromString(ShownAway));
	HomeNameText->SetText(FText::FromString(ShownHome));
	AwayScoreText->SetText(FText::FromString(ShownAwayScore));
	HomeScoreText->SetText(FText::FromString(ShownHomeScore));
	QuarterText->SetText(FText::FromString(ShownQuarter));
	ClockText->SetText(FText::FromString(ShownClock));
	StatusText->SetText(FText::FromString(ShownQuarter.IsEmpty() ? ShownClockLine : FString()));
	DelayedCaption->SetText(FText::FromString(DelayedText));
	DownText->SetText(FText::FromString(ShownDownDistance));
	TagText->SetText(FText::FromString(ShownTag));
	ApplyLook(); // stripe colours and the delayed clock follow the data
	ApplyLayout();
	RollText(AwayScoreText, OldAway, AwayScoreBox);
	RollText(HomeScoreText, OldHome, HomeScoreBox);
}

void ACCFootballBug::ApplyLayout()
{
	using namespace CCFootballBug;

	const float W = BugWidth;
	const float H = RowHeight;
	const bool bShow = IsShowing();
	const float RowCentre = EdgeHeight + (H - EdgeHeight) * 0.5f;

	PlaceBox(Panel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);
	PlaceBox(Strip, 0.f, H, W, StripHeight, LayerPanel);

	// Team cells: stripe | name (+ possession diamond) | score box.
	auto TeamCell = [&](float X0, UStaticMeshComponent* Stripe, UTextRenderComponent* Name, UStaticMeshComponent* Ball, bool bHasBall,
		UStaticMeshComponent* Box, UTextRenderComponent* Score)
	{
		PlaceBox(Stripe, X0, EdgeHeight, StripeWidth, H - EdgeHeight, LayerBlocks);
		const float NameX = X0 + StripeWidth + NamePad;
		const float BoxX = X0 + TeamCellWidth - ScoreBoxWidth;
		const float BallRoom = BallSize * 1.6f;
		Name->SetWorldSize(NameTextSize);
		const float NameW = FitTextWidth(Name, BoxX - NameX - BallRoom - 6.f);
		PlaceText(Name, NameX, RowCentre, NameTextSize, LayerText);
		Name->SetHorizontalAlignment(EHTA_Left);
		Name->SetVisibility(bShow);

		// Diamond: a square turned 45 degrees, just after the name.
		const float Side = BallSize / UE_SQRT_2;
		const float BallCentreX = NameX + NameW + 6.f + BallSize * 0.5f;
		PlaceBox(Ball, BallCentreX - Side * 0.5f, RowCentre - Side * 0.5f, bHasBall ? Side : 0.f, bHasBall ? Side : 0.f, LayerMarks);
		Ball->SetRelativeRotation(FRotator(0.f, 0.f, 45.f));

		PlaceBox(Box, BoxX, EdgeHeight, ScoreBoxWidth, H - EdgeHeight, LayerBlocks);
		Score->SetWorldSize(ScoreTextSize);
		FitTextWidth(Score, ScoreBoxWidth - 12.f);
		PlaceText(Score, BoxX + ScoreBoxWidth * 0.5f, RowCentre, ScoreTextSize, LayerText);
		Score->SetHorizontalAlignment(EHTA_Center);
		Score->SetVisibility(bShow && !Score->Text.IsEmpty());
	};
	TeamCell(0.f, AwayStripe, AwayNameText, AwayBall, ShownPossession == TEXT("away"), AwayScoreBox, AwayScoreText);
	PlaceBox(Divider, TeamCellWidth, EdgeHeight, DividerWidth, H - EdgeHeight, LayerBlocks);
	TeamCell(TeamCellWidth + DividerWidth, HomeStripe, HomeNameText, HomeBall, ShownPossession == TEXT("home"), HomeScoreBox, HomeScoreText);

	// Status column: quarter + clock, or a status; DATA DELAYED above it.
	const float ColX = 2.f * TeamCellWidth + DividerWidth;
	const float ColW = W - ColX;
	const float ColCentreX = ColX + ColW * 0.5f;
	const float LineY = bDataDelayed ? RowCentre + 7.f : RowCentre;
	const bool bClock = !ShownQuarter.IsEmpty();
	if (bClock)
	{
		QuarterText->SetWorldSize(QuarterTextSize);
		ClockText->SetWorldSize(ClockTextSize);
		const float QW = FitTextWidth(QuarterText, ColW * 0.4f);
		const float CW = ShownClock.IsEmpty() ? 0.f : FitTextWidth(ClockText, ColW * 0.55f);
		const float Gap = CW > 0.f ? 16.f : 0.f;
		const float Left = ColCentreX - (QW + Gap + CW) * 0.5f;
		PlaceText(QuarterText, Left, LineY, QuarterTextSize, LayerText);
		QuarterText->SetHorizontalAlignment(EHTA_Left);
		PlaceText(ClockText, Left + QW + Gap, LineY, ClockTextSize, LayerText);
		ClockText->SetHorizontalAlignment(EHTA_Left);
	}
	else
	{
		StatusText->SetWorldSize(QuarterTextSize);
		FitTextWidth(StatusText, ColW - 24.f);
		PlaceText(StatusText, ColCentreX, LineY, QuarterTextSize, LayerText);
		StatusText->SetHorizontalAlignment(EHTA_Center);
	}
	QuarterText->SetVisibility(bShow && bClock);
	ClockText->SetVisibility(bShow && bClock && !ShownClock.IsEmpty());
	StatusText->SetVisibility(bShow && !bClock && !ShownClockLine.IsEmpty());
	PlaceText(DelayedCaption, ColCentreX, EdgeHeight + 13.f, DelayedTextSize, LayerText);
	DelayedCaption->SetHorizontalAlignment(EHTA_Center);
	DelayedCaption->SetVisibility(bShow && bDataDelayed);

	// Strip: down & distance on the left, the tag block on the right.
	const float StripCentre = H + StripHeight * 0.5f;
	DownText->SetWorldSize(DownTextSize);
	PlaceText(DownText, StripeWidth + NamePad, StripCentre, DownTextSize, LayerText);
	DownText->SetHorizontalAlignment(EHTA_Left);
	DownText->SetVisibility(bShow && !ShownDownDistance.IsEmpty());

	TagText->SetWorldSize(TagTextSize);
	const float TagW = ShownTag.IsEmpty() ? 0.f : TextWidth(TagText) + 32.f;
	PlaceBox(TagBlock, W - TagW, H, TagW, StripHeight, LayerBlocks);
	PlaceText(TagText, W - TagW * 0.5f, StripCentre, TagTextSize, LayerText);
	TagText->SetHorizontalAlignment(EHTA_Center);
	TagText->SetVisibility(bShow && !ShownTag.IsEmpty());
}
