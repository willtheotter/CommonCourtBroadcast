#pragma once

#include "CoreMinimal.h"
#include "CCGraphicBase.h"
#include "Containers/Ticker.h"
#include "CCCreditStrip.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * One credit strip above the ticker (canvas x 96, 1728 wide, bottom at 960: 40 px tall for one line, 66 for two, 92 for three), in the ticker's style: every credit that applies to
 * what is on screen, in caps at 24 px. It is not placed in the level: the first graphic taken on air spawns it
 * (transient). Each frame it gathers the credit of every on-air graphic (ACCGraphicBase::GetOnAirCredit: the
 * credit its update carried, or SetCredit) and of the background photo, drops repeats, and lays them out on up to
 * three lines; Retrosheet's notice, when on air, has the first line to itself, in full. It is on air whenever there is
 * a credit to show and no slate is up (a slate carries its credits as lines); nothing to call remotely.
 */
UCLASS(NotPlaceable, meta = (DisplayName = "CC Credit Strip"))
class COMMONCOURTBROADCAST_API ACCCreditStrip : public ACCGraphicBase
{
	GENERATED_BODY()

public:
	ACCCreditStrip();

	/** The strip, spawned on the graphics plane of Placed if there isn't one yet. */
	static ACCCreditStrip* EnsureFor(const ACCGraphicBase* Placed);

	static constexpr float BoxX = 96.f;
	/** Up to three lines: 868 to 960, 6 px above the ticker. The box grows up from 960: 40 px for one line, 26 more per line. */
	static constexpr float BoxY = 868.f;
	static constexpr float BoxW = 1728.f;
	static constexpr float BoxH = 92.f;
	static constexpr float OneLineH = 40.f;
	static constexpr float LineStep = 26.f;
	static constexpr float TextSize = 24.f;
	static constexpr int32 MaxLines = 3;
	static float HeightFor(int32 Lines) { return OneLineH + LineStep * (FMath::Clamp(Lines, 1, MaxLines) - 1); }

	UPROPERTY(VisibleAnywhere, Category = "CreditStrip|Components")
	TObjectPtr<UStaticMeshComponent> StripPanel;

	UPROPERTY(VisibleAnywhere, Category = "CreditStrip|Components")
	TArray<TObjectPtr<UTextRenderComponent>> LineTexts;

	/** Read-backs: the credits listed (in order, " | " between), the lines as drawn, and any that didn't fit. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "CreditStrip|State")
	FString ShownCredits;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "CreditStrip|State")
	TArray<FString> ShownLines;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "CreditStrip|State")
	FString Overflow;

protected:
	virtual FVector2D GetGraphicSize() const override { return FVector2D(BoxW, HeightFor(ShownLines.Num())); }
	virtual void ApplyLook() override;
	virtual void ApplyLayout() override;
	virtual void RefreshContent() override;
	virtual void BeginDestroy() override;

private:
	bool OnTicker(float DeltaSeconds);
	TArray<FString> Gather() const;
	void Lay(const TArray<FString>& Credits);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PanelMID;

	FTSTicker::FDelegateHandle Ticker;
};
