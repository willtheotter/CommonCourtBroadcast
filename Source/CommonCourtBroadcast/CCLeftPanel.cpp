#include "CCLeftPanel.h"

#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCLeftPanel, Log, All);

namespace CCLeftPanel
{
	constexpr float Pad = 20.f;
	constexpr float EdgeHeight = 3.f;
	// Every letter 24 px or more (house minimum): kicker and tag 24, title 30, labels 26, values 30, notes 24.
	constexpr float KickerY = 24.f;
	constexpr float TitleY = 58.f;
	constexpr float RuleY = 80.f;
	constexpr float FirstRowY = 86.f;    // top of the first row
	constexpr float RowStep = 54.f;      // a two-line row (label, note under it); 7 of them end at 464
	constexpr float LineRowStep = 44.f;  // a one-line row (no note, or a table row)
	constexpr float BottomPad = 6.f;
	constexpr float TagW = 112.f;
	constexpr float TagH = 32.f;
	constexpr float BarH = 4.f;
	constexpr float KickerSize = 24.f, TitleSize = 30.f, LabelSize = 26.f, ValueSize = 30.f, NoteSize = 24.f, CellSize = 24.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerText = 3;

	enum EMid { MidPanel, MidEdge, MidRule, MidTag, MidFrame, MidBar, MidCount };

	const TCHAR* NotYet = TEXT("—");
}

ACCLeftPanel::ACCLeftPanel()
{
	// The placed centre is canvas y 521; 476 px tall and 27 px up: 256 to 732, clear of the lower third (740).
	// Shorter content keeps the top on 256 (CommitLatestToShown).
	LayoutOffset = FVector2D(0.f, -27.f);
	Slot = ECCSlot::Tower;   // the left side: shared with the leader tower, so only one of them is ever on air
	TransitionStyle = ECCTransitionStyle::WipeAndSlide;
	TransitionDirection = ECCTransitionDirection::FromLeft;
	TransitionSeconds = 0.5f;

	Panel = MakeBox(TEXT("Panel"));
	TopEdge = MakeBox(TEXT("TopEdge"));
	Rule = MakeBox(TEXT("Rule"));
	TagPlate = MakeBox(TEXT("TagPlate"));
	LatestFrame = MakeBox(TEXT("LatestFrame"));
	TagText = MakeText(TEXT("Tag"));
	KickerText = MakeText(TEXT("Kicker"));
	TitleText = MakeText(TEXT("Title"));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		LabelTexts.Add(MakeText(*FString::Printf(TEXT("Label%d"), i)));
		ValueTexts.Add(MakeText(*FString::Printf(TEXT("Value%d"), i)));
		NoteTexts.Add(MakeText(*FString::Printf(TEXT("Note%d"), i)));
		Bars.Add(MakeBox(*FString::Printf(TEXT("Bar%d"), i)));
	}
	for (int32 i = 0; i < MaxTableRows * MaxCells; ++i)
	{
		CellTexts.Add(MakeText(*FString::Printf(TEXT("Cell%d_%d"), i / MaxCells, i % MaxCells)));
	}
	for (int32 i = 0; i < MaxCreditLines; ++i)
	{
		CreditTexts.Add(MakeText(*FString::Printf(TEXT("Credit%d"), i + 1)));
	}
}

bool ACCLeftPanel::SplitCredit(const FString& Credit, int32 LineLen, TArray<FString>& Lines)
{
	Lines.Reset();
	TArray<FString> Words;
	Credit.ParseIntoArrayWS(Words);
	FString Line;
	for (const FString& Word : Words)
	{
		if (Word.Len() > LineLen)
		{
			return false;
		}
		if (Line.IsEmpty())
		{
			Line = Word;
		}
		else if (Line.Len() + 1 + Word.Len() <= LineLen)
		{
			Line += TEXT(" ") + Word;
		}
		else
		{
			Lines.Add(Line);
			Line = Word;
		}
	}
	if (!Line.IsEmpty())
	{
		Lines.Add(Line);
	}
	return Lines.Num() <= MaxCreditLines;
}

