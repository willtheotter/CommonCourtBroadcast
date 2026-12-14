#include "CCGraphicBase.h"

#include "CCCreditStrip.h"
#include "CCGraphicsSettings.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY(LogCCGraphics);

namespace CCGraphic
{
	// Engine basic cube: 100 x 100 x 100 units, pivot at its centre.
	constexpr float CubeSize = 100.f;

	// Never scale to exactly zero (degenerate transforms); the content is hidden at zero anyway.
	constexpr float MinScale = 0.001f;

	/** Color darkened toward black (in linear light) by Amount (1 = unchanged). */
	FColor Shade(const FColor& Color, float Amount)
	{
		const FLinearColor Dark = FLinearColor::FromSRGBColor(Color) * Amount;
		return FLinearColor(Dark.R, Dark.G, Dark.B, 1.f).ToFColorSRGB();
	}
}

ACCGraphicBase::ACCGraphicBase()
{
	// Transitions run on the core ticker, which also runs in the editor world (no actor tick needed).
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FallbackFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> UnlitTextFinder(TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));

	CubeMesh = CubeFinder.Object;
	FallbackShapeMaterial = FallbackFinder.Object;
	TextMaterial = UnlitTextFinder.Object;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Content = CreateDefaultSubobject<USceneComponent>(TEXT("Content"));
	Content->SetupAttachment(Root);
}

UStaticMeshComponent* ACCGraphicBase::MakeBox(const TCHAR* Name)
{
	UStaticMeshComponent* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Box->SetupAttachment(Content);
	Box->SetStaticMesh(CubeMesh);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCastShadow(false);
	Box->bReceivesDecals = false;
	return Box;
}

UTextRenderComponent* ACCGraphicBase::MakeText(const TCHAR* Name)
{
	UTextRenderComponent* Text = CreateDefaultSubobject<UTextRenderComponent>(Name);
	Text->SetupAttachment(Content);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);
	return Text;
}

void ACCGraphicBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (!bHasShown)
	{
		CommitLatestToShown();
		bHasShown = true;
	}

	RefreshGraphic();
	if (!AuditTicker.IsValid())
	{
		AuditTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCGraphicBase::OnAuditTicker), 0.25f);
	}
}

bool ACCGraphicBase::OnAuditTicker(float)
{
	if (!IsValid(this) || !Content || !bOnAir || !IsShowing() || TransitionTicker.IsValid())
	{
		AuditLastSignature = 0;
		return true;
	}
	TArray<UTextRenderComponent*> Texts;
	GetComponents(Texts);
	uint32 Sig = 17;
	for (const UTextRenderComponent* T : Texts)
	{
		if (T->IsVisible() && !T->bHiddenInGame)
		{
			const FVector L = T->GetRelativeLocation();
			Sig = HashCombine(Sig, HashCombine(GetTypeHash(T->Text.ToString()), HashCombine(GetTypeHash(FMath::RoundToInt(L.Y)),
				HashCombine(GetTypeHash(FMath::RoundToInt(L.Z)), GetTypeHash(FMath::RoundToInt(T->WorldSize))))));
		}
	}
	if (Sig != AuditLastSignature)
	{
		AuditLastSignature = Sig;   // still changing: wait for it to settle
		return true;
	}
	if (Sig == AuditDoneSignature)
	{
		return true;
	}
	AuditDoneSignature = Sig;
	const FBox2D Box = GetLayoutBounds();
	const FVector2D Size = GetGraphicSize();
	const FTransform Frame = Content->GetComponentTransform();
	for (const UTextRenderComponent* T : Texts)
	{
		const FString S = T->Text.ToString().TrimStartAndEnd();
		if (!T->IsVisible() || T->bHiddenInGame || S.IsEmpty() || MayOverhang(T))
		{
			continue;
		}
		// Its bounds in the graphic's own px (as ToLocal places parts: origin top-left, y down).
		const FBox B = T->Bounds.GetBox();
		FBox2D Px(ForceInit);
		for (int32 C = 0; C < 8; ++C)
		{
			const FVector L = Frame.InverseTransformPosition(FVector(C & 1 ? B.Max.X : B.Min.X, C & 2 ? B.Max.Y : B.Min.Y, C & 4 ? B.Max.Z : B.Min.Z));
			Px += FVector2D(Size.X * 0.5f - L.Y - LayoutOffset.X, Size.Y * 0.5f - L.Z - LayoutOffset.Y);
		}
		const float Left = Box.Min.X - Px.Min.X, Top = Box.Min.Y - Px.Min.Y, Right = Px.Max.X - Box.Max.X, Bottom = Px.Max.Y - Box.Max.Y;
		if (FMath::Max(FMath::Max(Left, Top), FMath::Max(Right, Bottom)) > 1.f)
		{
			const FString Line = FString::Printf(TEXT("TEXTFIT|%s|%s|%s|%.0f/%.0f/%.0f/%.0f"), *GetName(), *T->GetName(), *S.Left(80),
				FMath::Max(0.f, Left), FMath::Max(0.f, Top), FMath::Max(0.f, Right), FMath::Max(0.f, Bottom));
			if (!AuditReported.Contains(Line))
			{
				AuditReported.Add(Line);
				UE_LOG(LogCCGraphics, Warning, TEXT("%s"), *Line);
			}
		}
	}
	return true;
}

void ACCGraphicBase::BeginDestroy()
{
	if (AuditTicker.IsValid())
	{
		FTSTicker::RemoveTicker(AuditTicker);
		AuditTicker.Reset();
	}
	if (TransitionTicker.IsValid())
	{
		FTSTicker::RemoveTicker(TransitionTicker);
		TransitionTicker.Reset();
	}
	if (AnimationTicker.IsValid())
	{
		FTSTicker::RemoveTicker(AnimationTicker);
		AnimationTicker.Reset();
	}
	if (SweepTicker.IsValid())
	{
		FTSTicker::RemoveTicker(SweepTicker);
		SweepTicker.Reset();
	}
	if (RollTicker.IsValid())
	{
		FTSTicker::RemoveTicker(RollTicker);
		RollTicker.Reset();
	}
	Super::BeginDestroy();
}

