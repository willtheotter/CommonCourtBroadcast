#include "CCCreditStrip.h"

#include "CCBackdrop.h"
#include "CCGraphicsSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCCreditStrip, Log, All);

namespace CCCreditStrip
{
	constexpr float Pad = 22.f;
	const TCHAR* Sep = TEXT("   ·   ");
}

ACCCreditStrip::ACCCreditStrip()
{
	Slot = ECCSlot::CreditStrip;
	TransitionStyle = ECCTransitionStyle::Wipe;
	TransitionSeconds = 0.3f;
	bSwingIn3D = false;
	bLightSweep = false;
	StripPanel = MakeBox(TEXT("StripPanel"));
	for (int32 i = 0; i < MaxLines; ++i)
	{
		LineTexts.Add(MakeText(*FString::Printf(TEXT("CreditLine%d"), i)));
	}
}

ACCCreditStrip* ACCCreditStrip::EnsureFor(const ACCGraphicBase* Placed)
{
	UWorld* World = Placed ? Placed->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	if (TActorIterator<ACCCreditStrip> It(World); It)
	{
		return *It;
	}
	const FVector Location(CCCanvas::OriginX - (BoxX + BoxW * 0.5f), Placed->GetActorLocation().Y - Placed->RideOffset.Y,
		CCCanvas::OriginZ - (BoxY + BoxH * 0.5f));
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.Name = TEXT("CCCreditStrip_0");
	Params.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACCCreditStrip* Strip = World->SpawnActor<ACCCreditStrip>(Location, Placed->GetActorRotation(), Params);
	if (Strip)
	{
		Strip->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(Strip, &ACCCreditStrip::OnTicker));
		UE_LOG(LogCCCreditStrip, Log, TEXT("Spawned %s (transient) for the credits"), *Strip->GetName());
	}
	return Strip;
}

TArray<FString> ACCCreditStrip::Gather() const
{
	TArray<FString> Out;
	FString Notice;
	for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
	{
		const ACCGraphicBase* G = *It;
		if (G == this || !G->bOnAir || G->Slot == ECCSlot::Slate)
		{
			continue;
		}
		const ACCBackdrop* Back = Cast<ACCBackdrop>(G);
		TArray<FString> Lines;
		(Back ? (Back->bPhotoOn ? Back->ShownCredit : FString()) : G->GetOnAirCredit()).ParseIntoArrayLines(Lines);
		for (const FString& Line : Lines)
		{
			const FString C = Line.TrimStartAndEnd().ToUpper();
			if (C.IsEmpty())
			{
				continue;
			}
			if (C.Contains(TEXT("RETROSHEET")) && C.StartsWith(TEXT("THE INFORMATION USED HERE")))
			{
				Notice = C;   // Retrosheet's notice: first, on its own line
				continue;
			}
			Out.AddUnique(C);
		}
	}
	// Photo or video last, as on the slates; data first.
	Out.StableSort([](const FString& A, const FString& B) { return !A.StartsWith(TEXT("PHOTO")) && !A.StartsWith(TEXT("VIDEO")) && (B.StartsWith(TEXT("PHOTO")) || B.StartsWith(TEXT("VIDEO"))); });
	if (!Notice.IsEmpty())
	{
		Out.Insert(Notice, 0);
	}
	return Out;
}