float ACCLeftPanel::RowHeight(const FRow& R)
{
	if ((R.IsTable() || R.Note.IsEmpty()) && R.Bar < 0.f)
	{
		return CCLeftPanel::LineRowStep;
	}
	return CCLeftPanel::RowStep + (R.Bar >= 0.f && !R.Note.IsEmpty() ? 6.f : 0.f);   // a bar sits under the note
}

void ACCLeftPanel::UpdateLeftPanel(const FString& Kicker, const FString& Title, const TArray<FString>& InRows, int32 Latest,
	const FString& Tag, const FString& Credit)
{
	auto Refuse = [](const FString& Why)
	{
		UE_LOG(LogCCLeftPanel, Warning, TEXT("UpdateLeftPanel refused: %s; keeping the current panel."), *Why);
	};
	const FString T = Title.TrimStartAndEnd();
	const FString C = Credit.TrimStartAndEnd();
	if (T.IsEmpty())
	{
		Refuse(TEXT("Title is empty"));
		return;
	}
	if (C.IsEmpty())
	{
		Refuse(TEXT("Credit is empty (the data's credit is always on air with it)"));
		return;
	}
	// No rows is allowed: a panel whose rows arrive as they happen (Game 7's key moments) starts with its header.
	if (InRows.Num() > MaxRows)
	{
		Refuse(FString::Printf(TEXT("%d rows; 0 to %d"), InRows.Num(), MaxRows));
		return;
	}
	if (Latest < 0 || Latest > InRows.Num())
	{
		Refuse(FString::Printf(TEXT("Latest %d is outside 0..%d"), Latest, InRows.Num()));
		return;
	}
	TArray<FRow> Parsed;
	for (int32 i = 0; i < InRows.Num(); ++i)
	{
		TArray<FString> P;
		InRows[i].ParseIntoArray(P, TEXT("|"), false);
		while (P.Num() < 4)
		{
			P.Add(FString());
		}
		FRow R;
		R.Label = P[0].TrimStartAndEnd().ToUpper();
		R.Value = P[1].TrimStartAndEnd().ToUpper();
		R.Note = P[2].TrimStartAndEnd().ToUpper();
		const FString B = P[3].TrimStartAndEnd();
		if (R.Label.StartsWith(TEXT("=")))
		{
			R.bHeading = true;
			R.Label = R.Label.Mid(1).TrimStartAndEnd();
		}
		if (R.Note.StartsWith(TEXT("=")))
		{
			R.Note.Mid(1).ParseIntoArrayWS(R.Cells);
			R.Note.Reset();
			if (R.Cells.Num() == 0 || R.Cells.Num() > MaxCells)
			{
				Refuse(FString::Printf(TEXT("row %d has %d cells (1 to %d)"), i + 1, R.Cells.Num(), MaxCells));
				return;
			}
			for (FString& Cell : R.Cells)
			{
				Cell = Cell.Left(3);
			}
		}
		if (R.Label.IsEmpty() && !R.bHeading)
		{
			Refuse(FString::Printf(TEXT("row %d has no label"), i + 1));
			return;
		}
		if (!B.IsEmpty())
		{
			if (!B.IsNumeric() || FCString::Atof(*B) < 0.f || FCString::Atof(*B) > 1.f)
			{
				Refuse(FString::Printf(TEXT("row %d bar '%s' isn't a number 0-1"), i + 1, *B.Left(12)));
				return;
			}
			R.Bar = FCString::Atof(*B);
		}
		FString Cut;
		if (TrimToWord(R.Label, 22, Cut))
		{
			UE_LOG(LogCCLeftPanel, Warning, TEXT("Row %d label \"%s\" trimmed to \"%s\"."), i + 1, *R.Label, *Cut);
			R.Label = Cut;
		}
		if (TrimToWord(R.Note, 34, Cut))
		{
			UE_LOG(LogCCLeftPanel, Warning, TEXT("Row %d note \"%s\" trimmed to \"%s\"."), i + 1, *R.Note, *Cut);
			R.Note = Cut;
		}
		R.Value = R.Value.Left(10);
		Parsed.Add(R);
	}
	{
		float Height = CCLeftPanel::FirstRowY + CCLeftPanel::BottomPad;
		int32 Tables = 0;
		for (const FRow& R : Parsed)
		{
			Height += RowHeight(R);
			Tables += R.IsTable() ? 1 : 0;
		}
		if (Height > PanelHeight || Tables > MaxTableRows)
		{
			Refuse(FString::Printf(TEXT("%d rows (%d table rows, %d at most) need %.0f px; the panel is %.0f"), Parsed.Num(), Tables, MaxTableRows, Height, PanelHeight));
			return;
		}
	}
	FString TitleOut;
	if (TrimToWord(T.ToUpper(), 30, TitleOut))
	{
		UE_LOG(LogCCLeftPanel, Warning, TEXT("Title \"%s\" trimmed to \"%s\"."), *T, *TitleOut);
	}
	LatestKicker = Kicker.TrimStartAndEnd().ToUpper().Left(24);
	LatestTitle = TitleOut;
	LatestRows = MoveTemp(Parsed);
	LatestLatest = Latest;
	LatestTag = Tag.TrimStartAndEnd().ToUpper().Left(8);
	LatestCredit = C;
	if (bDataDelayed)
	{
		UE_LOG(LogCCLeftPanel, Log, TEXT("UpdateLeftPanel received while data is delayed: holding the shown panel until SetDataDelayed(false)."));
	}
	else
	{
		CommitLatestToShown();
	}
	RefreshContent();
}

