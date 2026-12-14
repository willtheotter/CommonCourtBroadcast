#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Containers/Ticker.h"
#include "CCBackdrop.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;
class UTextRenderComponent;
class UFileMediaSource;
class UMediaPlayer;
class UMediaTexture;

/**
 * The full-frame clips behind the graphics (aerial video of a venue or its city, or a slow push across an aerial
 * photo; data/backgrounds.json) whose credits the credit strip lists. Not placed in the level: CC Camera Rig spawns
 * one (transient) the first time SetBackground is called, and every call goes through the rig (scripts/backgrounds.py
 * builds them).
 *
 * A Classic has 2-3 clips: they play in turn, each for RotateSeconds, crossfading over CrossfadeSeconds (two layers:
 * the incoming one, translucent, in front of the outgoing one). Each is read from data/backgrounds/<File> only
 * (H.264 MP4, already blurred, darkened and masked darker behind the graphics' areas by
 * scripts/build_backgrounds.py), played through Media Framework on a loop.
 *
 * Locked to the program camera: every frame the layers are placed square to ProgramCamera's current view, far
 * behind the graphics plane, sized to fill the 16:9 frame exactly (cover, no bars, no drift). A push-in or the court
 * orbit moves the graphics only; the clip, and its dark zones behind the graphics' slots, stay put in the frame.
 *
 * The frame check knows it: the frame is captured twice, with it (text and contrast of every graphic over the clip,
 * and the clip's brightness behind the graphics' areas) and without it (stray ink, empty plates, off-air graphics).
 */
UCLASS(NotPlaceable, meta = (DisplayName = "CC Backdrop"))
class COMMONCOURTBROADCAST_API ACCBackdrop : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCBackdrop();

	/**
	 * Plays data/backgrounds/<File> with Credit; File may be several, "a.mp4;b.mp4;c.mp4", with one credit per line
	 * in Credit, played in turn. The first fades up from black, or crossfades in over whatever is showing. False
	 * (and Why, nothing changes) if any file or credit isn't usable.
	 */
	bool ShowClip(const FString& File, const FString& Credit, FString& Why);

	/** Fades the clips out to black (their credits leave the strip) and closes them. */
	void HideClip();

	/** Places both layers square to ProgramCamera's current view (every frame, and after a camera move). */
	void PlacePhoto();

	/** Whether a component is one of the clip layers (the frame check skips them as drawn parts). */
	bool IsLayer(const UPrimitiveComponent* Part) const { return Part && (Part == Photo || Part == PhotoB); }

	UPROPERTY(VisibleAnywhere, Category = "Backdrop|Components")
	TObjectPtr<UStaticMeshComponent> Photo;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop|Components")
	TObjectPtr<UStaticMeshComponent> PhotoB;

	/** How far behind the graphics plane the clip stands, in multiples of the camera's distance to that plane. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0.5"))
	float DepthFactor = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0.05", Units = "s"))
	float FadeSeconds = 1.2f;

	/** Each clip of a Classic's set stays this long before the next crossfades in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "5", Units = "s"))
	float RotateSeconds = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0.1", Units = "s"))
	float CrossfadeSeconds = 2.f;

	// ---------- Read-backs ----------

	/** The clip(s) showing: one file, or "outgoing > incoming" during a crossfade. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	FString ShownFile;

	/** The credit of every clip on screen, one per line (both during a crossfade). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	FString ShownCredit;

	/** The set being played, "a.mp4;b.mp4". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	FString ShownSet;

	/** True while a clip is up (fading in, shown or crossfading); false once faded out. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	bool bPhotoOn = false;

	/** The current clip's player is playing, and where it is in the clip (s): moves, and wraps at the loop. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	bool bClipPlaying = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	float ClipSeconds = 0.f;

	/** How many crossfades this set has made (the rotation is running). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	int32 Crossfades = 0;

	/** The clip's mean and brightest luma (0-255) behind the graphics' areas, as the last frame check measured it on air. */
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
	/** Opens one clip of the set on a layer (0 = Photo, 1 = PhotoB). */
	bool OpenOnLayer(int32 Layer, int32 Item, FString& Why);
	void StartCrossfade(int32 Item);
	void ApplyTints();
	void UpdateReadBacks();
	UStaticMeshComponent* LayerMesh(int32 Layer) const { return Layer == 0 ? Photo.Get() : PhotoB.Get(); }

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> OpaqueMIDs;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> TranslucentMIDs;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMediaPlayer>> Players;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMediaTexture>> Textures;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFileMediaSource>> Sources;

	TArray<FString> SetFiles, SetCredits;
	int32 SetItem = 0;          // the set's clip on the current layer
	int32 Cur = 0;              // the layer showing (the other is incoming during a crossfade)
	int32 LayerItem[2] = { -1, -1 };
	bool bCrossfading = false;
	float XFade = 0.f;          // 0 .. 1: the incoming layer's opacity
	double SinceSwitch = 0.0;
	float Fade = 0.f;           // 0 black .. 1 shown
	float FadeTarget = 0.f;
	FTSTicker::FDelegateHandle Ticker;
};
