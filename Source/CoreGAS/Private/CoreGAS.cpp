// Copyright Epic Games, Inc. All Rights Reserved.

#include "CoreGAS.h"

#if WITH_EDITOR
#include "ISettingsContainer.h"
#include "ISettingsModule.h"
#endif

#define LOCTEXT_NAMESPACE "FCoreGASModule"

void FCoreGASModule::StartupModule()
{
#if WITH_EDITOR
	// Project Settings: show the CoreGAS category (Combat, Debug) right after "Project". Categories sort by priority
	// (lower first, equal ones keep their registration order; all default to 0), so Project -2, CoreGAS -1.
	if (ISettingsModule* SettingsModule = FModuleManager::LoadModulePtr<ISettingsModule>("Settings"))
	{
		if (const TSharedPtr<ISettingsContainer> ProjectContainer = SettingsModule->GetContainer("Project"))
		{
			ProjectContainer->SetCategorySortPriority("Project", -2.f);
			ProjectContainer->SetCategorySortPriority("CoreGAS", -1.f);
		}
	}
#endif
}

void FCoreGASModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FCoreGASModule, CoreGAS)