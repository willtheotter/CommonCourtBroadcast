#include "CCLeaderTower.h"

#include "CCGraphicsSettings.h"
#include "CCPhotoFinish.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCLeaderTower, Log, All);

namespace CCLeaderTower
{
	constexpr float CubeSize = 100.f;
	constexpr float Pad = 18.f;
	constexpr float EdgeHeight = 2.f;
	constexpr float HeaderHeight = 72.f;
	constexpr float TitleY = 24.f;
	constexpr float KickerY = 54.f;
	constexpr float FirstRowY = 96.f;
	constexpr float RowStep = 36.f;   // 10 rows end at 434, above the divider (440) and the footer (458; 24 px text ends at 470 < 476)
	constexpr float FooterY = 458.f;
	constexpr float CreditY = 510.f;
	constexpr float PosRight = 44.f;
	constexpr float PlateX = 54.f;
	constexpr float PlateW = 44.f;
	constexpr float PlateH = 28.f;
	constexpr float DriverX = 110.f;
	constexpr float TagW = 96.f;
	constexpr float TagH = 30.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerMarks = 2;
	constexpr int32 LayerText = 3;

	enum EMid { MidPanel, MidEdge, MidHeader, MidDivider, MidTag, MidPlate, MidFrame, MidCount };

	bool IsCarNumber(const FString& S)
	{
		if (S.IsEmpty() || S.Len() > 3)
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
	bool IsGap(const FString& S, double& Out)
	{
		FString Whole, Frac;
		if (!S.Split(TEXT("."), &Whole, &Frac) || Whole.IsEmpty() || Frac.IsEmpty())
		{
			return false;
		}
		for (const TCHAR C : Whole + Frac)
		{
			if (!FChar::IsDigit(C))
			{
				return false;
			}
		}
		Out = FCString::Atod(*S);
		return Out > 0.0;
	}

	bool ParseCount(const FString& S, int32& Out)
	{
		if (S.IsEmpty())
		{
			Out = 0;
			return true;
		}
		for (const TCHAR C : S)
		{
			if (!FChar::IsDigit(C))
			{
				return false;
			}
		}
		Out = FCString::Atoi(*S);
		return S.Len() <= 4;
	}

	FString LapsText(int32 N)
	{
		return FString::Printf(TEXT("%d LAP%s"), N, N == 1 ? TEXT("") : TEXT("S"));
	}
}

ACCLeaderTower::ACCLeaderTower()
{
	// The placed centre is canvas y 521; 476 px tall and 27 px up: 256 to 732, clear of the lower third (740).
	LayoutOffset = FVector2D(0.f, -27.f);
	Slot = ECCSlot::Tower;
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::FromLeft;
	TransitionSeconds = 0.4f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Panel = MakeBox(TEXT("Panel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	HeaderBlock = MakeBox(TEXT("HeaderBlock"));
	Divider = MakeBox(TEXT("Divider"));
	TagPlate = MakeBox(TEXT("TagPlate"));
	Frames = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Frames"));
	Frames->SetupAttachment(Content);
	Frames->SetStaticMesh(CubeFinder.Object);
	Frames->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Frames->SetGenerateOverlapEvents(false);
	Frames->SetCastShadow(false);
	Frames->bReceivesDecals = false;
	for (int32 i = 0; i < RowsPerPage; ++i)
	{
		CarPlates.Add(MakeBox(*FString::Printf(TEXT("CarPlate%d"), i)));
		PosTexts.Add(MakeText(*FString::Printf(TEXT("Pos%d"), i)));
		CarTexts.Add(MakeText(*FString::Printf(TEXT("Car%d"), i)));
		DriverTexts.Add(MakeText(*FString::Printf(TEXT("Driver%d"), i)));
		IntervalTexts.Add(MakeText(*FString::Printf(TEXT("Interval%d"), i)));
	}
	TitleText = MakeText(TEXT("Title"));
	KickerText = MakeText(TEXT("Kicker"));
	TagText = MakeText(TEXT("Tag"));
	LeadChangesText = MakeText(TEXT("LeadChanges"));
	PageText = MakeText(TEXT("Page"));
	EmptyText = MakeText(TEXT("Empty"));
	CreditText = MakeText(TEXT("Credit"));
}

// ---------------------------------------------------------------------------
// Data

FString ACCLeaderTower::TrimNamed(const FString& In, int32 MaxLen, const TCHAR* Field) const
{
	FString Out;
	if (TrimToWord(In, MaxLen, Out))
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("%s \"%s\" is %d characters; trimmed to \"%s\" (max %d)."), Field, *In, In.Len(), *Out, MaxLen);
	}
	return Out;
}

void ACCLeaderTower::UpdateLeaderTower(const FString& Mode, const FString& Title, int32 Lap, int32 Laps, const TArray<FString>& Rows, int32 Page,
	int32 LeadChanges, const FString& Highlight, const FString& Tag, const FString& Credit)
{
	using namespace CCLeaderTower;
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("UpdateLeaderTower refused: %s; keeping the current tower."), *Why);
	};
	const FString M = Mode.TrimStartAndEnd().ToUpper();
	const bool bOrder = M == TEXT("ORDER");
	if (!bOrder && M != TEXT("LED"))
	{
		Refuse(FString::Printf(TEXT("Mode \"%s\" is not ORDER or LED"), *Mode));
		return;
	}
	const FString T = Title.TrimStartAndEnd();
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
	if (Laps < 1 || Laps > 999 || Lap < 0 || Lap > Laps)
	{
		Refuse(FString::Printf(TEXT("lap %d of %d is not 0 <= lap <= laps, 1 <= laps <= 999"), Lap, Laps));
		return;
	}
	if (LeadChanges < 0)
	{
		Refuse(FString::Printf(TEXT("LeadChanges %d is negative"), LeadChanges));
		return;
	}
	if (Rows.Num() > MaxRows)
	{
		Refuse(FString::Printf(TEXT("%d rows, more than %d"), Rows.Num(), MaxRows));
		return;
	}

	TArray<FRow> Parsed;
	TSet<FString> Cars;
	double LastGap = 0.0;
	int32 LastDown = 0, LastLed = MAX_int32, LedSum = 0;
	for (int32 i = 0; i < Rows.Num(); ++i)
	{
		TArray<FString> F;
		Rows[i].ParseIntoArray(F, TEXT("|"), false);
		for (FString& X : F) { X.TrimStartAndEndInline(); }
		const FString Where = FString::Printf(TEXT("row %d \"%s\""), i + 1, *Rows[i]);
		int32 Pos = 0, Down = 0, Led = 0;
		if (F.Num() != 6 || !ParseCount(F[0], Pos) || Pos != i + 1)
		{
			Refuse(FString::Printf(TEXT("%s is not pos|car|driver|gap|laps_down|laps_led with position %d"), *Where, i + 1));
			return;
		}
		if (!IsCarNumber(F[1]) || Cars.Contains(F[1]))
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
		if (!ParseCount(F[4], Down) || !ParseCount(F[5], Led))
		{
			Refuse(FString::Printf(TEXT("%s: laps down and laps led must be whole numbers"), *Where));
			return;
		}
		FRow Row;
		Row.Pos = Pos;
		Row.Car = F[1];
		Row.Driver = TrimNamed(F[2], MaxDriverLength, TEXT("Driver"));
		if (bOrder)
		{
			double Gap = 0.0;
			if (!F[3].IsEmpty() && !IsGap(F[3], Gap))
			{
				Refuse(FString::Printf(TEXT("%s: gap \"%s\" is not a number of seconds above 0 (digits.digits; 0 would read as a tie)"), *Where, *F[3]));
				return;
			}
			if (!F[3].IsEmpty() && Down > 0)
			{
				Refuse(FString::Printf(TEXT("%s has a gap and laps down"), *Where));
				return;
			}
			if (Pos == 1 && (!F[3].IsEmpty() || Down > 0))
			{
				Refuse(FString::Printf(TEXT("%s: the leader has no gap and no laps down"), *Where));
				return;
			}
			if ((!F[3].IsEmpty() && (Gap < LastGap || LastDown > 0)) || Down < LastDown)
			{
				Refuse(FString::Printf(TEXT("%s: gaps and laps down can't decrease down the order"), *Where));
				return;
			}
			LastGap = F[3].IsEmpty() ? LastGap : Gap;
			LastDown = Down;
			Row.Interval = Pos == 1 ? FString(TEXT("LEADER")) : Down > 0 ? TEXT("+") + LapsText(Down) : F[3].IsEmpty() ? FString() : TEXT("+") + F[3];
		}
		else
		{
			if (!F[3].IsEmpty() || Down != 0 || Led < 1 || Led > LastLed)
			{
				Refuse(FString::Printf(TEXT("%s: in LED mode a row has no gap, no laps down, and laps led >= 1, never increasing"), *Where));
				return;
			}
			LastLed = Led;
			LedSum += Led;
			Row.Interval = LapsText(Led);
		}
		Parsed.Add(Row);
	}
	if (!bOrder && LedSum > Lap)
	{
		Refuse(FString::Printf(TEXT("laps led add up to %d, more than lap %d"), LedSum, Lap));
		return;
	}
	const int32 Pages = FMath::Max(1, (Parsed.Num() + RowsPerPage - 1) / RowsPerPage);
	if (Page < 0 || Page >= Pages)
	{
		Refuse(FString::Printf(TEXT("page %d is not 0-%d"), Page, Pages - 1));
		return;
	}
	const FString H = Highlight.TrimStartAndEnd();
	if (!H.IsEmpty() && !Cars.Contains(H))
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("Highlight car \"%s\" is not in the rows; nothing outlined."), *H);
	}

	ModeValue = bOrder ? TEXT("ORDER") : TEXT("LED");
	LapValue = Lap;
	RowsValue = Parsed.Num();
	LatestTitle = TrimNamed(T, MaxTitleLength, TEXT("Title"));
	LatestLaps = Laps;
	LatestRows = MoveTemp(Parsed);
	LatestPage = Page;
	LatestLeadChanges = LeadChanges;
	LatestHighlight = H;
	LatestTag = Tag.TrimStartAndEnd().ToUpper().Left(10);
	FString C;
	if (TrimToLength(Line, MaxCreditLength, C))
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("Credit is %d characters; trimmed (max %d)."), Line.Len(), MaxCreditLength);
	}
	LatestCredit = C;

	if (bDataDelayed)
	{
		UE_LOG(LogCCLeaderTower, Log, TEXT("UpdateLeaderTower received while data is delayed: holding the shown tower until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCLeaderTower::CommitLatestToShown()
{
	// New rows: whatever flew out before is back.
	bRowsFlown = false;
	if (CurrentView != TEXT("Finish"))
	{
		CurrentView = TEXT("Rows");
		ViewAmount = 0.f;
	}
	ShownMode = ModeValue;
	ShownTitle = LatestTitle;
	ShownLap = LapValue;
	ShownLaps = LatestLaps;
	ShownAll = LatestRows;
	ShownPageIndex = LatestPage;
	ShownLeadChanges = LatestLeadChanges;
	ShownTag = LatestTag;
	ShownCredit = LatestCredit;
	ShownTotal = ShownAll.Num();
	const bool bOrder = ShownMode == TEXT("ORDER");
	ShownKicker = bOrder && ShownLap == ShownLaps ? FString(TEXT("FINAL · RUNNING ORDER"))
		: FString::Printf(TEXT("LAP %d/%d · %s"), ShownLap, ShownLaps, bOrder ? TEXT("RUNNING ORDER") : TEXT("LAPS LED"));
	ShownRows.Reset();
	ShownHighlight.Reset();
	const int32 First = ShownPageIndex * RowsPerPage;
	for (int32 i = First; i < FMath::Min(First + RowsPerPage, ShownTotal); ++i)
	{
		const FRow& R = ShownAll[i];
		ShownRows.Add(FString::Printf(TEXT("%d|%s|%s|%s"), R.Pos, *R.Car, *R.Driver.ToUpper(), *R.Interval));
		if (R.Car == LatestHighlight)
		{
			ShownHighlight = R.Car;
		}
	}
	ShownPage = ShownTotal == 0 ? FString() : FString::Printf(TEXT("%d-%d OF %d"), First + 1, FMath::Min(First + RowsPerPage, ShownTotal), ShownTotal);
	bHasShown = true;
}

// ---------------------------------------------------------------------------
// Look and layout

void ACCLeaderTower::ApplyLook()
{
	using namespace CCLeaderTower;
	const FCCPalette& Pal = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(Panel, MIDs[MidPanel], Pal.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? Pal.Delayed : Pal.Edge);
	ApplyShapeColor(HeaderBlock, MIDs[MidHeader], Pal.PanelDeep);
	ApplyShapeColor(Divider, MIDs[MidDivider], Pal.Edge);
	ApplyShapeColor(TagPlate, MIDs[MidTag], Pal.PanelDeep);
	for (UStaticMeshComponent* P : CarPlates) { ApplyShapeColor(P, MIDs[MidPlate], Pal.PanelAlt); }
	ApplyShapeColor(Frames, MIDs[MidFrame], Pal.Accent);

	for (UTextRenderComponent* X : PosTexts) { ApplyTextStyle(X, Pal.TextDim); }
	for (UTextRenderComponent* X : CarTexts) { ApplyTextStyle(X, Pal.Text); }
	for (UTextRenderComponent* X : DriverTexts) { ApplyTextStyle(X, Pal.Text); X->SetHorizSpacingAdjust(1.f); }
	for (UTextRenderComponent* X : IntervalTexts) { ApplyTextStyle(X, Pal.Text); }
	ApplyTextStyle(TitleText, Pal.Text);
	ApplyTextStyle(KickerText, bDataDelayed ? Pal.Delayed : Pal.TextDim);
	ApplyTextStyle(TagText, Pal.Text);
	ApplyTextStyle(LeadChangesText, Pal.TextDim);
	ApplyTextStyle(PageText, Pal.TextDim);
	ApplyTextStyle(EmptyText, Pal.TextDim);
	ApplyTextStyle(CreditText, Pal.TextDim);
	TitleText->SetHorizSpacingAdjust(1.5f);
	KickerText->SetHorizSpacingAdjust(1.5f);
	TagText->SetHorizSpacingAdjust(2.f);
	LeadChangesText->SetHorizSpacingAdjust(1.f);
	PageText->SetHorizSpacingAdjust(1.f);
}

void ACCLeaderTower::RefreshContent()
{
	TitleText->SetText(FText::FromString(ShownTitle.ToUpper()));
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText : ShownKicker));
	TagText->SetText(FText::FromString(ShownTag));
	for (int32 i = 0; i < RowsPerPage; ++i)
	{
		TArray<FString> F;
		if (i < ShownRows.Num())
		{
			ShownRows[i].ParseIntoArray(F, TEXT("|"), false);
		}
		const bool bRow = F.Num() == 4;
		PosTexts[i]->SetText(FText::FromString(bRow ? F[0] : FString()));
		CarTexts[i]->SetText(FText::FromString(bRow ? F[1] : FString()));
		DriverTexts[i]->SetText(FText::FromString(bRow ? F[2] : FString()));
		IntervalTexts[i]->SetText(FText::FromString(bRow ? F[3] : FString()));
	}
	LeadChangesText->SetText(FText::FromString(bHasShown ? FString::Printf(TEXT("LEAD CHANGES %d"), ShownLeadChanges) : FString()));
	PageText->SetText(FText::FromString(ShownPage));
	EmptyText->SetText(FText::FromString(bHasShown && ShownTotal == 0 ? TEXT("NO ROWS") : TEXT("")));
	// The credit is listed in the credit strip above the ticker, not on the card.
	CreditText->SetText(FText::GetEmpty());
	ApplyLook();
	ApplyLayout();
}

void ACCLeaderTower::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCLeaderTower::LayerText);
	Text->SetHorizontalAlignment(Align);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCLeaderTower::AddSegment(float X0, float Y0, float X1, float Y1, float Width) const
{
	const FVector A = ToLocal(X0, Y0, CCLeaderTower::LayerMarks);
	const FVector B = ToLocal(X1, Y1, CCLeaderTower::LayerMarks);
	const FVector D = B - A;
	const float Length = FMath::Sqrt(D.Y * D.Y + D.Z * D.Z);
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FQuat Rotation(FVector::XAxisVector, FMath::Atan2(D.Z, D.Y));
	Frames->AddInstance(FTransform(Rotation, (A + B) * 0.5f, FVector(0.5f, Length + Width * 0.5f, Width) / CCLeaderTower::CubeSize));
}

