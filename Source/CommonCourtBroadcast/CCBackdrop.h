#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Containers/Ticker.h"
#include "CCBackdrop.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;
class UFileMediaSource;
class UMediaPlayer;
class UMediaTexture;

/**
 * The full-frame clip behind the graphics (aerial video of a venue or its city, or a slow push across an aerial
 * photo; data/backgrounds.json) whose credit the credit strip lists. Not placed in the level: CC Camera Rig spawns
 * one (transient) the first time SetBackground is called, and every call goes through the rig (scripts/backgrounds.py
 * builds them).
 *
 * The clip is read from data/backgrounds/<File> only (H.264 MP4, already blurred and darkened by
 * scripts/build_backgrounds.py), played through Media Framework on a loop, and drawn unlit on a plane far behind
 * the graphics plane, sized to cover the frame with room for the drift, a push-in and the court orbit. It fades in
 * from black, drifts slowly (a few px of the frame over DriftSeconds), and fades out to black.
 *
 * The frame check knows it: the frame is captured twice, with it (text and contrast of every graphic over the clip,
 * and the clip's brightness where nothing covers it) and without it (stray ink, empty plates, off-air graphics).
 */
UCLASS(NotPlaceable, meta = (DisplayName = "CC Backdrop"))
class COMMONCOURTBROADCAST_API ACCBackdrop : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCBackdrop();

	/** Opens data/backgrounds/<File> and plays it on a loop with Credit; false (and Why) if the file or credit isn't usable. */
	bool ShowClip(const FString& File, const FString& Credit, FString& Why);

	/** Fades the clip out to black (its credit leaves the strip) and closes it. */
	void HideClip();

	/** Where the photo plane sits: from ProgramCamera's view at rest (the rig calls it after a move ends too). */
	void PlacePhoto();

	UPROPERTY(VisibleAnywhere, Category = "Backdrop|Components")
	TObjectPtr<UStaticMeshComponent> Photo;


	/** How far behind the graphics plane the photo stands, in multiples of the camera's distance to that plane. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0.5"))
	float DepthFactor = 3.f;

	/** The photo covers this much more than the frame (drift, push-in, orbit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "1.05"))
	float CoverMargin = 1.35f;

	/** Drift: how far the photo wanders (fraction of the frame width) and how long one slow cycle takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0"))
	float DriftFraction = 0.02f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "5", Units = "s"))
	float DriftSeconds = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0.05", Units = "s"))
	float FadeSeconds = 1.2f;

	// ---------- Read-backs ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	FString ShownFile;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	FString ShownCredit;

	/** True while a clip is up (fading in, shown or drifting); false once faded out. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	bool bPhotoOn = false;

	/** The player is playing, and where it is in the clip (s): moves, and wraps at the loop. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	bool bClipPlaying = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	float ClipSeconds = 0.f;


	/** The drift right now, "x,y" in px of the frame; the clip's mean and brightest luma (0-255) as the last frame check measured it on air. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	FString DriftPx;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	float MeanLuma = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	float MaxLuma = 0.f;

	/** A token box (the backdrop draws no plate or text of its own): bottom right of title safe. */
	static constexpr float BoxW = 1.f;
	static constexpr float BoxH = 1.f;
	static constexpr float CanvasRight = 1824.f;
	static constexpr float CanvasTop = 960.f;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(BoxW, BoxH); }
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual void BeginDestroy() override;

private:
	bool OnTicker(float DeltaSeconds);
	void SetTint(float Amount);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PhotoMID;


	UPROPERTY(Transient)
	TObjectPtr<UMediaPlayer> Player;

	UPROPERTY(Transient)
	TObjectPtr<UMediaTexture> ClipTexture;

	UPROPERTY(Transient)
	TObjectPtr<UFileMediaSource> ClipSource;

	float Aspect = 16.f / 9.f;
	float Fade = 0.f;          // 0 black .. 1 shown
	float FadeTarget = 0.f;
	double DriftClock = 0.0;
	float FrameWorldWidth = 0.f;   // the frame's width at the photo's depth (world units)
	FTransform PhotoBase;          // the photo's place with no drift
	FTSTicker::FDelegateHandle Ticker;
};
