#include "Agents/ResumeImporter.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResumeChooserTest, "AgentOffice.Resume.Script",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FResumeChooserTest::RunTest(const FString& Parameters)
{
	// The same quoting the file chooser needs, without opening a window.
	FString Out;
	TestTrue(TEXT("script runs"), FResumeImporter::RunScript(TEXT("item 1 of {\"pdf file\", \"txt\"}\n"), Out));
	TestEqual(TEXT("output comes back"), Out.TrimStartAndEnd(), FString(TEXT("pdf file")));
	return true;
}

#endif
