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
	constexpr float KickerY = 26.f;
	constexpr float TitleY = 60.f;
	constexpr float RuleY = 84.f;
	constexpr float FirstRowY = 94.f;    // top of the first row
	constexpr float RowStep = 49.f;      // 8 rows end at 486
	constexpr float LastCreditY = 518.f;  // the credit's last line; lines above it every CreditStep
	constexpr float CreditStep = 18.f;
	constexpr float CreditGap = 6.f;      // between the last row and the credit
	constexpr float TagW = 96.f;
	constexpr float TagH = 26.f;
	constexpr float BarH = 5.f;

	constexpr int32 LayerPanel = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerText = 3;

	enum EMid { MidPanel, MidEdge, MidRule, MidTag, MidFrame, MidBar, MidCount };

	const TCHAR* NotYet = TEXT("—");
}

ACCLeftPanel::ACCLeftPanel()
{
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

int32 ACCLeftPanel::RowsFitting(int32 NumCreditLines)
{
	using namespace CCLeftPanel;
	const float CreditTop = LastCreditY - (FMath::Max(NumCreditLines, 1) - 1) * CreditStep - 9.f;
	return FMath::Clamp(FMath::FloorToInt32((CreditTop - CreditGap - FirstRowY) / RowStep), 0, MaxRows);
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
	TArray<FString> CreditLines;
	if (!SplitCredit(C, CreditLineLength, CreditLines))
	{
		Refuse(FString::Printf(TEXT("the credit doesn't fit %d lines of %d characters; credits are never cut"), MaxCreditLines, CreditLineLength));
		return;
	}
	const int32 Fit = RowsFitting(CreditLines.Num());
	if (InRows.Num() == 0 || InRows.Num() > Fit)
	{
		Refuse(FString::Printf(TEXT("%d rows; 1 to %d fit above a %d-line credit"), InRows.Num(), Fit, CreditLines.Num()));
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
		R.Value = P[1].TrimStartAndEnd();
		R.Note = P[2].TrimStartAndEnd();
		const FString B = P[3].TrimStartAndEnd();
		if (R.Label.IsEmpty())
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
	for (const FRow& R : Rows)
	{
		ShownRows.Add(FString::Printf(TEXT("%s|%s|%s"), *R.Label, R.Value.IsEmpty() ? CCLeftPanel::NotYet : *R.Value, *R.Note));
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
		const bool bPending = Rows.IsValidIndex(i) && Rows[i].Value.IsEmpty();
		ApplyTextStyle(LabelTexts[i], bPending ? Pal.TextDim : Pal.Text);
		ApplyTextStyle(ValueTexts[i], bPending ? Pal.TextDim : Pal.Text);
		ApplyTextStyle(NoteTexts[i], Pal.TextDim);
		LabelTexts[i]->SetHorizSpacingAdjust(1.f);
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
	TArray<FString> Lines;
	SplitCredit(ShownCredit, CreditLineLength, Lines);
	for (int32 i = 0; i < MaxCreditLines; ++i)
	{
		CreditTexts[i]->SetText(FText::FromString(Lines.IsValidIndex(i) ? Lines[i] : FString()));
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
	const float H = PanelHeight;
	const bool bTag = !ShownTag.IsEmpty();
	PlaceBox(Panel, 0.f, 0.f, W, H, LayerPanel);
	PlaceBox(TopEdge, 0.f, 0.f, W, EdgeHeight, LayerBlocks);

	KickerText->SetWorldSize(18.f);
	PlaceLabel(KickerText, Pad, KickerY, 18.f, EHTA_Left);
	PlaceBox(TagPlate, W - Pad - TagW, KickerY - TagH * 0.5f, bTag ? TagW : 0.f, bTag ? TagH : 0.f, LayerBlocks);
	TagText->SetWorldSize(18.f);
	PlaceLabel(TagText, W - Pad - TagW * 0.5f, KickerY, 18.f, EHTA_Center);
	TitleText->SetWorldSize(26.f);
	FitTextWidth(TitleText, W - 2.f * Pad);
	PlaceLabel(TitleText, Pad, TitleY, 26.f, EHTA_Left);
	PlaceBox(Rule, Pad, RuleY, W - 2.f * Pad, 2.f, LayerBlocks);

	bool bFramed = false;
	for (int32 i = 0; i < MaxRows; ++i)
	{
		const float Top = FirstRowY + i * RowStep;
		const bool bRow = Rows.IsValidIndex(i);
		const bool bNote = bRow && !Rows[i].Note.IsEmpty();
		// Label and value on the first line; the note under the label; the bar along the row's foot.
		LabelTexts[i]->SetWorldSize(20.f);
		FitTextWidth(LabelTexts[i], W - 2.f * Pad - 100.f);
		PlaceLabel(LabelTexts[i], Pad + 8.f, Top + (bNote ? 13.f : 22.f), 20.f, EHTA_Left);
		ValueTexts[i]->SetWorldSize(26.f);
		FitTextWidth(ValueTexts[i], 96.f);
		PlaceLabel(ValueTexts[i], W - Pad, Top + 20.f, 26.f, EHTA_Right);
		NoteTexts[i]->SetWorldSize(18.f);
		PlaceLabel(NoteTexts[i], Pad + 8.f, Top + 34.f, 18.f, EHTA_Left);
		const float Bar = bRow ? Rows[i].Bar : -1.f;
		const float BarW = Bar > 0.f ? FMath::Max(2.f, (W - 2.f * Pad - 8.f) * Bar) : 0.f;
		PlaceBox(Bars[i], Pad + 8.f, Top + RowStep - BarH - 3.f, BarW, BarW > 0.f ? BarH : 0.f, LayerBlocks);
		Bars[i]->SetVisibility(IsShowing() && BarW > 0.f);
		if (bRow && ShownLatest == i + 1)
		{
			PlaceBox(LatestFrame, Pad - 6.f, Top + 4.f, 4.f, RowStep - 8.f, LayerBlocks);
			bFramed = true;
		}
	}
	if (!bFramed)
	{
		PlaceBox(LatestFrame, 0.f, 0.f, 0.f, 0.f, LayerBlocks);
	}
	LatestFrame->SetVisibility(IsShowing() && bFramed);

	int32 NumCredit = 0;
	for (UTextRenderComponent* T : CreditTexts)
	{
		NumCredit += T->Text.IsEmpty() ? 0 : 1;
	}
	for (int32 i = 0; i < MaxCreditLines; ++i)
	{
		CreditTexts[i]->SetWorldSize(15.f);
		PlaceLabel(CreditTexts[i], Pad, LastCreditY - (NumCredit - 1 - i) * CreditStep, 15.f, EHTA_Left);
	}
}
