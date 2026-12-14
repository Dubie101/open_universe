#include "open_universe.h"
#include "Modules/ModuleManager.h"

extern void OUSurveyTouchConsole();

class FOpenUniverseModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        OUSurveyTouchConsole();
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FOpenUniverseModule, open_universe, "open_universe");