void ACCGraphicBase::RefreshGraphic()
{
	if (!Content)
	{
		return;
	}

	// Outside a transition, what is drawn follows bOnAir (so ticking it in Details cuts on or off).
	if (!TransitionTicker.IsValid())
	{
		Progress = TargetProgress = bOnAir ? 1.f : 0.f;
	}

	AttachPartsToContent();
	ResolveLook();
	ApplyLook();
	ApplyLayout();
	UpdateCanvasRect();
	RefreshContent();
	ApplyTransition();
}

void ACCGraphicBase::AttachPartsToContent()
{
	// A part on the root (or on nothing) neither moves with the transition nor hides with Content: an actor
	// placed before Content existed keeps that attachment from the level file, whatever the constructor says.
	TInlineComponentArray<USceneComponent*> Parts(this);
	for (USceneComponent* Part : Parts)
	{
		if (!Part || Part == Root || Part == Content || Part->ComponentHasTag(CCOwnVisibilityTag))
		{
			continue;
		}
		USceneComponent* Parent = Part->GetAttachParent();
		if (Parent == nullptr || Parent == Root)
		{
			UE_LOG(LogCCGraphics, Warning, TEXT("%s: %s was attached to %s, not Content; re-attached (save the level to keep it)."),
				*GetName(), *Part->GetName(), Parent ? *Parent->GetName() : TEXT("nothing"));
			Part->AttachToComponent(Content, FAttachmentTransformRules::KeepRelativeTransform);
		}
	}
}

void ACCGraphicBase::HideAllParts()
{
	TInlineComponentArray<UPrimitiveComponent*> Parts(this);
	for (UPrimitiveComponent* Part : Parts)
	{
		if (Part && Part->IsVisible() && !Part->ComponentHasTag(CCOwnVisibilityTag))
		{
			Part->SetVisibility(false);
		}
	}
}

// ---------------------------------------------------------------------------
// Data

void ACCGraphicBase::SetDataDelayed(bool bDelayed)
{
	bDataDelayed = bDelayed;

	if (!bDataDelayed)
	{
		// Show the latest values that arrived during the hold.
		CommitLatestToShown();
		bHasShown = true;
	}

	UE_LOG(LogCCGraphics, Log, TEXT("%s: SetDataDelayed(%s)"), *GetName(), bDataDelayed ? TEXT("true") : TEXT("false"));
	RefreshContent();
}

bool ACCGraphicBase::TrimToLength(const FString& In, int32 MaxLen, FString& Out)
{
	MaxLen = FMath::Max(1, MaxLen);
	if (In.Len() <= MaxLen)
	{
		Out = In;
		return false;
	}
	Out = In.Left(MaxLen);
	return true;
}

bool ACCGraphicBase::TrimToWord(const FString& In, int32 MaxLen, FString& Out)
{
	MaxLen = FMath::Max(1, MaxLen);
	if (In.Len() <= MaxLen)
	{
		Out = In;
		return false;
	}
	FString Cut = In.Left(MaxLen);
	if (!FChar::IsWhitespace(In[MaxLen]))
	{
		// The cut falls inside a word: go back to the last space, if there is one.
		int32 Space = INDEX_NONE;
		for (int32 i = Cut.Len() - 1; i > 0; --i)
		{
			if (FChar::IsWhitespace(Cut[i]))
			{
				Space = i;
				break;
			}
		}
		if (Space != INDEX_NONE)
		{
			Cut = Cut.Left(Space);
		}
	}
	Cut.TrimEndInline();
	Out = Cut.IsEmpty() ? In.Left(MaxLen) : Cut;
	return true;
}

// ---------------------------------------------------------------------------
// Transitions

const TCHAR* ACCGraphicBase::SlotName(ECCSlot InSlot)
{
	switch (InSlot)
	{
	case ECCSlot::Bug: return TEXT("bug");
	case ECCSlot::LowerThird: return TEXT("lower-third");
	case ECCSlot::Card: return TEXT("card");
	case ECCSlot::Ticker: return TEXT("ticker");
	case ECCSlot::Tower: return TEXT("left");
	case ECCSlot::Slate: return TEXT("slate");
	case ECCSlot::Backdrop: return TEXT("backdrop");
	case ECCSlot::CreditStrip: return TEXT("credit-strip");
	}
	return TEXT("?");
}

FBox2D ACCGraphicBase::GetCanvasRect() const
{
	// Uses the actor's own transform (not Content, which the transition moves), so it is where the
	// graphic sits when fully on air.
	const FBox2D Bounds = GetLayoutBounds();
	const FTransform& Xf = GetActorTransform();
	FBox2D Rect(ForceInit);
	for (const FVector2D Corner : { Bounds.Min, FVector2D(Bounds.Max.X, Bounds.Min.Y), Bounds.Max, FVector2D(Bounds.Min.X, Bounds.Max.Y) })
	{
		const FVector World = Xf.TransformPosition(ToLocal(Corner.X, Corner.Y, 0)) - RideOffset;
		Rect += FVector2D(CCCanvas::OriginX - World.X, CCCanvas::OriginZ - World.Z);
	}
	return Rect;
}

