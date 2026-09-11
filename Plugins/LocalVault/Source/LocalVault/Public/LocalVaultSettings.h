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
	/** Dedicated Core vault, separate from commercial storage. Restart after changing. */
	UPROPERTY(Config, EditAnywhere, Category="Storage", meta=(RelativeToGameDir)) FDirectoryPath LocalVaultStoragePath;
	/** Empty uses the official Fab cache setting, or the temporary FabLibrary directory. */
	UPROPERTY(Config, EditAnywhere, Category="Cache") FDirectoryPath FabCachePath;
	/** Local scan only. No network requests. */
	UPROPERTY(Config, EditAnywhere, Category="Cache") bool bScanCacheOnStartup;
};
