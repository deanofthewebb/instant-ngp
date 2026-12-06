#pragma once

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include <initializer_list>

// Plays a puzzle through its own actions and writes the result to a save slot, so that a
// scripted review can begin at a later chapter with every earlier one honestly complete.
template<class TPuzzle> void CoastSeedSave(TPuzzle& Puzzle,std::initializer_list<typename TPuzzle::EAction> Steps,
    const FString& Slot,const TCHAR* Who)
{
    int32 Index=0;
    for (const auto Step:Steps)
    {
        if (!Puzzle.Use(Step,true))
            UE_LOG(LogTemp,Error,TEXT("%s seed: step %d (action %d) was refused"),Who,Index,int32(Step));
        ++Index;
    }
    const auto Record=Puzzle.Encode();
    TArray<uint8> Bytes;
    Bytes.Append(Record.data(),int32(Record.size()));
    if (!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0))
        UE_LOG(LogTemp,Error,TEXT("%s seed: the save could not be written"),Who);
}
#endif
