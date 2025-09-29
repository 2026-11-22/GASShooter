// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "Abilities/Tasks/AbilityTask_WaitTargetData.h"
#include "GSAT_ServerWaitForClientTargetData.generated.h"

/**
 * 在服务器端等待客户端发送目标数据的能力任务
 * 用于处理多人游戏中客户端向服务器发送目标信息的网络同步
 */
UCLASS()
class GASSHOOTER_API UGSAT_ServerWaitForClientTargetData : public UAbilityTask
{
	GENERATED_UCLASS_BODY()

	/** 当接收到有效的目标数据时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FWaitTargetDataDelegate	ValidData;

	/**
	 * 创建一个服务器端等待客户端目标数据的任务实例
	 *
	 * @param OwningAbility 拥有此任务的能力
	 * @param TaskInstanceName 设置为覆盖此任务的名称，用于以后查询
	 * @param TriggerOnce 如果为true，任务在接收到一次有效数据后就会结束；如果为false，任务会持续监听
	 * @return 能力任务对象指针
	 */
	UFUNCTION(BlueprintCallable, meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true", HideSpawnParms = "Instigator"), Category = "Ability|Tasks")
	static UGSAT_ServerWaitForClientTargetData* ServerWaitForClientTargetData(UGameplayAbility* OwningAbility, FName TaskInstanceName, bool TriggerOnce);

	/** 激活任务，开始监听客户端发送的目标数据 */
	virtual void Activate() override;

	/**
	 * 目标数据复制到服务器时的回调函数
	 *
	 * @param Data 从客户端复制过来的目标数据句柄
	 * @param ActivationTag 激活标签
	 */
	UFUNCTION()
	void OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ActivationTag);

protected:
	/** 任务销毁时调用的清理函数
	 * @param AbilityEnded 能力是否已结束
	 */
	virtual void OnDestroy(bool AbilityEnded) override;

	/** 是否只触发一次有效数据事件 */
	bool bTriggerOnce;
};
