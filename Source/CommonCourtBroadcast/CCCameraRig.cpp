#include "CCCameraRig.h"

#include "Camera/CameraActor.h"
#include "CCGraphicBase.h"
#include "CCShotChart.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCCamera, Log, All);

namespace CCCameraRig
{
	float Ease(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	bool NameMatches(const AActor* Actor, const FString& Name)
	{
#if WITH_EDITOR
		if (Actor->GetActorLabel() == Name)
		{
			return true;
		}
#endif
		return Actor->GetName() == Name;
	}
}

ACCCameraRig::ACCCameraRig()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACCCameraRig::BeginDestroy()
{
	if (Ticker.IsValid())
	{
		FTSTicker::RemoveTicker(Ticker);
		Ticker.Reset();
	}
	Super::BeginDestroy();
}

ACameraActor* ACCCameraRig::FindProgramCamera() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ACameraActor> It(World); It; ++It)
	{
		if (CCCameraRig::NameMatches(*It, TEXT("ProgramCamera")) || It->GetName().StartsWith(TEXT("ProgramCamera")))
		{
			return *It;
		}
	}
	return nullptr;
}

void ACCCameraRig::Program()
{
	CameraMove(TEXT("Program"), FString());
}

void ACCCameraRig::TryPushIn()
{
	CameraMove(TEXT("PushIn"), FString());
}

void ACCCameraRig::TryOrbitCourt()
{
	CameraMove(TEXT("OrbitCourt"), FString());
}

void ACCCameraRig::CameraMove(const FString& Preset, const FString& Focus)
{
	ACameraActor* Cam = FindProgramCamera();
	if (!Cam)
	{
		UE_LOG(LogCCCamera, Warning, TEXT("%s: CameraMove refused: no camera actor labelled ProgramCamera in the level"), *GetName());
		return;
	}
	const FString P = Preset.TrimStartAndEnd();
	const bool bPush = P.Equals(TEXT("PushIn"), ESearchCase::IgnoreCase);
	const bool bOrbit = P.Equals(TEXT("OrbitCourt"), ESearchCase::IgnoreCase);
	const bool bProgram = P.Equals(TEXT("Program"), ESearchCase::IgnoreCase);
	if (!bPush && !bOrbit && !bProgram)
	{
		UE_LOG(LogCCCamera, Warning, TEXT("%s: CameraMove refused: unknown preset '%s' (PushIn, OrbitCourt, Program)"), *GetName(), *Preset.Left(40));
		return;
	}

	// The program frame: captured from the camera at rest, so a move never starts from a moved camera.
	if (!bHasProgramFrame || (Move == EMove::None && bOnProgramFrame))
	{
		ProgramLocation = Cam->GetActorLocation();
		ProgramRotation = Cam->GetActorRotation();
		bHasProgramFrame = true;
	}

	if (bProgram)
	{
		Camera = Cam;
		Finish();
		UE_LOG(LogCCCamera, Log, TEXT("%s: CameraMove Program"), *GetName());
		return;
	}

	FVector NewTarget = FVector::ZeroVector;
	const FString F = Focus.TrimStartAndEnd();
	if (bPush)
	{
		// The focus point on the canvas plane: a named on-air graphic's centre, or the frame centre.
		FVector2D Centre(CCCanvas::Width * 0.5f, CCCanvas::Height * 0.5f);
		if (!F.IsEmpty())
		{
			ACCGraphicBase* Graphic = nullptr;
			for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
			{
				if (CCCameraRig::NameMatches(*It, F))
				{
					Graphic = *It;
					break;
				}
			}
			if (!Graphic)
			{
				UE_LOG(LogCCCamera, Warning, TEXT("%s: CameraMove refused: no graphic named '%s' to push in on"), *GetName(), *F.Left(60));
				return;
			}
			if (!Graphic->bOnAir)
			{
				UE_LOG(LogCCCamera, Warning, TEXT("%s: CameraMove refused: %s is not on air"), *GetName(), *F.Left(60));
				return;
			}
			Centre = Graphic->GetCanvasRect().GetCenter();
		}
		NewTarget = FVector(CCCanvas::OriginX - Centre.X, 100.f, CCCanvas::OriginZ - Centre.Y);
	}
	else
	{
		TActorIterator<ACCShotChart> It(GetWorld());
		ACCShotChart* Chart = It ? *It : nullptr;
		if (!Chart || !Chart->bOnAir || !Chart->CourtFloor)
		{
			UE_LOG(LogCCCamera, Warning, TEXT("%s: CameraMove refused: OrbitCourt needs the shot chart on air"), *GetName());
			return;
		}
		NewTarget = Chart->CourtFloor->Bounds.Origin;
	}

	// A move started mid-move begins from the program frame, so moves never stack.
	Camera = Cam;
	Cam->SetActorLocationAndRotation(ProgramLocation, ProgramRotation);
	Move = bPush ? EMove::PushIn : EMove::Orbit;
	Target = NewTarget;
	Elapsed = 0.f;
	CurrentPreset = bPush ? TEXT("PushIn") : TEXT("OrbitCourt");
	CurrentFocus = bPush ? F : FString();
	bOnProgramFrame = false;
	if (!Ticker.IsValid())
	{
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCCameraRig::OnTicker));
	}
	UE_LOG(LogCCCamera, Log, TEXT("%s: CameraMove %s%s"), *GetName(), *CurrentPreset, CurrentFocus.IsEmpty() ? TEXT("") : *(TEXT(" on ") + CurrentFocus));
}

