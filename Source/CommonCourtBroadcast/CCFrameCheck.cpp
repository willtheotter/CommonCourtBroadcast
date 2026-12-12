#include "CCFrameCheck.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CCGraphicBase.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "TextureResource.h"

DEFINE_LOG_CATEGORY_STATIC(LogCCFrameCheck, Log, All);

namespace CCFrameCheck
{
	constexpr int32 Width = 1920;
	constexpr int32 Height = 1080;
	constexpr int32 MinBox = 6;
	constexpr float MinContrast = 40.f;  // luminance 0-255 between the darkest and brightest pixel of a box
	constexpr float MaxInk = 0.72f;      // letters never fill this much of their box; a block does
	constexpr float MinInk = 0.03f;
	constexpr float MinSwitches = 2.5f;  // average ink/background changes along a row; a block gives ~0-2

	float Luma(const FColor& C)
	{
		return 0.2126f * C.R + 0.7152f * C.G + 0.0722f * C.B;
	}

	UWorld* EditorOrPlayWorld()
	{
		UWorld* Found = nullptr;
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			if (Ctx.WorldType == EWorldType::PIE && Ctx.World())
			{
				return Ctx.World();
			}
			if (Ctx.WorldType == EWorldType::Editor && Ctx.World())
			{
				Found = Ctx.World();
			}
		}
		return Found;
	}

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

