#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ERWolfAnimInstance.generated.h"

UCLASS(Transient)
class EXTINCTIONREBORN_API UERWolfAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
