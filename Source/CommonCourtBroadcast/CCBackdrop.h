#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Containers/Ticker.h"
#include "CCBackdrop.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;
class UTexture2D;

/**
 * The full-frame photo behind the graphics (a venue or its city, data/backgrounds.json) and its on-air credit.
 * Not placed in the level: CC Camera Rig spawns one (transient) the first time SetBackground is called, and every
 * call goes through the rig (scripts/backgrounds.py builds them).
 *
 * The photo is read from data/backgrounds/<File> only, scaled to 1280 px wide, blurred (three box passes) and
 * darkened when it loads, and drawn unlit on a plane far behind the graphics plane, sized to cover the frame with
 * room for the drift, a push-in and the court orbit. It fades in from black, drifts slowly (a few px of the frame
 * over DriftSeconds), and fades out to black. The credit ("Photo: <author>, Wikimedia Commons, <licence>", 15 px,
 * on a dark plate) sits bottom right above the ticker, inside title safe; it hides itself while any on-air
 * graphic covers its spot (a slate: the opener slates carry the photo credit as a line instead).
 *
 * The frame check knows it: the photo's frame is captured twice, with it (text and contrast of every graphic over
 * the photo, and the credit itself) and without it (stray ink, empty plates, off-air graphics, as before).
 */
UCLASS(NotPlaceable, meta = (DisplayName = "CC Backdrop"))
class COMMONCOURTBROADCAST_API ACCBackdrop : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCBackdrop();

	/** Loads data/backgrounds/<File> and shows it with Credit; false (and Why) if the file or credit isn't usable. */
	bool ShowPhoto(const FString& File, const FString& Credit, FString& Why);

	/** Fades the photo out to black and takes the credit off. */
	void HidePhoto();

	/** Where the photo plane sits: from ProgramCamera's view at rest (the rig calls it after a move ends too). */
	void PlacePhoto();

	UPROPERTY(VisibleAnywhere, Category = "Backdrop|Components")
	TObjectPtr<UStaticMeshComponent> Photo;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop|Components")
	TObjectPtr<UStaticMeshComponent> CreditPlate;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop|Components")
	TObjectPtr<UTextRenderComponent> PhotoCreditText;

	/** Blur radius of each of the three box passes, in px of the 1280-px working copy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0", ClampMax = "40"))
	int32 BlurRadius = 7;

	/** Brightness kept after darkening (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Backdrop", meta = (ClampMin = "0.05", ClampMax = "1"))
	float Brightness = 0.42f;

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

	/** True while a photo is up (fading in, shown or drifting); false once faded out. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	bool bPhotoOn = false;

	/** True while the credit is drawn (false while a graphic covers its spot). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	bool bCreditShown = false;

	/** The drift right now, "x,y" in px of the frame, and the loaded photo's mean and brightest luma (0-255). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	FString DriftPx;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	float MeanLuma = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Backdrop|State")
	float MaxLuma = 0.f;

	/** Room for the credit (px): it is right-aligned to the title-safe edge. */
	static constexpr float BoxW = 640.f;
	static constexpr float BoxH = 30.f;
	/** Its canvas box: right edge at the title-safe margin, bottom 30 px above the ticker. */
	static constexpr float CanvasRight = 1824.f;
	static constexpr float CanvasTop = 906.f;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(BoxW, BoxH); }
	virtual FBox2D GetLayoutBounds() const override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual void BeginDestroy() override;

private:
	bool OnTicker(float DeltaSeconds);
	void SetTint(float Amount);
	bool CreditCovered() const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PhotoMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PlateMID;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> PhotoTexture;

	float Aspect = 16.f / 9.f;
	float Fade = 0.f;          // 0 black .. 1 shown
	float FadeTarget = 0.f;
	double DriftClock = 0.0;
	float FrameWorldWidth = 0.f;   // the frame's width at the photo's depth (world units)
	FTransform PhotoBase;          // the photo's place with no drift
	FTSTicker::FDelegateHandle Ticker;
};
