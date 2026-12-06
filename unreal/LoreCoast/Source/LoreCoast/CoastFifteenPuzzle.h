#pragma once

#include "CoastNinePuzzle.h"
#include <array>
#include <cstdint>

// Fifteen packs the portable harbor at the quay workbench. Fifteen splits into
// Ten and the returning Five. Ten steadies the ten-panel travel screen while
// the Explorer folds it into its case, two panels at a time. Five lies along
// the five-slot sound tray while the Navigator chooses which saved phrase
// travels with the screen: Nine's harbor phrase, or either of Ten's verses.
// The exhibit keeps its own copy, so the workshop originals never change.
// Rejoined with the screen cased and a phrase packed, Fifteen confirms the
// complete exhibit, and the quay cart can take it along the quay.
struct FCoastFifteenPuzzle
{
    using ESound = FCoastNinePuzzle::ESound;
    using FPhrase = FCoastNinePuzzle::FPhrase;
    enum class EAction { Begin, Regroup, TenToScreen, FiveToTray, Fold, Unfold, PreviousPhrase, NextPhrase, Listen, Pack, Cart, Back };
    using FRecord = std::array<std::uint8_t, 10>;
    static constexpr int Cells = 15, Panels = 10, Pairs = Panels / 2, Choices = 3;

    bool Active = false, Split = false, AtScreen = false, AtTray = false, Packed = false, Confirmed = false, CartTaken = false;
    int Folded = 0;            // panel pairs in the case, 0 to 5
    int Choice = 0;            // 0 Nine's phrase, 1 Ten's first verse, 2 Ten's reply
    int PackedFrom = 0;
    FPhrase Phrase{};          // the exhibit's own copy of the packed phrase
    // The saved phrases on offer this visit; they come from their own workshops and are not saved here.
    std::array<FPhrase, Choices> Options{};
    std::array<bool, Choices> Offered{false, false, false};

    // Fifteen stands three columns wide and five tall: the left two columns leave as Ten,
    // the right column as Five. Ten keeps its reading order; Five counts up her column.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id % 3 == 2 ? 5 : 10; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : Id % 3 == 2 ? Id / 3 : (Id / 3) * 2 + Id % 3; }

    bool Cased() const { return Folded == Pairs; }
    bool Exhibit() const { return Cased() && Packed; }
    bool HeardChoice() const { return Heard; }
    void Offer(int Index, const FPhrase& P)
    {
        if (Index < 0 || Index >= Choices || !FCoastNinePuzzle::Complete(P)) return;
        Options[Index] = P; Offered[Index] = true;
    }
    // After every saved phrase is offered, keep the saved choice if it is still on offer.
    void Settle()
    {
        for (int I = 0; I < Choices && !Offered[Choice]; ++I) if (Offered[I]) Choice = I;
    }
    int Step(int Direction) const
    {
        for (int K = 1; K < Choices; ++K)
        {
            const int Next = ((Choice + Direction * K) % Choices + Choices) % Choices;
            if (Offered[Next]) return Next;
        }
        return Choice;
    }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        // Once the quay cart has taken the exhibit, only the friends themselves move at the bench.
        if (CartTaken && A != EAction::Regroup && A != EAction::Back) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::TenToScreen: case EAction::FiveToTray: return Split;
        case EAction::Fold: return Split && AtScreen && Folded < Pairs;
        case EAction::Unfold: return Split && AtScreen && Folded > 0;
        case EAction::PreviousPhrase: return Split && AtTray && Step(-1) != Choice;
        case EAction::NextPhrase: return Split && AtTray && Step(1) != Choice;
        case EAction::Listen: return Split && AtTray && Offered[Choice];
        case EAction::Pack:
            return Split && AtTray && Offered[Choice] && Heard && !(Packed && PackedFrom == Choice && Phrase == Options[Choice]);
        case EAction::Cart: return !Split && Confirmed && Cased();
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup:
            Split = !Split;
            AtScreen = AtTray = false;
            // Rejoined around a cased screen and a packed phrase, Fifteen confirms the exhibit.
            if (!Split && Exhibit()) Confirmed = true;
            break;
        case EAction::TenToScreen: AtScreen = !AtScreen; break;
        case EAction::FiveToTray: AtTray = !AtTray; break;
        case EAction::Fold: ++Folded; break;
        case EAction::Unfold: --Folded; break;
        case EAction::PreviousPhrase: Choice = Step(-1); break;
        case EAction::NextPhrase: Choice = Step(1); break;
        case EAction::Listen: Heard = true; return true;
        case EAction::Pack: Packed = true; PackedFrom = Choice; Phrase = Options[Choice]; break;
        case EAction::Cart: CartTaken = true; break;
        case EAction::Back: Active = false; break;
        }
        Heard = false;
        return true;
    }

    FRecord Encode() const
    {
        using N = FCoastNinePuzzle;
        return {'F', 'H', 1,
            std::uint8_t(Active | (Split << 1) | (AtScreen << 2) | (AtTray << 3) | (Packed << 4) | (Confirmed << 5) | (CartTaken << 6)),
            std::uint8_t(Folded), std::uint8_t(Choice | (PackedFrom << 4)), N::Pack(Phrase, 0), N::Pack(Phrase, 1), 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastFifteenPuzzle& Out)
    {
        using N = FCoastNinePuzzle;
        if (Bytes[0] != 'F' || Bytes[1] != 'H' || Bytes[2] != 1 || Bytes[3] > 127 || Bytes[4] > Pairs ||
            (Bytes[5] & 15) >= Choices || (Bytes[5] >> 4) >= Choices || Bytes[8] != 0 || Bytes[9] != 0) return false;
        FCoastFifteenPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.AtScreen = F & 4; Read.AtTray = F & 8;
        Read.Packed = F & 16; Read.Confirmed = F & 32; Read.CartTaken = F & 64;
        Read.Folded = Bytes[4]; Read.Choice = Bytes[5] & 15; Read.PackedFrom = Bytes[5] >> 4;
        if (!N::Unpack(Bytes[6], Bytes[7], Read.Phrase)) return false;
        if (!Read.Split && (Read.AtScreen || Read.AtTray)) return false;
        if (Read.Packed ? !N::Complete(Read.Phrase) : (Read.Phrase != FPhrase{} || Read.PackedFrom != 0)) return false;
        if ((Read.Confirmed && !Read.Packed) || (Read.CartTaken && !Read.Confirmed)) return false;
        Out = Read;
        return true;
    }

private:
    bool Heard = false;
};
