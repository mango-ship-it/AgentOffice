#pragma once

#include "CoreMinimal.h"

/** Has the Inspector fill an application in a browser window. Submitting stays with you. */
class FFiller
{
public:
	/** Returns a sentence saying what is happening. */
	static FString Start(const FString& JobId);
	/** Call often: records the result once the browser is filled in. */
	static void Poll();
};
