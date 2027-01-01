#pragma once

#include "CoreMinimal.h"

/** Runs Tailor then Inspector on job.json, with send-backs. */
class FPipeline
{
public:
	/** bPlantFakeSkill adds a skill you don't have to the first draft, to prove it gets rejected. */
	static void Run(bool bPlantFakeSkill);
	/** Scout finds jobs, then each one goes through Tailor and Inspector. */
	static void Hunt();
};