void ACCGraphicBase::UpdateCanvasRect()
{
	const FBox2D Rect = GetCanvasRect();
	const FVector2D Size = Rect.GetSize();
	CanvasRect = FString::Printf(TEXT("%.0f,%.0f,%.0f,%.0f"), Rect.Min.X, Rect.Min.Y, Size.X, Size.Y);
	// Half a pixel of slack for float rounding.
	bInTitleSafe = Rect.Min.X >= CCCanvas::SafeX - 0.5f && Rect.Min.Y >= CCCanvas::SafeY - 0.5f
		&& Rect.Max.X <= CCCanvas::Width - CCCanvas::SafeX + 0.5f && Rect.Max.Y <= CCCanvas::Height - CCCanvas::SafeY + 0.5f;
	// The graphic faces its local +X; the camera looks along +Y, so +X must point at -Y (Rotation Z -90).
	bFacesCamera = GetActorForwardVector().Y < -0.99f;
}

void ACCGraphicBase::SetCredit(const FString& Credit)
{
	const FString C = Credit.TrimStartAndEnd();
	TArray<FString> Lines;
	C.ParseIntoArrayLines(Lines);
	for (const FString& L : Lines)
	{
		if (L.TrimStartAndEnd().Len() > 200)
		{
			UE_LOG(LogCCGraphics, Warning, TEXT("%s: SetCredit refused: a credit of %d characters (max 200); credits are never cut."), *GetName(), L.Len());
			return;
		}
	}
	if (Lines.Num() > 3)
	{
		UE_LOG(LogCCGraphics, Warning, TEXT("%s: SetCredit refused: %d credits (max 3)."), *GetName(), Lines.Num());
		return;
	}
	DataCredit = C;
	UE_LOG(LogCCGraphics, Log, TEXT("%s: SetCredit(\"%s\")"), *GetName(), *C);
}

FString ACCGraphicBase::GetOnAirCredit() const
{
	if (!DataCredit.IsEmpty())
	{
		return DataCredit;
	}
	// The credit a graphic's own update carried (left panel, pass chart, pitch card, ticker crawl, backdrop, ...).
	if (const FStrProperty* Prop = FindFProperty<FStrProperty>(GetClass(), TEXT("ShownCredit")))
	{
		return Prop->GetPropertyValue_InContainer(this).TrimStartAndEnd();
	}
	return FString();
}

void ACCGraphicBase::TakeIn()
{
	UE_LOG(LogCCGraphics, Log, TEXT("%s: TakeIn"), *GetName());
	UpdateCanvasRect();
	const FBox2D Mine = GetCanvasRect();
	if (!bFacesCamera)
	{
		LastTakeIn = TEXT("refused: faces away from the camera");
		UE_LOG(LogCCGraphics, Error, TEXT("%s: TakeIn refused: it faces away from the camera (Rotation %s); set Details > Transform > Rotation Z to -90 and save the level."),
			*GetName(), *GetActorRotation().ToCompactString());
		return;
	}

	// One graphic per slot; never two on air on top of each other.
	TArray<ACCGraphicBase*> SameSlot;
	TArray<ACCGraphicBase*> StillLeaving;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ACCGraphicBase> It(World); It; ++It)
		{
			ACCGraphicBase* Other = *It;
			if (Other == this || !IsValid(Other))
			{
				continue;
			}
			if (!Other->bOnAir)
			{
				// Taken out a moment ago and still animating out in this spot: it would draw under this one.
				if (Other->Slot == Slot && Other->IsShowing())
				{
					StillLeaving.Add(Other);
				}
				continue;
			}
			if (Other->Slot == Slot)
			{
				SameSlot.Add(Other);
				continue;
			}
			if (IsFurniture(Other->Slot) || IsFurniture(Slot))
			{
				continue;   // the backdrop and the credit strip never block a graphic (the strip hides under a slate)
			}
			const FBox2D Theirs = Other->GetCanvasRect();
			constexpr float Slack = 0.5f; // touching edges is not overlapping
			const bool bOverlap = Mine.Min.X < Theirs.Max.X - Slack && Theirs.Min.X < Mine.Max.X - Slack
				&& Mine.Min.Y < Theirs.Max.Y - Slack && Theirs.Min.Y < Mine.Max.Y - Slack;
			if (bOverlap)
			{
				LastTakeIn = FString::Printf(TEXT("refused: overlaps %s"), *Other->GetName());
				UE_LOG(LogCCGraphics, Error, TEXT("%s: TakeIn refused: it would overlap %s (slot %s), which is on air. Clear that first, or move one of them."),
					*GetName(), *Other->GetName(), SlotName(Other->Slot));
				return;
			}
		}
	}

	TArray<FString> Taken;
	for (ACCGraphicBase* Other : SameSlot)
	{
		UE_LOG(LogCCGraphics, Log, TEXT("%s: TakeIn takes %s out of slot %s"), *GetName(), *Other->GetName(), SlotName(Slot));
		// Cut, not animated: an outgoing card shrinking under the incoming one shows its letters through it.
		Other->CutOut();
		Taken.Add(Other->GetName());
	}
	for (ACCGraphicBase* Other : StillLeaving)
	{
		UE_LOG(LogCCGraphics, Log, TEXT("%s: TakeIn cuts %s, still animating out of slot %s"), *GetName(), *Other->GetName(), SlotName(Slot));
		Other->CutOut();
	}
	LastTakeIn = Taken.IsEmpty() ? FString(TEXT("on air"))
		: FString::Printf(TEXT("on air (took %s out of slot %s)"), *FString::Join(Taken, TEXT(", ")), SlotName(Slot));
	if (!bInTitleSafe)
	{
		UE_LOG(LogCCGraphics, Warning, TEXT("%s: outside title safe (canvas %s; margins %.0f / %.0f px)."), *GetName(), *CanvasRect, CCCanvas::SafeX, CCCanvas::SafeY);
	}

	bOnAir = true;
	StartTransition(1.f);
	if (!IsFurniture(Slot))
	{
		ACCCreditStrip::EnsureFor(this);   // the strip lists this graphic's credit while it is on air
	}

	// The light sweep crosses the plates once, late in the move in.
	if (bLightSweep && SweepSeconds > 0.f)
	{
		SweepTime = -SweepDelay * EffectiveTransitionSeconds();
		PlaceSweeps(-1.f);
		if (!SweepTicker.IsValid())
		{
			SweepTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCGraphicBase::OnSweepTicker));
		}
	}
}

