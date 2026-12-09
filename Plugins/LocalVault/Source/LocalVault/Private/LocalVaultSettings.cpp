// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#include "LocalVaultSettings.h"

ULocalVaultSettings::ULocalVaultSettings()
	: bScanCacheOnStartup(false)
{
	LocalVaultStoragePath.Path = TEXT("../LocalVaultCoreStorage");
}
