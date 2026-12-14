#include "CCPhotoFinish.h"

#include "CCGraphicsSettings.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCPhotoFinish, Log, All);

namespace CCPhotoFinish
{
	constexpr float CubeSize = 100.f;
	constexpr float Pad = 26.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float KickerY = 36.f;
	constexpr float BandY = 64.f;
	constexpr float BandH = 96.f;
	constexpr float FirstRowY = 200.f;
	constexpr float RowStep = 50.f;
	constexpr float DividerY = 396.f;
	constexpr float StatY = 418.f;
	constexpr float NoteY = 446.f;
	constexpr float CreditY = 474.f;
	constexpr float PlateW = 52.f;
	constexpr float PlateH = 34.f;
	constexpr float TagWidth = 180.f;
	const TCHAR* Note = TEXT("Gaps behind second aren't in the data.");

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerText = 3;

	enum EMid { MidPanel, MidEdge, MidBand, MidDivider, MidReplay, MidPlate, MidFrame, MidCount };

	bool AllDigits(const FString& S)
	{
		if (S.IsEmpty())
		{
			return false;
		}
		for (const TCHAR C : S)
		{
			if (!FChar::IsDigit(C))
			{
				return false;
			}
		}
		return true;
	}

	/** digits.digits, greater than zero. */
	bool IsSeconds(const FString& S, double& Out)
	{
		FString Whole, Frac;
		if (!S.Split(TEXT("."), &Whole, &Frac) || !AllDigits(Whole) || !AllDigits(Frac))
		{
			return false;
		}
		Out = FCString::Atod(*S);
		return Out > 0.0;
	}

	FString LastName(const FString& Driver)
	{
		// "Martin Truex Jr." -> "TRUEX JR.": the last word, or the last two when the last is a suffix.
		TArray<FString> W;
		Driver.ParseIntoArrayWS(W);
		if (W.Num() == 0)
		{
			return FString();
		}
		const FString Last = W.Last();
		const bool bSuffix = Last == TEXT("Jr.") || Last == TEXT("Sr.") || Last == TEXT("II") || Last == TEXT("III");
		return (bSuffix && W.Num() > 2 ? W[W.Num() - 2] + TEXT(" ") + Last : Last).ToUpper();
	}
}