bool ACCCameraRig::OnTicker(float DeltaSeconds)
{
	Elapsed += FMath::Min(DeltaSeconds, 0.1f);
	if (!PlaceCamera())
	{
		Finish();
		return false;
	}
	return true;
}

bool ACCCameraRig::PlaceCamera()
{
	ACameraActor* Cam = Camera.Get();
	if (!Cam || Move == EMove::None)
	{
		return false;
	}
	if (Move == EMove::PushIn)
	{
		const float Out = FMath::Max(PushSeconds, 0.1f);
		const float Back = FMath::Max(ReturnSeconds, 0.1f);
		const float Total = Out + PushHoldSeconds + Back;
		if (Elapsed >= Total)
		{
			return false;
		}
		float Amount = 1.f;
		if (Elapsed < Out)
		{
			Amount = CCCameraRig::Ease(Elapsed / Out);
		}
		else if (Elapsed > Out + PushHoldSeconds)
		{
			Amount = 1.f - CCCameraRig::Ease((Elapsed - Out - PushHoldSeconds) / Back);
		}
		// Along the line to the focus point, rotation unchanged: the focus stays put on screen and grows.
		Cam->SetActorLocationAndRotation(FMath::Lerp(ProgramLocation, Target, PushAmount * Amount), ProgramRotation);
		return true;
	}
	const float Total = FMath::Max(OrbitSeconds, 0.5f);
	if (Elapsed >= Total)
	{
		return false;
	}
	// Out and back on a half sine, eased at both ends; about the court's vertical axis, turning with it.
	const float Angle = OrbitDegrees * FMath::Sin(PI * CCCameraRig::Ease(Elapsed / Total));
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(Angle));
	const FVector Location = Target + Turn.RotateVector(ProgramLocation - Target);
	Cam->SetActorLocationAndRotation(Location, (Turn * ProgramRotation.Quaternion()).Rotator());
	return true;
}

void ACCCameraRig::Finish()
{
	if (Ticker.IsValid())
	{
		FTSTicker::RemoveTicker(Ticker);
		Ticker.Reset();
	}
	if (ACameraActor* Cam = Camera.Get(); Cam && bHasProgramFrame)
	{
		Cam->SetActorLocationAndRotation(ProgramLocation, ProgramRotation);
	}
	Move = EMove::None;
	Elapsed = 0.f;
	CurrentPreset = TEXT("Program");
	CurrentFocus.Reset();
	bOnProgramFrame = true;
}