void ACCLeaderTower::AddFrame(float X, float Y, float W, float H, float Width) const
{
	const float L = X + Width * 0.5f, R = X + W - Width * 0.5f, T = Y + Width * 0.5f, Bm = Y + H - Width * 0.5f;
	AddSegment(L, T, R, T, Width);
	AddSegment(R, T, R, Bm, Width);
	AddSegment(R, Bm, L, Bm, Width);
	AddSegment(L, Bm, L, T, Width);
}

void ACCLeaderTower::ApplyLayout()
{
	using namespace CCLeaderTower;
	const float W = TowerWidth;
	const float H = TowerHeight;
	const bool bShow = IsShowing();

	PlaceBox(Panel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(HeaderBlock, 0.f, 0.f, W, HeaderHeight, LayerBlocks);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerMarks);
	PlaceBox(Divider, Pad, FooterY - 18.f, W - 2.f * Pad, 2.f, LayerBlocks);

	const bool bTag = !ShownTag.IsEmpty();
	TitleText->SetWorldSize(26.f);
	FitTextWidth(TitleText, W - 2.f * Pad - (bTag ? TagW + 10.f : 0.f));
	PlaceLabel(TitleText, Pad, TitleY, 26.f, EHTA_Left);
	KickerText->SetWorldSize(18.f);
	FitTextWidth(KickerText, W - 2.f * Pad);
	PlaceLabel(KickerText, Pad, KickerY, 18.f, EHTA_Left);

	PlaceBox(TagPlate, W - Pad - TagW, TitleY - TagH * 0.5f, bTag ? TagW : 0.f, bTag ? TagH : 0.f, LayerMarks);
	TagText->SetWorldSize(18.f);
	FitTextWidth(TagText, TagW - 12.f);
	PlaceLabel(TagText, W - Pad - TagW * 0.5f, TitleY, 18.f, EHTA_Center);

	Frames->ClearInstances();
	Frames->SetVisibility(bShow);
	if (bShow && bTag)
	{
		AddFrame(W - Pad - TagW, TitleY - TagH * 0.5f, TagW, TagH, 2.f);
	}
	const float IntervalRight = W - Pad;
	for (int32 i = 0; i < RowsPerPage; ++i)
	{
		const float Y = FirstRowY + i * RowStep;
		const bool bRow = i < ShownRows.Num();
		PlaceLabel(PosTexts[i], PosRight, Y, 20.f, EHTA_Right);
		PlaceBox(CarPlates[i], PlateX, Y - PlateH * 0.5f, bRow ? PlateW : 0.f, bRow ? PlateH : 0.f, LayerBlocks);
		CarTexts[i]->SetWorldSize(18.f);
		FitTextWidth(CarTexts[i], PlateW - 6.f);
		PlaceLabel(CarTexts[i], PlateX + PlateW * 0.5f, Y, 18.f, EHTA_Center);
		IntervalTexts[i]->SetWorldSize(18.f);
		FitTextWidth(IntervalTexts[i], 96.f);
		PlaceLabel(IntervalTexts[i], IntervalRight, Y, 18.f, EHTA_Right);
		DriverTexts[i]->SetWorldSize(19.f);
		FitTextWidth(DriverTexts[i], IntervalRight - 104.f - DriverX);
		PlaceLabel(DriverTexts[i], DriverX, Y, 19.f, EHTA_Left);
		FString RowCar;
		if (bRow)
		{
			ShownRows[i].Split(TEXT("|"), nullptr, &RowCar);
			RowCar.Split(TEXT("|"), &RowCar, nullptr);
		}
		if (bShow && bRow && !ShownHighlight.IsEmpty() && RowCar == ShownHighlight && !((bRowsFlown || CurrentView == TEXT("Finish")) && i < FlyRows))
		{
			AddFrame(6.f, Y - RowStep * 0.5f + 1.f, W - 12.f, RowStep - 2.f, 2.f);
		}
		// Rows that have flown into the photo finish card are the card's now.
		if (bRowsFlown && i < FlyRows)
		{
			for (USceneComponent* C : { (USceneComponent*)PosTexts[i].Get(), (USceneComponent*)CarPlates[i].Get(), (USceneComponent*)CarTexts[i].Get(),
				(USceneComponent*)DriverTexts[i].Get(), (USceneComponent*)IntervalTexts[i].Get() })
			{
				C->SetVisibility(false);
			}
		}
	}
	PlaceLabel(EmptyText, Pad, FirstRowY, 18.f, EHTA_Left);

	LeadChangesText->SetWorldSize(18.f);
	FitTextWidth(LeadChangesText, W - 2.f * Pad - 60.f);
	PlaceLabel(LeadChangesText, Pad, FooterY, 18.f, EHTA_Left);
	PlaceLabel(PageText, W - Pad, FooterY, 18.f, EHTA_Right);
	CreditText->SetWorldSize(15.f);
	FitTextWidth(CreditText, W - 2.f * Pad);
	PlaceLabel(CreditText, Pad, CreditY, 15.f, EHTA_Left);
}

