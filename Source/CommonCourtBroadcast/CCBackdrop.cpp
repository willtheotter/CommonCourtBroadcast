#include "CCBackdrop.h"

#include "CCGraphicsSettings.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCBackdrop, Log, All);

namespace CCBackdrop
{
	constexpr float CreditSize = 15.f;
	constexpr float CreditPad = 10.f;
	constexpr int32 MaxCreditLength = 72;
	constexpr int32 WorkWidth = 1280;
	constexpr int32 LayerPlate = 0;
	constexpr int32 LayerText = 2;

	ACameraActor* FindProgramCamera(UWorld* World)
	{
		for (TActorIterator<ACameraActor> It(World); It; ++It)
		{
#if WITH_EDITOR
			if (It->GetActorLabel() == TEXT("ProgramCamera"))
			{
				return *It;
			}
#endif
			if (It->GetName().StartsWith(TEXT("ProgramCamera")))
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** One horizontal or vertical box-blur pass over BGRA8 pixels (edges clamp). */
	void BoxPass(TArray<FColor>& Px, int32 W, int32 H, int32 R, bool bRows)
	{
		if (R <= 0)
		{
			return;
		}
		const int32 Lines = bRows ? H : W, Len = bRows ? W : H;
		TArray<FColor> Line;
		Line.SetNumUninitialized(Len);
		for (int32 L = 0; L < Lines; ++L)
		{
			auto At = [&](int32 i) -> FColor& { return bRows ? Px[L * W + i] : Px[i * W + L]; };
			for (int32 i = 0; i < Len; ++i)
			{
				Line[i] = At(i);
			}
			int32 SR = 0, SG = 0, SB = 0;
			for (int32 k = -R; k <= R; ++k)
			{
				const FColor& C = Line[FMath::Clamp(k, 0, Len - 1)];
				SR += C.R; SG += C.G; SB += C.B;
			}
			const int32 N = 2 * R + 1;
			for (int32 i = 0; i < Len; ++i)
			{
				FColor& Out = At(i);
				Out.R = uint8(SR / N); Out.G = uint8(SG / N); Out.B = uint8(SB / N); Out.A = 255;
				const FColor& Add = Line[FMath::Clamp(i + R + 1, 0, Len - 1)];
				const FColor& Sub = Line[FMath::Clamp(i - R, 0, Len - 1)];
				SR += Add.R - Sub.R; SG += Add.G - Sub.G; SB += Add.B - Sub.B;
			}
		}
	}
}

ACCBackdrop::ACCBackdrop()
{
	Slot = ECCSlot::Backdrop;
	TransitionStyle = ECCTransitionStyle::Cut;
	TransitionSeconds = 0.1f;
	bSwingIn3D = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Photo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Photo"));
	Photo->SetupAttachment(RootComponent);
	Photo->SetUsingAbsoluteLocation(true);
	Photo->SetUsingAbsoluteRotation(true);
	Photo->SetUsingAbsoluteScale(true);
	Photo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Photo->CastShadow = false;
	Photo->SetVisibility(false);
	Photo->ComponentTags.Add(CCOwnVisibilityTag);
	if (PlaneFinder.Succeeded())
	{
		Photo->SetStaticMesh(PlaneFinder.Object);
	}

	CreditPlate = MakeBox(TEXT("CreditPlate"));
	PhotoCreditText = MakeText(TEXT("PhotoCredit"));
}

FBox2D ACCBackdrop::GetLayoutBounds() const
{
	const float W = PhotoCreditText && !ShownCredit.IsEmpty() ? FMath::Min(BoxW, TextWidth(PhotoCreditText) + 2.f * CCBackdrop::CreditPad) : BoxW;
	return FBox2D(FVector2D(BoxW - W, 0.f), FVector2D(BoxW, BoxH));
}

bool ACCBackdrop::ShowPhoto(const FString& File, const FString& Credit, FString& Why)
{
	using namespace CCBackdrop;
	const FString Name = File.TrimStartAndEnd();
	const FString C = Credit.TrimStartAndEnd();
	// A file name only, from the project's own folder: never a path.
	for (const TCHAR Ch : Name)
	{
		if (!(FChar::IsAlnum(Ch) || Ch == TEXT('_') || Ch == TEXT('-') || Ch == TEXT('.')))
		{
			Why = FString::Printf(TEXT("\"%s\" isn't a plain file name in data/backgrounds"), *Name);
			return false;
		}
	}
	if (Name.IsEmpty() || Name.StartsWith(TEXT(".")) || !(Name.EndsWith(TEXT(".jpg")) || Name.EndsWith(TEXT(".png"))))
	{
		Why = FString::Printf(TEXT("\"%s\" isn't a .jpg or .png file name"), *Name);
		return false;
	}
	if (C.IsEmpty() || !C.StartsWith(TEXT("Photo: ")) || !C.Contains(TEXT("Wikimedia Commons")))
	{
		Why = TEXT("the credit must read \"Photo: <author>, Wikimedia Commons, <licence>\"");
		return false;
	}
	if (C.Len() > MaxCreditLength)
	{
		Why = FString::Printf(TEXT("the credit is %d characters (max %d); credits are never cut"), C.Len(), MaxCreditLength);
		return false;
	}
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("data/backgrounds") / Name);
	FImage Source;
	if (!FImageUtils::LoadImage(*Path, Source))
	{
		Why = FString::Printf(TEXT("couldn't read %s"), *Path);
		return false;
	}
	Source.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	const int32 W = FMath::Min(WorkWidth, Source.SizeX);
	const int32 H = FMath::Max(1, FMath::RoundToInt(float(Source.SizeY) * W / Source.SizeX));
	FImage Work;
	Source.ResizeTo(Work, W, H, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	TArray<FColor> Px;
	Px.SetNumUninitialized(W * H);
	FMemory::Memcpy(Px.GetData(), Work.RawData.GetData(), W * H * sizeof(FColor));
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		BoxPass(Px, W, H, BlurRadius, true);
		BoxPass(Px, W, H, BlurRadius, false);
	}
	double Sum = 0.0;
	float Max = 0.f;
	for (FColor& P : Px)
	{
		P.R = uint8(P.R * Brightness);
		P.G = uint8(P.G * Brightness);
		P.B = uint8(P.B * Brightness);
		P.A = 255;
		const float L = 0.299f * P.R + 0.587f * P.G + 0.114f * P.B;
		Sum += L;
		Max = FMath::Max(Max, L);
	}
	MeanLuma = float(Sum / Px.Num());
	MaxLuma = Max;
	UTexture2D* Tex = FImageUtils::CreateTexture2DFromImage(FImageView(Px.GetData(), W, H, EGammaSpace::sRGB));
	if (!Tex)
	{
		Why = TEXT("couldn't make a texture from the photo");
		return false;
	}
	PhotoTexture = Tex;
	Aspect = float(W) / H;

	if (!PhotoMID)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
		if (!Base)
		{
			Why = TEXT("the engine material Widget3DPassThrough_Opaque is missing");
			return false;
		}
		PhotoMID = UMaterialInstanceDynamic::Create(Base, this);
		Photo->SetMaterial(0, PhotoMID);
	}
	PhotoMID->SetTextureParameterValue(TEXT("SlateUI"), PhotoTexture);