TArray<FString> UCCFrameCheck::CheckProgramText()
{
	using namespace CCFrameCheck;
	TArray<FString> Out;
	UWorld* World = EditorOrPlayWorld();
	ACameraActor* Camera = World ? FindProgramCamera(World) : nullptr;
	if (!Camera || !Camera->GetCameraComponent())
	{
		Out.Add(TEXT("error|no camera actor labelled ProgramCamera in the level (docs/FRAME.md C)"));
		return Out;
	}

	// The camera's own view: location, rotation, horizontal FOV (cine filmback and focal length) and post process.
	FMinimalViewInfo View;
	Camera->GetCameraComponent()->GetCameraView(0.f, View);

	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), NAME_None, RF_Transient);
	Target->ClearColor = FLinearColor::Black;
	Target->InitCustomFormat(Width, Height, PF_B8G8R8A8, /*bForceLinearGamma*/ false);

	USceneCaptureComponent2D* Capture = NewObject<USceneCaptureComponent2D>(GetTransientPackage(), NAME_None, RF_Transient);
	Capture->bCaptureEveryFrame = false;
	Capture->bCaptureOnMovement = false;
	Capture->CaptureSource = SCS_FinalColorLDR;
	Capture->ProjectionType = ECameraProjectionMode::Perspective;
	Capture->FOVAngle = View.FOV;
	Capture->TextureTarget = Target;
	Capture->PostProcessSettings = View.PostProcessSettings;
	Capture->PostProcessBlendWeight = 1.f;
	// One still frame: no temporal history to blend, no motion.
	Capture->ShowFlags.SetTemporalAA(false);
	Capture->ShowFlags.SetMotionBlur(false);
	Capture->SetWorldLocationAndRotation(View.Location, View.Rotation);
	Capture->RegisterComponentWithWorld(World);
	Capture->CaptureScene();
	FlushRenderingCommands();

	TArray<FColor> Pixels;
	FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
	const bool bRead = Resource && Resource->ReadPixels(Pixels) && Pixels.Num() == Width * Height;
	Capture->UnregisterComponent();
	Capture->DestroyComponent();
	if (!bRead)
	{
		Out.Add(TEXT("error|couldn't read the captured frame"));
		return Out;
	}
	for (FColor& P : Pixels)
	{
		P.A = 255;
	}

	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CCChecks"));
	IFileManager::Get().MakeDirectory(*Dir, true);
	const FString Png = Dir / TEXT("program.png");
	FImageUtils::SaveImageByExtension(*Png, FImageView(Pixels.GetData(), Width, Height, EGammaSpace::sRGB));

	// World point -> frame pixel through the camera (horizontal FOV, 16:9).
	const FRotationMatrix Axes(View.Rotation);
	const FVector Fwd = Axes.GetUnitAxis(EAxis::X), Right = Axes.GetUnitAxis(EAxis::Y), Up = Axes.GetUnitAxis(EAxis::Z);
	const float TanX = FMath::Tan(FMath::DegreesToRadians(View.FOV) * 0.5f);
	const float TanY = TanX * Height / Width;
	auto Project = [&](const FVector& P, FVector2D& Px)
	{
		const FVector D = P - View.Location;
		const float Z = FVector::DotProduct(D, Fwd);
		if (Z <= 1.f)
		{
			return false;
		}
		Px.X = (FVector::DotProduct(D, Right) / Z / TanX + 1.f) * 0.5f * Width;
		Px.Y = (1.f - FVector::DotProduct(D, Up) / Z / TanY) * 0.5f * Height;
		return true;
	};

	int32 Strings = 0, Problems = 0;
	for (TActorIterator<ACCGraphicBase> It(World); It; ++It)
	{
		ACCGraphicBase* Graphic = *It;
		if (!Graphic->bOnAir)
		{
			continue;
		}
		TArray<UTextRenderComponent*> Texts;
		Graphic->GetComponents(Texts);
		for (UTextRenderComponent* Text : Texts)
		{
			if (!Text->IsVisible() || Text->Text.IsEmpty() || Text->Text.ToString().TrimStartAndEnd().IsEmpty())
			{
				continue;
			}
			const FBox Box = Text->Bounds.GetBox();
			FBox2D Rect(ForceInit);
			bool bInFront = true;
			for (int32 C = 0; C < 8; ++C)
			{
				FVector2D Px;
				bInFront &= Project(FVector(C & 1 ? Box.Max.X : Box.Min.X, C & 2 ? Box.Max.Y : Box.Min.Y, C & 4 ? Box.Max.Z : Box.Min.Z), Px);
				Rect += Px;
			}
			const int32 X0 = FMath::Clamp(FMath::FloorToInt(Rect.Min.X), 0, Width), X1 = FMath::Clamp(FMath::CeilToInt(Rect.Max.X), 0, Width);
			const int32 Y0 = FMath::Clamp(FMath::FloorToInt(Rect.Min.Y), 0, Height), Y1 = FMath::Clamp(FMath::CeilToInt(Rect.Max.Y), 0, Height);
			const int32 W = X1 - X0, H = Y1 - Y0;
			const FString Head = FString::Printf(TEXT("%s|%s|%d,%d,%d,%d"), *Graphic->GetName(), *Text->GetName(), X0, Y0, W, H);
			++Strings;
			if (!bInFront || W < 1 || H < MinBox)
			{
				Out.Add(Head + TEXT("|||SMALL|"));
				continue;
			}

			// The text's own colour, as it should come out (palette colours are sRGB; see ToTextColor).
			const FColor Want = Graphic->bLinearizeTextColors ? Text->TextRenderColor.ReinterpretAsLinear().ToFColor(true) : Text->TextRenderColor;
			const float WantLuma = Luma(Want);
			float Lo = 255.f, Hi = 0.f;
			for (int32 Y = Y0; Y < Y1; ++Y)
			{
				for (int32 X = X0; X < X1; ++X)
				{
					const float L = Luma(Pixels[Y * Width + X]);
					Lo = FMath::Min(Lo, L);
					Hi = FMath::Max(Hi, L);
				}
			}
			FString Verdict;
			float Ink = 0.f, Switches = 0.f;
			int32 InkLeft = -1, InkRight = -1; // frame columns holding ink
			if (Hi - Lo < MinContrast)
			{
				// One flat colour: a block of the text colour, or nothing but background.
				Ink = FMath::Abs((Lo + Hi) * 0.5f - WantLuma) < MinContrast ? 1.f : 0.f;
				Verdict = Ink > 0.5f ? TEXT("SOLID") : TEXT("MISSING");
			}
			else
			{
				// Ink is the side of the midpoint nearer the text's colour.
				const float Mid = (Lo + Hi) * 0.5f;
				const bool bInkBright = FMath::Abs(Hi - WantLuma) <= FMath::Abs(Lo - WantLuma);
				int32 InkCount = 0, SwitchCount = 0;
				for (int32 Y = Y0; Y < Y1; ++Y)
				{
					bool bPrev = false;
					for (int32 X = X0; X < X1; ++X)
					{
						const bool bInk = (Luma(Pixels[Y * Width + X]) > Mid) == bInkBright;
						InkCount += bInk;
						if (bInk)
						{
							InkLeft = InkLeft < 0 ? X : FMath::Min(InkLeft, X);
							InkRight = FMath::Max(InkRight, X);
						}
						SwitchCount += X > X0 && bInk != bPrev;
						bPrev = bInk;
					}
				}
				Ink = float(InkCount) / (W * H);
				Switches = float(SwitchCount) / H;
				// One letter on its own (a ticker letter, a position) crosses a row only a couple of times even when
				// drawn right, so it is judged on how much of its cell it fills; a string also on its row switches.
				const bool bOneLetter = Text->Text.ToString().TrimStartAndEnd().Len() == 1;
				const bool bBlock = Ink > MaxInk || (!bOneLetter && Switches < MinSwitches && Ink > 0.4f);
				Verdict = bBlock ? TEXT("SOLID") : Ink < MinInk ? TEXT("MISSING") : TEXT("OK");
			}
			if (W < MinBox)
			{
				// Too narrow to judge the shape ("1", "I"), but its ink columns still count for overlap.
				Verdict = TEXT("SMALL");
			}
			Problems += Verdict != TEXT("OK") && Verdict != TEXT("SMALL");
			Out.Add(FString::Printf(TEXT("%s|%.2f|%.1f|%s|%s"), *Head, Ink, Switches, *Verdict,
				InkLeft >= 0 ? *FString::Printf(TEXT("%d,%d"), InkLeft, InkRight) : TEXT("")));
		}
	}
	Out.Insert(FString::Printf(TEXT("frame|%dx%d|%s|%d|%d"), Width, Height, *Png, Strings, Problems), 0);
	UE_LOG(LogCCFrameCheck, Log, TEXT("CheckProgramText: %d strings, %d problem(s); frame saved to %s"), Strings, Problems, *Png);
	return Out;
}
