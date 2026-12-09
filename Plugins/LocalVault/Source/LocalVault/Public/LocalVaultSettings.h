// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LocalVaultSettings.generated.h"

UCLASS(Config=EditorPerProjectUserSettings, meta=(DisplayName="LocalVault Core"))
class LOCALVAULT_API ULocalVaultSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	ULocalVaultSettings();

	/** Dedicated Core vault directory, separate from commercial storage. Restart after changing. */
	UPROPERTY(Config, EditAnywhere, Category="Storage", meta=(RelativeToGameDir))
	FDirectoryPath LocalVaultStoragePath;

	/** Leave empty to read the official Fab cache directory setting or fall back to the temp FabLibrary folder. */
	UPROPERTY(Config, EditAnywhere, Category="Cache")
	FDirectoryPath FabCachePath;

	/** Automatically scan the local Fab cache when the editor starts. Offline only; no network requests. */
	UPROPERTY(Config, EditAnywhere, Category="Cache")
	bool bScanCacheOnStartup;
};
