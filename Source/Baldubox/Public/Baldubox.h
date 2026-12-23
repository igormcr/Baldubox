#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class BALDUBOX_API FBalduboxModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
