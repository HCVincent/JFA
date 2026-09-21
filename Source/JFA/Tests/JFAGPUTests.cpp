#include "DynamicRHI.h"
#include "HAL/FileManager.h"
#include "JFAGPU.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFAGPUOracle, "JFA.GPU.DispatchReadbackOracle",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFAGPUOracle::RunTest(const FString &)
{
    using namespace JFA;
    if (GUsingNullRHI || !GDynamicRHI)
    {
        AddError(TEXT("Real GPU required"));
        return false;
    }
    FString CSV = TEXT("case,width,height,seeds,extra_step,passes,max_error,rms_error,worst_x,worst_y,gpu_us_including_"
                       "readback,wall_ms\n");
    auto Check = [&](const TCHAR *Name, FIntPoint Size, const TArray<FSeed> &Seeds, bool Exact) {
        const auto Oracle = ExactNearest(Size, Seeds);
        TArray<float> Standard;
        for (int32 Extra = 0; Extra < 2; ++Extra)
        {
            const auto R = ReadbackJFA(Size, Seeds, Extra != 0);
            if (!TestTrue(TEXT("GPU staging buffer ready"), R.ReadbackReady) ||
                !TestEqual(TEXT("Readback count"), R.Resolved.Num(), Size.X * Size.Y))
                return;
            double Sum = 0;
            float Max = 0;
            int32 Worst = 0;
            for (int32 I = 0; I < R.Resolved.Num(); ++I)
            {
                const FVector4f V = R.Resolved[I];
                if (Oracle.Nearest[I].Id < 0)
                {
                    TestEqual(TEXT("empty GPU ID"), R.Nearest[I].Id, -1);
                    TestEqual(TEXT("empty GPU sentinel"), V.X, Unreachable);
                    continue;
                }
                if (!ValidSeed(R.Nearest[I], Size))
                {
                    AddError(TEXT("Invalid GPU nearest coordinate"));
                    return;
                }
                const float Err = FMath::Abs(V.X - Oracle.Distance[I]);
                Sum += Err * Err;
                if (Err > Max)
                {
                    Max = Err;
                    Worst = I;
                }
                TestTrue(TEXT("finite derived outputs"),
                         FMath::IsFinite(V.X) && FMath::IsFinite(V.Y) && FMath::IsFinite(V.Z));
                TestTrue(TEXT("distance agrees with returned seed"),
                         FMath::Abs(V.X - FMath::Sqrt(float(FMath::Square(I % Size.X - R.Nearest[I].X) +
                                                            FMath::Square(I / Size.X - R.Nearest[I].Y)))) < 1.e-4f);
                if (Extra)
                    TestTrue(TEXT("extra step cannot worsen distance"), V.X <= Standard[I] + 1.e-4f);
                if (Exact)
                    TestEqual(TEXT("exact ID and ties"), R.Nearest[I].Id, Oracle.Nearest[I].Id);
                const float GradLen = FMath::Sqrt(V.Y * V.Y + V.Z * V.Z);
                TestTrue(TEXT("gradient unit or zero"), FMath::Abs(GradLen - (V.X > 0 ? 1.f : 0.f)) < 1.e-4f);
            }
            const double RMS = FMath::Sqrt(Sum / R.Resolved.Num());
            TestTrue(TEXT("predeclared maximum error budget"), Max <= (Exact ? 1.e-4 : 2.));
            TestTrue(TEXT("predeclared RMS budget"), RMS <= (Exact ? 1.e-4 : 0.25));
            if (!Extra)
            {
                for (const auto &V : R.Resolved)
                    Standard.Add(V.X);
            }
            AddInfo(FString::Printf(TEXT("%s %dx%d extra=%d max=%.6f RMS=%.6f worst=(%d,%d) GPU=%.1fus wall=%.3fms"),
                                    Name, Size.X, Size.Y, Extra, Max, RMS, Worst % Size.X, Worst / Size.X, R.GPUUs,
                                    R.WallMs));
            CSV += FString::Printf(TEXT("%s,%d,%d,%d,%d,%d,%.8f,%.8f,%d,%d,%.3f,%.3f\n"), Name, Size.X, Size.Y,
                                   Seeds.Num(), Extra, R.Passes, Max, RMS, Worst % Size.X, Worst / Size.X, R.GPUUs,
                                   R.WallMs);
        }
    };
    Check(TEXT("empty"), {32, 32}, {}, true);
    Check(TEXT("single"), {64, 64}, {{0, 0, 3, 0}}, true);
    Check(TEXT("ties_duplicates_invalid"), {32, 32}, {{0, 0, 9, 0}, {0, 0, 1, 0}, {31, 31, 2, 0}, {-1, 2, 0, 0}}, true);
    Check(TEXT("narrow"), {1, 19}, {{0, 0, 0, 0}, {0, 18, 1, 0}}, true);
    Check(TEXT("unit"), {1, 1}, {{0, 0, 0, 0}}, true);
    FRandomStream Random(20260922);
    for (const FIntPoint Size : {FIntPoint(32, 32), FIntPoint(64, 64), FIntPoint(47, 29)})
    {
        TArray<FSeed> S;
        for (int32 I = 0; I < 32; ++I)
            S.Add({Random.RandRange(0, Size.X - 1), Random.RandRange(0, Size.Y - 1), I, 0});
        Check(TEXT("random"), Size, S, false);
    }
    // Repeated allocations and different sizes exercise RDG lifetimes; no persistent RDG refs survive.
    Check(TEXT("resize_after_random"), {7, 11}, {{6, 10, 0, 0}}, true);
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("JFA");
    IFileManager::Get().MakeDirectory(*Dir, true);
    TestTrue(TEXT("CSV saved"), FFileHelper::SaveStringToFile(CSV, *(Dir / TEXT("gpu-jfa.csv"))));
    return true;
}
