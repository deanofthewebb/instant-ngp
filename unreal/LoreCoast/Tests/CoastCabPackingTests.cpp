#include "../Source/LoreCoast/CoastCabPacking.h"
#include <algorithm>
#include <array>
#include <cassert>

int main()
{
    using F = FCoastCabPacking;
    using A = F::EAction;
    std::array<A,3> Invitations{A::InviteC,A::InviteA,A::InviteB};
    do
    {
        F State;
        for (auto Letter : Invitations)
        {
            assert(!State.Can(A::FormCab));
            assert(!State.Apply(A::Join));
            assert(State.Apply(Letter));
            assert(!State.Apply(Letter));
        }
        assert(State.Apply(A::FormCab));
        assert(!State.Apply(A::Lift));
        for (auto Action : {A::Join,A::Split,A::Join,A::Lift,A::Lower,A::Lift,A::Split,
                            A::Join,A::Split,A::Brace,A::Release,A::Brace,A::Clip,A::Unclip,A::Clip})
        {
            assert(!State.CanDrive() || Action == A::Unclip);
            assert(State.Apply(Action));
            const auto Groups=State.Groups();
            assert((Groups[0]|Groups[1])==0x3f && !(Groups[0]&Groups[1]));
            assert(Groups[0]==(State.IsJoined()?0x3f:0x1f));
            F Restored;
            assert(F::Decode(State.Encode(),Restored) && State.Encode()==Restored.Encode());
            for (int Key=0;Key<=int(A::Unclip);++Key)
                assert(State.Can(A(Key))==Restored.Can(A(Key)));
        }
        assert(State.CanDrive() && !State.Apply(A::Release) && !State.Apply(A::Join));
        auto Damaged=State.Encode();Damaged[3]=3;
        assert(!F::Decode(Damaged,State) && State.CanDrive());
        for (auto Pair : {std::array<int,2>{0,0}, {1,5}, {2,99}, {3,8}, {4,254}})
        {
            auto Data=State.Encode();Data[Pair[0]]=F::Byte(Pair[1]);
            assert(!F::Decode(Data,State) && State.CanDrive());
        }
    } while (std::next_permutation(Invitations.begin(),Invitations.end()));

    F Former;
    assert(F::Decode({'C','F',1,7,5},Former) && !Former.EarnedSix);
    assert(F::Decode({'C','F',1,7,6},Former) && Former.EarnedSix);
    assert(Former.Apply(A::Unclip) && Former.EarnedSix && !Former.CanDrive());
    assert(Former.Apply(A::Release) && Former.Apply(A::Join) && Former.Apply(A::Lower) && Former.Apply(A::Split));
    F Restored;
    assert(F::Decode(Former.Encode(),Restored) && Restored.EarnedSix && Restored.Step==F::EStep::BesideCase);
    assert(!F::Decode({'C','F',2,7,6},Restored) && Restored.EarnedSix);
    assert(!F::Decode({'C','F',2,7,0x80},Restored) && Restored.EarnedSix);
}
