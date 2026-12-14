#include "CCBackdrop.h"

#include "CCGraphicsSettings.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FileMediaSource.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCBackdrop, Log, All);

namespace CCBackdrop
{
	constexpr int32 MaxCreditLength = 72;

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
}

bool ACCBackdrop::ShowClip(const FString& File, const FString& Credit, FString& Why)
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
	if (Name.IsEmpty() || Name.StartsWith(TEXT(".")) || !Name.EndsWith(TEXT(".mp4")))
	{
		Why = FString::Printf(TEXT("\"%s\" isn't an .mp4 file name"), *Name);
		return false;
	}
	if (C.IsEmpty() || !(C.StartsWith(TEXT("Video: ")) || C.StartsWith(TEXT("Photo: "))) || !C.Contains(TEXT("Wikimedia Commons")))
	{
		Why = TEXT("the credit must read \"Video: <author>, Wikimedia Commons, <licence>\" (or \"Photo: ...\" for a clip made from a photo)");
		return false;
	}
	if (C.Len() > MaxCreditLength)
	{
		Why = FString::Printf(TEXT("the credit is %d characters (max %d); credits are never cut"), C.Len(), MaxCreditLength);
		return false;
	}
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("data/backgrounds") / Name);
	if (!FPaths::FileExists(Path))
	{
		Why = FString::Printf(TEXT("couldn't read %s"), *Path);
		return false;
	}

	if (!Player)
	{
		Player = NewObject<UMediaPlayer>(this, TEXT("ClipPlayer"), RF_Transient);
		Player->PlayOnOpen = true;
		Player->SetLooping(true);
		ClipTexture = NewObject<UMediaTexture>(this, TEXT("ClipTexture"), RF_Transient);
		ClipTexture->AutoClear = true;
		ClipTexture->ClearColor = FLinearColor::Black;
		ClipTexture->SetMediaPlayer(Player);
		ClipTexture->UpdateResource();
	}
	ClipSource = NewObject<UFileMediaSource>(this, NAME_None, RF_Transient);
	ClipSource->SetFilePath(Path);
	if (!Player->OpenSource(ClipSource))
	{
		Why = FString::Printf(TEXT("Media Framework couldn't open %s"), *Path);
		return false;
	}
	Player->SetLooping(true);
	Aspect = 16.f / 9.f;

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
	PhotoMID->SetTextureParameterValue(TEXT("SlateUI"), ClipTexture);

	ShownFile = Name;
	ShownCredit = C;
	MeanLuma = MaxLuma = -1.f;   // measured by the next frame check, over what is actually on air
	PlacePhoto();
	// A new clip fades up from black.
	Fade = 0.f;
	FadeTarget = 1.f;
	SetTint(0.f);
	Photo->SetVisibility(true);
	bPhotoOn = true;
	DriftClock = 0.0;
	if (!bOnAir)
	{
		TakeIn();
	}
	if (!Ticker.IsValid())
	{
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCBackdrop::OnTicker));
	}
	UE_LOG(LogCCBackdrop, Log, TEXT("%s: clip %s, credit \"%s\""), *GetName(), *Name, *C);
	return true;
}

void ACCBackdrop::HideClip()
{
	FadeTarget = 0.f;
	if (bOnAir)
	{
		TakeOut();
	}
	UE_LOG(LogCCBackdrop, Log, TEXT("%s: clip off (plain black)"), *GetName());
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
		if (Player)
		{
			Player->Close();
		}
	}
	bClipPlaying = Player && Player->IsPlaying();
	ClipSeconds = Player ? float(Player->GetTime().GetTotalSeconds()) : 0.f;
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
	return true;
}

void ACCBackdrop::ApplyLook()
{
}

void ACCBackdrop::ApplyLayout()
{
}

void ACCBackdrop::RefreshContent()
{
}

void ACCBackdrop::BeginDestroy()
{
	if (Ticker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
		Ticker.Reset();
	}
	if (Player)
	{
		Player->Close();
	}
	Super::BeginDestroy();
}
