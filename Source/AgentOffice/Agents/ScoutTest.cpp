#include "Agents/ScoutAgent.h"
#include "Data/EventLog.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScoutRankTest, "AgentOffice.Scout.Rank",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// Made-up listings, no network or model calls.
bool FScoutRankTest::RunTest(const FString& Parameters)
{
	const TSharedRef<FJsonObject> Criteria = FEventLog::ParseJson(
		TEXT(R"json({"keywords":["Software"],"term":"2027","places":[", CA","Remote"],"avoid":["Toronto"]})json")).ToSharedRef();
	auto Listing = [](const TCHAR* Company, const TCHAR* Title, const TCHAR* Location)
	{
		return FListing{ TEXT("id"), Company, Title, Location };
	};
	const TArray<FListing> Found = FScoutAgent::Rank({
		Listing(TEXT("A"), TEXT("Software Engineer Intern"), TEXT("Austin, CA")),
		Listing(TEXT("A"), TEXT("Software Intern 2027"), TEXT("Remote")),
		Listing(TEXT("B"), TEXT("Software Intern 2027"), TEXT("San Jose, CA")),
		Listing(TEXT("C"), TEXT("PhD Software Intern"), TEXT("Remote")),
		Listing(TEXT("C"), TEXT("Internal Tools Software Engineer"), TEXT("Remote")),
		Listing(TEXT("C"), TEXT("Software Intern"), TEXT("London")),
		Listing(TEXT("C"), TEXT("Marketing Intern"), TEXT("Remote")),
		Listing(TEXT("D"), TEXT("Software Intern"), TEXT("Toronto, ON, CA")) }, Criteria, { TEXT("Remote") });

	TestEqual(TEXT("only matching internships"), Found.Num(), 3);
	TestEqual(TEXT("open-to place and term first"), Found[0].Location, TEXT("Remote"));
	TestEqual(TEXT("another company before a repeat"), Found[1].Company, TEXT("B"));
	TestEqual(TEXT("HTML to text"), FScoutAgent::PlainText(TEXT("&lt;p&gt;C++ &amp;amp; Git&lt;/p&gt;")), TEXT("C++ & Git"));
	const TSharedRef<FJsonObject> Form = FEventLog::ParseJson(TEXT(R"json({"questions":[
{"label":"Resume/CV","fields":[{"type":"input_file"},{"type":"textarea"}]},
{"label":"Why us?","fields":[{"type":"textarea"}]},
{"label":"Other Links","fields":[{"type":"textarea"}]},
{"label":"LinkedIn","fields":[{"type":"input_text"}]}]})json")).ToSharedRef();
	TestEqual(TEXT("only written questions"), FScoutAgent::EssayQuestions(Form).Num(), 1);
	return true;
}

#endif
