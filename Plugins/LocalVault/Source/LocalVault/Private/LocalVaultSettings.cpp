// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT
#include "LocalVaultSettings.h"
ULocalVaultSettings::ULocalVaultSettings()
{
	CategoryName = TEXT("Plugins");
	LocalVaultStoragePath.Path = TEXT("../LocalVaultCoreStorage");
	bScanCacheOnStartup = false;
}
