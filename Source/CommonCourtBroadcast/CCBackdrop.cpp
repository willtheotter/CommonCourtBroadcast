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
	for (int32 Layer = 0; Layer < 2; ++Layer)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Layer == 0 ? TEXT("Photo") : TEXT("PhotoB"));
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetUsingAbsoluteLocation(true);
		Mesh->SetUsingAbsoluteRotation(true);
		Mesh->SetUsingAbsoluteScale(true);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->CastShadow = false;
		Mesh->SetVisibility(false);
		Mesh->ComponentTags.Add(CCOwnVisibilityTag);
		if (PlaneFinder.Succeeded())
		{
			Mesh->SetStaticMesh(PlaneFinder.Object);
		}
		(Layer == 0 ? Photo : PhotoB) = Mesh;
	}
}

namespace CCBackdrop
{
	bool CheckItem(const FString& Name, const FString& C, FString& Why)
	{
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
			Why = TEXT("each credit must read \"Video: <author>, Wikimedia Commons, <licence>\" (or \"Photo: ...\" for a clip made from a photo)");
			return false;
		}
		if (C.Len() > MaxCreditLength)
		{
			Why = FString::Printf(TEXT("a credit is %d characters (max %d); credits are never cut"), C.Len(), MaxCreditLength);
			return false;
		}
		if (!FPaths::FileExists(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("data/backgrounds") / Name)))
		{
			Why = FString::Printf(TEXT("couldn't read data/backgrounds/%s"), *Name);
			return false;
		}
		return true;
	}
}

bool ACCBackdrop::ShowClip(const FString& File, const FString& Credit, FString& Why)
{
	using namespace CCBackdrop;
	TArray<FString> Files, Credits;
	File.ParseIntoArray(Files, TEXT(";"), true);
	Credit.ParseIntoArrayLines(Credits, true);
	for (FString& F : Files) { F.TrimStartAndEndInline(); }
	for (FString& C : Credits) { C.TrimStartAndEndInline(); }
	if (Files.Num() == 0 || Files.Num() > 4 || Files.Num() != Credits.Num())
	{
		Why = FString::Printf(TEXT("%d file(s) and %d credit line(s): one credit per file, 1 to 4 files"), Files.Num(), Credits.Num());
		return false;
	}
	for (int32 i = 0; i < Files.Num(); ++i)
	{
		if (!CheckItem(Files[i], Credits[i], Why))
		{
			return false;
		}
	}
	if (bPhotoOn && FadeTarget > 0.f && Files == SetFiles)
	{
		return true;   // the same set is already playing: it carries on
	}

	const bool bWasOn = bPhotoOn && FadeTarget > 0.f;
	if (bCrossfading)
	{
		// A new set mid-crossfade: the incoming clip simply becomes the current one.
		XFade = 1.f;
		OnTicker(0.f);
	}
	SetFiles = Files;
	SetCredits = Credits;
	ShownSet = FString::Join(Files, TEXT(";"));
	Crossfades = 0;
	if (bWasOn)
	{
		StartCrossfade(0);
		if (!bCrossfading)
		{
			Why = TEXT("couldn't open the first clip of the set");
			return false;
		}
	}
	else
	{
		Cur = 0;
		if (!OpenOnLayer(Cur, 0, Why))
		{
			return false;
		}
		SetItem = 0;
		LayerMesh(1 - Cur)->SetVisibility(false);
		// The first clip fades up from black.
		Fade = 0.f;
		FadeTarget = 1.f;
		bPhotoOn = true;
		LayerMesh(Cur)->SetVisibility(true);
	}
	SinceSwitch = 0.0;
	MeanLuma = MaxLuma = -1.f;   // measured by the next frame check, over what is actually on air
	PlacePhoto();
	ApplyTints();
	UpdateReadBacks();
	if (!bOnAir)
	{
		TakeIn();
	}
	if (!Ticker.IsValid())
	{
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACCBackdrop::OnTicker));
	}
	UE_LOG(LogCCBackdrop, Log, TEXT("%s: clips %s, credits \"%s\""), *GetName(), *ShownSet, *FString::Join(Credits, TEXT(" / ")));
	return true;
}