	ShownFile = Name;
	ShownCredit = C;
	PlacePhoto();
	// A new photo fades up from black; one replacing another cuts through black quickly.
	Fade = 0.f;
	FadeTarget = 1.f;
	SetTint(0.f);
	Photo->SetVisibility(true);
	bPhotoOn = true;
	DriftClock = 0.0;
	RefreshContent();
	if (!bOnAir)
	{
		TakeIn();
	}
	if (!Ticker.IsValid())
	{
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCBackdrop::OnTicker));
	}
	UE_LOG(LogCCBackdrop, Log, TEXT("%s: photo %s (mean luma %.0f, brightest %.0f), credit \"%s\""), *GetName(), *Name, MeanLuma, MaxLuma, *C);
	return true;
}

void ACCBackdrop::HidePhoto()
{
	FadeTarget = 0.f;
	if (bOnAir)
	{
		TakeOut();
	}
	UE_LOG(LogCCBackdrop, Log, TEXT("%s: photo off (plain black)"), *GetName());
}

void ACCBackdrop::PlacePhoto()
{
	UWorld* World = GetWorld();
	ACameraActor* Cam = World ? CCBackdrop::FindProgramCamera(World) : nullptr;
	if (!Cam || !Cam->GetCameraComponent())
	{
		return;
	}
	FMinimalViewInfo View;
	Cam->GetCameraComponent()->GetCameraView(0.f, View);
	const FRotationMatrix Axes(View.Rotation);
	const FVector F = Axes.GetUnitAxis(EAxis::X), R = Axes.GetUnitAxis(EAxis::Y), U = Axes.GetUnitAxis(EAxis::Z);
	// The graphics plane's distance (this actor stands on it), then the photo's, DepthFactor times further back.
	const float D0 = FMath::Max(10.f, float(FVector::DotProduct(GetActorLocation() - View.Location, F)));
	const float Dist = D0 * (1.f + DepthFactor);
	const float HalfW = Dist * FMath::Tan(FMath::DegreesToRadians(View.FOV) * 0.5f);
	const float HalfH = HalfW * CCCanvas::Height / CCCanvas::Width;
	FrameWorldWidth = 2.f * HalfW;
	// Cover the frame (with margin) at the photo's own aspect: crop, never stretch.
	float PlaneW = 2.f * HalfW * CoverMargin, PlaneH = PlaneW / Aspect;
	if (PlaneH < 2.f * HalfH * CoverMargin)
	{
		PlaneH = 2.f * HalfH * CoverMargin;
		PlaneW = PlaneH * Aspect;
	}
	// Plane mesh: 100x100 in its XY, facing +Z. Face the camera; X along the frame's right, Y down.
	const FMatrix M(R, -U, -F, FVector::ZeroVector);
	PhotoBase = FTransform(M.Rotator(), View.Location + F * Dist, FVector(PlaneW / 100.f, PlaneH / 100.f, 1.f));
	Photo->SetWorldTransform(PhotoBase);
}

