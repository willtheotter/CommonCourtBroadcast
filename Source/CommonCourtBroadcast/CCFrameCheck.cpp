#include "CCFrameCheck.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CCBackdrop.h"
#include "CCCreditStrip.h"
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
#include "Containers/Ticker.h"
#include "Misc/FileHelper.h"
#if WITH_EDITOR
#include "Editor.h"
#include "LevelEditorViewport.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogCCFrameCheck, Log, All);

namespace CCFrameCheck
{
	constexpr int32 Width = 1920;
	constexpr int32 Height = 1080;
	constexpr int32 MinBox = 6;
	constexpr int32 MinJudgeHeight = 14; // shorter (the spray chart's 1B / HR labels) is too few rows to judge a shape
	// Smallest letters allowed on air, px at 1920x1080 (the text's size, about its cap-to-descender height):
	// credits and source lines, and everything else (body text, labels, legends).
	// Every on-air letter, credits included, at least 24 px tall at 1920x1080 (ACCGraphicBase::MinTextPx).
	constexpr float MinCreditPx = 24.f;
	constexpr float MinBodyPx = 24.f;
	constexpr float MinContrast = 40.f;  // luminance 0-255 between the darkest and brightest pixel of a box
	constexpr float MaxInk = 0.72f;      // letters never fill this much of their box; a block does
	constexpr float MinInk = 0.03f;
	constexpr float MinSwitches = 2.5f;  // average ink/background changes along a row; a block gives ~0-2
	constexpr float StrayLuma = 32.f;    // brighter than this outside every on-air graphic is something drawn
	constexpr int32 StrayMinPixels = 24; // fewer is noise, not a letter or a mark
	constexpr int32 StrayMargin = 8;     // px around a graphic's box for antialiasing and soft edges
	constexpr float OverlapSlack = 2.f;  // px; touching boxes rounded out to whole pixels don't overlap

	float Luma(const FColor& C)
	{
		return 0.2126f * C.R + 0.7152f * C.G + 0.0722f * C.B;
	}

