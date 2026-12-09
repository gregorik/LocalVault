// Copyright (c) 2026 GregOrigin. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"

struct FLocalVaultPackageInfo;

/** Supported Unreal Engine release and the highest UE5 object version it reads. */
struct FLocalVaultEngineRelease
{
	int32 Major = 5;
	int32 Minor = 0;
	int32 MaxUE5ObjectVersion = 0;

	FString Label() const { return FString::Printf(TEXT("%d.%d"), Major, Minor); }
};

namespace LocalVaultEngineVersions
{
	TConstArrayView<FLocalVaultEngineRelease> SupportedReleases();
	FString RunningEngine();
	const FLocalVaultEngineRelease* FindRelease(const FString& Label);
	FString EarliestReleaseForObjectVersion(int32 UE5Version);
	int32 Compare(const FString& A, const FString& B);
	bool CanLoad(const FLocalVaultPackageInfo& Info, const FLocalVaultEngineRelease& Release);
	FString MinimumEngineFor(const FLocalVaultPackageInfo& Info);
}
