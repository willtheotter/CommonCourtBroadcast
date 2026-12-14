#include "CCCameraRig.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/TextRenderComponent.h"
#include "CCBackdrop.h"
#include "CCCreditStrip.h"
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

	/** One axis of a push: the anchor A and the largest scale so [Lo, Hi] grown by S about A stays inside [Min, Max]. */
	float MaxScale(float Lo, float Hi, float Min, float Max)
	{
		return Hi - Lo > 1.f ? FMath::Max(1.f, (Max - Min) / (Hi - Lo)) : 100.f;
	}
	float Anchor(float Lo, float Hi, float Min, float Max, float S)
	{
		const float Centre = (Lo + Hi) * 0.5f;
		if (S <= 1.0001f)
		{
			return Centre;
		}
		// A + S(Lo - A) >= Min  and  A + S(Hi - A) <= Max.
		const float From = (S * Hi - Max) / (S - 1.f);
		const float To = (S * Lo - Min) / (S - 1.f);
		return From <= To ? FMath::Clamp(Centre, From, To) : (From + To) * 0.5f;
	}

	/** Where the frame check will find these graphics' parts (their bounds, projected) with the camera at Location
	 *  and Rotation: the union, in canvas px. False if nothing visible projects. */
	bool PredictCovered(const TArray<ACCGraphicBase*>& Graphics, const FVector& Location, const FRotator& Rotation, float FOV, FBox2D& Out)
	{
		const FRotationMatrix Axes(Rotation);
		const FVector Fwd = Axes.GetUnitAxis(EAxis::X), Right = Axes.GetUnitAxis(EAxis::Y), Up = Axes.GetUnitAxis(EAxis::Z);
		const float TanX = FMath::Tan(FMath::DegreesToRadians(FOV) * 0.5f);
		const float TanY = TanX * CCCanvas::Height / CCCanvas::Width;
		Out = FBox2D(ForceInit);
		for (ACCGraphicBase* Graphic : Graphics)
		{
			TArray<UPrimitiveComponent*> Parts;
			Graphic->GetComponents(Parts);
			for (UPrimitiveComponent* Part : Parts)
			{
				const UTextRenderComponent* Text = Cast<UTextRenderComponent>(Part);
				if (!Part->IsVisible() || Part->bHiddenInGame || (Text && Text->Text.ToString().TrimStartAndEnd().IsEmpty()))
				{
					continue;
				}
				const FBox Box = Part->Bounds.GetBox();
				for (int32 C = 0; C < 8; ++C)
				{
					const FVector D = FVector(C & 1 ? Box.Max.X : Box.Min.X, C & 2 ? Box.Max.Y : Box.Min.Y, C & 4 ? Box.Max.Z : Box.Min.Z) - Location;
					const float Z = FVector::DotProduct(D, Fwd);
					if (Z > 1.f)
					{
						Out += FVector2D((FVector::DotProduct(D, Right) / Z / TanX + 1.f) * 0.5f * CCCanvas::Width,
							(1.f - FVector::DotProduct(D, Up) / Z / TanY) * 0.5f * CCCanvas::Height);
					}
				}
			}
		}
		return Out.bIsValid;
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
	ReleaseRiders();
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

ACCBackdrop* ACCCameraRig::FindOrSpawnBackdrop()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	if (TActorIterator<ACCBackdrop> It(World); It)
	{
		return *It;
	}
	// It stands on the graphics plane like every graphic: copy a placed one's plane and facing.
	TActorIterator<ACCGraphicBase> First(World);
	const ACCGraphicBase* Placed = First ? *First : nullptr;
	if (!Placed)
	{
		UE_LOG(LogCCCamera, Warning, TEXT("%s: no graphic placed in the level to take the graphics plane from"), *GetName());
		return nullptr;
	}
	const float CentreX = ACCBackdrop::CanvasRight - ACCBackdrop::BoxW * 0.5f;
	const float CentreY = ACCBackdrop::CanvasTop + ACCBackdrop::BoxH * 0.5f;
	const FVector Location(CCCanvas::OriginX - CentreX, Placed->GetActorLocation().Y, CCCanvas::OriginZ - CentreY);
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.Name = TEXT("CCBackdrop_0");
	Params.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACCBackdrop* Backdrop = World->SpawnActor<ACCBackdrop>(Location, Placed->GetActorRotation(), Params);
	if (Backdrop)
	{
		UE_LOG(LogCCCamera, Log, TEXT("%s: spawned %s (transient) for the background photo"), *GetName(), *Backdrop->GetName());
	}
	return Backdrop;
}

