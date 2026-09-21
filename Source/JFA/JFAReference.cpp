#include "JFAReference.h"
#include <queue>
#include <vector>
namespace JFA
{
bool ValidSize(FIntPoint S)
{
    return S.X > 0 && S.Y > 0 && S.X <= 2048 && S.Y <= 2048;
}
bool ValidSeed(const FSeed &S, FIntPoint D)
{
    return S.X >= 0 && S.Y >= 0 && S.X < D.X && S.Y < D.Y && S.Id >= 0 && S.Id < 16777216;
}
FExactField ExactNearest(FIntPoint Size, TConstArrayView<FSeed> Seeds)
{
    FExactField R;
    if (!ValidSize(Size))
        return R;
    R.Nearest.SetNum(Size.X * Size.Y);
    R.Distance.Init(Unreachable, Size.X * Size.Y);
    for (int32 Y = 0; Y < Size.Y; ++Y)
        for (int32 X = 0; X < Size.X; ++X)
        {
            const int32 I = Y * Size.X + X;
            int64 Best = MAX_int64;
            for (const FSeed &S : Seeds)
                if (ValidSeed(S, Size))
                {
                    const int64 DX = X - S.X, DY = Y - S.Y, D = DX * DX + DY * DY;
                    const FSeed &B = R.Nearest[I];
                    if (D < Best ||
                        (D == Best && (S.Id < B.Id || (S.Id == B.Id && (S.Y < B.Y || (S.Y == B.Y && S.X < B.X))))))
                    {
                        Best = D;
                        R.Nearest[I] = S;
                    }
                }
            if (Best != MAX_int64)
                R.Distance[I] = FMath::Sqrt(float(Best));
        }
    return R;
}
TArray<float> ExactArrival(FIntPoint Size, TConstArrayView<uint32> Obstacles, TConstArrayView<FSeed> Seeds)
{
    TArray<float> D;
    if (!ValidSize(Size) || Obstacles.Num() != Size.X * Size.Y)
        return D;
    D.Init(Unreachable, Obstacles.Num());
    using Node = std::pair<float, int32>;
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> Q;
    for (const FSeed &S : Seeds)
        if (ValidSeed(S, Size) && !Obstacles[S.Y * Size.X + S.X])
        {
            int32 I = S.Y * Size.X + S.X;
            D[I] = 0;
            Q.push({0, I});
        }
    while (!Q.empty())
    {
        const auto [Cost, I] = Q.top();
        Q.pop();
        if (Cost > D[I])
            continue;
        const int32 X = I % Size.X, Y = I / Size.X;
        for (const FIntPoint O : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1)})
        {
            const int32 NX = X + O.X, NY = Y + O.Y;
            if (NX < 0 || NY < 0 || NX >= Size.X || NY >= Size.Y)
                continue;
            const int32 J = NY * Size.X + NX;
            if (Obstacles[J])
                continue;
            const float Candidate = Cost + 1.f;
            if (Candidate < D[J])
            {
                D[J] = Candidate;
                Q.push({Candidate, J});
            }
        }
    }
    return D;
}
} // namespace JFA
