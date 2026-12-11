#include "CCScoreBug.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCScoreBug, Log, All);

namespace CCScoreBug
{
	// Engine basic cube: 100 x 100 x 100 units, pivot at its centre.
	constexpr float CubeSize = 100.f;

	// Layers along X, back to front.
	constexpr int32 LayerPlate = 0;
	constexpr int32 LayerBlocks = 1;
	constexpr int32 LayerText = 2;
}

ACCScoreBug::ACCScoreBug()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FallbackFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> UnlitTextFinder(TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));

	FallbackShapeMaterial = FallbackFinder.Object;
	TextMaterial = UnlitTextFinder.Object;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	UStaticMesh* CubeMesh = CubeFinder.Object;
	auto MakeBox = [this, CubeMesh](const TCHAR* Name)
	{
		UStaticMeshComponent* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Box->SetupAttachment(Root);
		Box->SetStaticMesh(CubeMesh);
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->SetGenerateOverlapEvents(false);
		Box->SetCastShadow(false);
		Box->bReceivesDecals = false;
		return Box;
	};

	auto MakeText = [this](const TCHAR* Name)
	{
		UTextRenderComponent* Text = CreateDefaultSubobject<UTextRenderComponent>(Name);
		Text->SetupAttachment(Root);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text->SetCastShadow(false);
		return Text;
	};

	Plate = MakeBox(TEXT("Plate"));
	AccentBar = MakeBox(TEXT("AccentBar"));
	ClockBlock = MakeBox(TEXT("ClockBlock"));
	Divider = MakeBox(TEXT("Divider"));

	HomeText = MakeText(TEXT("Home"));
	HomeScoreText = MakeText(TEXT("HomeScore"));
	AwayText = MakeText(TEXT("Away"));
	AwayScoreText = MakeText(TEXT("AwayScore"));
	ClockText = MakeText(TEXT("Clock"));
	StatusText = MakeText(TEXT("Status"));
}

void ACCScoreBug::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (!bHasShown)
	{
		CopyLatestToShown();
	}

	ApplyLook();
	ApplyLayout();
	RefreshText();
}

// ---------------------------------------------------------------------------
// Data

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
		CopyLatestToShown();
	}

	RefreshText();
}

void ACCScoreBug::SetDataDelayed(bool bDelayed)
{
	bDataDelayed = bDelayed;

	if (!bDataDelayed)
	{
		// Show the latest values that arrived, including the last real status.
		CopyLatestToShown();
	}

	UE_LOG(LogCCScoreBug, Log, TEXT("SetDataDelayed(%s)"), bDataDelayed ? TEXT("true") : TEXT("false"));
	RefreshText();
}

void ACCScoreBug::ApplyDataFromDetails()
{
	UpdateScoreBug(HomeValue, HomeScoreValue, AwayValue, AwayScoreValue, ClockValue, StatusValue);
}

FString ACCScoreBug::TrimName(const FString& Name, const TCHAR* Which) const
{
	const int32 MaxLen = FMath::Max(1, MaxNameLength);
	if (Name.Len() <= MaxLen)
	{
		return Name;
	}

	const FString Trimmed = Name.Left(MaxLen);
	UE_LOG(LogCCScoreBug, Warning, TEXT("%s team name \"%s\" is %d characters; trimmed to \"%s\" (MaxNameLength = %d)."),
		Which, *Name, Name.Len(), *Trimmed, MaxLen);
	return Trimmed;
}

void ACCScoreBug::CopyLatestToShown()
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

void ACCScoreBug::RefreshText()
{
	HomeText->SetText(FText::FromString(ShownHome));
	HomeScoreText->SetText(FText::FromString(ShownHomeScore));
	AwayText->SetText(FText::FromString(ShownAway));
	AwayScoreText->SetText(FText::FromString(ShownAwayScore));
	ClockText->SetText(FText::FromString(ShownClock));
	StatusText->SetText(FText::FromString(bDataDelayed ? DelayedText : ShownStatus));
}

// ---------------------------------------------------------------------------
// Layout

FVector ACCScoreBug::ToLocal(float X, float Y, int32 Layer) const
{
	// Graphic faces +X, so screen-right is -Y and screen-up is +Z. Origin = plate centre.
	return FVector(Layer * LayerSpacing, PlateWidth * 0.5f - X, PlateHeight * 0.5f - Y);
}

