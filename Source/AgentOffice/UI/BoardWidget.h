#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BoardWidget.generated.h"

class UEditableTextBox;
class UMultiLineEditableTextBox;
class UTextBlock;

/** The bulletin board: your resume, what you are looking for, and how much the agents should prepare. */
UCLASS()
class UBoardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TFunction<void()> OnClose;

	/** Fills the fields from the saved settings. */
	void Open();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY() TObjectPtr<UTextBlock> Resume;
	UPROPERTY() TObjectPtr<UTextBlock> Message;
	UPROPERTY() TObjectPtr<UTextBlock> SearchLabel;
	UPROPERTY() TObjectPtr<UEditableTextBox> Keywords;
	UPROPERTY() TObjectPtr<UEditableTextBox> Places;
	UPROPERTY() TObjectPtr<UEditableTextBox> Term;
	UPROPERTY() TObjectPtr<UEditableTextBox> Ready;
	UPROPERTY() TObjectPtr<UEditableTextBox> DailyLimit;
	UPROPERTY() TObjectPtr<UMultiLineEditableTextBox> Notes;
	bool bKeepSearching = true;
	bool bImporting = false;

	void Upload();
	void Save();
	void ShowResume();
	void ShowSearch();
};