	FString RectText(const FBox2D& R)
	{
		const int32 X0 = FMath::FloorToInt32(R.Min.X), Y0 = FMath::FloorToInt32(R.Min.Y);
		return FString::Printf(TEXT("%d,%d,%d,%d"), X0, Y0, FMath::CeilToInt32(R.Max.X) - X0, FMath::CeilToInt32(R.Max.Y) - Y0);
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

TArray<FString> UCCFrameCheck::CheckProgramText(const FString& ExpectOnAir, const FString& FrameName)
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

	// The photo behind the graphics, if one is up: the frame is captured with it (what airs: every string's
	// legibility and contrast is judged on top of it) and without it (stray ink, empty plates, off-air graphics).
	ACCBackdrop* Backdrop = nullptr;
	for (TActorIterator<ACCBackdrop> It(World); It; ++It)
	{
		if (It->bPhotoOn)
		{
			Backdrop = *It;
		}
	}
	TArray<FColor> PixelsNoBackdrop;
	auto Grab = [&](AActor* Hide, TArray<FColor>& Into) -> bool
	{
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
	if (Hide)
	{
		Capture->HiddenActors.Add(Hide);
	}
	Capture->RegisterComponentWithWorld(World);
	Capture->CaptureScene();
	FlushRenderingCommands();

	FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
	const bool bRead = Resource && Resource->ReadPixels(Into) && Into.Num() == Width * Height;
	Capture->UnregisterComponent();
	Capture->DestroyComponent();
	for (FColor& P : Into)
	{
		P.A = 255;
	}
	return bRead;
	};
	TArray<FColor> Pixels;
	if (!Grab(nullptr, Pixels) || (Backdrop && !Grab(Backdrop, PixelsNoBackdrop)))
	{
		Out.Add(TEXT("error|couldn't read the captured frame"));
		return Out;
	}
	for (TActorIterator<ACCCreditStrip> It(World); It; ++It)
	{
		if (It->bOnAir)
		{
			Out.Add(FString::Printf(TEXT("@strip|%d|%s|%s"), It->ShownLines.Num(), *FString::Join(It->ShownLines, TEXT(" // ")).Replace(TEXT("|"), TEXT("/")),
				*It->Overflow.Replace(TEXT("|"), TEXT("/"))));
		}
	}
	if (Backdrop)
	{
		// The clip's brightness as it airs: every pixel that is black without the backdrop shows only the clip. It is
		// judged where the graphics are (the left panel, the right card and the bottom band, 40 px around each), the
		// areas the clip is darkened behind; the whole frame's mean is reported too.
		auto NearGraphics = [](int32 X, int32 Y)
		{
			static const int32 Areas[][4] = { { 96, 256, 496, 732 }, { 1224, 56, 1824, 860 }, { 96, 740, 1824, 1022 } };
			for (const auto& A : Areas)
			{
				if (X >= A[0] - 40 && X < A[2] + 40 && Y >= A[1] - 40 && Y < A[3] + 40)
				{
					return true;
				}
			}
			return false;
		};
		TArray<uint8> Lumas;
		Lumas.Reserve(Pixels.Num());
		double Sum = 0.0, AllSum = 0.0;
		int32 AllCount = 0;
		for (int32 i = 0; i < Pixels.Num(); ++i)
		{
			const FColor& Bare = PixelsNoBackdrop[i];
			if (Bare.R + Bare.G + Bare.B <= 6)
			{
				const FColor& P = Pixels[i];
				const uint8 L = uint8(FMath::Clamp(0.299f * P.R + 0.587f * P.G + 0.114f * P.B, 0.f, 255.f));
				AllSum += L;
				++AllCount;
				if (NearGraphics(i % Width, i / Width))
				{
					Lumas.Add(L);
					Sum += L;
				}
			}
		}
		if (Lumas.Num() > 0)
		{
			Lumas.Sort();
			Backdrop->MeanLuma = float(Sum / Lumas.Num());
			Backdrop->MaxLuma = Lumas[FMath::Min(Lumas.Num() - 1, int32(Lumas.Num() * 0.999))];   // ignore single hot pixels
		}
		// The clip fills the frame (cover): the outermost columns are never pure black bars while it is up.
		if (Backdrop->bPhotoOn)
		{
			int32 BlackL = 0, BlackR = 0;
			for (int32 Y = 0; Y < Height; ++Y)
			{
				const FColor& L = Pixels[Y * Width];
				const FColor& R = Pixels[Y * Width + Width - 1];
				BlackL += (L.R + L.G + L.B) <= 1;
				BlackR += (R.R + R.G + R.B) <= 1;
			}
			Out.Add(FString::Printf(TEXT("@edges|%.2f|%.2f"), float(BlackL) / Height, float(BlackR) / Height));
		}
		Out.Add(FString::Printf(TEXT("@backdrop|%s|%.0f|%.0f|%s|%.0f"), *Backdrop->ShownFile, Backdrop->MeanLuma, Backdrop->MaxLuma,
			*Backdrop->ShownCredit.Replace(TEXT("\n"), TEXT(" ;; ")), AllCount > 0 ? AllSum / AllCount : -1.0));
	}

	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CCChecks"));
	IFileManager::Get().MakeDirectory(*Dir, true);
	FString Name = FrameName.IsEmpty() ? FString(TEXT("program")) : FrameName;
	for (TCHAR& Ch : Name)
	{
		Ch = FChar::IsAlnum(Ch) || Ch == TEXT('-') || Ch == TEXT('_') ? Ch : TEXT('_');
	}
	const FString Png = Dir / (Name + TEXT(".png"));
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
			// The letters' size on screen: the text's world size, scaled as drawn, through the camera.
			float SizePx = 0.f;
			{
				const FVector Base = Text->GetComponentLocation();
				const FVector TextUp = Text->GetUpVector() * Text->WorldSize * Text->GetComponentScale().Z;
				FVector2D A, B;
				if (Project(Base, A) && Project(Base + TextUp, B))
				{
					SizePx = FVector2D::Distance(A, B);
				}
			}
			const FString PartName = Text->GetName();
			const bool bCredit = PartName.Contains(TEXT("Credit")) || PartName.Contains(TEXT("Source"));
			const float MinPx = bCredit ? MinCreditPx : MinBodyPx;
			const FString SizeField = FString::Printf(TEXT("|%.1f|%.0f"), SizePx, MinPx);
			if (!bInFront || W < 1 || H < MinBox)
			{
				++Problems;
				Out.Add(Head + TEXT("|||SMALL|") + SizeField);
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
				// One or two letters on their own (a ticker letter, a position, a spray chart's "1B") cross a row only a
				// couple of times even when drawn right, so they are judged on how much of the cell they fill; a
				// longer string also has to switch along its rows.
				const bool bOneLetter = Text->Text.ToString().TrimStartAndEnd().Len() <= 2;
				const bool bBlock = Ink > MaxInk || (!bOneLetter && Switches < MinSwitches && Ink > 0.4f);
				Verdict = bBlock ? TEXT("SOLID") : Ink < MinInk ? TEXT("MISSING") : TEXT("OK");
			}
			if (H < MinJudgeHeight || SizePx < MinPx - 0.5f)
			{
				// Too short to read (or to judge the shape): a failure, whatever the pixels show.
				Verdict = TEXT("SMALL");
			}
			else if (W < MinBox)
			{
				// One thin letter ("1", "I"): tall enough, too narrow to judge the shape; its ink still counts for overlap.
				Verdict = TEXT("NARROW");
			}
			{
				// House style: all caps. A lower-case letter on air fails whatever the pixels show.
				const FString S = Text->Text.ToString();
				if (!S.Equals(S.ToUpper(), ESearchCase::CaseSensitive))
				{
					Verdict = TEXT("CASE");
				}
			}
			Problems += Verdict != TEXT("OK") && Verdict != TEXT("NARROW");
			Out.Add(FString::Printf(TEXT("%s|%.2f|%.1f|%s|%s%s"), *Head, Ink, Switches, *Verdict,
				InkLeft >= 0 ? *FString::Printf(TEXT("%d,%d"), InkLeft, InkRight) : TEXT(""), *SizeField));
		}
	}
	// ---------- Whole frame: what is on air, what renders, where ----------
	// Judged without the photo: what is lit outside the graphics must be nothing but the photo.
	if (Backdrop)
	{
		Pixels = MoveTemp(PixelsNoBackdrop);
	}
	auto ProjectBox = [&](const FBox& Box, FBox2D& Rect)
	{
		Rect = FBox2D(ForceInit);
		bool bInFront = true;
		for (int32 C = 0; C < 8; ++C)
		{
			FVector2D Px;
			bInFront &= Project(FVector(C & 1 ? Box.Max.X : Box.Min.X, C & 2 ? Box.Max.Y : Box.Min.Y, C & 4 ? Box.Max.Z : Box.Min.Z), Px);
			Rect += Px;
		}
		Rect.Min.X = FMath::Clamp(Rect.Min.X, 0.f, float(Width));
		Rect.Max.X = FMath::Clamp(Rect.Max.X, 0.f, float(Width));
		Rect.Min.Y = FMath::Clamp(Rect.Min.Y, 0.f, float(Height));
		Rect.Max.Y = FMath::Clamp(Rect.Max.Y, 0.f, float(Height));
		return bInFront && Rect.Max.X > Rect.Min.X && Rect.Max.Y > Rect.Min.Y;
	};

	TArray<FString> Expected;
	ExpectOnAir.ParseIntoArray(Expected, TEXT(","), /*CullEmpty*/ true);
	for (FString& E : Expected)
	{
		E.TrimStartAndEndInline();
	}
	const bool bCheckExpected = !Expected.IsEmpty();
	if (Expected.Num() == 1 && Expected[0].Equals(TEXT("none"), ESearchCase::IgnoreCase))
	{
		Expected.Reset();
	}
	auto Matches = [](const ACCGraphicBase* G, const FString& E)
	{
		const FString ActorName = G->GetName();
		return ActorName == E || G->GetClass()->GetName() == E;
	};
	TArray<bool> ExpectedSeen;
	ExpectedSeen.Init(false, Expected.Num());

	struct FDrawn
	{
		FString Name;
		FBox2D Rect;
		bool bOnAir;
		const ACCGraphicBase* Graphic;
	};
	TArray<FDrawn> Drawn;
	TArray<FBox2D> OnAirRects;
	for (TActorIterator<ACCGraphicBase> It(World); It; ++It)
	{
		ACCGraphicBase* Graphic = *It;
		TArray<UPrimitiveComponent*> Parts;
		Graphic->GetComponents(Parts);
		FBox2D Covered(ForceInit);
		int32 PlatesDrawn = 0, TextsDrawn = 0;
		for (UPrimitiveComponent* Part : Parts)
		{
			if (Backdrop && Backdrop->IsLayer(Part))
			{
				continue;   // the photo fills the frame by design; only its credit counts as a drawn part
			}
			const UTextRenderComponent* Text = Cast<UTextRenderComponent>(Part);
			if (!Part->IsVisible() || Part->bHiddenInGame || (Text && Text->Text.ToString().TrimStartAndEnd().IsEmpty()))
			{
				continue;
			}
			FBox2D Rect;
			if (!ProjectBox(Part->Bounds.GetBox(), Rect))
			{
				continue;
			}
			Covered += Rect;
			(Text ? TextsDrawn : PlatesDrawn) += Rect.GetArea() > 0.f ? 1 : 0;
			if (!Graphic->bOnAir)
			{
				++Problems;
				Out.Add(FString::Printf(TEXT("@offair|%s|%s|%s"), *Graphic->GetName(), *Part->GetName(), *RectText(Rect)));
			}
		}
		// A graphic drawn as plates with no text on them at all (an empty lower third: bar and plate, no words).
		if (PlatesDrawn > 0 && TextsDrawn == 0)
		{
			++Problems;
			Out.Add(FString::Printf(TEXT("@emptyplate|%s|%s"), *Graphic->GetName(), *RectText(Covered)));
		}
		if (Graphic->bOnAir && !ACCGraphicBase::IsFurniture(Graphic->Slot))
		{
			// Every graphic on air carries a credit for its data, listed in the credit strip (slates carry theirs as lines).
			if (Graphic->Slot != ECCSlot::Slate)
			{
				Out.Add(FString::Printf(TEXT("@credit|%s|%s"), *Graphic->GetName(), *Graphic->GetOnAirCredit().Replace(TEXT("|"), TEXT("/")).Replace(TEXT("\r"), TEXT("")).Replace(TEXT("\n"), TEXT(" ;; "))));
			}
			int32 Index = Expected.IndexOfByPredicate([&](const FString& E) { return Matches(Graphic, E); });
			if (Index != INDEX_NONE)
			{
				ExpectedSeen[Index] = true;
			}
			else if (bCheckExpected)
			{
				++Problems;
				Out.Add(FString::Printf(TEXT("@expect|extra|%s"), *Graphic->GetName()));
			}
		}
		if (Covered.bIsValid)
		{
			Drawn.Add({ Graphic->GetName(), Covered, Graphic->bOnAir, Graphic });
			if (Graphic->bOnAir)
			{
				OnAirRects.Add(Covered);
				Out.Add(FString::Printf(TEXT("@graphic|%s|%s"), *Graphic->GetName(), *RectText(Covered)));
			}
		}
	}
	for (int32 i = 0; i < Expected.Num(); ++i)
	{
		if (!ExpectedSeen[i])
		{
			++Problems;
			Out.Add(FString::Printf(TEXT("@expect|missing|%s"), *Expected[i]));
		}
	}

	// Two graphics drawing in the same place, on air or not.
	for (int32 i = 0; i < Drawn.Num(); ++i)
	{
		for (int32 j = i + 1; j < Drawn.Num(); ++j)
		{
			const FBox2D& A = Drawn[i].Rect;
			const FBox2D& B = Drawn[j].Rect;
			const FBox2D Both(FVector2D(FMath::Max(A.Min.X, B.Min.X), FMath::Max(A.Min.Y, B.Min.Y)),
				FVector2D(FMath::Min(A.Max.X, B.Max.X), FMath::Min(A.Max.Y, B.Max.Y)));
			if (Both.Max.X - Both.Min.X > OverlapSlack && Both.Max.Y - Both.Min.Y > OverlapSlack
				&& (Drawn[i].Graphic->IsHandingOffTo(Drawn[j].Graphic) || Drawn[j].Graphic->IsHandingOffTo(Drawn[i].Graphic)))
			{
				// Parts of one flying into the other (a Transform): reported, not a problem.
				Out.Add(FString::Printf(TEXT("@handoff|%s|%s|%s"), *Drawn[i].Name, *Drawn[j].Name, *RectText(Both)));
			}
			else if (Both.Max.X - Both.Min.X > OverlapSlack && Both.Max.Y - Both.Min.Y > OverlapSlack)
			{
				++Problems;
				Out.Add(FString::Printf(TEXT("@overlap|%s|%s|%s"), *Drawn[i].Name, *Drawn[j].Name, *RectText(Both)));
			}
		}
	}

	// Anything lit outside every on-air graphic: a part the visibility check can't see (another actor, a stuck
	// transition) still shows up here.
	TBitArray<> Covered(false, Width * Height);
	for (const FBox2D& R : OnAirRects)
	{
		const int32 X0 = FMath::Max(0, FMath::FloorToInt(R.Min.X) - StrayMargin), X1 = FMath::Min(Width, FMath::CeilToInt(R.Max.X) + StrayMargin);
		const int32 Y0 = FMath::Max(0, FMath::FloorToInt(R.Min.Y) - StrayMargin), Y1 = FMath::Min(Height, FMath::CeilToInt(R.Max.Y) + StrayMargin);
		for (int32 Y = Y0; Y < Y1; ++Y)
		{
			for (int32 X = X0; X < X1; ++X)
			{
				Covered[Y * Width + X] = true;
			}
		}
	}
	int32 StrayCount = 0;
	FBox2D StrayBox(ForceInit);
	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			if (!Covered[Y * Width + X] && Luma(Pixels[Y * Width + X]) > StrayLuma)
			{
				++StrayCount;
				StrayBox += FVector2D(X, Y);
				StrayBox += FVector2D(X + 1, Y + 1);
			}
		}
	}
	if (StrayCount >= StrayMinPixels)
	{
		TArray<FString> Near;
		for (TActorIterator<ACCGraphicBase> It(World); It; ++It)
		{
			if (!It->bOnAir && It->GetCanvasRect().Intersect(StrayBox))
			{
				Near.Add(It->GetName());
			}
		}
		++Problems;
		Out.Add(FString::Printf(TEXT("@stray|%s|%d|%s"), *RectText(StrayBox), StrayCount, *FString::Join(Near, TEXT(","))));
	}

	Out.Insert(FString::Printf(TEXT("frame|%dx%d|%s|%d|%d"), Width, Height, *Png, Strings, Problems), 0);
	UE_LOG(LogCCFrameCheck, Log, TEXT("CheckProgramText: %d strings, %d problem(s); frame saved to %s"), Strings, Problems, *Png);
	return Out;
}