bool ACCGraphicBase::OnSweepTicker(float DeltaSeconds)
{
	SweepTime += FMath::Min(DeltaSeconds, 0.1f);
	const float T = SweepTime / FMath::Max(SweepSeconds, KINDA_SMALL_NUMBER);
	// Done, or taken out meanwhile: no band.
	if (T >= 1.f || !IsShowing() || TargetProgress < 1.f)
	{
		PlaceSweeps(-1.f);
		SweepTicker.Reset();
		return false;
	}
	PlaceSweeps(T);
	return true;
}

void ACCGraphicBase::RollText(UTextRenderComponent* Text, const FString& OldValue, UStaticMeshComponent* Background)
{
	if (!Text || !bRollScores || OldValue.IsEmpty() || Text->Text.ToString() == OldValue)
	{
		return;
	}
	// A roll already under way on this text ends where it is going.
	for (int32 i = Rolls.Num() - 1; i >= 0; --i)
	{
		if (Rolls[i].Text == Text)
		{
			PlaceRoll(Rolls[i], 1.f);
			Rolls.RemoveAt(i);
		}
	}
	// Only when the graphic is fully on air: off air or moving, the new value simply shows.
	if (!bOnAir || Progress < 1.f || TargetProgress < 1.f || !GetWorld() || HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
	{
		return;
	}

	TObjectPtr<UTextRenderComponent>& Copy = RollCopies.FindOrAdd(Text);
	if (!Copy)
	{
		Copy = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		Copy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Copy->SetCastShadow(false);
		Copy->SetupAttachment(Text->GetAttachParent() ? Text->GetAttachParent() : Content.Get());
		Copy->RegisterComponent();
	}
	Copy->SetFont(Text->Font);
	Copy->SetTextMaterial(Text->TextMaterial);
	Copy->SetWorldSize(Text->WorldSize);
	Copy->SetHorizontalAlignment(Text->HorizontalAlignment);
	Copy->SetVerticalAlignment(Text->VerticalAlignment);
	Copy->SetXScale(Text->XScale);
	Copy->SetYScale(Text->YScale);
	Copy->SetHorizSpacingAdjust(Text->HorizSpacingAdjust);
	Copy->SetText(FText::FromString(OldValue));
	Copy->SetRelativeRotation(Text->GetRelativeRotation());

	FCCRoll& Roll = Rolls.AddDefaulted_GetRef();
	Roll.Text = Text;
	Roll.Old = Copy.Get();
	Roll.Rest = Text->GetRelativeLocation();
	Roll.Ink = Text->TextRenderColor;
	const FColor* Back = Background ? BoxColors.Find(Background) : nullptr;
	Roll.Back = ToTextColor(Back ? *Back : Palette().Panel);
	PlaceRoll(Roll, 0.f);

	if (!RollTicker.IsValid())
	{
		RollTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCGraphicBase::OnRollTicker));
	}
}

void ACCGraphicBase::PlaceRoll(const FCCRoll& Roll, float T) const
{
	UTextRenderComponent* Text = Roll.Text.Get();
	UTextRenderComponent* Old = Roll.Old.Get();
	if (!Text)
	{
		return;
	}
	const float E = 1.f - FMath::Pow(1.f - FMath::Clamp(T, 0.f, 1.f), 3.f);
	// Up is local +Z. A short travel (under half the letters' height), and the old value is gone by half way,
	// so neither ever leaves its own row or crosses the plate's edge.
	const float Travel = Text->WorldSize * 0.3f;
	auto Mix = [](const FColor& A, const FColor& B, float Alpha)
	{
		return FColor(uint8(FMath::RoundToInt(FMath::Lerp(float(A.R), float(B.R), Alpha))), uint8(FMath::RoundToInt(FMath::Lerp(float(A.G), float(B.G), Alpha))),
			uint8(FMath::RoundToInt(FMath::Lerp(float(A.B), float(B.B), Alpha))), 255);
	};
	const bool bDone = T >= 1.f;
	Text->SetRelativeLocation(Roll.Rest - FVector(0.f, 0.f, bDone ? 0.f : Travel * (1.f - E)));
	Text->SetTextRenderColor(bDone ? Roll.Ink : Mix(Roll.Back, Roll.Ink, E));
	if (Old)
	{
		Old->SetRelativeLocation(Roll.Rest + FVector(0.f, 0.f, Travel * E));
		Old->SetTextRenderColor(Mix(Roll.Ink, Roll.Back, FMath::Min(1.f, E * 2.f)));
		Old->SetVisibility(!bDone && E < 0.5f && IsShowing() && Text->IsVisible());
		if (bDone)
		{
			// Empty, so the graphic's own show/hide pass can't bring the old value back later.
			Old->SetText(FText::GetEmpty());
		}
	}
}

bool ACCGraphicBase::OnRollTicker(float DeltaSeconds)
{
	const float Step = FMath::Min(DeltaSeconds, 0.1f);
	for (int32 i = Rolls.Num() - 1; i >= 0; --i)
	{
		FCCRoll& Roll = Rolls[i];
		Roll.Elapsed += Step;
		const float T = !IsShowing() ? 1.f : Roll.Elapsed / FMath::Max(RollSeconds, KINDA_SMALL_NUMBER);
		PlaceRoll(Roll, T);
		if (T >= 1.f)
		{
			Rolls.RemoveAt(i);
		}
	}
	if (Rolls.IsEmpty())
	{
		RollTicker.Reset();
		return false;
	}
	return true;
}