void ACCLeftPanel::CommitLatestToShown()
{
	ShownKicker = LatestKicker;
	ShownTitle = LatestTitle;
	Rows = LatestRows;
	ShownLatest = LatestLatest;
	ShownTag = LatestTag;
	ShownCredit = LatestCredit;
	ShownRows.Reset();
	// Shrink to the content: the heading, every row, the bottom pad. The top edge stays on canvas y 256 (the
	// actor's centre is 521 for the full 476: offset = height / 2 - 265).
	float Height = CCLeftPanel::FirstRowY + CCLeftPanel::BottomPad;
	for (const FRow& R : Rows)
	{
		Height += RowHeight(R);
	}
	ShownHeight = FMath::Min(Height, PanelHeight);
	LayoutOffset = FVector2D(0.f, ShownHeight * 0.5f - (PanelHeight * 0.5f + 27.f));
	UpdateCanvasRect();
	for (const FRow& R : Rows)
	{
		ShownRows.Add(FString::Printf(TEXT("%s%s|%s|%s"), R.bHeading ? TEXT("=") : TEXT(""), *R.Label, R.Value.IsEmpty() ? CCLeftPanel::NotYet : *R.Value,
			R.IsTable() ? *(TEXT("=") + FString::Join(R.Cells, TEXT(" "))) : *R.Note));
	}
	bHasShown = true;
}

