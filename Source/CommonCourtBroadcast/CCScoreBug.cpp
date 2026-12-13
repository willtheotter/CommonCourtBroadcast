#include "CCScoreBug.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCScoreBug, Log, All);

namespace CCScoreBug
{
	// Layers along X, back to front.
	constexpr int32 LayerPlate = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerText = 2;
}

ACCScoreBug::ACCScoreBug()
{
	Slot = ECCSlot::Bug;
	// Enters upwards like the web score bug. Opens off air like every graphic (bOnAir isn't saved).
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	Plate = MakeBox(TEXT("Plate"));
	AccentBar = MakeBox(TEXT("AccentBar"));
	ClockBlock = MakeBox(TEXT("ClockBlock"));
	Divider = MakeBox(TEXT("Divider"));
	AwayStripe = MakeBox(TEXT("AwayStripe"));
	HomeStripe = MakeBox(TEXT("HomeStripe"));

	HomeText = MakeText(TEXT("Home"));
	HomeScoreText = MakeText(TEXT("HomeScore"));
	AwayText = MakeText(TEXT("Away"));
	AwayScoreText = MakeText(TEXT("AwayScore"));
	ClockText = MakeText(TEXT("Clock"));
	StatusText = MakeText(TEXT("Status"));
}

// ---------------------------------------------------------------------------
// Data

void ACCScoreBug::SetTeamColors(const FString& AwayColor, const FString& HomeColor)
{
	const FString A = AwayColor.TrimStartAndEnd(), H = HomeColor.TrimStartAndEnd();
	const FCCPalette& P = SharedPalette();
	if (A.IsEmpty() && H.IsEmpty())
	{
		bTeamColors = false;
		ShownTeamColors.Reset();
		ApplyLook();
		return;
	}
	FColor Away, Home;
	if (!CCColor::ParseHex(A, Away) || !CCColor::ParseHex(H, Home))
	{
		UE_LOG(LogCCGraphics, Warning, TEXT("%s: SetTeamColors refused: \"%s\" / \"%s\" aren't both hex colours (#RRGGBB)"), *GetName(), *A, *H);
		return;
	}
	for (const FColor& C : { Away, Home })
	{
		if (CCColor::ContrastRatio(C, P.Panel) < MinBarContrast)
		{
			UE_LOG(LogCCGraphics, Warning, TEXT("%s: SetTeamColors refused: %s is %.2f:1 against the panel, under %.1f:1"),
				*GetName(), *CCColor::ToHex(C), CCColor::ContrastRatio(C, P.Panel), MinBarContrast);
			return;
		}
	}
	bTeamColors = true;
	AwayStripeColor = Away;
	HomeStripeColor = Home;
	ShownTeamColors = CCColor::ToHex(Away) + TEXT("|") + CCColor::ToHex(Home);
	UE_LOG(LogCCGraphics, Log, TEXT("%s: SetTeamColors(%s)"), *GetName(), *ShownTeamColors);
	ApplyLook();
}