bool ACCBackdrop::CreditCovered() const
{
	const FBox2D Mine = GetCanvasRect();
	for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
	{
		const ACCGraphicBase* Other = *It;
		if (Other == this || !Other->bOnAir || Other->Slot == ECCSlot::Backdrop)
		{
			continue;
		}
		const FBox2D Theirs = Other->GetCanvasRect();
		if (Mine.Min.X < Theirs.Max.X && Theirs.Min.X < Mine.Max.X && Mine.Min.Y < Theirs.Max.Y && Theirs.Min.Y < Mine.Max.Y)
		{
			return true;
		}
	}
	return false;
}

void ACCBackdrop::SetTint(float Amount)
{
	if (PhotoMID)
	{
		PhotoMID->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(Amount, Amount, Amount, 1.f));
	}
}

bool ACCBackdrop::OnTicker(float DeltaSeconds)
{
	if (!IsValid(this) || !Photo)
	{
		return true;
	}
	const float Step = DeltaSeconds / FMath::Max(0.05f, FadeSeconds);
	Fade = FadeTarget > Fade ? FMath::Min(FadeTarget, Fade + Step) : FMath::Max(FadeTarget, Fade - Step);
	SetTint(FMath::SmoothStep(0.f, 1.f, Fade));
	if (Fade <= 0.f && FadeTarget <= 0.f && bPhotoOn)
	{
		bPhotoOn = false;
		Photo->SetVisibility(false);
		ShownFile.Reset();
		ShownCredit.Reset();
		RefreshContent();
	}
	if (bPhotoOn)
	{
		DriftClock += DeltaSeconds;
		const float A = DriftFraction * FrameWorldWidth;
		const float X = A * FMath::Sin(2.f * PI * DriftClock / DriftSeconds);
		const float Y = 0.5f * A * FMath::Sin(2.f * PI * DriftClock / (DriftSeconds * 1.37f));
		const FRotationMatrix Axes(PhotoBase.Rotator());
		FTransform Now = PhotoBase;
		Now.AddToTranslation(Axes.GetUnitAxis(EAxis::X) * X + Axes.GetUnitAxis(EAxis::Y) * Y);
		Photo->SetWorldTransform(Now);
		const float PxPerUnit = FrameWorldWidth > 0.f ? CCCanvas::Width / FrameWorldWidth : 0.f;
		DriftPx = FString::Printf(TEXT("%.1f,%.1f"), X * PxPerUnit, Y * PxPerUnit);
	}
	const bool bShow = bPhotoOn && FadeTarget > 0.f && !CreditCovered();
	if (bShow != bCreditShown)
	{
		bCreditShown = bShow;
		ApplyLayout();
	}
	return true;
}

void ACCBackdrop::ApplyLook()
{
	const FCCPalette& Pal = SharedPalette();
	ApplyShapeColor(CreditPlate, PlateMID, Pal.PanelDeep);
	ApplyTextStyle(PhotoCreditText, Pal.TextDim);
}

void ACCBackdrop::ApplyLayout()
{
	using namespace CCBackdrop;
	PlaceText(PhotoCreditText, BoxW - CreditPad, BoxH * 0.5f, CreditSize, LayerText);
	PhotoCreditText->SetHorizontalAlignment(EHTA_Right);
	// Plate (with its edge) and text together, only while the credit has its spot to itself: a hidden credit is a
	// zero-size plate, which PlaceBox hides along with its edge.
	const bool bShow = bCreditShown && IsShowing();
	const FBox2D B = GetLayoutBounds();
	PlaceBox(CreditPlate, B.Min.X, 0.f, bShow ? B.GetSize().X : 0.f, BoxH, LayerPlate);
	if (PhotoCreditText->IsVisible() != bShow)
	{
		PhotoCreditText->SetVisibility(bShow);
	}
}

void ACCBackdrop::RefreshContent()
{
	PhotoCreditText->SetText(FText::FromString(ShownCredit));
	bCreditShown = bPhotoOn && FadeTarget > 0.f && !CreditCovered();
	ApplyLayout();
}

void ACCBackdrop::BeginDestroy()
{
	if (Ticker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
		Ticker.Reset();
	}
	Super::BeginDestroy();
}
