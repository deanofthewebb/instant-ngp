#include "Modules/ModuleManager.h"
#include "CoastExplorerComponent.h"
#include "CoastCrewPortraits.h"
#include "HAL/FileManager.h"
#include "Misc/MountPoint.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"

class FLoreCoastModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
        if (!UCoastExplorerComponent::IsRequested()) return;
        const FString Path = FPaths::ConvertRelativePathToFull(
            FPaths::ProjectSavedDir() / TEXT("PrivateExplorer/Content/"));
        if (IFileManager::Get().MakeDirectory(*Path, true))
            LocalMount = FPackageName::RegisterMountPoint(TEXT("/LocalExplorer/"), Path);
#endif
    }
    virtual void ShutdownModule() override
    {
        FCoastCrewPortraits::Shutdown();
        if (LocalMount) FPackageName::UnRegisterMountPoint(LocalMount);
        LocalMount.SafeRelease();
    }
private:
    TRefCountPtr<UE::PackageName::IMountPoint> LocalMount;
};

IMPLEMENT_PRIMARY_GAME_MODULE(FLoreCoastModule, LoreCoast, "LoreCoast");