ACCPhotoFinish::ACCPhotoFinish()
{
	Slot = ECCSlot::Card;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::Up;
	TransitionSeconds = 0.4f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	CardPanel = MakeBox(TEXT("CardPanel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	MarginBand = MakeBox(TEXT("MarginBand"));
	Divider = MakeBox(TEXT("Divider"));
	ReplayPlate = MakeBox(TEXT("ReplayPlate"));
	Frames = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Frames"));
	Frames->SetupAttachment(Content);
	Frames->SetStaticMesh(CubeFinder.Object);
	Frames->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Frames->SetGenerateOverlapEvents(false);
	Frames->SetCastShadow(false);
	Frames->bReceivesDecals = false;
	for (int32 i = 0; i < MaxRows; ++i)
	{
		CarPlates.Add(MakeBox(*FString::Printf(TEXT("CarPlate%d"), i)));
		PosTexts.Add(MakeText(*FString::Printf(TEXT("Pos%d"), i)));
		CarTexts.Add(MakeText(*FString::Printf(TEXT("Car%d"), i)));
		DriverTexts.Add(MakeText(*FString::Printf(TEXT("Driver%d"), i)));
		GapTexts.Add(MakeText(*FString::Printf(TEXT("Gap%d"), i)));
		LedTexts.Add(MakeText(*FString::Printf(TEXT("Led%d"), i)));
	}
	KickerText = MakeText(TEXT("Kicker"));
	TitleText = MakeText(TEXT("Title"));
	MarginText = MakeText(TEXT("Margin"));
	StatText = MakeText(TEXT("Stat"));
	NoteText = MakeText(TEXT("Note"));
	CreditText = MakeText(TEXT("Credit"));
	ReplayText = MakeText(TEXT("Replay"));
}

FBox2D ACCPhotoFinish::GetLayoutBounds() const
{
	return FBox2D(FVector2D(0.f, -ReplayTagHeight - ReplayTagGap), FVector2D(CardWidth, CardHeight));
}

// ---------------------------------------------------------------------------
// Data

FString ACCPhotoFinish::TrimNamed(const FString& In, int32 MaxLen, const TCHAR* Field) const
{
	FString Out;
	if (TrimToWord(In, MaxLen, Out))
	{
		UE_LOG(LogCCPhotoFinish, Warning, TEXT("%s \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), Field, *In, In.Len(), *Out, MaxLen);
	}
	return Out;
}

void ACCPhotoFinish::UpdatePhotoFinish(const FString& Title, const FString& Margin, const TArray<FString>& Rows, int32 Laps, int32 LeadChanges,
	const FString& Tag, const FString& Credit)
{
	using namespace CCPhotoFinish;
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCPhotoFinish, Warning, TEXT("UpdatePhotoFinish refused: %s; keeping the current card."), *Why);
	};
	const FString T = Title.TrimStartAndEnd();
	const FString M = Margin.TrimStartAndEnd();
	const FString Line = Credit.TrimStartAndEnd();
	if (T.IsEmpty())
	{
		Refuse(TEXT("Title is empty"));
		return;
	}
	if (Line.IsEmpty())
	{
		Refuse(TEXT("Credit is empty (the data's credit must appear on air)"));
		return;
	}
	double MarginSeconds = 0.0;
	if (!IsSeconds(M, MarginSeconds))
	{
		Refuse(FString::Printf(TEXT("Margin \"%s\" is not a number of seconds above 0 (digits.digits; 0 would read as a tie)"), *Margin));
		return;
	}
	if (Laps < 1 || Laps > 999 || LeadChanges < 0)
	{
		Refuse(FString::Printf(TEXT("Laps %d / LeadChanges %d out of range (1-999 / >= 0)"), Laps, LeadChanges));
		return;
	}
	if (Rows.Num() < 2 || Rows.Num() > MaxRows)
	{
		Refuse(FString::Printf(TEXT("%d rows; 2-%d needed"), Rows.Num(), MaxRows));
		return;
	}

	TArray<FString> Out;
	TSet<FString> Cars;
	double LastGap = 0.0;
	int32 LedSum = 0, WinnerLed = 0;
	bool bMissingGap = false;
	FString Winner;
	for (int32 i = 0; i < Rows.Num(); ++i)
	{
		TArray<FString> F;
		Rows[i].ParseIntoArray(F, TEXT("|"), false);
		for (FString& X : F) { X.TrimStartAndEndInline(); }
		const FString Where = FString::Printf(TEXT("row %d \"%s\""), i + 1, *Rows[i]);
		if (F.Num() != 5 || !AllDigits(F[0]) || FCString::Atoi(*F[0]) != i + 1)
		{
			Refuse(FString::Printf(TEXT("%s is not pos|car|driver|gap|laps_led with position %d"), *Where, i + 1));
			return;
		}
		if (!AllDigits(F[1]) || F[1].Len() > 3 || Cars.Contains(F[1]))
		{
			Refuse(FString::Printf(TEXT("%s: car number \"%s\" is not 1-3 digits or is repeated"), *Where, *F[1]));
			return;
		}
		Cars.Add(F[1]);
		if (F[2].IsEmpty())
		{
			Refuse(FString::Printf(TEXT("%s: driver is empty"), *Where));
			return;
		}
		const int32 Led = F[4].IsEmpty() ? 0 : (AllDigits(F[4]) && F[4].Len() <= 3 ? FCString::Atoi(*F[4]) : -1);
		if (Led < 0 || Led > Laps)
		{
			Refuse(FString::Printf(TEXT("%s: laps led \"%s\" is not 0-%d"), *Where, *F[4], Laps));
			return;
		}
		LedSum += Led;
		double Gap = 0.0;
		if (i == 0)
		{
			if (!F[3].IsEmpty())
			{
				Refuse(FString::Printf(TEXT("%s: the winner has no gap"), *Where));
				return;
			}
			Winner = F[2];
			WinnerLed = Led;
		}
		else if (!F[3].IsEmpty())
		{
			if (!IsSeconds(F[3], Gap))
			{
				Refuse(FString::Printf(TEXT("%s: gap \"%s\" is not a number of seconds above 0"), *Where, *F[3]));
				return;
			}
			if (i == 1 && F[3] != M)
			{
				Refuse(FString::Printf(TEXT("%s: second place's gap \"%s\" is not the margin \"%s\" as sent"), *Where, *F[3], *M));
				return;
			}
			if (Gap < LastGap)
			{
				Refuse(FString::Printf(TEXT("%s: gaps can't decrease down the order"), *Where));
				return;
			}
			LastGap = Gap;
		}
		else if (i == 1)
		{
			Refuse(FString::Printf(TEXT("%s: second place's gap is the margin and can't be empty"), *Where));
			return;
		}
		else
		{
			bMissingGap = true;
		}
		const FString Name = TrimNamed(F[2], MaxDriverLength, TEXT("Driver")).ToUpper();
		const FString GapText = i == 0 ? FString(TEXT("WINNER")) : F[3].IsEmpty() ? FString() : TEXT("+") + F[3];
		Out.Add(FString::Printf(TEXT("%s|%s|%s|%s|%d"), *F[0], *F[1], *Name, *GapText, Led));
	}
	if (LedSum > Laps)
	{
		Refuse(FString::Printf(TEXT("laps led add up to %d, more than the race's %d"), LedSum, Laps));
		return;
	}

	MarginValue = M;
	RowsValue = Out.Num();
	LatestTitle = TrimNamed(T, MaxTitleLength, TEXT("Title"));
	LatestRows = MoveTemp(Out);
	LatestStat = FString::Printf(TEXT("%s LED %d OF %d LAPS · %d LEAD CHANGE%s"), *LastName(Winner), WinnerLed, Laps, LeadChanges,
		LeadChanges == 1 ? TEXT("") : TEXT("S"));
	LatestNote = bMissingGap ? Note : TEXT("");
	LatestTag = Tag.TrimStartAndEnd().ToUpper().Left(10);
	FString C;
	if (TrimToLength(Line, MaxCreditLength, C))
	{
		UE_LOG(LogCCPhotoFinish, Warning, TEXT("Credit is %d characters; trimmed (max %d)."), Line.Len(), MaxCreditLength);
	}
	LatestCredit = C;

	if (bDataDelayed)
	{
		UE_LOG(LogCCPhotoFinish, Log, TEXT("UpdatePhotoFinish received while data is delayed: holding the shown card until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCPhotoFinish::CommitLatestToShown()
{
	ShownTitle = LatestTitle;
	ShownMargin = MarginValue.IsEmpty() ? FString() : MarginValue + TEXT(" SECONDS");
	ShownRows = LatestRows;
	ShownStat = LatestStat;
	ShownNote = LatestNote;
	ShownTag = LatestTag;
	ShownCredit = LatestCredit;
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCPhotoFinish::ApplyLook()
{
	using namespace CCPhotoFinish;
	const FCCPalette& Pal = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(CardPanel, MIDs[MidPanel], Pal.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? Pal.Delayed : Pal.Edge);
	ApplyShapeColor(MarginBand, MIDs[MidBand], Pal.PanelDeep);
	ApplyShapeColor(Divider, MIDs[MidDivider], Pal.Edge);
	ApplyShapeColor(ReplayPlate, MIDs[MidReplay], Pal.PanelDeep);
	for (UStaticMeshComponent* P : CarPlates) { ApplyShapeColor(P, MIDs[MidPlate], Pal.PanelAlt); }
	ApplyShapeColor(Frames, MIDs[MidFrame], Pal.Accent);

	for (UTextRenderComponent* X : PosTexts) { ApplyTextStyle(X, Pal.TextDim); }
	for (UTextRenderComponent* X : CarTexts) { ApplyTextStyle(X, Pal.Text); }
	for (UTextRenderComponent* X : DriverTexts) { ApplyTextStyle(X, Pal.Text); X->SetHorizSpacingAdjust(1.f); }
	for (UTextRenderComponent* X : GapTexts) { ApplyTextStyle(X, Pal.Text); }
	for (UTextRenderComponent* X : LedTexts) { ApplyTextStyle(X, Pal.TextDim); }
	ApplyTextStyle(KickerText, bDataDelayed ? Pal.Delayed : Pal.TextDim);
	ApplyTextStyle(TitleText, Pal.TextDim);
	ApplyTextStyle(MarginText, Pal.AccentInk);
	ApplyTextStyle(StatText, Pal.Text);
	ApplyTextStyle(NoteText, Pal.TextDim);
	ApplyTextStyle(CreditText, Pal.TextDim);
	ApplyTextStyle(ReplayText, Pal.Text);
	KickerText->SetHorizSpacingAdjust(2.f);
	TitleText->SetHorizSpacingAdjust(1.5f);
	MarginText->SetHorizSpacingAdjust(2.f);
	StatText->SetHorizSpacingAdjust(1.f);
	ReplayText->SetHorizSpacingAdjust(3.f);
}

void ACCPhotoFinish::RefreshContent()
{
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText : FString(TEXT("PHOTO FINISH"))));
	TitleText->SetText(FText::FromString(ShownTitle.IsEmpty() ? FString() : ShownTitle.ToUpper() + TEXT(" · FINAL")));
	MarginText->SetText(FText::FromString(ShownMargin));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		TArray<FString> F;
		if (i < ShownRows.Num())
		{
			ShownRows[i].ParseIntoArray(F, TEXT("|"), false);
		}
		const bool bRow = F.Num() == 5;
		PosTexts[i]->SetText(FText::FromString(bRow ? F[0] : FString()));
		CarTexts[i]->SetText(FText::FromString(bRow ? F[1] : FString()));
		DriverTexts[i]->SetText(FText::FromString(bRow ? F[2] : FString()));
		GapTexts[i]->SetText(FText::FromString(bRow ? F[3] : FString()));
		LedTexts[i]->SetText(FText::FromString(bRow ? F[4] + TEXT(" LED") : FString()));
	}
	StatText->SetText(FText::FromString(ShownStat));
	NoteText->SetText(FText::FromString(ShownNote));
	// The credit is listed in the credit strip above the ticker, not on the card.
	CreditText->SetText(FText::GetEmpty());
	ReplayText->SetText(FText::FromString(ShownTag));
	ApplyLook();
	ApplyLayout();
}

void ACCPhotoFinish::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCPhotoFinish::LayerText);
	Text->SetHorizontalAlignment(Align);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCPhotoFinish::AddSegment(float X0, float Y0, float X1, float Y1, float Width) const
{
	const FVector A = ToLocal(X0, Y0, CCPhotoFinish::LayerMarks);
	const FVector B = ToLocal(X1, Y1, CCPhotoFinish::LayerMarks);
	const FVector D = B - A;
	const float Length = FMath::Sqrt(D.Y * D.Y + D.Z * D.Z);
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FQuat Rotation(FVector::XAxisVector, FMath::Atan2(D.Z, D.Y));
	Frames->AddInstance(FTransform(Rotation, (A + B) * 0.5f, FVector(0.5f, Length + Width * 0.5f, Width) / CCPhotoFinish::CubeSize));
}

void ACCPhotoFinish::AddFrame(float X, float Y, float W, float H, float Width) const
{
	const float L = X + Width * 0.5f, R = X + W - Width * 0.5f, T = Y + Width * 0.5f, Bm = Y + H - Width * 0.5f;
	AddSegment(L, T, R, T, Width);
	AddSegment(R, T, R, Bm, Width);
	AddSegment(R, Bm, L, Bm, Width);
	AddSegment(L, Bm, L, T, Width);
}

void ACCPhotoFinish::ApplyLayout()
{
	using namespace CCPhotoFinish;
	const float W = CardWidth;
	const float H = CardHeight;
	const bool bShow = IsShowing();

	PlaceBox(CardPanel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerMarks);
	PlaceBox(MarginBand, 0.f, BandY, W, BandH, LayerBlocks);
	PlaceBox(Divider, Pad, DividerY, W - 2.f * Pad, 2.f, LayerBlocks);

	KickerText->SetWorldSize(20.f);
	FitTextWidth(KickerText, W * 0.42f);
	PlaceLabel(KickerText, Pad, KickerY, 20.f, EHTA_Left);
	TitleText->SetWorldSize(18.f);
	FitTextWidth(TitleText, W * 0.5f);
	PlaceLabel(TitleText, W - Pad, KickerY, 18.f, EHTA_Right);
	MarginText->SetWorldSize(60.f);
	FitTextWidth(MarginText, W - 2.f * Pad);
	PlaceLabel(MarginText, W * 0.5f, BandY + BandH * 0.5f, 60.f, EHTA_Center);

	Frames->ClearInstances();
	Frames->SetVisibility(bShow);
	for (int32 i = 0; i < MaxRows; ++i)
	{
		const float Y = FirstRowY + i * RowStep;
		const bool bRow = i < ShownRows.Num();
		PlaceLabel(PosTexts[i], Pad + 20.f, Y, 24.f, EHTA_Right);
		PlaceBox(CarPlates[i], Pad + 32.f, Y - PlateH * 0.5f, bRow ? PlateW : 0.f, bRow ? PlateH : 0.f, LayerBlocks);
		CarTexts[i]->SetWorldSize(22.f);
		FitTextWidth(CarTexts[i], PlateW - 8.f);
		PlaceLabel(CarTexts[i], Pad + 32.f + PlateW * 0.5f, Y, 22.f, EHTA_Center);
		DriverTexts[i]->SetWorldSize(24.f);
		FitTextWidth(DriverTexts[i], 280.f);
		PlaceLabel(DriverTexts[i], Pad + 100.f, Y, 24.f, EHTA_Left);
		GapTexts[i]->SetWorldSize(24.f);
		FitTextWidth(GapTexts[i], 100.f);
		PlaceLabel(GapTexts[i], W - Pad - 110.f, Y, 24.f, EHTA_Right);
		LedTexts[i]->SetWorldSize(18.f);
		PlaceLabel(LedTexts[i], W - Pad, Y, 18.f, EHTA_Right);
		if (bShow && bRow && i == 0 && !bRowsHeld)
		{
			AddFrame(Pad - 10.f, Y - RowStep * 0.5f + 2.f, W - 2.f * Pad + 20.f, RowStep - 4.f, 2.f);
		}
		if (bRowsHeld)
		{
			for (USceneComponent* C : { (USceneComponent*)PosTexts[i].Get(), (USceneComponent*)CarPlates[i].Get(), (USceneComponent*)CarTexts[i].Get(),
				(USceneComponent*)DriverTexts[i].Get(), (USceneComponent*)GapTexts[i].Get(), (USceneComponent*)LedTexts[i].Get() })
			{
				C->SetVisibility(false);
			}
		}
	}

	StatText->SetWorldSize(18.f);
	FitTextWidth(StatText, W - 2.f * Pad);
	PlaceLabel(StatText, Pad, StatY, 18.f, EHTA_Left);
	NoteText->SetWorldSize(18.f);
	PlaceLabel(NoteText, Pad, NoteY, 18.f, EHTA_Left);
	CreditText->SetWorldSize(15.f);
	FitTextWidth(CreditText, W - 2.f * Pad);
	PlaceLabel(CreditText, Pad, CreditY, 15.f, EHTA_Left);

	// REPLAY tag above the card's top-right corner, when Tag is set.
	const bool bTag = !ShownTag.IsEmpty();
	const float TagX = W - TagWidth;
	const float TagY = -ReplayTagHeight - ReplayTagGap;
	PlaceBox(ReplayPlate, TagX, TagY, bTag ? TagWidth : 0.f, bTag ? ReplayTagHeight : 0.f, LayerBlocks);
	if (bShow && bTag)
	{
		AddFrame(TagX, TagY, TagWidth, ReplayTagHeight, 2.f);
	}
	ReplayText->SetWorldSize(22.f);
	FitTextWidth(ReplayText, TagWidth - 30.f);
	PlaceLabel(ReplayText, TagX + TagWidth * 0.5f, TagY + ReplayTagHeight * 0.5f, 22.f, EHTA_Center);
}

void ACCPhotoFinish::SetRowsHeld(bool bHeld)
{
	if (bRowsHeld != bHeld)
	{
		bRowsHeld = bHeld;
		ApplyLayout();
	}
}