bool ACCBackdrop::OpenOnLayer(int32 Layer, int32 Item, FString& Why)
{
	if (Players.Num() < 2)
	{
		Players.SetNum(2);
		Textures.SetNum(2);
		Sources.SetNum(2);
		OpaqueMIDs.SetNum(2);
		TranslucentMIDs.SetNum(2);
	}
	if (!Players[Layer])
	{
		Players[Layer] = NewObject<UMediaPlayer>(this, NAME_None, RF_Transient);
		Players[Layer]->PlayOnOpen = true;
		Textures[Layer] = NewObject<UMediaTexture>(this, NAME_None, RF_Transient);
		Textures[Layer]->AutoClear = true;
		Textures[Layer]->ClearColor = FLinearColor::Black;
		Textures[Layer]->SetMediaPlayer(Players[Layer]);
		Textures[Layer]->UpdateResource();
	}
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("data/backgrounds") / SetFiles[Item]);
	Sources[Layer] = NewObject<UFileMediaSource>(this, NAME_None, RF_Transient);
	Sources[Layer]->SetFilePath(Path);
	if (!Players[Layer]->OpenSource(Sources[Layer]))
	{
		Why = FString::Printf(TEXT("Media Framework couldn't open %s"), *Path);
		return false;
	}
	Players[Layer]->SetLooping(true);
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		TObjectPtr<UMaterialInstanceDynamic>& MID = Kind == 0 ? OpaqueMIDs[Layer] : TranslucentMIDs[Layer];
		if (!MID)
		{
			UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, Kind == 0
				? TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque")
				: TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
			if (!Base)
			{
				Why = TEXT("an engine Widget3DPassThrough material is missing");
				return false;
			}
			MID = UMaterialInstanceDynamic::Create(Base, this);
		}
		MID->SetTextureParameterValue(TEXT("SlateUI"), Textures[Layer]);
	}
	LayerMesh(Layer)->SetMaterial(0, OpaqueMIDs[Layer]);
	LayerItem[Layer] = Item;
	return true;
}

void ACCBackdrop::StartCrossfade(int32 Item)
{
	FString Why;
	const int32 Next = 1 - Cur;
	if (!OpenOnLayer(Next, Item, Why))
	{
		UE_LOG(LogCCBackdrop, Warning, TEXT("%s: crossfade skipped: %s"), *GetName(), *Why);
		return;
	}
	LayerMesh(Next)->SetMaterial(0, TranslucentMIDs[Next]);
	LayerMesh(Next)->SetVisibility(true);
	XFade = 0.f;
	bCrossfading = true;
	PlacePhoto();
	ApplyTints();
	UpdateReadBacks();
	UE_LOG(LogCCBackdrop, Log, TEXT("%s: crossfade to %s"), *GetName(), *SetFiles[Item]);
}

void ACCBackdrop::HideClip()
{
	FadeTarget = 0.f;
	if (bOnAir)
	{
		TakeOut();
	}
	UE_LOG(LogCCBackdrop, Log, TEXT("%s: clips off (plain black)"), *GetName());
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
	// The graphics plane's distance (this actor stands on it), then the clip's, DepthFactor times further back.
	const float D0 = FMath::Max(10.f, float(FVector::DotProduct(GetActorLocation() - View.Location, F)));
	for (int32 Layer = 0; Layer < 2; ++Layer)
	{
		// The incoming layer a little nearer, so it draws over the outgoing one.
		const float Dist = D0 * (1.f + DepthFactor) * (Layer == Cur ? 1.f : 0.98f);
		const float HalfW = Dist * FMath::Tan(FMath::DegreesToRadians(View.FOV) * 0.5f);
		const float HalfH = HalfW * CCCanvas::Height / CCCanvas::Width;
		// Exactly the frame (both 16:9): the clip's mask lines up with the graphics' slots. 0.5 % over hides the edge.
		const FMatrix M(R, -U, -F, FVector::ZeroVector);
		LayerMesh(Layer)->SetWorldTransform(FTransform(M.Rotator(), View.Location + F * Dist,
			FVector(2.f * HalfW * 1.005f / 100.f, 2.f * HalfH * 1.005f / 100.f, 1.f)));
	}
}

