#pragma once
#include "ERBuildingFurnishings.h"

namespace ERBuildingLayout
{
    constexpr int TestWalletCap=100000;
    struct FTestWallet
    {
        std::array<int,3> Amounts{};
        bool IsValid() const
        {
            for(int N:Amounts) if(N<0 || N>TestWalletCap) return false;
            return true;
        }
        int Count(EStoredResource R) const
        {
            const auto I=static_cast<std::size_t>(R);
            return I<Amounts.size() && IsValid()?Amounts[I]:0;
        }
        // Separate test currency. Never adds or debits the real H1 inventory.
        bool Change(EStoredResource R,int N,bool Debit)
        {
            const auto I=static_cast<std::size_t>(R);
            if(!IsValid() || I>=Amounts.size() || N<=0 || N>TestWalletCap) return false;
            if(Debit?N>Amounts[I]:N>TestWalletCap-Amounts[I]) return false;
            Amounts[I]+=Debit?-N:N;
            return true;
        }
    };
    inline EStorageStatus TransferTestWallet(FFurnishings& Furniture,FTestWallet& Wallet,FCell Cell,
        EStoredResource Resource,int Amount,bool Deposit)
    {
        if(!Wallet.IsValid()) return EStorageStatus::Invalid;
        return TransferStorage(Furniture,Cell,Resource,Amount,Deposit,[&](EStoredResource R,int N,bool In)
        {return Wallet.Change(R,N,In);});
    }
}
