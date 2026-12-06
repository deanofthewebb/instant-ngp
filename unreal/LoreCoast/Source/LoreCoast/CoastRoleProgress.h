#pragma once

#include <array>
#include <cstdint>

enum class ECoastSibling : std::uint8_t { Explorer, Navigator };

struct FCoastRoleProgress
{
    enum class EChapter : std::uint8_t { Choose, Discover, Meet, Together };
    struct FPlace { int X, Y; bool AtDock = false; };
    using FRecord = std::array<std::uint8_t, 21>;

    EChapter Chapter = EChapter::Choose;
    ECoastSibling Origin = ECoastSibling::Explorer;
    ECoastSibling Lead = ECoastSibling::Explorer;
    std::array<unsigned, 2> Projects{};
    std::array<FPlace, 2> Places{{{-135, -1490}, {190, -680}}};
    unsigned Calls = 0;
    bool Offered = false;
    bool Bridged = false;

    unsigned Index() const { return static_cast<unsigned>(Lead); }
    unsigned Step() const { return Projects[Index()]; }
    static unsigned LastStep(ECoastSibling Role) { return Role == ECoastSibling::Explorer ? 2 : 3; }
    ECoastSibling Partner() const
    {
        return Lead == ECoastSibling::Explorer ? ECoastSibling::Navigator : ECoastSibling::Explorer;
    }
    bool Choose(ECoastSibling Role)
    {
        if (Chapter != EChapter::Choose) return false;
        Lead = Origin = Role;
        Chapter = EChapter::Discover;
        return true;
    }
    bool Discover()
    {
        if (Chapter != EChapter::Discover) return false;
        if (++Projects[Index()] == LastStep(Lead)) Chapter = EChapter::Meet;
        return true;
    }
    bool Meet()
    {
        if (Chapter != EChapter::Meet) return false;
        Chapter = EChapter::Together;
        Offered = false;
        return true;
    }
    bool Call()
    {
        if (Chapter != EChapter::Meet && Chapter != EChapter::Together) return false;
        Calls |= 1u << Index();
        Offered = true;
        return true;
    }
    bool CanHandOver(bool AtMission, bool EarnedFive) const
    {
        if (Chapter == EChapter::Meet) return Offered;
        return Chapter == EChapter::Together && (EarnedFive || (Offered && AtMission));
    }
    bool HandOver(bool AtMission, bool EarnedFive)
    {
        if (!CanHandOver(AtMission, EarnedFive)) return false;
        Lead = Partner();
        Offered = false;
        if (Chapter == EChapter::Meet && Step() < LastStep(Lead)) Chapter = EChapter::Discover;
        return true;
    }
    bool RevisitProject()
    {
        if (Chapter != EChapter::Together || Step() == LastStep(Lead)) return false;
        Chapter = EChapter::Discover;
        Offered = false;
        return true;
    }

    FRecord Encode() const
    {
        FRecord R{'L','R',1, static_cast<std::uint8_t>(Chapter), static_cast<std::uint8_t>(Origin),
            static_cast<std::uint8_t>(Lead), static_cast<std::uint8_t>(Projects[0]), static_cast<std::uint8_t>(Projects[1]),
            static_cast<std::uint8_t>(Calls), static_cast<std::uint8_t>(Offered)};
        for (unsigned I = 0; I < 2; ++I)
        {
            const unsigned At = 10 + I * 5;
            const unsigned X = unsigned(Places[I].X + 230), Y = unsigned(Places[I].Y + 2520);
            R[At] = std::uint8_t(X); R[At+1] = std::uint8_t(X >> 8);
            R[At+2] = std::uint8_t(Y); R[At+3] = std::uint8_t(Y >> 8);
            R[At+4] = std::uint8_t(Places[I].AtDock);
        }
        R[20] = std::uint8_t(Bridged);
        return R;
    }
    static bool Decode(const FRecord& R, FCoastRoleProgress& Out)
    {
        if (R[0]!='L' || R[1]!='R' || R[2]!=1 || R[3]>3 || R[4]>1 || R[5]>1 ||
            R[6]>2 || R[7]>3 || R[8]>3 || R[9]>1 || R[20]>1) return false;
        FCoastRoleProgress S;
        S.Chapter = static_cast<EChapter>(R[3]);
        S.Origin = static_cast<ECoastSibling>(R[4]); S.Lead = static_cast<ECoastSibling>(R[5]);
        S.Projects = {R[6],R[7]}; S.Calls = R[8]; S.Offered = R[9] != 0; S.Bridged = R[20] != 0;
        for (unsigned I=0; I<2; ++I)
        {
            const unsigned At = 10+5*I;
            const int X = R[At]+256*R[At+1]-230, Y = R[At+2]+256*R[At+3]-2520;
            if (X>230 || Y>-520 || R[At+4]>1) return false;
            S.Places[I] = {X,Y,R[At+4]!=0};
        }
        if (S.Chapter == EChapter::Choose && (R[4] || R[5] || R[6] || R[7] || R[8] || R[9])) return false;
        if ((S.Chapter == EChapter::Discover && S.Step() == LastStep(S.Lead)) ||
            (S.Chapter == EChapter::Meet && S.Step() != LastStep(S.Lead))) return false;
        if (S.Offered && (!(S.Calls & (1u << S.Index())) || S.Chapter < EChapter::Meet)) return false;
        if (S.Chapter == EChapter::Together && R[6] < 2 && R[7] < 3) return false;
        Out = S;
        return true;
    }
};