void ACCLeaderTower::Transform(const FString& View)
{
	const FString V = View.TrimStartAndEnd();
	if (V.Equals(TEXT("Rows"), ESearchCase::IgnoreCase))
	{
		if (CurrentView == TEXT("Finish"))
		{
			UE_LOG(LogCCLeaderTower, Warning, TEXT("Transform refused: the rows are flying into the photo finish; wait for them to land."));
			return;
		}
		UE_LOG(LogCCLeaderTower, Log, TEXT("%s: Transform to Rows"), *GetName());
		CurrentView = TEXT("Rows");
		ViewAmount = 0.f;
		bRowsFlown = false;
		ApplyLayout();
		return;
	}
	if (!V.Equals(TEXT("Finish"), ESearchCase::IgnoreCase))
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("Transform refused: unknown view '%s' (Rows, Finish); keeping the current view."), *View.Left(40));
		return;
	}
	if (!IsShowing() || CurrentView != TEXT("Rows"))
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("Transform refused: Finish needs the tower on air showing its rows."));
		return;
	}
	ACCPhotoFinish* Card = nullptr;
	if (TActorIterator<ACCPhotoFinish> It(GetWorld()); It)
	{
		Card = *It;
	}
	if (!Card || Card->ShownRows.Num() == 0)
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("Transform refused: no photo finish card with rows in the level."));
		return;
	}
	// Same finish: the card's rows are the tower's first rows (position and car), so nothing changes in flight.
	const int32 N = FMath::Min(Card->ShownRows.Num(), FMath::Min(ShownRows.Num(), ACCPhotoFinish::MaxRows));
	if (N < Card->ShownRows.Num())
	{
		UE_LOG(LogCCLeaderTower, Warning, TEXT("Transform refused: the tower shows %d rows; the card has %d."), ShownRows.Num(), Card->ShownRows.Num());
		return;
	}
	for (int32 i = 0; i < N; ++i)
	{
		TArray<FString> A, B;
		ShownRows[i].ParseIntoArray(A, TEXT("|"), false);
		Card->ShownRows[i].ParseIntoArray(B, TEXT("|"), false);
		if (A.Num() < 2 || B.Num() < 2 || A[0] != B[0] || A[1] != B[1])
		{
			UE_LOG(LogCCLeaderTower, Warning, TEXT("Transform refused: row %d is %s on the tower and %s on the card (page 1 of the final order goes into the card)."),
				i + 1, *ShownRows[i].Left(40), *Card->ShownRows[i].Left(40));
			return;
		}
	}
	Card->SetRowsHeld(true);
	const bool bWasShowing = Card->bOnAir;
	if (!bWasShowing)
	{
		Card->TakeIn();
		if (!Card->bOnAir)
		{
			Card->SetRowsHeld(false);
			UE_LOG(LogCCLeaderTower, Warning, TEXT("Transform refused: the photo finish card couldn't come in (see its log)."));
			return;
		}
	}
	UE_LOG(LogCCLeaderTower, Log, TEXT("%s: Transform to Finish: %d rows fly into %s"), *GetName(), N, *Card->GetName());
	FinishCard = Card;
	FlyRows = N;
	FlyElapsed = 0.f;
	FlyDelay = bWasShowing ? 0.f : Card->TransitionSeconds;
	CurrentView = TEXT("Finish");
	ViewAmount = 0.f;
	StartAnimation();
}