void ACCLeftPanel::ApplyLook()
{
	using namespace CCLeftPanel;
	const FCCPalette& Pal = Palette();
	MIDs.SetNum(MidCount);
	ApplyShapeColor(Panel, MIDs[MidPanel], Pal.Panel);
	ApplyShapeColor(TopEdge, MIDs[MidEdge], bDataDelayed ? Pal.Delayed : Pal.Accent);
	ApplyShapeColor(Rule, MIDs[MidRule], Pal.Edge);
	ApplyShapeColor(TagPlate, MIDs[MidTag], Pal.PanelDeep);
	ApplyShapeColor(LatestFrame, MIDs[MidFrame], Pal.Accent);
	for (UStaticMeshComponent* B : Bars)
	{
		ApplyShapeColor(B, MIDs[MidBar], Pal.Accent);
	}
	ApplyTextStyle(TagText, Pal.Text);
	ApplyTextStyle(KickerText, bDataDelayed ? Pal.Delayed : Pal.AccentInk);
	ApplyTextStyle(TitleText, Pal.Text);
	for (int32 i = 0; i < MaxRows; ++i)
	{
		const bool bDim = Rows.IsValidIndex(i) && (Rows[i].Value.IsEmpty() || Rows[i].bHeading);
		ApplyTextStyle(LabelTexts[i], bDim ? Pal.TextDim : Pal.Text);
		ApplyTextStyle(ValueTexts[i], bDim ? Pal.TextDim : Pal.Text);
		ApplyTextStyle(NoteTexts[i], Pal.TextDim);
		LabelTexts[i]->SetHorizSpacingAdjust(1.f);
	}
	{
		int32 T = 0;
		for (const FRow& R : Rows)
		{
			if (R.IsTable() && T < MaxTableRows)
			{
				for (int32 c = 0; c < MaxCells; ++c)
				{
					ApplyTextStyle(CellTexts[T * MaxCells + c], R.bHeading ? Pal.TextDim : Pal.Text);
				}
				++T;
			}
		}
	}
	for (UTextRenderComponent* T : CreditTexts)
	{
		ApplyTextStyle(T, Pal.TextDim);
	}
	TagText->SetHorizSpacingAdjust(2.f);
	KickerText->SetHorizSpacingAdjust(2.f);
	TitleText->SetHorizSpacingAdjust(1.f);
}

void ACCLeftPanel::RefreshContent()
{
	TagText->SetText(FText::FromString(ShownTag));
	KickerText->SetText(FText::FromString(bDataDelayed ? DelayedText : ShownKicker));
	TitleText->SetText(FText::FromString(ShownTitle));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		const bool bRow = Rows.IsValidIndex(i);
		LabelTexts[i]->SetText(FText::FromString(bRow ? Rows[i].Label : FString()));
		// A row that hasn't happened yet shows only its dim label: no value text (the read-back says "—").
		ValueTexts[i]->SetText(FText::FromString(bRow ? Rows[i].Value : FString()));
		NoteTexts[i]->SetText(FText::FromString(bRow ? Rows[i].Note : FString()));
	}
	{
		int32 T = 0;
		for (const FRow& R : Rows)
		{
			if (R.IsTable() && T < MaxTableRows)
			{
				for (int32 c = 0; c < MaxCells; ++c)
				{
					CellTexts[T * MaxCells + c]->SetText(FText::FromString(R.Cells.IsValidIndex(c) ? R.Cells[c] : FString()));
				}
				++T;
			}
		}
		for (; T < MaxTableRows; ++T)
		{
			for (int32 c = 0; c < MaxCells; ++c)
			{
				CellTexts[T * MaxCells + c]->SetText(FText::GetEmpty());
			}
		}
	}
	for (int32 i = 0; i < MaxCreditLines; ++i)
	{
		CreditTexts[i]->SetText(FText::GetEmpty());   // listed in the credit strip above the ticker
	}
	ApplyLook();
	ApplyLayout();
}

void ACCLeftPanel::PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size, EHorizTextAligment Align) const
{
	PlaceText(Text, X, Y, Size, CCLeftPanel::LayerText);
	Text->SetHorizontalAlignment(Align);
	Text->SetVisibility(IsShowing() && !Text->Text.IsEmpty());
}

