// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "GSAT_WaitDelayOneFrame.generated.h"

/** 一帧延迟完成委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWaitDelayOneFrameDelegate);

/**
 * 等待一帧(tick)的能力任务
 * 类似于WaitDelay但只延迟一帧，用于需要在下一帧执行操作的场景
 */
UCLASS()
class GASSHOOTER_API UGSAT_WaitDelayOneFrame : public UAbilityTask
{
	GENERATED_UCLASS_BODY()

	/** 当一帧延迟完成时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FWaitDelayOneFrameDelegate OnFinish;

	/** 激活任务，设置一帧延迟 */
	virtual void Activate() override;

	/**
	 * 创建一个等待一帧的能力任务实例
	 *
	 * @param OwningAbility 拥有此任务的能力
	 * @return 能力任务对象指针
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UGSAT_WaitDelayOneFrame* WaitDelayOneFrame(UGameplayAbility* OwningAbility);

private:
	/** 延迟完成时的回调函数，触发OnFinish委托 */
	void OnDelayFinish();
};
