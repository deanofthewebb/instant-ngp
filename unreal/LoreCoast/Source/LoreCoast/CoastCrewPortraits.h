#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/GCObject.h"
#include "CoastCrewPortraitLayout.h"

class UTexture2D;

/** Bounded, offline portrait cache. Never decodes source PNGs in the game. */
class FCoastCrewPortraits final : public FGCObject
{
public:
    virtual ~FCoastCrewPortraits() override = default;
    static FCoastCrewPortraits& Get();
    static void Shutdown();

    /** Stable until module shutdown. nullptr means invalid number/missing cooked page. */
    const FSlateBrush* GetBrush(int32 Number);

    virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
    virtual FString GetReferencerName() const override;

private:
    FCoastCrewPortraits() = default;
    bool LoadPage(int32 Page);

    FSlateBrush Brushes[CoastCrewPortraitLayout::Count];
    TObjectPtr<UTexture2D> Textures[CoastCrewPortraitLayout::PageCount] = {};
    bool bPageAttempted[CoastCrewPortraitLayout::PageCount] = {};
};
