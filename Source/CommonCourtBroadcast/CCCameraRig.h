#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "GameFramework/Actor.h"
#include "CCCameraRig.generated.h"

class ACameraActor;

/**
 * Small camera controller for the program output: slow, broadcast-paced moves of the level's ProgramCamera
 * (the camera actor labelled ProgramCamera, docs/FRAME.md C), always ending back on the program frame.
 *
 * Presets (CameraMove):
 *  - PushIn: a slow push toward Focus (an on-air graphic's name or label; empty = frame centre) over
 *    PushSeconds, a hold of PushHoldSeconds, then back over ReturnSeconds. The camera travels along the line
 *    to a point on the focus graphic, so that point stays where it is on screen and the graphic grows around it.
 *    Every other graphic rides with the camera and stays exactly where it is on screen. The point and the
 *    amount are chosen so the grown graphic stays inside title safe and clear of every other on-air graphic:
 *    a graphic at the top margin grows downward, one that already fills its room is pushed less (or not at all).
 *  - OrbitCourt: a slow orbit around the shot chart's court (OrbitDegrees out and back over OrbitSeconds),
 *    the camera turning with it so the court stays put on screen while the flat graphics turn a little.
 *  - Program: straight back to the program frame, at once.
 *
 * The program frame is where ProgramCamera stands when a move starts from rest; Program and the end of every
 * move put it back there exactly. Frame checks should run only when bOnProgramFrame is true.
 */
UCLASS(meta = (DisplayName = "CC Camera Rig"))
class COMMONCOURTBROADCAST_API ACCCameraRig : public AActor
{
	GENERATED_BODY()

public:
	ACCCameraRig();

	/** Starts a move: Preset is PushIn, OrbitCourt or Program; Focus is used by PushIn only. Refused moves are logged and change nothing. */
	UFUNCTION(BlueprintCallable, Category = "CameraRig")
	void CameraMove(const FString& Preset, const FString& Focus);

	/**
	 * The photo behind the graphics: File is a file name in data/backgrounds (e.g. "oracle.jpg"), Credit its on-air
	 * credit ("Photo: <author>, Wikimedia Commons, <licence>"; scripts/backgrounds.py builds both from
	 * data/backgrounds.json). Spawns the CC Backdrop the first time (transient: never saved in the level). Refused
	 * and logged, changing nothing, if the file can't be read or the credit isn't in that form.
	 */
	UFUNCTION(BlueprintCallable, Category = "CameraRig")
	void SetBackground(const FString& File, const FString& Credit);

	/** Plain black behind the graphics again (the photo fades out; for overlays and keying). */
	UFUNCTION(BlueprintCallable, Category = "CameraRig")
	void ClearBackground();

	/** Read-back: the photo file on air and its credit (empty: plain black). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	FString ShownBackground;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	FString ShownPhotoCredit;

	/** Back to the program frame at once (same as CameraMove("Program", "")). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "CameraRig")
	void Program();

	/** Details-panel buttons for trying the moves by hand. */
	UFUNCTION(CallInEditor, Category = "CameraRig")
	void TryPushIn();

	UFUNCTION(CallInEditor, Category = "CameraRig")
	void TryOrbitCourt();

	/** Most of the way to the focus point a push travels (0.07 makes the focus graphic about 7.5% larger). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraRig", meta = (ClampMin = "0", ClampMax = "0.25"))
	float PushAmount = 0.07f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraRig", meta = (ClampMin = "0.1", Units = "s"))
	float PushSeconds = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraRig", meta = (ClampMin = "0", Units = "s"))
	float PushHoldSeconds = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraRig", meta = (ClampMin = "0.1", Units = "s"))
	float ReturnSeconds = 2.f;

	/** How far the orbit swings out before it comes back (degrees about the court's vertical axis). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraRig", meta = (ClampMin = "0", ClampMax = "20", Units = "deg"))
	float OrbitDegrees = 8.f;

	/** The whole orbit, out and back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraRig", meta = (ClampMin = "0.5", Units = "s"))
	float OrbitSeconds = 8.f;

	/** Read-back (Remote Control): the move under way (PushIn, OrbitCourt) or Program at rest. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	FString CurrentPreset = TEXT("Program");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	FString CurrentFocus;

	/** Read-back: how much the focus graphic grows at the peak of the current (or last) push, e.g. 1.075, and the
	 * canvas point it grows around, "x,y" px. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	float PushScale = 1.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	FString PushAnchor;

	/** True when ProgramCamera is at rest on the program frame: the only time frame checks are meaningful. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	bool bOnProgramFrame = true;

	/** The program frame as last captured (ProgramCamera at rest when a move started). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	FVector ProgramLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	FRotator ProgramRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CameraRig|State")
	bool bHasProgramFrame = false;

protected:
	virtual void BeginDestroy() override;

private:
	ACameraActor* FindProgramCamera() const;
	class ACCBackdrop* FindOrSpawnBackdrop();
	/** Puts the camera where the current move has it at Elapsed; returns false when the move is over. */
	bool PlaceCamera();
	bool OnTicker(float DeltaSeconds);
	void Finish();
	/** Graphics carried with the camera: put each at its rest place plus Delta (zero puts them back). */
	void PlaceRiders(const FVector& Delta, const FQuat& Turn, const FVector& Pivot);
	void ReleaseRiders();

	struct FRider
	{
		TWeakObjectPtr<class ACCGraphicBase> Graphic;
		FVector Location;
		FQuat Rotation;
	};
	TArray<FRider> Riders;
	/** The fraction of the way to Target this push travels (PushAmount, or less to stay inside title safe). */
	float PushTravel = 0.f;

	enum class EMove : uint8 { None, PushIn, Orbit };
	EMove Move = EMove::None;
	float Elapsed = 0.f;
	/** PushIn: the point pushed toward. Orbit: the court's centre the camera turns around. */
	FVector Target = FVector::ZeroVector;
	TWeakObjectPtr<ACameraActor> Camera;
	FTSTicker::FDelegateHandle Ticker;
};
