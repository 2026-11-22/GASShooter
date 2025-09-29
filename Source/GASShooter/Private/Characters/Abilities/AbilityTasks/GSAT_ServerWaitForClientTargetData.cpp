// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_ServerWaitForClientTargetData.h"
#include "AbilitySystemComponent.h"

/**
 * UGSAT_ServerWaitForClientTargetData类的构造函数
 */
UGSAT_ServerWaitForClientTargetData::UGSAT_ServerWaitForClientTargetData(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

/**
 * 创建并初始化一个在服务器上等待客户端发送目标数据的任务
 * 
 * @param OwningAbility 拥有此任务的能力
 * @param TaskInstanceName 任务实例名称
 * @param TriggerOnce 是否只触发一次
 * @return 新创建的能力任务实例
 */
UGSAT_ServerWaitForClientTargetData* UGSAT_ServerWaitForClientTargetData::ServerWaitForClientTargetData(UGameplayAbility* OwningAbility, FName TaskInstanceName, bool TriggerOnce)
{
	UGSAT_ServerWaitForClientTargetData* MyObj = NewAbilityTask<UGSAT_ServerWaitForClientTargetData>(OwningAbility, TaskInstanceName);
	MyObj->bTriggerOnce = TriggerOnce;
	return MyObj;
}

/**
 * 激活任务，设置目标数据委托（仅在服务器上执行）
 */
void UGSAT_ServerWaitForClientTargetData::Activate()
{
	// 确保我们在服务器上运行
	if (!Ability || !Ability->GetCurrentActorInfo()->IsNetAuthority())
	{
		return;
	}

	FGameplayAbilitySpecHandle	SpecHandle = GetAbilitySpecHandle();
	FPredictionKey ActivationPredictionKey = GetActivationPredictionKey();
	// 设置目标数据回调委托
	AbilitySystemComponent->AbilityTargetDataSetDelegate(SpecHandle, ActivationPredictionKey).AddUObject(this, &UGSAT_ServerWaitForClientTargetData::OnTargetDataReplicatedCallback);
}

/**
 * 当目标数据从客户端复制到服务器时的回调函数
 * 
 * @param Data 从客户端接收的目标数据
 * @param ActivationTag 激活标签
 */
void UGSAT_ServerWaitForClientTargetData::OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ActivationTag)
{
	FGameplayAbilityTargetDataHandle MutableData = Data;
	// 消费客户端复制的目标数据，防止重复处理
	AbilitySystemComponent->ConsumeClientReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey());

	if (ShouldBroadcastAbilityTaskDelegates())
	{
		// 广播有效的目标数据
		ValidData.Broadcast(MutableData);
	}

	// 如果只需要触发一次，则结束任务
	if (bTriggerOnce)
	{
		EndTask();
	}
}

/**
 * 任务销毁时的清理函数
 * 
 * @param AbilityEnded 能力是否已结束
 */
void UGSAT_ServerWaitForClientTargetData::OnDestroy(bool AbilityEnded)
{
	if (AbilitySystemComponent.IsValid())
	{
		FGameplayAbilitySpecHandle	SpecHandle = GetAbilitySpecHandle();
		FPredictionKey ActivationPredictionKey = GetActivationPredictionKey();
		// 移除所有与此对象相关的目标数据委托
		AbilitySystemComponent->AbilityTargetDataSetDelegate(SpecHandle, ActivationPredictionKey).RemoveAll(this);
	}

	Super::OnDestroy(AbilityEnded);
}