bool ACCLeaderTower::TickAnimation(float DeltaSeconds)
{
	if (CurrentView != TEXT("Finish"))
	{
		return false;
	}
	ACCPhotoFinish* Card = FinishCard.Get();
	if (!Card)
	{
		CurrentView = TEXT("Rows");
		ViewAmount = 0.f;
		ApplyLayout();
		return false;
	}
	FlyElapsed += DeltaSeconds;
	const float T = FMath::Clamp((FlyElapsed - FlyDelay) / FMath::Max(TransformSeconds, 0.1f), 0.f, 1.f);
	ViewAmount = T;
	ApplyLayout();
	if (T >= 1.f)
	{
		// Landed: the card's own rows take over where the flown ones are, and the tower goes out without them.
		Card->SetRowsHeld(false);
		bRowsFlown = true;
		CurrentView = TEXT("Flown");
		ApplyLayout();
		TakeOut();
		return false;
	}
	// Eased, with each row leaving a little after the one above it.
	for (int32 i = 0; i < FlyRows; ++i)
	{
		const float Ti = FMath::Clamp((T - 0.08f * i) / (1.f - 0.08f * (FlyRows - 1)), 0.f, 1.f);
		const float E = Ti * Ti * (3.f - 2.f * Ti);
		auto Fly = [E](USceneComponent* From, const USceneComponent* To)
		{
			From->SetWorldLocation(FMath::Lerp(From->GetComponentLocation(), To->GetComponentLocation(), E));
			From->SetWorldScale3D(FMath::Lerp(From->GetComponentScale(), To->GetComponentScale(), E));
		};
		Fly(PosTexts[i], Card->PosTexts[i]);
		Fly(CarPlates[i], Card->CarPlates[i]);
		Fly(CarTexts[i], Card->CarTexts[i]);
		Fly(DriverTexts[i], Card->DriverTexts[i]);
		// Text grows from the tower's size to the card's (never below the tower's: no shrinking mid-flight).
		PosTexts[i]->SetWorldSize(FMath::Lerp(PosTexts[i]->WorldSize, Card->PosTexts[i]->WorldSize, E));
		CarTexts[i]->SetWorldSize(FMath::Lerp(CarTexts[i]->WorldSize, Card->CarTexts[i]->WorldSize, E));
		DriverTexts[i]->SetWorldSize(FMath::Lerp(DriverTexts[i]->WorldSize, Card->DriverTexts[i]->WorldSize, E));
		// The interval belongs to the tower: it goes as the row leaves.
		if (E > 0.f)
		{
			IntervalTexts[i]->SetVisibility(false);
		}
	}
	return true;
}

bool ACCLeaderTower::IsHandingOffTo(const ACCGraphicBase* Other) const
{
	return Other && CurrentView == TEXT("Finish") && FinishCard.Get() == Other;
}