UStaticMeshComponent* ACCGraphicBase::MakeRuntimeBox()
{
	if (!GetWorld() || HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject) || !Content)
	{
		return nullptr;
	}
	UStaticMeshComponent* Box = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	Box->SetStaticMesh(CubeMesh);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCastShadow(false);
	Box->bReceivesDecals = false;
	Box->SetupAttachment(Content);
	Box->RegisterComponent();
	return Box;
}

void ACCGraphicBase::PlaceSweeps(float T)
{
	for (const TPair<TWeakObjectPtr<UStaticMeshComponent>, FBox2D>& Pair : PlateRects)
	{
		UStaticMeshComponent* Face = Pair.Key.Get();
		if (!Face)
		{
			continue;
		}
		TObjectPtr<UStaticMeshComponent>* Found = PlateSweeps.Find(Face);
		UStaticMeshComponent* Band = Found ? Found->Get() : nullptr;
		const FBox2D R = Pair.Value;
		const FVector2D RS = R.GetSize();
		// Eased across: from just off the plate's left edge to just off its right edge.
		const float E = T < 0.f ? 0.f : FMath::InterpEaseInOut(0.f, 1.f, T, 2.f);
		const float Left = FMath::Max(R.Min.X - SweepWidth + (RS.X + SweepWidth) * E, R.Min.X);
		const float Right = FMath::Min(R.Min.X + (RS.X + SweepWidth) * E, R.Max.X);
		const bool bWant = T >= 0.f && Face->IsVisible() && Right > Left && RS.Y > 0.f;
		if (!Band)
		{
			if (!bWant || !(Band = MakeRuntimeBox()))
			{
				continue;
			}
			PlateSweeps.Add(Face, Band);
			const FColor* Color = BoxColors.Find(Face);
			const FLinearColor Base = FLinearColor::FromSRGBColor(Color ? *Color : Palette().Panel);
			const FLinearColor Light = FMath::Lerp(Base, FLinearColor::White, SweepStrength);
			ApplyShapeColor(Band, PlateSweepMIDs.FindOrAdd(Band), FLinearColor(Light.R, Light.G, Light.B, 1.f).ToFColorSRGB());
		}
		Band->SetVisibility(bWant);
		if (bWant)
		{
			// Where layer 0 would be: a step in front of the plate (which sits a step back) and a step behind
			// every block and letter drawn on it.
			const FVector Centre = ToLocal((Left + Right) * 0.5f, R.Min.Y + RS.Y * 0.5f, 0);
			Band->SetRelativeLocation(Centre);
			Band->SetRelativeRotation(FRotator::ZeroRotator);
			Band->SetRelativeScale3D(FVector(ShapeThickness, Right - Left, RS.Y) / CCGraphic::CubeSize);
		}
	}
}

void ACCGraphicBase::TakeOut()
{
	UE_LOG(LogCCGraphics, Log, TEXT("%s: TakeOut"), *GetName());
	bOnAir = false;
	StartTransition(0.f);
}

void ACCGraphicBase::CutOut()
{
	UE_LOG(LogCCGraphics, Log, TEXT("%s: TakeOut (cut)"), *GetName());
	bOnAir = false;
	if (TransitionTicker.IsValid())
	{
		FTSTicker::RemoveTicker(TransitionTicker);
		TransitionTicker.Reset();
	}
	Progress = TargetProgress = 0.f;
	ApplyTransition();
	UE_LOG(LogCCGraphics, Log, TEXT("%s: off air"), *GetName());
}

void ACCGraphicBase::StartTransition(float Target)
{
	TargetProgress = Target;

	if (TransitionStyle == ECCTransitionStyle::Cut || TransitionSeconds <= 0.f || FMath::IsNearlyEqual(Progress, Target))
	{
		if (TransitionTicker.IsValid())
		{
			FTSTicker::RemoveTicker(TransitionTicker);
			TransitionTicker.Reset();
		}
		Progress = Target;
		ApplyTransition();
		return;
	}

	// Reverses smoothly from wherever a running transition is.
	if (!TransitionTicker.IsValid())
	{
		TransitionTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCGraphicBase::TickTransition));
	}
}

bool ACCGraphicBase::TickTransition(float DeltaSeconds)
{
	// A hitch (or a backgrounded editor) resumes smoothly instead of jumping to the end.
	const float Step = FMath::Min(DeltaSeconds, 0.1f) / FMath::Max(EffectiveTransitionSeconds(), KINDA_SMALL_NUMBER);
	Progress = TargetProgress > Progress ? FMath::Min(TargetProgress, Progress + Step) : FMath::Max(TargetProgress, Progress - Step);
	ApplyTransition();

	if (Progress == TargetProgress)
	{
		TransitionTicker.Reset();
		UE_LOG(LogCCGraphics, Log, TEXT("%s: %s"), *GetName(), Progress > 0.f ? TEXT("on air") : TEXT("off air"));
		return false; // removes the ticker
	}
	return true;
}