void ACCScoreBug::UpdateScoreBug(const FString& Home, const FString& HomeScore, const FString& Away, const FString& AwayScore, const FString& Clock, const FString& Status)
{
	HomeValue = TrimName(Home, TEXT("Home"));
	HomeScoreValue = HomeScore;
	AwayValue = TrimName(Away, TEXT("Away"));
	AwayScoreValue = AwayScore;
	ClockValue = Clock;
	StatusValue = Status;

	if (bDataDelayed)
	{
		UE_LOG(LogCCScoreBug, Log, TEXT("UpdateScoreBug received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}

	RefreshContent();
}

void ACCScoreBug::ApplyDataFromDetails()
{
	UpdateScoreBug(HomeValue, HomeScoreValue, AwayValue, AwayScoreValue, ClockValue, StatusValue);
}

FString ACCScoreBug::TrimName(const FString& Name, const TCHAR* Which) const
{
	FString Trimmed;
	if (TrimToLength(Name, MaxNameLength, Trimmed))
	{
		UE_LOG(LogCCScoreBug, Warning, TEXT("%s team name \"%s\" is %d characters; trimmed to \"%s\" (MaxNameLength = %d)."),
			Which, *Name, Name.Len(), *Trimmed, FMath::Max(1, MaxNameLength));
	}
	return Trimmed;
}

void ACCScoreBug::CommitLatestToShown()
{
	// Values typed into the Details panel are trimmed silently here; UpdateScoreBug is where the warning is logged.
	const int32 MaxLen = FMath::Max(1, MaxNameLength);
	ShownHome = HomeValue.Left(MaxLen);
	ShownHomeScore = HomeScoreValue;
	ShownAway = AwayValue.Left(MaxLen);
	ShownAwayScore = AwayScoreValue;
	ShownClock = ClockValue;
	ShownStatus = StatusValue;
	bHasShown = true;
}

void ACCScoreBug::RefreshContent()
{
	const FString OldHome = HomeScoreText->Text.ToString();
	const FString OldAway = AwayScoreText->Text.ToString();
	HomeText->SetText(FText::FromString(ShownHome));
	HomeScoreText->SetText(FText::FromString(ShownHomeScore));
	AwayText->SetText(FText::FromString(ShownAway));
	AwayScoreText->SetText(FText::FromString(ShownAwayScore));
	ClockText->SetText(FText::FromString(ShownClock));
	StatusText->SetText(FText::FromString(bDataDelayed ? DelayedText : ShownStatus));
	RollText(HomeScoreText, OldHome, Plate);
	RollText(AwayScoreText, OldAway, Plate);
}

// ---------------------------------------------------------------------------
// Layout

void ACCScoreBug::ApplyLayout()
{
	using namespace CCScoreBug;

	const float W = PlateWidth;
	const float H = PlateHeight;
	const float Accent = FMath::Clamp(AccentHeight, 0.f, H);
	const float ClockW = FMath::Clamp(ClockBlockWidth, 0.f, W);
	const float ContentTop = Accent;
	const float ContentH = H - Accent;
	const float RowH = ContentH * 0.5f;
	const float LeftAreaW = W - ClockW;

	PlaceBox(Plate, 0.f, 0.f, W, H, LayerPlate);
	PlaceBox(AccentBar, 0.f, 0.f, W, Accent, LayerBlocks);
	PlaceBox(ClockBlock, LeftAreaW, ContentTop, ClockW, ContentH, LayerBlocks);
	PlaceBox(Divider, 0.f, ContentTop + RowH - DividerThickness * 0.5f, LeftAreaW, DividerThickness, LayerBlocks);
	// Team stripes in the names' left padding, 10 px wide, 60% of a row tall.
	const float StripeW = 10.f, StripeH = RowH * 0.6f, StripeX = FMath::Max(0.f, NameLeftPadding - StripeW - 12.f);
	PlaceBox(AwayStripe, StripeX, ContentTop + (RowH - StripeH) * 0.5f, StripeW, StripeH, LayerBlocks);
	PlaceBox(HomeStripe, StripeX, ContentTop + RowH + (RowH - StripeH) * 0.5f, StripeW, StripeH, LayerBlocks);

	const float AwayRowY = ContentTop + RowH * 0.5f;
	const float HomeRowY = ContentTop + RowH * 1.5f;
	const float NameX = NameLeftPadding;
	const float ScoreX = LeftAreaW - ScoreRightPadding;
	const float ClockCentreX = LeftAreaW + ClockW * 0.5f;

	PlaceText(AwayText, NameX, AwayRowY, NameTextSize, LayerText);
	PlaceText(HomeText, NameX, HomeRowY, NameTextSize, LayerText);
	AwayText->SetHorizontalAlignment(EHTA_Left);
	HomeText->SetHorizontalAlignment(EHTA_Left);

	PlaceText(AwayScoreText, ScoreX, AwayRowY, ScoreTextSize, LayerText);
	PlaceText(HomeScoreText, ScoreX, HomeRowY, ScoreTextSize, LayerText);
	AwayScoreText->SetHorizontalAlignment(EHTA_Right);
	HomeScoreText->SetHorizontalAlignment(EHTA_Right);

	PlaceText(ClockText, ClockCentreX, ContentTop + ContentH * 0.25f, ClockTextSize, LayerText);
	PlaceText(StatusText, ClockCentreX, ContentTop + ContentH * 0.75f, StatusTextSize, LayerText);
	ClockText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetHorizontalAlignment(EHTA_Center);
}

// ---------------------------------------------------------------------------
// Look

void ACCScoreBug::ApplyLook()
{
	ApplyShapeColor(Plate, PlateMID, PlateColor);
	// A team accent (SetTeamAccent) replaces the yellow bar; team stripes show only when SetTeamColors gave them.
	ApplyShapeColor(AccentBar, AccentMID, ShownTeamAccent.IsEmpty() ? AccentColor : Palette().Accent);
	const FColor Neutral = SharedPalette().NeutralTeam;
	ApplyShapeColor(AwayStripe, AwayStripeMID, bTeamColors ? AwayStripeColor : Neutral);
	ApplyShapeColor(HomeStripe, HomeStripeMID, bTeamColors ? HomeStripeColor : Neutral);
	ApplyShapeColor(ClockBlock, ClockBlockMID, ClockBlockColor);
	ApplyShapeColor(Divider, DividerMID, DividerColor);

	for (UTextRenderComponent* Text : { HomeText.Get(), HomeScoreText.Get(), AwayText.Get(), AwayScoreText.Get(), ClockText.Get() })
	{
		ApplyTextStyle(Text, TextColor);
	}
	ApplyTextStyle(StatusText, StatusColor);
}
