#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CCFrameCheck.generated.h"

/**
 * Pixel checks on the program output: renders one frame through the level's ProgramCamera (a camera actor
 * labelled ProgramCamera, docs/FRAME.md C) and measures every visible text string of every on-air graphic.
 * Called over Remote Control on the class default object:
 *   /Script/CommonCourtBroadcast.Default__CCFrameCheck  CheckProgramText
 */
UCLASS()
class COMMONCOURTBROADCAST_API UCCFrameCheck : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Renders 1920x1080 through ProgramCamera, saves it to Saved/CCChecks/program.png (fixed path), and returns
	 * one line per visible, non-empty text component of each on-air CC graphic:
	 *   "Actor|Component|x,y,w,h|ink|switches|verdict|inkleft,inkright"
	 * x,y,w,h: the string's box in the frame (px). ink: the fraction of the box in the text's own colour.
	 * switches: average ink/background changes along a pixel row. verdict: OK, SOLID (drawn as a block: no letter
	 * shapes), MISSING (nothing drawn) or SMALL (box under 6 px; shape not judged). inkleft,inkright: the first and last
	 * frame columns holding ink (empty when none was measured), to check that neighbouring letters don't overlap.
	 * The first line is "frame|WxH|<png path>|<strings>|<problems>", or "error|<why>".
	 */
	UFUNCTION(BlueprintCallable, Category = "CC|Checks")
	static TArray<FString> CheckProgramText();
};