void ACCScoreBug::PlaceBox(UStaticMeshComponent* Box, float X, float Y, float W, float H, int32 Layer) const
{
	const bool bVisible = W > 0.f && H > 0.f;
	Box->SetVisibility(bVisible);
	if (!bVisible)
	{
		return;
	}

	Box->SetRelativeLocation(ToLocal(X + W * 0.5f, Y + H * 0.5f, Layer));
	Box->SetRelativeRotation(FRotator::ZeroRotator);
	Box->SetRelativeScale3D(FVector(ShapeThickness, W, H) / CCScoreBug::CubeSize);
}

void ACCScoreBug::PlaceText(UTextRenderComponent* Text, float X, float Y, float Size) const
{
	Text->SetRelativeLocation(ToLocal(X, Y + TextVerticalOffset, CCScoreBug::LayerText));
	Text->SetRelativeRotation(FRotator::ZeroRotator);
	Text->SetWorldSize(Size);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
}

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

	const float AwayRowY = ContentTop + RowH * 0.5f;
	const float HomeRowY = ContentTop + RowH * 1.5f;
	const float NameX = NameLeftPadding;
	const float ScoreX = LeftAreaW - ScoreRightPadding;
	const float ClockCentreX = LeftAreaW + ClockW * 0.5f;

	PlaceText(AwayText, NameX, AwayRowY, NameTextSize);
	PlaceText(HomeText, NameX, HomeRowY, NameTextSize);
	AwayText->SetHorizontalAlignment(EHTA_Left);
	HomeText->SetHorizontalAlignment(EHTA_Left);

	PlaceText(AwayScoreText, ScoreX, AwayRowY, ScoreTextSize);
	PlaceText(HomeScoreText, ScoreX, HomeRowY, ScoreTextSize);
	AwayScoreText->SetHorizontalAlignment(EHTA_Right);
	HomeScoreText->SetHorizontalAlignment(EHTA_Right);

	PlaceText(ClockText, ClockCentreX, ContentTop + ContentH * 0.25f, ClockTextSize);
	PlaceText(StatusText, ClockCentreX, ContentTop + ContentH * 0.75f, StatusTextSize);
	ClockText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetHorizontalAlignment(EHTA_Center);
}

// ---------------------------------------------------------------------------
// Look

FColor ACCScoreBug::ToTextColor(const FColor& Srgb) const
{
	// FLinearColor(FColor) decodes sRGB to linear; ToFColor(false) stores it without re-encoding.
	return bLinearizeTextColors ? FLinearColor(Srgb).ToFColor(false) : Srgb;
}

void ACCScoreBug::ApplyShapeColor(UStaticMeshComponent* Box, TObjectPtr<UMaterialInstanceDynamic>& MID, UMaterialInterface* Parent, const FColor& Color)
{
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
}

void ACCScoreBug::ApplyLook()
{
	UMaterialInterface* ShapeParent = ShapeMaterial ? ShapeMaterial.Get() : FallbackShapeMaterial.Get();
	if (ShapeMaterial)
	{
		bWarnedFallbackMaterial = false;
	}
	else if (!bWarnedFallbackMaterial)
	{
		UE_LOG(LogCCScoreBug, Warning, TEXT("%s: ShapeMaterial is empty; using the engine's lit BasicShapeMaterial. Assign an unlit material so lighting cannot change the colours."), *GetName());
		bWarnedFallbackMaterial = true;
	}

	ApplyShapeColor(Plate, PlateMID, ShapeParent, PlateColor);
	ApplyShapeColor(AccentBar, AccentMID, ShapeParent, AccentColor);
	ApplyShapeColor(ClockBlock, ClockBlockMID, ShapeParent, ClockBlockColor);
	ApplyShapeColor(Divider, DividerMID, ShapeParent, DividerColor);

	const bool bRuntimeFont = Font && Font->FontCacheType != EFontCacheType::Offline;
	if (!bRuntimeFont)
	{
		bWarnedRuntimeFont = false;
	}
	else if (!bWarnedRuntimeFont)
	{
		UE_LOG(LogCCScoreBug, Warning, TEXT("%s: Font %s uses Font Cache Type = Runtime; Text Render components only draw Offline fonts, so text will be invisible."), *GetName(), *Font->GetName());
		bWarnedRuntimeFont = true;
	}

	const FColor MainText = ToTextColor(TextColor);
	const FColor Status = ToTextColor(StatusColor);

	for (UTextRenderComponent* Text : { HomeText.Get(), HomeScoreText.Get(), AwayText.Get(), AwayScoreText.Get(), ClockText.Get(), StatusText.Get() })
	{
		if (Font)
		{
			Text->SetFont(Font);
		}
		if (TextMaterial)
		{
			Text->SetTextMaterial(TextMaterial);
		}
		Text->SetTextRenderColor(Text == StatusText ? Status : MainText);
	}
}