// ---------------------------------------------------------------------------
// Motion check: consecutive frames of the editor's level viewport

namespace CCMotion
{
	struct FState
	{
		bool bRunning = false;
		int32 Want = 0;
		int32 Skip = 0;          // frames to let pass first (the viewport was just set to pilot the camera)
		int32 Got = 0;
		FIntRect Rect;           // the region, in viewport px
		FString Name;
		TArray<FString> Lines;
		FTSTicker::FDelegateHandle Ticker;
	};
	FState State;

	/** Mean width (px) of the edges along one direction, and how many: a run of same-sign steps that together
	 * change luminance by at least a quarter of the region's contrast is one edge. */
	void Edges(const TArray<float>& L, int32 W, int32 H, bool bRows, float Contrast, double& WidthSum, int32& Count)
	{
		const int32 Lines = bRows ? H : W;
		const int32 Len = bRows ? W : H;
		const float Need = Contrast * 0.25f;
		const float Step = FMath::Max(2.f, Contrast * 0.02f);
		for (int32 Line = 0; Line < Lines; ++Line)
		{
			auto At = [&](int32 i) { return bRows ? L[Line * W + i] : L[i * W + Line]; };
			int32 RunStart = -1, Sign = 0;
			float RunFrom = 0.f;
			for (int32 i = 1; i <= Len; ++i)
			{
				const float D = i < Len ? At(i) - At(i - 1) : 0.f;
				const int32 S = D > Step ? 1 : (D < -Step ? -1 : 0);
				if (S != Sign)
				{
					if (Sign != 0 && FMath::Abs(At(i - 1) - RunFrom) >= Need)
					{
						WidthSum += (i - 1) - RunStart;
						++Count;
					}
					Sign = S;
					RunStart = i - 1;
					RunFrom = At(i - 1);
				}
			}
		}
	}

#if WITH_EDITOR
	FLevelEditorViewportClient* FindViewport(AActor* Camera, bool& bLocked)
	{
		bLocked = false;
		if (!GEditor)
		{
			return nullptr;
		}
		FLevelEditorViewportClient* First = nullptr;
		for (FLevelEditorViewportClient* VC : GEditor->GetLevelViewportClients())
		{
			if (!VC || !VC->Viewport || !VC->IsPerspective() || VC->Viewport->GetSizeXY().X <= 0)
			{
				continue;
			}
			if (VC->GetActiveActorLock().Get() == Camera)
			{
				// The program view: no grid or editor icons.
				if (!VC->IsInGameView())
				{
					VC->SetGameView(true);
				}
				if (!VC->IsRealtime())
				{
					VC->SetRealtime(true);
				}
				return VC;
			}
			First = First ? First : VC;
		}
		if (First && Camera)
		{
			First->SetActorLock(Camera);
			First->bLockedCameraView = true;
			First->UpdateViewForLockedActor();
			First->SetGameView(true);
			bLocked = true;
		}
		if (First && !First->IsRealtime())
		{
			// A viewport that isn't realtime keeps showing its last frame (a take out half done, say).
			First->SetRealtime(true);
		}
		return First;
	}
#endif