void ACCGraphicBase::ApplyTransition()
{
	if (!Content)
	{
		return;
	}

	const bool bShow = IsShowing();
	if (bShow != bContentVisible)
	{
		Content->SetVisibility(bShow, /*bPropagateToChildren*/ true);
		bContentVisible = bShow;
		if (bShow)
		{
			// Propagation made every part visible; the layout hides the ones with zero size again.
			ApplyLayout();
		}
	}
	if (!bShow)
	{
		// Off air means nothing of it renders: every part, whatever it hangs off or whatever set it visible.
		HideAllParts();
	}
	const bool bSwing = UsesSwing();

	// Ease-out cubic on the way in; the same curve run backwards is ease-in on the way out.
	const float Amount = 1.f - FMath::Pow(1.f - Progress, 3.f);
	const float Rest = 1.f - Amount;
	const float Scale = FMath::Max(Amount, CCGraphic::MinScale);
	const FVector2D Size = GetGraphicSize();
	const float Slide = TransitionStyle == ECCTransitionStyle::WipeAndSlide ? SlideDistance : 0.f;

	FVector Location = FVector::ZeroVector;
	FVector Scale3D = FVector::OneVector;

	FRotator Rotation = FRotator::ZeroRotator;

	if (TransitionStyle == ECCTransitionStyle::Staged && bShow)
	{
		// The graphic moves its own parts (and may swing as a whole, below).
		ApplyLayout();
	}

	if (bSwing)
	{
		// A door on a vertical hinge at the outer edge: the free edge swings away from the camera (local -X),
		// and the whole card starts SwingDepth px back. Screen-right is local -Y.
		const float Side = GetCanvasRect().GetCenter().X >= CCCanvas::Width * 0.5f ? 1.f : -1.f;
		Rotation = FRotator(0.f, Side * SwingAngle * Rest, 0.f);
		const FVector Pivot(0.f, -Side * Size.X * 0.5f, 0.f);
		Location = Pivot - Rotation.RotateVector(Pivot) + FVector(-SwingDepth * Rest, 0.f, 0.f);
	}
	else if (TransitionStyle != ECCTransitionStyle::Staged && TransitionStyle != ECCTransitionStyle::Cut)
	{
		if (TransitionDirection == ECCTransitionDirection::Up)
		{
			// Grow upwards from the bottom edge (local -Z), which starts Slide px lower.
			Scale3D.Z = Scale;
			Location.Z = -(Size.Y * 0.5f + Slide) * Rest;
		}
		else
		{
			// Grow rightwards from the left edge (screen-left is local +Y), which starts Slide px further left.
			Scale3D.Y = Scale;
			Location.Y = (Size.X * 0.5f + Slide) * Rest;
		}
	}

	Content->SetRelativeLocation(Location);
	Content->SetRelativeRotation(Rotation);
	Content->SetRelativeScale3D(Scale3D);

	// Rows appear top to bottom while a (non-Staged) card swings in; anything else ends the reveal.
	if (bSwing && bStaggerRows && TransitionStyle != ECCTransitionStyle::Staged && bShow && Progress < 1.f && TargetProgress >= Progress)
	{
		StaggerParts();
	}
	else if (!StaggerHidden.IsEmpty())
	{
		EndStagger(bShow);
	}
}

bool ACCGraphicBase::UsesSwing() const
{
	return bSwingIn3D && TransitionStyle != ECCTransitionStyle::Cut && (Slot == ECCSlot::Card || Slot == ECCSlot::Tower);
}

float ACCGraphicBase::EffectiveTransitionSeconds() const
{
	return UsesSwing() ? FMath::Max(TransitionSeconds, SwingSeconds) : TransitionSeconds;
}

void ACCGraphicBase::StaggerParts()
{
	// A part's row is where its centre sits from the top of the box (world Z: the swing turns about Z, so
	// heights don't change). Plates and anything taller than half the box come in with the card.
	const FVector2D Size = GetGraphicSize();
	const float H = FMath::Max(Size.Y * GetActorScale3D().Z, 1.f);
	const float TopZ = GetActorLocation().Z + H * 0.5f;
	TInlineComponentArray<UPrimitiveComponent*> Parts(this);
	for (UPrimitiveComponent* Part : Parts)
	{
		if (!Part || !Part->IsAttachedTo(Content))
		{
			continue;
		}
		const FBoxSphereBounds& B = Part->Bounds;
		if (B.BoxExtent.Z * 2.f >= H * 0.5f)
		{
			continue;
		}
		const float Row = FMath::Clamp((TopZ - B.Origin.Z) / H, 0.f, 1.f);
		const bool bDue = Progress >= 0.3f + 0.6f * Row;
		if (!bDue && Part->IsVisible())
		{
			Part->SetVisibility(false);
			StaggerHidden.Add(Part);
		}
		else if (bDue && StaggerHidden.Remove(Part) > 0)
		{
			Part->SetVisibility(true);
		}
	}
}

void ACCGraphicBase::EndStagger(bool bShow)
{
	if (bShow)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& Part : StaggerHidden)
		{
			if (Part.IsValid())
			{
				Part->SetVisibility(true);
			}
		}
	}
	StaggerHidden.Reset();
	if (bShow)
	{
		// The layout decides what is really visible (an update during the reveal may have changed it).
		ApplyLayout();
	}
}

void ACCGraphicBase::StartAnimation()
{
	if (!AnimationTicker.IsValid())
	{
		AnimationTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCGraphicBase::OnAnimationTicker));
	}
}

bool ACCGraphicBase::OnAnimationTicker(float DeltaSeconds)
{
	if (TickAnimation(FMath::Min(DeltaSeconds, 0.1f)))
	{
		return true;
	}
	AnimationTicker.Reset();
	return false; // removes the ticker
}

float ACCGraphicBase::TextWidth(const UTextRenderComponent* Text)
{
	return (!Text || Text->Text.IsEmpty()) ? 0.f : Text->GetTextLocalSize().Y;
}

float ACCGraphicBase::FitTextWidth(UTextRenderComponent* Text, float Room)
{
	Text->SetXScale(1.f);
	const float Width = TextWidth(Text);
	if (Width > Room && Width > 0.f && Room > 0.f)
	{
		Text->SetXScale(Room / Width);
		return Room;
	}
	return Width;
}