void ACCCreditStrip::Lay(const TArray<FString>& Credits)
{
	using namespace CCCreditStrip;
	const float Room = BoxW - 2.f * Pad;
	UTextRenderComponent* Measure = LineTexts[0];
	auto Width = [&](const FString& S)
	{
		Measure->SetText(FText::FromString(S));
		Measure->SetWorldSize(TextSize);
		return TextWidth(Measure);
	};
	TArray<FString> Lines;
	TArray<FString> Left;
	FString Line;
	for (int32 i = 0; i < Credits.Num(); ++i)
	{
		const bool bNotice = i == 0 && Credits[0].StartsWith(TEXT("THE INFORMATION USED HERE"));
		const FString Try = Line.IsEmpty() ? Credits[i] : Line + Sep + Credits[i];
		if (!Line.IsEmpty() && Width(Try) > Room)
		{
			Lines.Add(Line);
			Line = Credits[i];
		}
		else
		{
			Line = Try;
		}
		if (bNotice)
		{
			Lines.Add(Line);   // the notice keeps its line to itself
			Line.Reset();
		}
	}
	if (!Line.IsEmpty())
	{
		Lines.Add(Line);
	}
	ShownLines.Reset();
	Overflow.Reset();
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		if (i < MaxLines && Width(Lines[i]) <= Room + 0.5f)
		{
			ShownLines.Add(Lines[i]);
		}
		else
		{
			Overflow += (Overflow.IsEmpty() ? TEXT("") : Sep) + Lines[i];
		}
	}
	if (!Overflow.IsEmpty())
	{
		UE_LOG(LogCCCreditStrip, Error, TEXT("Credits don't fit the strip (%d lines at %.0f px): %s"), MaxLines, TextSize, *Overflow);
	}
	ShownCredits = FString::Join(Credits, TEXT(" | "));
	// The box is centred on the actor (made for three lines); fewer keep the bottom edge on 960.
	LayoutOffset = FVector2D(0.f, (BoxH - HeightFor(ShownLines.Num())) * 0.5f);
	UpdateCanvasRect();
}

bool ACCCreditStrip::OnTicker(float)
{
	if (!IsValid(this) || !GetWorld())
	{
		return true;
	}
	const TArray<FString> Credits = Gather();
	const FString Key = FString::Join(Credits, TEXT(" | "));
	bool bSlate = false;
	for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
	{
		bSlate |= It->bOnAir && It->Slot == ECCSlot::Slate;
	}
	if (Key != ShownCredits || (Credits.IsEmpty() && !ShownLines.IsEmpty()))
	{
		Lay(Credits);
		RefreshContent();
	}
	const bool bWant = !Credits.IsEmpty() && !bSlate;
	if (bWant && !bOnAir)
	{
		TakeIn();
	}
	else if (!bWant && bOnAir)
	{
		TakeOut();
	}
	return true;
}

void ACCCreditStrip::ApplyLook()
{
	const FCCPalette& Pal = SharedPalette();
	ApplyShapeColor(StripPanel, PanelMID, Pal.Panel);
	for (int32 i = 0; i < LineTexts.Num(); ++i)
	{
		// Retrosheet's notice (always the first line when on air) in the full text colour: prominent.
		const bool bNotice = i == 0 && ShownLines.Num() > 0 && ShownLines[0].StartsWith(TEXT("THE INFORMATION USED HERE"));
		ApplyTextStyle(LineTexts[i], bNotice ? Pal.Text : Pal.TextDim);
		LineTexts[i]->SetHorizSpacingAdjust(0.f);
	}
}

void ACCCreditStrip::ApplyLayout()
{
	using namespace CCCreditStrip;
	const float H = GetGraphicSize().Y;
	PlaceBox(StripPanel, 0.f, 0.f, BoxW, H, 0);
	const int32 N = FMath::Max(1, ShownLines.Num());
	const float Top = H * 0.5f - (N - 1) * LineStep * 0.5f;
	for (int32 i = 0; i < LineTexts.Num(); ++i)
	{
		PlaceText(LineTexts[i], Pad, Top + i * LineStep, TextSize, 2);
		LineTexts[i]->SetHorizontalAlignment(EHTA_Left);
		LineTexts[i]->SetVisibility(IsShowing() && i < ShownLines.Num());
	}
}

void ACCCreditStrip::RefreshContent()
{
	for (int32 i = 0; i < LineTexts.Num(); ++i)
	{
		LineTexts[i]->SetText(FText::FromString(i < ShownLines.Num() ? ShownLines[i] : FString()));
		LineTexts[i]->SetXScale(1.f);
	}
	ApplyLook();
	ApplyLayout();
}

void ACCCreditStrip::BeginDestroy()
{
	if (Ticker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
		Ticker.Reset();
	}
	Super::BeginDestroy();
}