	bool Tick(float)
	{
#if WITH_EDITOR
		FState& S = State;
		if (S.Skip > 0)
		{
			--S.Skip;
			return true;
		}
		UWorld* World = CCFrameCheck::EditorOrPlayWorld();
		AActor* Camera = World ? CCFrameCheck::FindProgramCamera(World) : nullptr;
		bool bLocked = false;
		FLevelEditorViewportClient* VC = FindViewport(Camera, bLocked);
		// The whole viewport, cropped here: a sub-rectangle read comes back from the wrong place on Metal.
		TArray<FColor> Full, Pixels;
		const FIntPoint Size = VC ? VC->Viewport->GetSizeXY() : FIntPoint::ZeroValue;
		const bool bRead = VC && VC->Viewport->ReadPixels(Full, FReadSurfaceDataFlags()) && Full.Num() == Size.X * Size.Y &&
			S.Rect.Max.X <= Size.X && S.Rect.Max.Y <= Size.Y;
		if (bRead)
		{
			Pixels.Reserve(S.Rect.Area());
			for (int32 Y = S.Rect.Min.Y; Y < S.Rect.Max.Y; ++Y)
			{
				Pixels.Append(&Full[Y * Size.X + S.Rect.Min.X], S.Rect.Width());
			}
		}
		if (!bRead || Pixels.Num() != S.Rect.Area())
		{
			S.Lines.Add(TEXT("error|couldn't read the viewport"));
			S.Got = S.Want;
		}
		else
		{
			const int32 W = S.Rect.Width(), H = S.Rect.Height();
			TArray<float> L;
			L.SetNumUninitialized(Pixels.Num());
			TArray<float> Sorted;
			for (int32 i = 0; i < Pixels.Num(); ++i)
			{
				Pixels[i].A = 255;
				L[i] = CCFrameCheck::Luma(Pixels[i]);
			}
			Sorted = L;
			Sorted.Sort();
			const float Contrast = Sorted[FMath::Min(Sorted.Num() - 1, int32(Sorted.Num() * 0.99f))] - Sorted[int32(Sorted.Num() * 0.01f)];
			double WidthSum = 0.0;
			int32 RowEdges = 0, ColEdges = 0;
			Edges(L, W, H, true, Contrast, WidthSum, RowEdges);
			Edges(L, W, H, false, Contrast, WidthSum, ColEdges);
			const int32 All = RowEdges + ColEdges;
			S.Lines.Add(FString::Printf(TEXT("frame|%d|%.3f|%.3f|%.3f|%.1f|%d"), S.Got, All ? WidthSum / All : 0.0,
				float(RowEdges) / FMath::Max(H, 1), float(ColEdges) / FMath::Max(W, 1), Contrast, All));
			const FString Png = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CCChecks") /
				FString::Printf(TEXT("%s-motion-%02d.png"), *S.Name, S.Got));
			FImageUtils::SaveImageByExtension(*Png, FImageView(Pixels.GetData(), W, H, EGammaSpace::sRGB));
			++S.Got;
		}
		if (S.Got < S.Want)
		{
			return true;
		}
		S.Lines.Add(TEXT("done"));
		const FString Txt = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CCChecks") / (S.Name + TEXT("-motion.txt")));
		FFileHelper::SaveStringArrayToFile(S.Lines, *Txt);
		S.bRunning = false;
		S.Ticker.Reset();
		return false;
#else
		return false;
#endif
	}
}

