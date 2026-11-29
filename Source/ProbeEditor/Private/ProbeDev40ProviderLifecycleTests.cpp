#include "ProbeDev40ProviderLifecycle.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
    ProbePortable::FPortableProvider Provider(const TCHAR* Name, const TCHAR* Version = TEXT("1.0"))
    {
        ProbePortable::FPortableProvider P;
        P.PluginName = Name;
        P.ProviderId = Name;
        P.Version = Version;
        return P;
    }
    void AddTest(ProbePortable::FPortableProvider& P, const TCHAR* Id)
    {
        ProbePortable::FPortableTest T;
        T.Id = Id;
        P.Tests.Add(MoveTemp(T));
    }
    void AddPack(ProbePortable::FPortableProvider& P, const TCHAR* Id)
    {
        ProbePortable::FPortablePack Pack;
        Pack.Id = Id;
        P.Packs.Add(MoveTemp(Pack));
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDev40NoChanges,
    "Probe.Editor.Dev40StableRegistry", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDev40NoChanges::RunTest(const FString&)
{
    auto P = Provider(TEXT("OtherPlugin"));
    AddTest(P, TEXT("OtherPlugin.A"));
    const auto Snapshot = ProbeDev40::Capture({P});
    const auto Diff = ProbeDev40::Compare(Snapshot, Snapshot);
    TestEqual(TEXT("No added providers"), Diff.AddedProviders, 0);
    TestEqual(TEXT("No removed definitions"), Diff.RemovedDefinitions, 0);
    TestEqual(TEXT("No changed versions"), Diff.ChangedProviders, 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDev40Removed,
    "Probe.Editor.Dev40ProviderRemoval", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDev40Removed::RunTest(const FString&)
{
    auto P = Provider(TEXT("OptionalPlugin"));
    AddTest(P, TEXT("OptionalPlugin.A"));
    AddPack(P, TEXT("OptionalPlugin.Pack"));
    const auto Diff = ProbeDev40::Compare(ProbeDev40::Capture({P}), ProbeDev40::Capture({}));
    TestEqual(TEXT("Removed owner"), Diff.RemovedProviders, 1);
    TestEqual(TEXT("Removed test and pack"), Diff.RemovedDefinitions, 2);
    TestFalse(TEXT("Cannot execute stale test"), ProbeDev40::HasDefinition({}, TEXT("OptionalPlugin"), TEXT("OptionalPlugin.A"), false));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDev40Add,
    "Probe.Editor.Dev40ProviderAddition", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDev40Add::RunTest(const FString&)
{
    auto P = Provider(TEXT("OptionalPlugin"));
    AddTest(P, TEXT("OptionalPlugin.A"));
    const auto Diff = ProbeDev40::Compare(ProbeDev40::Capture({}), ProbeDev40::Capture({P}));
    TestEqual(TEXT("Added owner"), Diff.AddedProviders, 1);
    TestEqual(TEXT("Added test"), Diff.AddedDefinitions, 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDev40Ownership,
    "Probe.Editor.Dev40SelectionOwnership", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDev40Ownership::RunTest(const FString&)
{
    auto P = Provider(TEXT("PluginA"));
    AddTest(P, TEXT("Shared.Id"));
    AddPack(P, TEXT("Shared.Id"));
    const TArray<ProbePortable::FPortableProvider> Registry{P};
    TestTrue(TEXT("Exact owner test exists"), ProbeDev40::HasDefinition(Registry, TEXT("PluginA"), TEXT("Shared.Id"), false));
    TestTrue(TEXT("Same ID can be a separate Pack"), ProbeDev40::HasDefinition(Registry, TEXT("PluginA"), TEXT("Shared.Id"), true));
    TestFalse(TEXT("Another plugin cannot adopt selection"), ProbeDev40::HasDefinition(Registry, TEXT("PluginB"), TEXT("Shared.Id"), false));
    TestFalse(TEXT("Missing ID is never actionable"), ProbeDev40::HasDefinition(Registry, TEXT("PluginA"), TEXT(""), false));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDev40Changes,
    "Probe.Editor.Dev40DefinitionChanges", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDev40Changes::RunTest(const FString&)
{
    auto Old = Provider(TEXT("PluginA"));
    AddTest(Old, TEXT("PluginA.Old"));
    auto New = Provider(TEXT("PluginA"), TEXT("1.1"));
    AddTest(New, TEXT("PluginA.New"));
    const auto Diff = ProbeDev40::Compare(ProbeDev40::Capture({Old}), ProbeDev40::Capture({New}));
    TestEqual(TEXT("No owner removed"), Diff.RemovedProviders, 0);
    TestEqual(TEXT("Version change recognized"), Diff.ChangedProviders, 1);
    TestEqual(TEXT("Definition removed"), Diff.RemovedDefinitions, 1);
    TestEqual(TEXT("Definition added"), Diff.AddedDefinitions, 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDev40Order,
    "Probe.Editor.Dev40OrderIndependentRegistry", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDev40Order::RunTest(const FString&)
{
    auto A = Provider(TEXT("PluginA")); AddTest(A, TEXT("PluginA.T"));
    auto B = Provider(TEXT("PluginB")); AddPack(B, TEXT("PluginB.P"));
    const auto Diff = ProbeDev40::Compare(ProbeDev40::Capture({A,B}), ProbeDev40::Capture({B,A}));
    TestEqual(TEXT("Ordering is not a definition change"), Diff.AddedDefinitions, 0);
    TestEqual(TEXT("Ordering does not remove definitions"), Diff.RemovedDefinitions, 0);
    TestEqual(TEXT("Ordering does not modify providers"), Diff.ChangedProviders, 0);
    return true;
}
#endif