void ACCBackdrop::ApplyTints()
{
	const float A = FMath::SmoothStep(0.f, 1.f, Fade);
	for (int32 Layer = 0; Layer < 2; ++Layer)
	{
		const float Opacity = (Layer == Cur || !bCrossfading) ? 1.f : FMath::SmoothStep(0.f, 1.f, XFade);
		for (UMaterialInstanceDynamic* MID : { OpaqueMIDs.IsValidIndex(Layer) ? OpaqueMIDs[Layer].Get() : nullptr,
			TranslucentMIDs.IsValidIndex(Layer) ? TranslucentMIDs[Layer].Get() : nullptr })
		{
			if (MID)
			{
				MID->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(A, A, A, Opacity));
			}
		}
	}
}

void ACCBackdrop::UpdateReadBacks()
{
	const int32 Next = 1 - Cur;
	const bool bTwo = bCrossfading && LayerItem[Next] >= 0;
	const FString CurFile = SetFiles.IsValidIndex(LayerItem[Cur]) ? SetFiles[LayerItem[Cur]] : FString();
	const FString CurCredit = SetCredits.IsValidIndex(LayerItem[Cur]) ? SetCredits[LayerItem[Cur]] : FString();
	if (!bPhotoOn)
	{
		ShownFile.Reset();
		ShownCredit.Reset();
		return;
	}
	ShownFile = bTwo ? CurFile + TEXT(" > ") + SetFiles[LayerItem[Next]] : CurFile;
	ShownCredit = bTwo && SetCredits[LayerItem[Next]] != CurCredit ? CurCredit + TEXT("\n") + SetCredits[LayerItem[Next]] : CurCredit;
}

bool ACCBackdrop::OnTicker(float DeltaSeconds)
{
	if (!IsValid(this) || !Photo || !PhotoB)
	{
		return true;
	}
	const float Step = DeltaSeconds / FMath::Max(0.05f, FadeSeconds);
	Fade = FadeTarget > Fade ? FMath::Min(FadeTarget, Fade + Step) : FMath::Max(FadeTarget, Fade - Step);
	if (Fade <= 0.f && FadeTarget <= 0.f && bPhotoOn)
	{
		bPhotoOn = false;
		bCrossfading = false;
		Photo->SetVisibility(false);
		PhotoB->SetVisibility(false);
		for (UMediaPlayer* P : Players)
		{
			if (P)
			{
				P->Close();
			}
		}
		SetFiles.Reset();
		SetCredits.Reset();
		ShownSet.Reset();
		LayerItem[0] = LayerItem[1] = -1;
	}
	if (bPhotoOn)
	{
		// Locked to the camera: wherever ProgramCamera is now (a push-in, the orbit), the clip fills its frame.
		PlacePhoto();
		SinceSwitch += DeltaSeconds;
		if (bCrossfading)
		{
			XFade = FMath::Min(1.f, XFade + DeltaSeconds / FMath::Max(0.1f, CrossfadeSeconds));
			if (XFade >= 1.f)
			{
				// The incoming clip is the current one: opaque, at the back; the outgoing one closes.
				const int32 Old = Cur;
				Cur = 1 - Cur;
				SetItem = LayerItem[Cur];
				LayerMesh(Cur)->SetMaterial(0, OpaqueMIDs[Cur]);
				LayerMesh(Old)->SetVisibility(false);
				if (Players.IsValidIndex(Old) && Players[Old])
				{
					Players[Old]->Close();
				}
				LayerItem[Old] = -1;
				bCrossfading = false;
				SinceSwitch = 0.0;
				++Crossfades;
				PlacePhoto();
			}
		}
		else if (SetFiles.Num() > 1 && FadeTarget > 0.f && SinceSwitch >= RotateSeconds)
		{
			StartCrossfade((SetItem + 1) % SetFiles.Num());
			SinceSwitch = 0.0;
		}
	}
	ApplyTints();
	UpdateReadBacks();
	UMediaPlayer* P = Players.IsValidIndex(Cur) ? Players[Cur].Get() : nullptr;
	bClipPlaying = bPhotoOn && P && P->IsPlaying();
	ClipSeconds = P ? float(P->GetTime().GetTotalSeconds()) : 0.f;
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
	for (UMediaPlayer* P : Players)
	{
		if (P)
		{
			P->Close();
		}
	}
	Super::BeginDestroy();
}