void ACCLeftPanel::ApplyLayout()
{
	using namespace CCLeftPanel;
	const float W = PanelWidth;
	const float H = ShownHeight;
	const bool bTag = !ShownTag.IsEmpty();
	PlaceBox(Panel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);

	PlaceBox(TagPlate, W - Pad - TagW, KickerY - TagH * 0.5f, bTag ? TagW : 0.f, bTag ? TagH : 0.f, LayerBlocks);
	TagText->SetWorldSize(KickerSize);
	FitTextWidth(TagText, TagW - 12.f);
	PlaceLabel(TagText, W - Pad - TagW * 0.5f, KickerY, KickerSize, EHTA_Center);
	KickerText->SetWorldSize(KickerSize);
	FitTextWidth(KickerText, W - 2.f * Pad - (bTag ? TagW + 10.f : 0.f));
	PlaceLabel(KickerText, Pad, KickerY, KickerSize, EHTA_Left);
	TitleText->SetWorldSize(TitleSize);
	FitTextWidth(TitleText, W - 2.f * Pad);
	PlaceLabel(TitleText, Pad, TitleY, TitleSize, EHTA_Left);
	PlaceBox(Rule, Pad, RuleY, W - 2.f * Pad, 2.f, LayerBlocks);

	// Table rows (a line score): label, then the cells in equal columns, the value last, all on one line.
	const float LabelX = Pad + 8.f;
	const float CellsX0 = LabelX + 66.f;
	const float CellsX1 = W - Pad - 46.f;

	bool bFramed = false;
	float Top = FirstRowY;
	int32 Table = 0;
	for (int32 i = 0; i < MaxRows; ++i)
	{
		const bool bRow = Rows.IsValidIndex(i);
		const FRow* R = bRow ? &Rows[i] : nullptr;
		const bool bNote = R && !R->Note.IsEmpty();
		const bool bIsTable = R && R->IsTable();
		const float RowH = R ? RowHeight(*R) : LineRowStep;
		const float LineY = Top + (bNote ? 17.f : RowH * 0.5f);

		LabelTexts[i]->SetWorldSize(LabelSize);
		FitTextWidth(LabelTexts[i], bIsTable ? CellsX0 - LabelX - 8.f : W - 2.f * Pad - 150.f);
		PlaceLabel(LabelTexts[i], LabelX, LineY, LabelSize, EHTA_Left);
		ValueTexts[i]->SetWorldSize(ValueSize);
		FitTextWidth(ValueTexts[i], bIsTable ? W - Pad - CellsX1 - 6.f : 140.f);
		PlaceLabel(ValueTexts[i], W - Pad, bNote ? Top + 22.f : LineY, (R && R->bHeading) ? CellSize : ValueSize, EHTA_Right);
		NoteTexts[i]->SetWorldSize(NoteSize);
		FitTextWidth(NoteTexts[i], W - 2.f * Pad - 8.f);
		PlaceLabel(NoteTexts[i], LabelX, Top + 41.f, NoteSize, EHTA_Left);
		if (bIsTable && Table < MaxTableRows)
		{
			const int32 N = R->Cells.Num();
			const float Step = (CellsX1 - CellsX0) / FMath::Max(N, 1);
			for (int32 c = 0; c < MaxCells; ++c)
			{
				UTextRenderComponent* Cell = CellTexts[Table * MaxCells + c];
				Cell->SetWorldSize(CellSize);
				FitTextWidth(Cell, Step - 2.f);
				PlaceLabel(Cell, CellsX0 + Step * (c + 0.5f), LineY, CellSize, EHTA_Center);
			}
			++Table;
		}

		const float Bar = R ? R->Bar : -1.f;
		const float BarW = Bar > 0.f ? FMath::Max(2.f, (W - 2.f * Pad - 8.f) * Bar) : 0.f;
		PlaceBox(Bars[i], LabelX, Top + RowH - BarH - 1.f, BarW, BarW > 0.f ? BarH : 0.f, LayerBlocks);
		Bars[i]->SetVisibility(IsShowing() && BarW > 0.f);
		if (R && ShownLatest == i + 1 && !R->bHeading)
		{
			PlaceBox(LatestFrame, Pad - 6.f, Top + 4.f, 4.f, RowH - 8.f, LayerBlocks);
			bFramed = true;
		}
		Top += R ? RowH : 0.f;
	}
	for (; Table < MaxTableRows; ++Table)
	{
		for (int32 c = 0; c < MaxCells; ++c)
		{
			CellTexts[Table * MaxCells + c]->SetVisibility(false);
		}
	}
	if (!bFramed)
	{
		PlaceBox(LatestFrame, 0.f, 0.f, 0.f, 0.f, LayerBlocks);
	}
	LatestFrame->SetVisibility(IsShowing() && bFramed);

	// The credit is listed in the credit strip above the ticker, not drawn here.
	for (UTextRenderComponent* T : CreditTexts)
	{
		T->SetVisibility(false);
	}
}
