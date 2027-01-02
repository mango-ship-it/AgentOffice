#pragma once

#include "CoreMinimal.h"

/** Runs the agents on jobs, with send-backs, and keeps your inbox stocked. */
class FPipeline
{
public:
	/** bPlantFakeSkill adds a skill you don't have to the first draft, to prove it gets rejected. */
	static void Run(bool bPlantFakeSkill);
	/** Scout finds new jobs, then each one goes through the other agents. */
	static void Hunt(int32 Count);
	/** Call often while the office is open: tops up the applications waiting for you, if you asked it to. */
	static void KeepStocked();
	/** Check again now, for instance after the board is saved. */
	static void Wake();
};
