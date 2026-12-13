#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Components/TextRenderComponent.h"
#include "CCSlate.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Full-frame slate (slate slot, 1728x972: the whole title-safe area), for a title card before each Classic and the
 * end card with every data credit:
 *
 *                                 [ REPLAY ]
 *                                  CLASSIC
 *                         2016 NBA FINALS · GAME 7
 *                   JUNE 19, 2016 · ORACLE ARENA, OAKLAND
 *
 *   or, for the credits:          DATA CREDITS
 *                 Play-by-play: nflverse (nflverse-data / nflfastR), CC BY 4.0
 *                 The information used here was obtained free of charge from ...
 *
 * It covers the frame, so TakeIn is refused while any other graphic is on air (clear first).
 */
UCLASS(Blueprintable, meta = (DisplayName = "CC Slate"))
class COMMONCOURTBROADCAST_API ACCSlate : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxLines = 12;

	ACCSlate();

	/**
	 * Sets the whole slate in one call.
	 *  - Kicker: e.g. "CLASSIC" (may be empty). Title (required): e.g. "2016 NBA FINALS · GAME 7".
	 *  - Subtitle: e.g. "JUNE 19, 2016 · ORACLE ARENA, OAKLAND" (may be empty).
	 *  - Lines: 0-12 lines under the title (the credits), each up to MaxLineLength characters, drawn as sent.
	 *  - Tag: e.g. "REPLAY", or "".
	 * Refused (logged, nothing changes) on an empty title, more than 12 lines or an empty line among them.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Slate")
	void UpdateSlate(const FString& Kicker, const FString& Title, const FString& Subtitle, const TArray<FString>& Lines, const FString& Tag);

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UStaticMeshComponent> TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UStaticMeshComponent> Rule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UStaticMeshComponent> TagPlate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UTextRenderComponent> TagText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UTextRenderComponent> KickerText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TObjectPtr<UTextRenderComponent> SubtitleText;

	/** The credit lines (named CreditLine%d: the frame check holds them to the credit minimum, 15 px; drawn at 24). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slate|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LineTexts;

	// ---------- Layout (px) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slate|Layout", meta = (ClampMin = "100"))
	float SlateWidth = 1728.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slate|Layout", meta = (ClampMin = "100"))
	float SlateHeight = 972.f;

	// ---------- Data ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slate|Data", meta = (ClampMin = "1"))
	int32 MaxTitleLength = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slate|Data", meta = (ClampMin = "1"))
	int32 MaxSubtitleLength = 70;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slate|Data", meta = (ClampMin = "1"))
	int32 MaxLineLength = 200;

	// ---------- On screen (read-only, for checks) ----------

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slate|On Screen")
	FString ShownKicker;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slate|On Screen")
	FString ShownTitle;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slate|On Screen")
	FString ShownSubtitle;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slate|On Screen")
	TArray<FString> ShownLines;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slate|On Screen")
	FString ShownTag;

	/** "KICKER · TITLE · SUBTITLE" as one line, e.g. "CLASSIC · 2016 NBA FINALS · GAME 7 · JUNE 19, 2016 · ORACLE ARENA, OAKLAND". */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slate|On Screen")
	FString ShownLine;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(SlateWidth, SlateHeight); }
	virtual void CommitLatestToShown() override;
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;

private:
	void PlaceLabel(UTextRenderComponent* Text, float X, float Y, float Size) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	FString LatestKicker, LatestTitle, LatestSubtitle, LatestTag;
	TArray<FString> LatestLines;
};
