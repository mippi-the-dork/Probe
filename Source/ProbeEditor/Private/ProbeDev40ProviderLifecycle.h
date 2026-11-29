#pragma once

#include "CoreMinimal.h"
#include "ProbePortableProviders.h"

// Pure registry comparisons for provider lifecycle diagnostics and selection safety.
// Deliberately no execution, asset loading, reflection, or mutation of registrations.
namespace ProbeDev40
{
    struct FSnapshot
    {
        TMap<FString, FString> Providers; // Plugin name -> provider ID + version
        TSet<FString> Definitions;         // Plugin name, kind, ID (typed identity)
    };

    inline FString DefinitionKey(const FString& Owner, const FString& Id, const bool bPack)
    {
        return Owner + (bPack ? TEXT("|PACK|") : TEXT("|TEST|")) + Id;
    }

    inline FSnapshot Capture(const TArray<ProbePortable::FPortableProvider>& Registry)
    {
        FSnapshot Out;
        for (const auto& Provider : Registry)
        {
            Out.Providers.Add(Provider.PluginName, Provider.ProviderId + TEXT("|") + Provider.Version);
            for (const auto& Test : Provider.Tests)
            { Out.Definitions.Add(DefinitionKey(Provider.PluginName, Test.Id, false)); }
            for (const auto& Pack : Provider.Packs)
            { Out.Definitions.Add(DefinitionKey(Provider.PluginName, Pack.Id, true)); }
        }
        return Out;
    }

    inline bool HasDefinition(const TArray<ProbePortable::FPortableProvider>& Registry,
        const FString& Owner, const FString& Id, const bool bPack)
    {
        if (Owner.IsEmpty() || Id.IsEmpty()) { return false; }
        for (const auto& Provider : Registry)
        {
            if (Provider.PluginName != Owner) { continue; }
            if (bPack)
            {
                return Provider.Packs.ContainsByPredicate(
                    [&Id](const ProbePortable::FPortablePack& P) { return P.Id == Id; });
            }
            return Provider.Tests.ContainsByPredicate(
                [&Id](const ProbePortable::FPortableTest& T) { return T.Id == Id; });
        }
        return false;
    }

    struct FDelta
    {
        int32 AddedProviders = 0;
        int32 RemovedProviders = 0;
        int32 ChangedProviders = 0; // Changed published ID/version, not proof of runtime change
        int32 AddedDefinitions = 0;
        int32 RemovedDefinitions = 0;
        FString Summary() const
        {
            return FString::Printf(TEXT("Registry changes: providers +%d/-%d, versions/IDs changed %d; definitions +%d/-%d."),
                AddedProviders, RemovedProviders, ChangedProviders,
                AddedDefinitions, RemovedDefinitions);
        }
    };

    inline FDelta Compare(const FSnapshot& Before, const FSnapshot& After)
    {
        FDelta Result;
        for (const auto& Item : After.Providers)
        {
            const FString* Old = Before.Providers.Find(Item.Key);
            if (!Old) { ++Result.AddedProviders; }
            else if (*Old != Item.Value) { ++Result.ChangedProviders; }
        }
        for (const auto& Item : Before.Providers)
        { if (!After.Providers.Contains(Item.Key)) { ++Result.RemovedProviders; } }
        for (const FString& Key : After.Definitions)
        { if (!Before.Definitions.Contains(Key)) { ++Result.AddedDefinitions; } }
        for (const FString& Key : Before.Definitions)
        { if (!After.Definitions.Contains(Key)) { ++Result.RemovedDefinitions; } }
        return Result;
    }
}