float ACCGraphicBase::StageAmount(float From, float To) const
{
	const float T = To > From ? FMath::Clamp((Progress - From) / (To - From), 0.f, 1.f) : (Progress >= To ? 1.f : 0.f);
	return 1.f - FMath::Pow(1.f - T, 3.f);
}

// ---------------------------------------------------------------------------
// Layout helpers

FVector ACCGraphicBase::ToLocal(float X, float Y, int32 Layer) const
{
	// Graphic faces +X, so screen-right is -Y and screen-up is +Z. Origin = graphic centre.
	const FVector2D Size = GetGraphicSize();
	return FVector(Layer * LayerSpacing, Size.X * 0.5f - (X + LayoutOffset.X), Size.Y * 0.5f - (Y + LayoutOffset.Y));
}

void ACCGraphicBase::PlaceBox(UStaticMeshComponent* Box, float X, float Y, float W, float H, int32 Layer) const
{
	const bool bHasSize = W > 0.f && H > 0.f;
	Box->SetVisibility(bHasSize && IsShowing());
	if (!bHasSize)
	{
		// A plate hidden by size takes its depth edge with it.
		ACCGraphicBase* Self = const_cast<ACCGraphicBase*>(this);
		if (const TObjectPtr<UStaticMeshComponent>* Edge = Self->PlateEdges.Find(Box); Edge && Edge->Get())
		{
			(*Edge)->SetVisibility(false);
		}
		return;
	}

	// Plates (layer 0) sit one more step back, so the light sweep can pass a full step in front of them and
	// a full step behind layer 1: closer spacing loses to depth precision at the camera's distance.
	Box->SetRelativeLocation(ToLocal(X + W * 0.5f, Y + H * 0.5f, Layer) - FVector(Layer == 0 ? LayerSpacing : 0.f, 0.f, 0.f));
	Box->SetRelativeRotation(FRotator::ZeroRotator);
	Box->SetRelativeScale3D(FVector(ShapeThickness, W, H) / CCGraphic::CubeSize);
	if (Layer == 0)
	{
		ACCGraphicBase* Self = const_cast<ACCGraphicBase*>(this);
		Self->PlacePlateEdge(Box, X, Y, W, H);
		Self->PlateRects.Add(Box, FBox2D(FVector2D(X, Y), FVector2D(X + W, Y + H)));
	}
}

void ACCGraphicBase::PlacePlateEdge(UStaticMeshComponent* Face, float X, float Y, float W, float H)
{
	TObjectPtr<UStaticMeshComponent>* Found = PlateEdges.Find(Face);
	UStaticMeshComponent* Edge = Found ? Found->Get() : nullptr;
	const bool bWant = PlateDepth > 0.f && Face->IsVisible() && W > 0.f && H > 0.f;
	if (!Edge)
	{
		if (!bWant || !(Edge = MakeRuntimeBox()))
		{
			return;
		}
		PlateEdges.Add(Face, Edge);
		const FColor* Color = BoxColors.Find(Face);
		ApplyShapeColor(Edge, PlateEdgeMIDs.FindOrAdd(Edge), CCGraphic::Shade(Color ? *Color : Palette().Panel, PlateEdgeShade));
	}
	Edge->SetVisibility(bWant);
	if (!bWant)
	{
		return;
	}
	// Behind the plate: its front face just behind the plate's back face, PlateDepth deep.
	const FVector Front = ToLocal(X + W * 0.5f, Y + H * 0.5f, 0) - FVector(LayerSpacing, 0.f, 0.f);
	Edge->SetRelativeLocation(Front - FVector(ShapeThickness * 0.5f + PlateDepth * 0.5f, 0.f, 0.f));
	Edge->SetRelativeRotation(FRotator::ZeroRotator);
	Edge->SetRelativeScale3D(FVector(PlateDepth, W, H) / CCGraphic::CubeSize);
}

void ACCGraphicBase::PlaceText(UTextRenderComponent* Text, float X, float Y, float Size, int32 Layer) const
{
	Text->SetRelativeLocation(ToLocal(X, Y + TextVerticalOffset, Layer));
	Text->SetRelativeRotation(FRotator::ZeroRotator);
	Text->SetWorldSize(FMath::Max(Size, MinTextPx));
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	EnforceCaps(Text);
}

void ACCGraphicBase::EnforceCaps(UTextRenderComponent* Text)
{
	// The ticker's look everywhere: all caps. Only touched when something lower-case slipped in.
	const FString S = Text->Text.ToString();
	const FString Upper = S.ToUpper();
	if (!S.Equals(Upper, ESearchCase::CaseSensitive))
	{
		Text->SetText(FText::FromString(Upper));
	}
}

// ---------------------------------------------------------------------------
// Look helpers

const FCCPalette& ACCGraphicBase::Palette() const
{
	return TeamPalette.IsValid() ? *TeamPalette : SharedPalette();
}

