#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonValue.h"

/** One card in a panel, with its buttons as (label, action) pairs. */
struct FPanelItem
{
	FString Title, Subtitle, Badge;
	FColor BadgeColor = FColor(110, 90, 130);
	TArray<TPair<FString, FString>> Buttons;
};

/** What a panel shows, worked out from the saved records. */
struct FPanelContent
{
	FString Title, Status, Summary;
	TArray<FPanelItem> Items;
	/** A few recent happenings, newest first. */
	TArray<FString> Activity;

	static FPanelContent ForAgent(const FString& Name, const FString& Status,
		const TArray<TSharedPtr<FJsonValue>>& Events, const TArray<TSharedPtr<FJsonValue>>& Drafts,
		const TArray<TSharedPtr<FJsonValue>>& Jobs);
	static FPanelContent ForInbox(const TArray<TSharedPtr<FJsonValue>>& Drafts, const TArray<TSharedPtr<FJsonValue>>& Jobs);
	/** Everything on screen as one string, to tell when it changed. */
	FString Signature() const;
};
