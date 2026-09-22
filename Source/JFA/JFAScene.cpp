#include "JFAScene.h"
namespace JFA
{
int32 BuildScene(FIntPoint Grid, int32 Scenario, TArray<FSeed> &Seeds, TArray<uint32> &Obstacles)
{
    Seeds.Reset();
    Obstacles.Init(0, Grid.X * Grid.Y);
    auto Seed = [&](float X, float Y) { Seeds.Add({int32(X * Grid.X), int32(Y * Grid.Y), Seeds.Num(), 0}); };
    if (Scenario == 3)
    {
        Seed(.13f, .48f);
        for (int32 Y = 0; Y < Grid.Y; ++Y)
            for (int32 X = 0; X < Grid.X; ++X)
            {
                float U = float(X) / Grid.X, V = float(Y) / Grid.Y;
                bool GapWall = U > .34 && U < .365 && !(V > .23 && V < .32);
                bool FiniteWall = U > .58 && U < .605 && V > .44 && V < .84;
                bool Ring = U > .73 && U < .92 && V > .12 && V < .37 && (U < .75 || U > .90 || V < .15 || V > .34);
                Obstacles[Y * Grid.X + X] = GapWall || FiniteWall || Ring;
            }
    }
    else
    {
        Seed(.26f, .48f);
        Seed(.67f, .35f);
        Seed(.59f, .75f);
    }
    return ArrivalIterationBound(Grid, Obstacles);
}
int32 ArrivalIterationBound(FIntPoint Grid, const TArray<uint32>& Obstacles)
{
    // Every component is explored once to bound its diameter by twice a root's eccentricity.
    // This bounds GPU iterations for all seed positions; CPU does not supply the arrival field.
    TArray<int32> D;
    D.Init(-1, Obstacles.Num());
    int32 ArrivalIterations = 0;
    TArray<int32> Q;
    for (int32 Start = 0; Start < D.Num(); ++Start)
        if (!Obstacles[Start] && D[Start] < 0)
        {
            Q.Reset();
            Q.Add(Start);
            D[Start] = 0;
            int32 Max = 0;
            for (int32 H = 0; H < Q.Num(); ++H)
            {
                int32 I = Q[H], X = I % Grid.X, Y = I / Grid.X;
                const FIntPoint Off[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                for (auto O : Off)
                {
                    int32 XX = X + O.X, YY = Y + O.Y;
                    if (XX >= 0 && YY >= 0 && XX < Grid.X && YY < Grid.Y)
                    {
                        int32 J = YY * Grid.X + XX;
                        if (!Obstacles[J] && D[J] < 0)
                        {
                            D[J] = D[I] + 1;
                            Max = FMath::Max(Max, D[J]);
                            Q.Add(J);
                        }
                    }
                }
            }
            ArrivalIterations = FMath::Max(ArrivalIterations, Max * 2);
        }
    return ArrivalIterations;
}
} // namespace JFA
