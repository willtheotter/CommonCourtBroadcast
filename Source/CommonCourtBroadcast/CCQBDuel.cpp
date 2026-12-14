#include "CCQBDuel.h"

#include "CCGraphicsSettings.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCQBDuel, Log, All);

namespace CCQBDuel
{
	constexpr float CubeSize = 100.f;
	constexpr float Pad = 28.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float KickerY = 36.f;
	constexpr float NameY = 84.f;
	constexpr float TeamY = 116.f;
	constexpr float ColumnTop = 140.f;
	constexpr float FirstRowY = 172.f;
	constexpr float RowStep = 60.f;
	constexpr float NoteY = 412.f;
	constexpr float CreditY = 470.f;
	constexpr float LabelColumnWidth = 150.f;
	constexpr float ValueSize = 40.f;
	constexpr float TagWidth = 180.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerText = 3;

	const TCHAR* StatLabels[] = { TEXT("CMP/ATT"), TEXT("YDS"), TEXT("TD"), TEXT("INT") };

	enum EMid { MidPanel, MidEdge, MidColumn, MidUnderline, MidFrame, MidReplay, MidCount };
}

ACCQBDuel::ACCQBDuel()
{
	Slot = ECCSlot::Card;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	CardPanel = MakeBox(TEXT("CardPanel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	LabelColumn = MakeBox(TEXT("LabelColumn"));
	ReplayPlate = MakeBox(TEXT("ReplayPlate"));
	Underlines = MakeISM(TEXT("Underlines"));
	Frames = MakeISM(TEXT("Frames"));

	KickerText = MakeText(TEXT("Kicker"));
	AwayNameText = MakeText(TEXT("AwayName"));
	HomeNameText = MakeText(TEXT("HomeName"));
	AwayTeamText = MakeText(TEXT("AwayTeam"));
	HomeTeamText = MakeText(TEXT("HomeTeam"));
	for (int32 i = 0; i < NumStats; ++i)
	{
		LabelTexts.Add(MakeText(*FString::Printf(TEXT("Label%d"), i)));
		AwayValueTexts.Add(MakeText(*FString::Printf(TEXT("AwayValue%d"), i)));
		HomeValueTexts.Add(MakeText(*FString::Printf(TEXT("HomeValue%d"), i)));
	}
	AwayNoteText = MakeText(TEXT("AwayNote"));
	HomeNoteText = MakeText(TEXT("HomeNote"));
	CreditText = MakeText(TEXT("Credit"));
	ReplayText = MakeText(TEXT("Replay"));
}

UInstancedStaticMeshComponent* ACCQBDuel::MakeISM(const TCHAR* Name)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	ISM->SetupAttachment(Content);
	ISM->SetStaticMesh(CubeFinder.Object);
	ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ISM->SetGenerateOverlapEvents(false);
	ISM->SetCastShadow(false);
	ISM->bReceivesDecals = false;
	return ISM;
}

FBox2D ACCQBDuel::GetLayoutBounds() const
{
	return FBox2D(FVector2D(0.f, -ReplayTagHeight - ReplayTagGap), FVector2D(CardWidth, CardHeight));
}

// ---------------------------------------------------------------------------
// Data

bool ACCQBDuel::ParseCmpAtt(const FString& In, int32& Cmp, int32& Att)
{
	FString A, B;
	if (!In.TrimStartAndEnd().Split(TEXT("-"), &A, &B) || A.IsEmpty() || B.IsEmpty() || A.Len() > 3 || B.Len() > 3)
	{
		return false;
	}
	for (const FString& S : { A, B })
	{
		for (const TCHAR C : S)
		{
			if (!FChar::IsDigit(C))
			{
				return false;
			}
		}
	}
	Cmp = FCString::Atoi(*A);
	Att = FCString::Atoi(*B);
	return Cmp <= Att;
}

FString ACCQBDuel::Line(const FCCDuelSide& Side) const
{
	return FString::Printf(TEXT("%s|%s|%s|%s"), *Side.Stats[0], *Side.Stats[1], *Side.Stats[2], *Side.Stats[3]);
}

void ACCQBDuel::UpdateQBDuel(const FString& AwayPasser, const FString& AwayTeam, const FString& AwayCmpAtt, int32 AwayYards, int32 AwayTD, int32 AwayINT, const FString& AwayNote,
	const FString& HomePasser, const FString& HomeTeam, const FString& HomeCmpAtt, int32 HomeYards, int32 HomeTD, int32 HomeINT, const FString& HomeNote,
	const FString& Credit)
{
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCQBDuel, Warning, TEXT("UpdateQBDuel refused: %s; keeping the current values."), *Why);
	};
	const FString Line_ = Credit.TrimStartAndEnd();
	if (AwayPasser.TrimStartAndEnd().IsEmpty() || HomePasser.TrimStartAndEnd().IsEmpty())
	{
		Refuse(AwayPasser.TrimStartAndEnd().IsEmpty() ? TEXT("AwayPasser is empty") : TEXT("HomePasser is empty"));
		return;
	}
	if (Line_.IsEmpty())
	{
		Refuse(TEXT("Credit is empty (the data's licence needs it on air)"));
		return;
	}
	int32 C = 0, A = 0;
	if (!ParseCmpAtt(AwayCmpAtt, C, A) || !ParseCmpAtt(HomeCmpAtt, C, A))
	{
		Refuse(FString::Printf(TEXT("CmpAtt \"%s\" is not completions-attempts (completions <= attempts)"),
			!ParseCmpAtt(AwayCmpAtt, C, A) ? *AwayCmpAtt : *HomeCmpAtt));
		return;
	}
	if (AwayTD < 0 || AwayINT < 0 || HomeTD < 0 || HomeINT < 0)
	{
		Refuse(TEXT("a TD or INT count is negative"));
		return;
	}

	auto Build = [this](const TCHAR* Side, const FString& Passer, const FString& Team, const FString& CmpAtt, int32 Yards, int32 TD, int32 INT, const FString& Note)
	{
		FCCDuelSide S;
		const FString Name = Passer.TrimStartAndEnd();
		if (TrimToLength(Name, MaxPasserLength, S.Passer))
		{
			S.Passer.TrimEndInline();
			UE_LOG(LogCCQBDuel, Warning, TEXT("%sPasser \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), Side, *Name, Name.Len(), *S.Passer, MaxPasserLength);
		}
		S.Team = Team.TrimStartAndEnd().Left(4);
		int32 Cmp = 0, Att = 0;
		ParseCmpAtt(CmpAtt, Cmp, Att);
		S.Stats[0] = FString::Printf(TEXT("%d/%d"), Cmp, Att);
		S.Stats[1] = FString::FromInt(Yards);
		S.Stats[2] = FString::FromInt(TD);
		S.Stats[3] = FString::FromInt(INT);
		const FString N = Note.TrimStartAndEnd();
		if (TrimToLength(N, MaxNoteLength, S.Note))
		{
			UE_LOG(LogCCQBDuel, Warning, TEXT("%sNote \"%s\" is %d characters; trimmed (max %d)."), Side, *N, N.Len(), MaxNoteLength);
		}
		return S;
	};
	LatestAway = Build(TEXT("Away"), AwayPasser, AwayTeam, AwayCmpAtt, AwayYards, AwayTD, AwayINT, AwayNote);
	LatestHome = Build(TEXT("Home"), HomePasser, HomeTeam, HomeCmpAtt, HomeYards, HomeTD, HomeINT, HomeNote);
	AwayValue = FString::Printf(TEXT("%s|%s|%s|%s"), *LatestAway.Passer, *LatestAway.Team, *Line(LatestAway), *LatestAway.Note);
	HomeValue = FString::Printf(TEXT("%s|%s|%s|%s"), *LatestHome.Passer, *LatestHome.Team, *Line(LatestHome), *LatestHome.Note);
	FString Trimmed;
	if (TrimToLength(Line_, MaxCreditLength, Trimmed))
	{
		UE_LOG(LogCCQBDuel, Warning, TEXT("Credit is %d characters; trimmed to %d."), Line_.Len(), MaxCreditLength);
	}
	CreditValue = Trimmed;

	if (bDataDelayed)
	{
		UE_LOG(LogCCQBDuel, Log, TEXT("UpdateQBDuel received while data is delayed: holding the shown values until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCQBDuel::CommitLatestToShown()
{
	// Underline what changed, but only for the same two passers and only on air: a new matchup isn't a
	// change, and values sent while it's off air had nothing on screen to change from.
	const bool bSamePair = bOnAir && bHasShown && ShownAway.Passer == LatestAway.Passer && ShownHome.Passer == LatestHome.Passer;
	ShownChanged.Reset();
	bool bAny = false;
	for (int32 i = 0; i < NumStats; ++i)
	{
		bChanged[i] = bSamePair && ShownAway.Stats[i] != LatestAway.Stats[i];
		bChanged[NumStats + i] = bSamePair && ShownHome.Stats[i] != LatestHome.Stats[i];
	}
	for (int32 i = 0; i < 2 * NumStats; ++i)
	{
		if (bChanged[i])
		{
			ShownChanged.Add(FString::Printf(TEXT("%s %s"), i < NumStats ? TEXT("away") : TEXT("home"), CCQBDuel::StatLabels[i % NumStats]));
			bAny = true;
		}
	}

	ShownAway = LatestAway;
	ShownHome = LatestHome;
	ShownAwayPasser = ShownAway.Passer;
	ShownHomePasser = ShownHome.Passer;
	ShownAwayLine = Line(ShownAway);
	ShownHomeLine = Line(ShownHome);
	ShownAwayNote = ShownAway.Note;
	ShownHomeNote = ShownHome.Note;
	ShownTeams = ShownAway.Team + TEXT("|") + ShownHome.Team;
	ShownCredit = CreditValue;
	bHasShown = true;

	HighlightLeft = bAny ? HighlightSeconds : 0.f;
	if (bAny)
	{
		StartAnimation();
	}
}

bool ACCQBDuel::TickAnimation(float DeltaSeconds)
{
	HighlightLeft -= DeltaSeconds;
	if (HighlightLeft > 0.f)
	{
		return true;
	}
	HighlightLeft = 0.f;
	FMemory::Memzero(bChanged, sizeof(bChanged));
	ApplyLayout();
	return false;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCQBDuel::ApplyLook()
{
	using namespace CCQBDuel;
	const FCCPalette& P = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(CardPanel, MIDs[MidPanel], P.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? P.Delayed : P.Edge);
	ApplyShapeColor(LabelColumn, MIDs[MidColumn], P.PanelAlt);
	ApplyShapeColor(Underlines, MIDs[MidUnderline], P.Accent);
	ApplyShapeColor(Frames, MIDs[MidFrame], P.Accent);
	ApplyShapeColor(ReplayPlate, MIDs[MidReplay], P.PanelDeep);

	ApplyTextStyle(KickerText, bDataDelayed ? P.Delayed : P.TextDim);
	for (UTextRenderComponent* T : { AwayNameText.Get(), HomeNameText.Get(), ReplayText.Get() }) { ApplyTextStyle(T, P.Text); }
	for (UTextRenderComponent* T : { AwayTeamText.Get(), HomeTeamText.Get(), CreditText.Get() }) { ApplyTextStyle(T, P.TextDim); }
	for (UTextRenderComponent* T : LabelTexts) { ApplyTextStyle(T, P.TextDim); T->SetHorizSpacingAdjust(2.f); }
	for (UTextRenderComponent* T : AwayValueTexts) { ApplyTextStyle(T, P.Text); }
	for (UTextRenderComponent* T : HomeValueTexts) { ApplyTextStyle(T, P.Text); }
	ApplyTextStyle(AwayNoteText, P.AccentInk);
	ApplyTextStyle(HomeNoteText, P.AccentInk);
	KickerText->SetHorizSpacingAdjust(2.f);
	AwayNameText->SetHorizSpacingAdjust(1.f);
	HomeNameText->SetHorizSpacingAdjust(1.f);
	AwayTeamText->SetHorizSpacingAdjust(2.f);
	HomeTeamText->SetHorizSpacingAdjust(2.f);
	AwayNoteText->SetHorizSpacingAdjust(1.f);
	HomeNoteText->SetHorizSpacingAdjust(1.f);
	ReplayText->SetHorizSpacingAdjust(3.f);
}

void ACCQBDuel::RefreshContent()
{
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText : Kicker));
	AwayNameText->SetText(FText::FromString(ShownAway.Passer.ToUpper()));
	HomeNameText->SetText(FText::FromString(ShownHome.Passer.ToUpper()));
	AwayTeamText->SetText(FText::FromString(ShownAway.Team));
	HomeTeamText->SetText(FText::FromString(ShownHome.Team));
	for (int32 i = 0; i < NumStats; ++i)
	{
		LabelTexts[i]->SetText(FText::FromString(CCQBDuel::StatLabels[i]));
		AwayValueTexts[i]->SetText(FText::FromString(ShownAway.Stats[i]));
		HomeValueTexts[i]->SetText(FText::FromString(ShownHome.Stats[i]));
	}
	AwayNoteText->SetText(FText::FromString(ShownAway.Note));
	HomeNoteText->SetText(FText::FromString(ShownHome.Note));
	// The credit is listed in the credit strip above the ticker, not on the card.
	CreditText->SetText(FText::GetEmpty());
	ReplayText->SetText(FText::FromString(ReplayTagText));
	ApplyLook();
	ApplyLayout();
}

void ACCQBDuel::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCQBDuel::LayerText);
	Text->SetHorizontalAlignment(Align);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCQBDuel::AddBar(UInstancedStaticMeshComponent* ISM, float X, float Y, float W, float H) const
{
	ISM->AddInstance(FTransform(FQuat::Identity, ToLocal(X + W * 0.5f, Y + H * 0.5f, CCQBDuel::LayerMarks), FVector(0.5f, W, H) / CCQBDuel::CubeSize));
}

void ACCQBDuel::ApplyLayout()
{
	using namespace CCQBDuel;
	const float W = CardWidth;
	const float H = CardHeight;
	const bool bShow = IsShowing();
	const float ColX = (W - LabelColumnWidth) * 0.5f;
	const float AwayCX = ColX * 0.5f;
	const float HomeCX = W - ColX * 0.5f;
	const float NameRoom = W * 0.5f - Pad - 8.f;

	PlaceBox(CardPanel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);
	PlaceBox(LabelColumn, ColX, ColumnTop, LabelColumnWidth, FirstRowY + RowStep * (NumStats - 0.5f) - ColumnTop, LayerBlocks);

	PlaceLabel(KickerText, Pad, KickerY, 18.f, EHTA_Left);
	AwayNameText->SetWorldSize(28.f);
	FitTextWidth(AwayNameText, NameRoom);
	PlaceLabel(AwayNameText, Pad, NameY, 28.f, EHTA_Left);
	HomeNameText->SetWorldSize(28.f);
	FitTextWidth(HomeNameText, NameRoom);
	PlaceLabel(HomeNameText, W - Pad, NameY, 28.f, EHTA_Right);
	PlaceLabel(AwayTeamText, Pad, TeamY, 18.f, EHTA_Left);
	PlaceLabel(HomeTeamText, W - Pad, TeamY, 18.f, EHTA_Right);

	Underlines->ClearInstances();
	Underlines->SetVisibility(bShow);
	int32 Drawn = 0;
	for (int32 i = 0; i < NumStats; ++i)
	{
		const float Y = FirstRowY + RowStep * i;
		PlaceLabel(LabelTexts[i], W * 0.5f, Y, 18.f, EHTA_Center);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			UTextRenderComponent* Value = Side == 0 ? AwayValueTexts[i] : HomeValueTexts[i];
			const float CX = Side == 0 ? AwayCX : HomeCX;
			Value->SetWorldSize(ValueSize);
			const float VW = FitTextWidth(Value, ColX - 2.f * Pad);
			PlaceLabel(Value, CX, Y, ValueSize, EHTA_Center);
			if (bShow && bChanged[Side * NumStats + i] && VW > 0.f)
			{
				AddBar(Underlines, CX - VW * 0.5f - 6.f, Y + 22.f, VW + 12.f, 4.f);
				++Drawn;
			}
		}
	}
	UnderlinesVisible = Drawn;

	PlaceLabel(AwayNoteText, AwayCX, NoteY, 18.f, EHTA_Center);
	PlaceLabel(HomeNoteText, HomeCX, NoteY, 18.f, EHTA_Center);
	CreditText->SetWorldSize(15.f);
	FitTextWidth(CreditText, W - 2.f * Pad);
	PlaceLabel(CreditText, Pad, CreditY, 15.f, EHTA_Left);

	// REPLAY tag above the card's top-right corner: always drawn with the card.
	const float TagX = W - TagWidth;
	const float TagY = -ReplayTagHeight - ReplayTagGap;
	PlaceBox(ReplayPlate, TagX, TagY, TagWidth, ReplayTagHeight, LayerBlocks);
	Frames->ClearInstances();
	Frames->SetVisibility(bShow);
	if (bShow)
	{
		AddBar(Frames, TagX, TagY, TagWidth, 2.f);
		AddBar(Frames, TagX, TagY + ReplayTagHeight - 2.f, TagWidth, 2.f);
		AddBar(Frames, TagX, TagY, 2.f, ReplayTagHeight);
		AddBar(Frames, TagX + TagWidth - 2.f, TagY, 2.f, ReplayTagHeight);
	}
	ReplayText->SetWorldSize(22.f);
	FitTextWidth(ReplayText, TagWidth - 30.f);
	PlaceLabel(ReplayText, TagX + TagWidth * 0.5f, TagY + ReplayTagHeight * 0.5f, 22.f, EHTA_Center);
}
