#include "Data/EventLog.h"
#include "Misc/AutomationTest.h"
#include "Office/OfficeLayout.h"
#include "UI/TaskPanel.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTaskPanelTest, "AgentOffice.UI.TaskPanel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTaskPanelTest::RunTest(const FString& Parameters)
{
	const TSharedRef<FJsonObject> Data = FEventLog::ParseJson(TEXT(R"json({"events":[
{"agent":"Tailor","action":"start","message":"draft 1"},{"agent":"Inspector","action":"pass","message":"all checks passed"}],
"drafts":[{"version":1,"verdict":"pass","resume":"MY RESUME","reasons":[]}]})json")).ToSharedRef();
	const auto& Events = Data->GetArrayField(TEXT("events"));
	const auto& Drafts = Data->GetArrayField(TEXT("drafts"));

	const FAgentReport Written = FAgentReport::Make(TEXT("Tailor"), TEXT("Napping"), Events, Drafts);
	TestTrue(TEXT("own events"), Written.Recent.Contains(TEXT("draft 1")));
	TestFalse(TEXT("not others' events"), Written.Recent.Contains(TEXT("all checks passed")));
	TestTrue(TEXT("Tailor shows the resume"), Written.Output.Contains(TEXT("MY RESUME")));
	TestTrue(TEXT("Inspector shows the verdict"),
		FAgentReport::Make(TEXT("Inspector"), TEXT(""), Events, Drafts).Output.Contains(TEXT("All checks passed")));
	TestEqual(TEXT("empty log"), FAgentReport::Make(TEXT("Editor"), TEXT(""), {}, {}).Recent, TEXT("Nothing yet."));

	// Looking at an agent picks it; a wall in the way does not.
	using namespace OfficeLayout;
	const TArray<FVector> Bodies = { Home(Scout), Home(Tailor) };
	TestEqual(TEXT("looking at the Tailor"), Pick(FVector(-300, 0, 130), FVector(1, 0, 0), Bodies), 1);
	TestEqual(TEXT("looking away"), Pick(FVector(-300, 0, 130), FVector(-1, 0, 0), Bodies), INDEX_NONE);
	const FVector Behind(-300, RoomY(Scout) + 300, 130);
	TestEqual(TEXT("through a wall"),
		Pick(Behind, (Home(Scout) + FVector(0, 0, 130) - Behind).GetSafeNormal(), Bodies), INDEX_NONE);
	return true;
}

#endif