FString UCCFrameCheck::StartMotionCapture(const FString& FrameName, int32 Frames, const FString& Region)
{
#if WITH_EDITOR
	using namespace CCFrameCheck;
	CCMotion::FState& S = CCMotion::State;
	if (S.bRunning)
	{
		return TEXT("error|a motion capture is already running");
	}
	if (Frames < 1 || Frames > 30)
	{
		return TEXT("error|Frames must be 1-30");
	}
	TArray<FString> Parts;
	Region.ParseIntoArray(Parts, TEXT(","));
	if (Parts.Num() != 4)
	{
		return TEXT("error|Region must be x,y,w,h in canvas px");
	}
	const float RX = FCString::Atof(*Parts[0]), RY = FCString::Atof(*Parts[1]), RW = FCString::Atof(*Parts[2]), RH = FCString::Atof(*Parts[3]);
	if (RW < 4.f || RH < 4.f || RX < 0.f || RY < 0.f || RX + RW > Width || RY + RH > Height)
	{
		return TEXT("error|Region must lie inside the 1920x1080 canvas");
	}
	UWorld* World = EditorOrPlayWorld();
	ACameraActor* Camera = World ? FindProgramCamera(World) : nullptr;
	if (!Camera)
	{
		return TEXT("error|no camera actor labelled ProgramCamera in the level (docs/FRAME.md C)");
	}
	bool bLocked = false;
	FLevelEditorViewportClient* VC = CCMotion::FindViewport(Camera, bLocked);
	if (!VC)
	{
		return TEXT("error|no perspective level viewport to read");
	}
	// The camera's 16:9 frame inside the viewport: letterboxed or pillarboxed to fit when the aspect is constrained.
	const FIntPoint Size = VC->Viewport->GetSizeXY();
	const float Aspect = float(Width) / Height;
	FBox2D Frame(FVector2D(0, 0), FVector2D(Size.X, Size.Y));
	if (Size.X > Size.Y * Aspect)
	{
		const float FW = Size.Y * Aspect;
		Frame = FBox2D(FVector2D((Size.X - FW) * 0.5f, 0), FVector2D((Size.X + FW) * 0.5f, Size.Y));
	}
	else
	{
		const float FH = Size.X / Aspect;
		Frame = FBox2D(FVector2D(0, (Size.Y - FH) * 0.5f), FVector2D(Size.X, (Size.Y + FH) * 0.5f));
	}
	const float Scale = Frame.GetSize().X / Width;
	S.Rect = FIntRect(FMath::FloorToInt32(Frame.Min.X + RX * Scale), FMath::FloorToInt32(Frame.Min.Y + RY * Scale),
		FMath::CeilToInt32(Frame.Min.X + (RX + RW) * Scale), FMath::CeilToInt32(Frame.Min.Y + (RY + RH) * Scale));
	S.Rect.Clip(FIntRect(0, 0, Size.X, Size.Y));
	S.Name = FrameName.IsEmpty() ? FString(TEXT("motion")) : FrameName;
	for (TCHAR& Ch : S.Name)
	{
		Ch = FChar::IsAlnum(Ch) || Ch == TEXT('-') || Ch == TEXT('_') ? Ch : TEXT('_');
	}
	S.Want = Frames;
	S.Skip = bLocked ? 10 : 2;
	S.Got = 0;
	S.Lines.Reset();
	S.Lines.Add(FString::Printf(TEXT("viewport|%dx%d|%s|%s|scale %.3f%s"), Size.X, Size.Y, *RectText(Frame),
		*FString::Printf(TEXT("%d,%d,%d,%d"), S.Rect.Min.X, S.Rect.Min.Y, S.Rect.Width(), S.Rect.Height()), Scale,
		bLocked ? TEXT("|set to pilot ProgramCamera") : TEXT("")));
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CCChecks"));
	IFileManager::Get().MakeDirectory(*Dir, true);
	IFileManager::Get().Delete(*(Dir / (S.Name + TEXT("-motion.txt"))));
	S.bRunning = true;
	S.Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&CCMotion::Tick));
	return TEXT("started|") + S.Lines[0].RightChop(9);
#else
	return TEXT("error|the motion check reads the editor viewport; editor builds only");
#endif
}