void ACCCameraRig::SetBackground(const FString& File, const FString& Credit)
{
	ACCBackdrop* Backdrop = FindOrSpawnBackdrop();
	if (!Backdrop)
	{
		UE_LOG(LogCCCamera, Warning, TEXT("%s: SetBackground refused: no backdrop"), *GetName());
		return;
	}
	FString Why;
	if (!Backdrop->ShowClip(File, Credit, Why))
	{
		UE_LOG(LogCCCamera, Warning, TEXT("%s: SetBackground refused: %s"), *GetName(), *Why);
		return;
	}
	ShownBackground = Backdrop->ShownFile;
	ShownPhotoCredit = Backdrop->ShownCredit;
	ACCCreditStrip::EnsureFor(Backdrop);   // the photo's credit is listed in the credit strip
	UE_LOG(LogCCCamera, Log, TEXT("%s: SetBackground(%s)"), *GetName(), *ShownBackground);
}

void ACCCameraRig::ClearBackground()
{
	for (TActorIterator<ACCBackdrop> It(GetWorld()); It; ++It)
	{
		It->HideClip();
	}
	ShownBackground.Reset();
	ShownPhotoCredit.Reset();
	UE_LOG(LogCCCamera, Log, TEXT("%s: ClearBackground (plain black)"), *GetName());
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
	float NewTravel = PushAmount;
	float NewScale = 1.f / (1.f - PushAmount);
	const FString F = Focus.TrimStartAndEnd();
	if (bPush)
	{
		FVector2D Centre(CCCanvas::Width * 0.5f, CCCanvas::Height * 0.5f);
		// What grows: the named on-air graphic (every other graphic rides with the camera and stays put on
		// screen), or with no focus every on-air graphic, around the frame centre.
		TArray<ACCGraphicBase*> Growing;
		FBox2D R(ForceInit);
		// Its room: title safe, less a gap to every other on-air graphic beside it (they stay put on screen).
		FVector2D RoomMin(CCCanvas::SafeX, CCCanvas::SafeY);
		FVector2D RoomMax(CCCanvas::Width - CCCanvas::SafeX, CCCanvas::Height - CCCanvas::SafeY);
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
			Growing.Add(Graphic);
			R = Graphic->GetCanvasRect();
			constexpr float Gap = 8.f;
			for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
			{
				if (*It == Graphic || !It->bOnAir)
				{
					continue;
				}
				const FBox2D O = It->GetCanvasRect();
				// Apart on an axis: the larger clear distance decides which way it limits the growth.
				const float Above = R.Min.Y - O.Max.Y, Below = O.Min.Y - R.Max.Y;
				const float Left = R.Min.X - O.Max.X, Right = O.Min.X - R.Max.X;
				const float ApartY = FMath::Max(Above, Below), ApartX = FMath::Max(Left, Right);
				if (ApartY < -0.5f && ApartX < -0.5f)
				{
					continue; // overlapping already: nothing to keep clear of
				}
				if (ApartY >= ApartX)
				{
					if (Above >= Below) { RoomMin.Y = FMath::Max(RoomMin.Y, FMath::Min(O.Max.Y + Gap, R.Min.Y)); }
					else { RoomMax.Y = FMath::Min(RoomMax.Y, FMath::Max(O.Min.Y - Gap, R.Max.Y)); }
				}
				else
				{
					if (Left >= Right) { RoomMin.X = FMath::Max(RoomMin.X, FMath::Min(O.Max.X + Gap, R.Min.X)); }
					else { RoomMax.X = FMath::Min(RoomMax.X, FMath::Max(O.Min.X - Gap, R.Max.X)); }
				}
			}
		}
		else
		{
			for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
			{
				if (It->bOnAir)
				{
					Growing.Add(*It);
					R += It->GetCanvasRect();
				}
			}
		}
		if (R.bIsValid)
		{
			// A graphic already past the edge at rest can't be brought back in by a push: its room starts where it is.
			RoomMin = FVector2D(FMath::Min(RoomMin.X, R.Min.X), FMath::Min(RoomMin.Y, R.Min.Y));
			RoomMax = FVector2D(FMath::Max(RoomMax.X, R.Max.X), FMath::Max(RoomMax.Y, R.Max.Y));

			// Solve for the zoom and the anchor in the room, then check the peak the way the frame check will see it
			// (every visible part's bounds, projected from the peak camera position: parts in front of the canvas
			// plane grow a little more). If it spills, shrink the room on that side by the spill and solve again:
			// the anchor stays inside the room and the zoom comes down. After eight tries it doesn't zoom at all.
			FMinimalViewInfo View;
			Cam->GetCameraComponent()->GetCameraView(0.f, View);
			FVector2D InMin = RoomMin, InMax = RoomMax;
			bool bFits = false;
			for (int32 Try = 0; Try < 8 && !bFits; ++Try)
			{
				float S = FMath::Min3(1.f / (1.f - PushAmount), CCCameraRig::MaxScale(R.Min.X, R.Max.X, InMin.X, InMax.X),
					CCCameraRig::MaxScale(R.Min.Y, R.Max.Y, InMin.Y, InMax.Y));
				S = FMath::Max(1.f, S - 0.005f);   // parts sit a hair in front of the canvas plane: keep half a percent back
				NewScale = S;
				NewTravel = 1.f - 1.f / S;
				Centre = FVector2D(CCCameraRig::Anchor(R.Min.X, R.Max.X, InMin.X, InMax.X, S), CCCameraRig::Anchor(R.Min.Y, R.Max.Y, InMin.Y, InMax.Y, S));
				if (S <= 1.0001f)
				{
					bFits = true;
					break;
				}
				const FVector Aim(CCCanvas::OriginX - Centre.X, 100.f, CCCanvas::OriginZ - Centre.Y);
				FBox2D Peak;
				if (!CCCameraRig::PredictCovered(Growing, FMath::Lerp(ProgramLocation, Aim, NewTravel), ProgramRotation, View.FOV, Peak))
				{
					bFits = true;
					break;
				}
				const FVector2D SpillMin(FMath::Max(0.f, RoomMin.X - Peak.Min.X), FMath::Max(0.f, RoomMin.Y - Peak.Min.Y));
				const FVector2D SpillMax(FMath::Max(0.f, Peak.Max.X - RoomMax.X), FMath::Max(0.f, Peak.Max.Y - RoomMax.Y));
				bFits = SpillMin.IsNearlyZero(0.5f) && SpillMax.IsNearlyZero(0.5f);
				if (!bFits)
				{
					UE_LOG(LogCCCamera, Log, TEXT("%s: PushIn at %.1f%% would spill %.0f/%.0f/%.0f/%.0f px (left/top/right/bottom); trying smaller"),
						*GetName(), (S - 1.f) * 100.f, SpillMin.X, SpillMin.Y, SpillMax.X, SpillMax.Y);
					InMin += SpillMin + FVector2D(SpillMin.X > 0.f ? 1.f : 0.f, SpillMin.Y > 0.f ? 1.f : 0.f);
					InMax -= SpillMax + FVector2D(SpillMax.X > 0.f ? 1.f : 0.f, SpillMax.Y > 0.f ? 1.f : 0.f);
				}
			}
			if (!bFits)
			{
				NewScale = 1.f;
				NewTravel = 0.f;
				Centre = R.GetCenter();
			}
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
	ReleaseRiders();
	Cam->SetActorLocationAndRotation(ProgramLocation, ProgramRotation);

	// Every graphic but the focus (or, for the orbit, the shot chart) rides with the camera.
	const ACCGraphicBase* Still = nullptr;
	for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
	{
		if (bPush ? (!F.IsEmpty() && CCCameraRig::NameMatches(*It, F)) : It->IsA<ACCShotChart>())
		{
			Still = *It;
		}
	}
	for (TActorIterator<ACCGraphicBase> It(GetWorld()); It; ++It)
	{
		if (*It != Still && (bPush ? !F.IsEmpty() : true))
		{
			Riders.Add({ *It, It->GetActorLocation(), It->GetActorQuat() });
		}
	}
	PushTravel = bPush ? NewTravel : 0.f;
	PushScale = bPush ? 1.f / (1.f - NewTravel) : 1.f;
	PushAnchor = bPush ? FString::Printf(TEXT("%.0f,%.0f"), CCCanvas::OriginX - NewTarget.X, CCCanvas::OriginZ - NewTarget.Z) : FString();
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
	if (bPush)
	{
		UE_LOG(LogCCCamera, Log, TEXT("%s: PushIn grows the focus %.1f%% around %s (%d graphics ride with the camera)"),
			*GetName(), (PushScale - 1.f) * 100.f, *PushAnchor, Riders.Num());
	}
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
		const FVector Location = FMath::Lerp(ProgramLocation, Target, PushTravel * Amount);
		Cam->SetActorLocationAndRotation(Location, ProgramRotation);
		PlaceRiders(Location - ProgramLocation, FQuat::Identity, FVector::ZeroVector);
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
	PlaceRiders(FVector::ZeroVector, Turn, Target);
	return true;
}

void ACCCameraRig::PlaceRiders(const FVector& Delta, const FQuat& Turn, const FVector& Pivot)
{
	// Moved exactly as the camera is (translated, or turned about the pivot), so each stays put on screen.
	for (const FRider& R : Riders)
	{
		if (ACCGraphicBase* G = R.Graphic.Get())
		{
			const FVector Location = Pivot + Turn.RotateVector(R.Location - Pivot) + Delta;
			G->SetActorLocationAndRotation(Location, Turn * R.Rotation);
			// GetCanvasRect still reports the program rectangle (the turn of the orbit is small; only the move counts).
			G->RideOffset = Location - R.Location;
		}
	}
}

void ACCCameraRig::ReleaseRiders()
{
	for (const FRider& R : Riders)
	{
		if (ACCGraphicBase* G = R.Graphic.Get())
		{
			G->SetActorLocationAndRotation(R.Location, R.Rotation);
			G->RideOffset = FVector::ZeroVector;
		}
	}
	Riders.Reset();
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
	ReleaseRiders();
	Move = EMove::None;
	Elapsed = 0.f;
	CurrentPreset = TEXT("Program");
	CurrentFocus.Reset();
	bOnProgramFrame = true;
}
