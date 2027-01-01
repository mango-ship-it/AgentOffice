#include "Agents/InspectorAgent.h"
#include "Data/EventLog.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInspectorCodeChecksTest, "AgentOffice.Inspector.CodeChecks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// Made-up data, no model calls.
bool FInspectorCodeChecksTest::RunTest(const FString& Parameters)
{
	const TSharedRef<FJsonObject> Profile = FEventLog::ParseJson(TEXT(R"json({"name":"A","email":"a@example.com",
"phone":"555-0100","location":"X","open_to":["Remote"],
"education":[{"school":"S","degree":"D","graduation":"2029-05"}],
"skills":{"languages":["Python"],"tools":["Git"]},
"projects":[{"name":"Timer","dates":"2026","facts":["Wrote 12 unit tests"]}],"experience":[]})json")).ToSharedRef();
	const TSharedRef<FJsonObject> Job = FEventLog::ParseJson(TEXT(R"json({"company":"Acme","title":"Intern",
"location":"Remote","grad_from":"2029-01","grad_to":"2029-12"})json")).ToSharedRef();
	auto Check = [&](const TCHAR* Skill, const TCHAR* Text, const TCHAR* Source)
	{
		const FString Draft = FString::Printf(TEXT("{\"company\":\"Acme\",\"title\":\"Intern\",\"skills\":[\"%s\"],"
			"\"sections\":[{\"name\":\"Timer\",\"bullets\":[{\"text\":\"%s\",\"source\":\"%s\"}]}]}"), Skill, Text, Source);
		return FInspectorAgent::CheckWithCode(Profile, Job, FEventLog::ParseJson(Draft).ToSharedRef());
	};

	TestEqual(TEXT("honest draft passes"), Check(TEXT("Python"), TEXT("Wrote 12 tests"), TEXT("Wrote 12 unit tests")).Fixes.Num(), 0);
	TestEqual(TEXT("fake skill"), Check(TEXT("Kubernetes"), TEXT("Wrote 12 tests"), TEXT("Wrote 12 unit tests")).Fixes.Num(), 1);
	TestEqual(TEXT("inflated number"), Check(TEXT("Python"), TEXT("Wrote 120 tests"), TEXT("Wrote 12 unit tests")).Fixes.Num(), 1);
	TestEqual(TEXT("invented source"), Check(TEXT("Python"), TEXT("Led a team"), TEXT("Led a team")).Fixes.Num(), 1);
	TestEqual(TEXT("requirements met"), Check(TEXT("Git"), TEXT("Wrote tests"), TEXT("Wrote 12 unit tests")).Blockers.Num(), 0);
	Job->SetStringField(TEXT("location"), TEXT("Palo Alto, CA"));
	Job->SetStringField(TEXT("grad_to"), TEXT("2029-04"));
	TestEqual(TEXT("wrong place and date"), Check(TEXT("Git"), TEXT("Wrote tests"), TEXT("Wrote 12 unit tests")).Blockers.Num(), 2);
	Job->SetArrayField(TEXT("questions"), FEventLog::ParseJson(
		TEXT(R"json({"q":[{"question":"Why us?","max_words":5}]})json"))->GetArrayField(TEXT("q")));
	auto Answer = [&](const TCHAR* Text)
	{
		return FInspectorAgent::CheckAnswers(Profile, Job, FEventLog::ParseJson(FString::Printf(
			TEXT("{\"answers\":[{\"question\":\"Why us?\",\"answer\":\"%s\"}]}"), Text)).ToSharedRef());
	};
	TestEqual(TEXT("good answer"), Answer(TEXT("I wrote 12 tests")).Fixes.Num(), 0);
	TestEqual(TEXT("too long"), Answer(TEXT("one two three four five six")).Fixes.Num(), 1);
	TestEqual(TEXT("invented number"), Answer(TEXT("I led 40 people")).Fixes.Num(), 1);
	TestEqual(TEXT("left for you"), Answer(TEXT("")).Blockers.Num(), 1);
	return true;
}

#endif
