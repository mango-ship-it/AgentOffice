#include "Data/EventLog.h"
#include "Misc/AutomationTest.h"
#include "Office/OfficeLayout.h"
#include "UI/PanelContent.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTaskPanelTest, "AgentOffice.UI.TaskPanel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTaskPanelTest::RunTest(const FString& Parameters)
{
	const TSharedRef<FJsonObject> Data = FEventLog::ParseJson(TEXT(R"json({"events":[
{"agent":"Tailor","action":"start","message":"draft 1"},{"agent":"Inspector","action":"pass","message":"all checks passed"}],
"drafts":[{"job_id":"a","version":1,"verdict":"pass","answers":[],"reasons":[]}],
"jobs":[{"id":"a","company":"Acme","title":"Intern","location":"Remote","url":"https://example.com","status":"pass","resume_file":"r.txt"},
{"id":"b","company":"Beta","title":"Intern","location":"Remote","url":"https://example.com","status":"submitted"}]})json")).ToSharedRef();
	const auto& Events = Data->GetArrayField(TEXT("events"));
	const auto& Drafts = Data->GetArrayField(TEXT("drafts"));
	const auto& Saved = Data->GetArrayField(TEXT("jobs"));

	const FPanelContent Written = FPanelContent::ForAgent(TEXT("Tailor"), TEXT("Napping"), Events, Drafts, Saved);
	TestEqual(TEXT("own events only"), Written.Activity.Num(), 1);
	TestEqual(TEXT("a card per job with a draft"), Written.Items.Num(), 1);
	TestEqual(TEXT("opens the resume"), Written.Items[0].Buttons[0].Value, FString(TEXT("open:r.txt")));
	TestEqual(TEXT("Scout lists every job"),
		FPanelContent::ForAgent(TEXT("Scout"), TEXT(""), Events, Drafts, Saved).Items.Num(), 2);

	const FPanelContent Inbox = FPanelContent::ForInbox(Drafts, Saved);
	TestEqual(TEXT("only jobs waiting for you"), Inbox.Items.Num(), 1);
	TestEqual(TEXT("submit fills the form"), Inbox.Items[0].Buttons[0].Value, FString(TEXT("fill:a")));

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
