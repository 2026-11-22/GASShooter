// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_WaitInputPressWithTags.h"
#include "AbilitySystemComponent.h"

/**
 * UGSAT_WaitInputPressWithTags类的构造函数
 * 初始化起始时间和测试初始状态标志
 */
UGSAT_WaitInputPressWithTags::UGSAT_WaitInputPressWithTags(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	StartTime = 0.f;
	bTestInitialState = false;
}

/**
 * 创建并初始化一个等待输入按下并检查特定游戏标签的任务
 * 
 * @param OwningAbility 拥有此任务的能力
 * @param RequiredTags 必须满足的游戏标签容器
 * @param IgnoredTags 需要忽略的游戏标签容器
 * @param bTestAlreadyPressed 是否测试输入是否已经被按下
 * @return 新创建的能力任务实例
 */
UGSAT_WaitInputPressWithTags* UGSAT_WaitInputPressWithTags::WaitInputPressWithTags(UGameplayAbility* OwningAbility, FGameplayTagContainer RequiredTags, FGameplayTagContainer IgnoredTags, bool bTestAlreadyPressed)
{
	UGSAT_WaitInputPressWithTags* Task = NewAbilityTask<UGSAT_WaitInputPressWithTags>(OwningAbility);
	Task->bTestInitialState = bTestAlreadyPressed;
	Task->RequiredTags = RequiredTags;
	Task->IgnoredTags = IgnoredTags;
	return Task;
}

/**
 * 激活任务，设置输入按下的委托
 */
void UGSAT_WaitInputPressWithTags::Activate()
{
	StartTime = GetWorld()->GetTimeSeconds();
	if (Ability)
	{
		// 如果需要测试初始状态且是本地控制的
		if (bTestInitialState && IsLocallyControlled())
		{
			FGameplayAbilitySpec* Spec = Ability->GetCurrentAbilitySpec();
			if (Spec && Spec->InputPressed)
			{
				// 如果输入已经被按下，立即调用回调
				OnPressCallback();
				return;
			}
		}

		// 设置输入按下事件的委托
		DelegateHandle = AbilitySystemComponent->AbilityReplicatedEventDelegate(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey()).AddUObject(this, &UGSAT_WaitInputPressWithTags::OnPressCallback);
		if (IsForRemoteClient())
		{
			// 如果是远程客户端，尝试调用已设置的委托，如果不存在则等待远程玩家数据
			if (!AbilitySystemComponent->CallReplicatedEventDelegateIfSet(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey()))
			{
				SetWaitingOnRemotePlayerData();
			}
		}
	}
}

/**
 * 输入按下时的回调函数
 * 检查游戏标签条件并处理预测和复制
 */
void UGSAT_WaitInputPressWithTags::OnPressCallback()
{
	float ElapsedTime = GetWorld()->GetTimeSeconds() - StartTime;

	if (!Ability || !AbilitySystemComponent.IsValid())
	{
		EndTask();
		return;
	}

	//TODO 将此移到标签查询中
	// 检查是否有忽略标签或缺少必需标签
	if (AbilitySystemComponent->HasAnyMatchingGameplayTags(IgnoredTags) || !AbilitySystemComponent->HasAllMatchingGameplayTags(RequiredTags))
	{
		Reset();
		return;
	}

	//TODO 扩展标签查询以支持此功能并将其移至其中
	// 为GA_InteractPassive硬编码，在已经交互时忽略输入
	if (AbilitySystemComponent->GetTagCount(FGameplayTag::RequestGameplayTag("State.Interacting"))
		> AbilitySystemComponent->GetTagCount(FGameplayTag::RequestGameplayTag("State.InteractingRemoval")))
	{
		Reset();
		return;
	}

	// 移除输入按下的委托
	AbilitySystemComponent->AbilityReplicatedEventDelegate(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey()).Remove(DelegateHandle);

	// 设置预测窗口
	FScopedPredictionWindow ScopedPrediction(AbilitySystemComponent.Get(), IsPredictingClient());

	if (IsPredictingClient())
	{
		// 告诉服务器有关此输入按下事件
		AbilitySystemComponent->ServerSetReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey(), AbilitySystemComponent->ScopedPredictionKey);
	}
	else
	{
		// 消费通用复制事件
		AbilitySystemComponent->ConsumeGenericReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey());
	}

	// 我们完成了。结束任务，以免继续收到广播消息
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		// 广播按下事件，包含经过的时间
		OnPress.Broadcast(ElapsedTime);
	}

	EndTask();
}

/**
 * 任务销毁时的清理函数
 * 
 * @param AbilityEnded 能力是否已结束
 */
void UGSAT_WaitInputPressWithTags::OnDestroy(bool AbilityEnded)
{
	// 移除输入按下的委托
	AbilitySystemComponent->AbilityReplicatedEventDelegate(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey()).Remove(DelegateHandle);

	// 清除等待远程玩家数据的状态
	ClearWaitingOnRemotePlayerData();

	Super::OnDestroy(AbilityEnded);
}

/**
 * 重置任务状态和委托
 * 当条件不满足时重新设置输入按下的监听
 */
void UGSAT_WaitInputPressWithTags::Reset()
{
	// 移除现有的输入按下委托
	AbilitySystemComponent->AbilityReplicatedEventDelegate(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey()).Remove(DelegateHandle);

	// 重新添加输入按下委托
	DelegateHandle = AbilitySystemComponent->AbilityReplicatedEventDelegate(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey()).AddUObject(this, &UGSAT_WaitInputPressWithTags::OnPressCallback);
	if (IsForRemoteClient())
	{
		// 如果是远程客户端，尝试调用已设置的委托，如果不存在则等待远程玩家数据
		if (!AbilitySystemComponent->CallReplicatedEventDelegateIfSet(EAbilityGenericReplicatedEvent::InputPressed, GetAbilitySpecHandle(), GetActivationPredictionKey()))
		{
			SetWaitingOnRemotePlayerData();
		}
	}
}
