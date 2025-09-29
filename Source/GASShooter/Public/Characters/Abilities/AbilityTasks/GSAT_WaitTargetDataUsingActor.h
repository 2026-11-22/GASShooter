// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask_WaitTargetData.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "GameplayTagContainer.h"
#include "GSAT_WaitTargetDataUsingActor.generated.h"

/** 使用Actor等待目标数据委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWaitTargetDataUsingActorDelegate, const FGameplayAbilityTargetDataHandle&, Data);

/**
 * 等待已生成的TargetActor返回目标数据，但在接收到数据时*不会*销毁它
 *
 * 原始的WaitTargetData期望我们对其进行大量子类化，但它的大多数函数不是虚函数
 * 因此这是一个完全重写的版本，以添加bCreateKeyIfNotValidForMorePredicting功能
 */
UCLASS()
class GASSHOOTER_API UGSAT_WaitTargetDataUsingActor : public UAbilityTask
{
	GENERATED_UCLASS_BODY()

	/** 当接收到有效目标数据时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FWaitTargetDataUsingActorDelegate ValidData;

	/** 当目标数据收集被取消时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FWaitTargetDataUsingActorDelegate Cancelled;

	/**
	* 使用指定的已生成TargetActor并等待它返回有效数据或被取消，TargetActor*不会*被销毁
	*
	* @param OwningAbility 拥有此任务的能力
	* @param TaskInstanceName 设置为覆盖此任务的名称，用于以后查询
	* @param ConfirmationType 确认类型，指定如何确认目标数据
	* @param InTargetActor 已生成的目标Actor指针
	* @param bCreateKeyIfNotValidForMorePredicting 如果当前作用域预测键对更多预测无效，是否创建新的作用域预测键
	* 如果为false，将始终创建新的作用域预测键
	* 当我们希望在批处理能力中使用可能存在的有效作用域预测键（如能力的激活键）时，应将此设置为true
	* @return 能力任务对象指针
	*/
	UFUNCTION(BlueprintCallable, meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true", HideSpawnParms = "Instigator"), Category = "Ability|Tasks")
	static UGSAT_WaitTargetDataUsingActor* WaitTargetDataWithReusableActor(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		TEnumAsByte<EGameplayTargetingConfirmation::Type> ConfirmationType,
		AGameplayAbilityTargetActor* InTargetActor,
		bool bCreateKeyIfNotValidForMorePredicting = false
	);

	/** 激活任务，初始化TargetActor并注册回调 */
	virtual void Activate() override;

	/** 目标数据从服务器复制到客户端时的回调函数
	* @param Data 目标数据句柄
	* @param ActivationTag 激活标签
	*/
	UFUNCTION()
	virtual void OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ActivationTag);

	/** 复制的目标数据被取消时的回调函数 */
	UFUNCTION()
	virtual void OnTargetDataReplicatedCancelledCallback();

	/** 目标数据准备就绪时的回调函数
	* @param Data 目标数据句柄
	*/
	UFUNCTION()
	virtual void OnTargetDataReadyCallback(const FGameplayAbilityTargetDataHandle& Data);

	/** 目标数据被取消时的回调函数
	* @param Data 目标数据句柄
	*/
	UFUNCTION()
	virtual void OnTargetDataCancelledCallback(const FGameplayAbilityTargetDataHandle& Data);

	/** 当能力被外部节点要求确认时调用
	* 具体含义取决于各个任务，默认情况下，如果bEndTask为true，这只会结束任务
	* @param bEndTask 是否结束任务
	*/
	virtual void ExternalConfirm(bool bEndTask) override;

	/** 当能力被外部节点要求取消时调用
	* 具体含义取决于各个任务，默认情况下，这只会结束任务
	*/
	virtual void ExternalCancel() override;

protected:
	/** 用于收集目标数据的目标Actor */
	UPROPERTY()
	AGameplayAbilityTargetActor* TargetActor;

	/** 如果当前作用域预测键无效，是否创建新的作用域预测键 */
	bool bCreateKeyIfNotValidForMorePredicting;

	/** 目标确认类型 */
	TEnumAsByte<EGameplayTargetingConfirmation::Type> ConfirmationType;

	/** 目标数据复制回调委托句柄 */
	FDelegateHandle OnTargetDataReplicatedCallbackDelegateHandle;

	/** 初始化目标Actor
	* 设置目标Actor的参数，如能力系统组件、发起者等
	*/
	virtual void InitializeTargetActor() const;
	
	/** 完成目标Actor的设置
	* 清理目标Actor的状态
	*/
	virtual void FinalizeTargetActor() const;

	/** 注册目标数据回调函数
	* 将任务的回调函数绑定到目标Actor的事件上
	*/
	virtual void RegisterTargetDataCallbacks();

	/** 任务销毁时调用的清理函数
	* @param AbilityEnded 能力是否已结束
	*/
	virtual void OnDestroy(bool AbilityEnded) override;

	/** 判断是否应该将数据复制到服务器
	* @return 如果应该复制则返回true，否则返回false
	*/
	virtual bool ShouldReplicateDataToServer() const;
};