void ACCGraphicBase::SetTeamAccent(const FString& Bar, const FString& Ink)
{
	const FString B = Bar.TrimStartAndEnd(), I = Ink.TrimStartAndEnd();
	if (B.IsEmpty() && I.IsEmpty())
	{
		TeamPalette.Reset();
		ShownTeamAccent.Reset();
		UE_LOG(LogCCGraphics, Log, TEXT("%s: SetTeamAccent: the palette accent"), *GetName());
	}
	else
	{
		const FCCPalette& Shared = SharedPalette();
		FColor BarColor, InkColor;
		FString Why;
		if (!CCColor::ParseHex(B, BarColor) || !CCColor::ParseHex(I, InkColor))
		{
			Why = FString::Printf(TEXT("\"%s\" / \"%s\" aren't both hex colours (#RRGGBB)"), *B, *I);
		}
		else if (CCColor::ContrastRatio(BarColor, Shared.Panel) < MinBarContrast)
		{
			Why = FString::Printf(TEXT("bar %s is %.2f:1 against the panel, under %.1f:1"), *B, CCColor::ContrastRatio(BarColor, Shared.Panel), MinBarContrast);
		}
		else if (CCColor::ContrastRatio(InkColor, Shared.Panel) < MinInkContrast)
		{
			Why = FString::Printf(TEXT("ink %s is %.2f:1 against the panel, under %.1f:1"), *I, CCColor::ContrastRatio(InkColor, Shared.Panel), MinInkContrast);
		}
		if (!Why.IsEmpty())
		{
			UE_LOG(LogCCGraphics, Warning, TEXT("%s: SetTeamAccent refused: %s"), *GetName(), *Why);
			return;
		}
		TeamPalette = MakeShared<FCCPalette>(Shared);
		TeamPalette->Accent = BarColor;
		TeamPalette->AccentInk = InkColor;
		ShownTeamAccent = CCColor::ToHex(BarColor) + TEXT("|") + CCColor::ToHex(InkColor);
		UE_LOG(LogCCGraphics, Log, TEXT("%s: SetTeamAccent(%s)"), *GetName(), *ShownTeamAccent);
	}
	ApplyLook();
	RefreshContent();
}

const FCCPalette& ACCGraphicBase::SharedPalette()
{
	return UCCGraphicsSettings::GetPalette();
}

void ACCGraphicBase::ResolveLook()
{
	const UCCGraphicsSettings& Settings = UCCGraphicsSettings::Get();

	ResolvedShapeMaterial = ShapeMaterial ? ShapeMaterial.Get() : Settings.DefaultShapeMaterial.LoadSynchronous();
	if (ResolvedShapeMaterial)
	{
		bWarnedFallbackMaterial = false;
	}
	else
	{
		ResolvedShapeMaterial = FallbackShapeMaterial;
		if (!bWarnedFallbackMaterial)
		{
			UE_LOG(LogCCGraphics, Warning, TEXT("%s: no Shape Material (here or in Project Settings > Common Court Graphics); using the engine's lit BasicShapeMaterial. Assign an unlit material so lighting cannot change the colours."), *GetName());
			bWarnedFallbackMaterial = true;
		}
	}

	ResolvedFont = Font ? Font.Get() : Settings.DefaultFont.LoadSynchronous();
	const bool bRuntimeFont = ResolvedFont && ResolvedFont->FontCacheType != EFontCacheType::Offline;
	if (!bRuntimeFont)
	{
		bWarnedRuntimeFont = false;
	}
	else if (!bWarnedRuntimeFont)
	{
		UE_LOG(LogCCGraphics, Warning, TEXT("%s: Font %s uses Font Cache Type = Runtime; Text Render components only draw Offline fonts, so text will be invisible."), *GetName(), *ResolvedFont->GetName());
		bWarnedRuntimeFont = true;
	}

	// The text material (engine UnlitText) samples distance-field font pages. A page built any other way (plain
	// colour, sRGB) doesn't match its sampler, the material falls back to a default texture, and every string
	// draws as a solid bar. Offline fonts must be built with Use Distance Field Alpha (docs/FRAME.md D).
	FString BadPage;
	if (ResolvedFont && !bRuntimeFont)
	{
		for (const UTexture2D* Page : ResolvedFont->Textures)
		{
			if (Page && Page->CompressionSettings != TC_DistanceFieldFont)
			{
				BadPage = Page->GetName();
				break;
			}
		}
	}
	if (BadPage.IsEmpty())
	{
		bWarnedFontPages = false;
	}
	else if (!bWarnedFontPages)
	{
		UE_LOG(LogCCGraphics, Warning, TEXT("%s: Font %s page %s isn't a distance-field page; the text material can't sample it, so text draws as solid bars. Tick Use Distance Field Alpha in its Import Options, save, then Content Browser → right-click the font → Reimport (docs/FRAME.md D)."), *GetName(), *ResolvedFont->GetName(), *BadPage);
		bWarnedFontPages = true;
	}
}

FColor ACCGraphicBase::ToTextColor(const FColor& Srgb) const
{
	// FLinearColor(FColor) decodes sRGB to linear; ToFColor(false) stores it without re-encoding.
	return bLinearizeTextColors ? FLinearColor(Srgb).ToFColor(false) : Srgb;
}

void ACCGraphicBase::ApplyShapeColor(UStaticMeshComponent* Box, TObjectPtr<UMaterialInstanceDynamic>& MID, const FColor& Color)
{
	UMaterialInterface* Parent = ResolvedShapeMaterial;
	if (!Parent)
	{
		return;
	}

	if (!MID || MID->Parent != Parent)
	{
		MID = UMaterialInstanceDynamic::Create(Parent, this);
	}

	MID->SetVectorParameterValue(ColorParameterName, FLinearColor(Color));
	Box->SetMaterial(0, MID);

	// A plate's edge slab follows its colour, darker.
	BoxColors.Add(Box, Color);
	if (TObjectPtr<UStaticMeshComponent>* Edge = PlateEdges.Find(Box))
	{
		ApplyShapeColor(*Edge, PlateEdgeMIDs.FindOrAdd(*Edge), CCGraphic::Shade(Color, PlateEdgeShade));
	}
}

void ACCGraphicBase::ApplyTextStyle(UTextRenderComponent* Text, const FColor& Srgb) const
{
	if (ResolvedFont)
	{
		Text->SetFont(ResolvedFont);
	}
	if (TextMaterial)
	{
		Text->SetTextMaterial(TextMaterial);
	}
	Text->SetTextRenderColor(ToTextColor(Srgb));
}
