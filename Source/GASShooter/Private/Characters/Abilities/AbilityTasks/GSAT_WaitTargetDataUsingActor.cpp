// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_WaitTargetDataUsingActor.h"
#include "AbilitySystemComponent.h"
#include "Characters/Abilities/GSGATA_Trace.h"

/**
 * @brief 构造函数
 * @param ObjectInitializer 对象初始化器
 */
UGSAT_WaitTargetDataUsingActor::UGSAT_WaitTargetDataUsingActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

/**
 * @brief 静态方法，创建并初始化一个使用可重用目标Actor等待目标数据的任务
 * @param OwningAbility 拥有此任务的能力
 * @param TaskInstanceName 任务实例名称
 * @param ConfirmationType 目标确认类型
 * @param InTargetActor 目标Actor实例
 * @param bCreateKeyIfNotValidForMorePredicting 如果预测键无效是否创建新键以支持更多预测
 * @return 任务实例指针
 */
UGSAT_WaitTargetDataUsingActor* UGSAT_WaitTargetDataUsingActor::WaitTargetDataWithReusableActor(UGameplayAbility* OwningAbility, FName TaskInstanceName, TEnumAsByte<EGameplayTargetingConfirmation::Type> ConfirmationType, AGameplayAbilityTargetActor* InTargetActor, bool bCreateKeyIfNotValidForMorePredicting)
{
	// 创建任务实例并注册到任务列表
	UGSAT_WaitTargetDataUsingActor* MyObj = NewAbilityTask<UGSAT_WaitTargetDataUsingActor>(OwningAbility, TaskInstanceName);
	// 设置任务参数
	MyObj->TargetActor = InTargetActor;
	MyObj->ConfirmationType = ConfirmationType;
	MyObj->bCreateKeyIfNotValidForMorePredicting = bCreateKeyIfNotValidForMorePredicting;
	return MyObj;
}

/**
 * @brief 激活任务，初始化目标Actor并注册回调
 */
void UGSAT_WaitTargetDataUsingActor::Activate()
{
	if (!IsValid(this))
	{
		return;
	}

	if (Ability && TargetActor)
	{
		// 初始化目标Actor
		InitializeTargetActor();
		// 注册目标数据回调
		RegisterTargetDataCallbacks();
		// 完成目标Actor的设置
		FinalizeTargetActor();
	}
	else
	{
		// 如果能力或目标Actor无效，结束任务
		EndTask();
	}
}

/**
 * @brief 目标数据复制回调函数
 * @param Data 复制的目标数据句柄
 * @param ActivationTag 激活标签
 * @note 调用目标Actor来验证/检查数据。如果返回false，表示拒绝复制的目标数据并将其视为取消
 * 这也可用于带宽优化。OnReplicatedTargetDataReceived可以在服务器端执行实际的追踪/检查，
 * 客户端只需发送'确认'，服务器将在OnReplicatedTargetDataReceived中完成工作
 */
void UGSAT_WaitTargetDataUsingActor::OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ActivationTag)
{
	check(AbilitySystemComponent.IsValid());

	FGameplayAbilityTargetDataHandle MutableData = Data;
	// 消费客户端复制的目标数据
	AbilitySystemComponent->ConsumeClientReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey());

	// 调用目标Actor验证数据
	if (TargetActor && !TargetActor->OnReplicatedTargetDataReceived(MutableData))
	{
		// 数据验证失败，广播取消事件
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			Cancelled.Broadcast(MutableData);
		}
	}
	else
	{
		// 数据验证成功，广播有效数据事件
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			ValidData.Broadcast(MutableData);
		}
	}

	// 如果不是自定义多重确认类型，结束任务
	if (ConfirmationType != EGameplayTargetingConfirmation::CustomMulti)
	{
		EndTask();
	}
}

/**
 * @brief 目标数据复制取消回调函数
 */
void UGSAT_WaitTargetDataUsingActor::OnTargetDataReplicatedCancelledCallback()
{
	check(AbilitySystemComponent.IsValid());
	// 广播取消事件
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		Cancelled.Broadcast(FGameplayAbilityTargetDataHandle());
	}
	EndTask();
}

/**
 * @brief 目标数据准备好的回调函数
 * @param Data 准备好的目标数据句柄
 */
void UGSAT_WaitTargetDataUsingActor::OnTargetDataReadyCallback(const FGameplayAbilityTargetDataHandle& Data)
{
	check(AbilitySystemComponent.IsValid());
	if (!Ability)
	{
		return;
	}

	// 创建预测窗口，处理预测逻辑
	FScopedPredictionWindow	ScopedPrediction(AbilitySystemComponent.Get(),
		ShouldReplicateDataToServer() && (bCreateKeyIfNotValidForMorePredicting && !AbilitySystemComponent->ScopedPredictionKey.IsValidForMorePrediction()));

	const FGameplayAbilityActorInfo* Info = Ability->GetCurrentActorInfo();
	if (IsPredictingClient())
	{
		// 如果目标Actor不应该在服务器上产生目标数据，则发送数据到服务器
		if (!TargetActor->ShouldProduceTargetDataOnServer)
		{
			FGameplayTag ApplicationTag; // Fixme: 这个标签有什么用？
			AbilitySystemComponent->CallServerSetReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey(), Data, ApplicationTag, AbilitySystemComponent->ScopedPredictionKey);
		}
		// 如果是用户确认类型，发送通用确认消息而不是目标数据
		else if (ConfirmationType == EGameplayTargetingConfirmation::UserConfirmed)
		{
			// 我们不会发送目标数据，但会发送通用确认消息
			AbilitySystemComponent->ServerSetReplicatedEvent(EAbilityGenericReplicatedEvent::GenericConfirm, GetAbilitySpecHandle(), GetActivationPredictionKey(), AbilitySystemComponent->ScopedPredictionKey);
		}
	}

	// 广播有效数据事件
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		ValidData.Broadcast(Data);
	}

	// 如果不是自定义多重确认类型，结束任务
	if (ConfirmationType != EGameplayTargetingConfirmation::CustomMulti)
	{
		EndTask();
	}
}

/**
 * @brief 目标数据取消回调函数
 * @param Data 取消的目标数据句柄
 */
void UGSAT_WaitTargetDataUsingActor::OnTargetDataCancelledCallback(const FGameplayAbilityTargetDataHandle& Data)
{
	check(AbilitySystemComponent.IsValid());

	// 创建预测窗口
	FScopedPredictionWindow ScopedPrediction(AbilitySystemComponent.Get(), IsPredictingClient());

	if (IsPredictingClient())
	{
		// 如果目标Actor不应该在服务器上产生目标数据，则通知服务器目标数据已取消
		if (!TargetActor->ShouldProduceTargetDataOnServer)
		{
			AbilitySystemComponent->ServerSetReplicatedTargetDataCancelled(GetAbilitySpecHandle(), GetActivationPredictionKey(), AbilitySystemComponent->ScopedPredictionKey);
		}
		else
		{
			// 我们不会发送目标数据，但会发送通用取消消息
			AbilitySystemComponent->ServerSetReplicatedEvent(EAbilityGenericReplicatedEvent::GenericCancel, GetAbilitySpecHandle(), GetActivationPredictionKey(), AbilitySystemComponent->ScopedPredictionKey);
		}
	}
	// 广播取消事件并结束任务
	Cancelled.Broadcast(Data);
	EndTask();
}

/**
 * @brief 外部确认方法
 * @param bEndTask 是否结束任务
 */
void UGSAT_WaitTargetDataUsingActor::ExternalConfirm(bool bEndTask)
{
	check(AbilitySystemComponent.IsValid());
	if (TargetActor)
	{
		// 如果目标Actor应该产生目标数据，则确认目标选择并继续
		if (TargetActor->ShouldProduceTargetData())
		{
			TargetActor->ConfirmTargetingAndContinue();
		}
	}
	Super::ExternalConfirm(bEndTask);
}

/**
 * @brief 外部取消方法
 */
void UGSAT_WaitTargetDataUsingActor::ExternalCancel()
{
	check(AbilitySystemComponent.IsValid());
	// 广播取消事件
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		Cancelled.Broadcast(FGameplayAbilityTargetDataHandle());
	}
	Super::ExternalCancel();
}

/**
 * @brief 初始化目标Actor
 */
void UGSAT_WaitTargetDataUsingActor::InitializeTargetActor() const
{
	check(TargetActor);
	check(Ability);

	// 设置目标Actor的主要玩家控制器
	TargetActor->PrimaryPC = Ability->GetCurrentActorInfo()->PlayerController.Get();

	// 注册目标数据准备好和取消的回调
	TargetActor->TargetDataReadyDelegate.AddUObject(const_cast<UGSAT_WaitTargetDataUsingActor*>(this), &UGSAT_WaitTargetDataUsingActor::OnTargetDataReadyCallback);
	TargetActor->CanceledDelegate.AddUObject(const_cast<UGSAT_WaitTargetDataUsingActor*>(this), &UGSAT_WaitTargetDataUsingActor::OnTargetDataCancelledCallback);
}

/**
 * @brief 完成目标Actor的设置
 */
void UGSAT_WaitTargetDataUsingActor::FinalizeTargetActor() const
{
	check(TargetActor);
	check(Ability);

	// 开始目标选择过程
	TargetActor->StartTargeting(Ability);

	if (TargetActor->ShouldProduceTargetData())
	{
		// 如果是即时确认类型，立即停止目标选择
		// 注意这有点不好：我们应该能够只调用CDO上的静态函数来做到这一点
		// 但这样我们就无法设置ExposeOnSpawnParameters
		if (ConfirmationType == EGameplayTargetingConfirmation::Instant)
		{
			TargetActor->ConfirmTargeting();
		}
		// 如果是用户确认类型，绑定到确认/取消输入
		else if (ConfirmationType == EGameplayTargetingConfirmation::UserConfirmed)
		{
			// 绑定到确认/取消委托（从本地确认或复制的确认调用）
			TargetActor->BindToConfirmCancelInputs();
		}
	}
}

/**
 * @brief 注册目标数据回调
 */
void UGSAT_WaitTargetDataUsingActor::RegisterTargetDataCallbacks()
{
	// 检查任务是否有效
	if (!ensure(!IsValid(this)))
	{
		return;
	}

	check(Ability);

	// 检查是否本地控制
	const bool bIsLocallyControlled = Ability->GetCurrentActorInfo()->IsLocallyControlled();
	// 检查目标Actor是否应该在服务器上产生目标数据
	const bool bShouldProduceTargetDataOnServer = TargetActor->ShouldProduceTargetDataOnServer;

	// 如果不是本地控制（远程客户端的服务器），检查目标数据是否已经发送
	// 否则注册回调以等待数据到达
	if (!bIsLocallyControlled)
	{
		// 如果我们期望客户端发送目标数据，则注册回调
		if (!bShouldProduceTargetDataOnServer)
		{
			FGameplayAbilitySpecHandle	SpecHandle = GetAbilitySpecHandle();
			FPredictionKey ActivationPredictionKey = GetActivationPredictionKey();

			// 由于支持多重触发，我们仍然需要连接回调
			AbilitySystemComponent->AbilityTargetDataSetDelegate(SpecHandle, ActivationPredictionKey).AddUObject(this, &UGSAT_WaitTargetDataUsingActor::OnTargetDataReplicatedCallback);
			AbilitySystemComponent->AbilityTargetDataCancelledDelegate(SpecHandle, ActivationPredictionKey).AddUObject(this, &UGSAT_WaitTargetDataUsingActor::OnTargetDataReplicatedCancelledCallback);

			// 如果已经设置了委托，立即调用
			AbilitySystemComponent->CallReplicatedTargetDataDelegatesIfSet(SpecHandle, ActivationPredictionKey);

			// 设置等待远程玩家数据的状态
			SetWaitingOnRemotePlayerData();
		}
	}
}

/**
 * @brief 任务销毁时调用，清理目标Actor
 * @param AbilityEnded 能力是否结束
 */
void UGSAT_WaitTargetDataUsingActor::OnDestroy(bool AbilityEnded)
{
	if (TargetActor)
	{
		// 尝试将目标Actor转换为Trace类型
		AGSGATA_Trace* TraceTargetActor = Cast<AGSGATA_Trace>(TargetActor);
		if (TraceTargetActor)
		{
			// 如果是Trace类型，调用StopTargeting方法
			TraceTargetActor->StopTargeting();
		}
		else
		{
			// 如果目标Actor没有StopTargeting函数
			TargetActor->SetActorTickEnabled(false);

			// 清除添加的回调
			TargetActor->TargetDataReadyDelegate.RemoveAll(this);
			TargetActor->CanceledDelegate.RemoveAll(this);

			// 移除通用确认和取消回调
			AbilitySystemComponent->GenericLocalConfirmCallbacks.RemoveDynamic(TargetActor, &AGameplayAbilityTargetActor::ConfirmTargeting);
			AbilitySystemComponent->GenericLocalCancelCallbacks.RemoveDynamic(TargetActor, &AGameplayAbilityTargetActor::CancelTargeting);
			TargetActor->GenericDelegateBoundASC = nullptr;
		}
	}

	Super::OnDestroy(AbilityEnded);
}

/**
 * @brief 检查是否应该将数据复制到服务器
 * @return 如果应该复制数据到服务器，返回true
 * @note 仅当我们是客户端且目标Actor不能在服务器上产生数据时，才发送目标数据到服务器
 */
bool UGSAT_WaitTargetDataUsingActor::ShouldReplicateDataToServer() const
{
	if (!Ability || !TargetActor)
	{
		return false;
	}

	// 仅当我们是客户端且目标Actor不能在服务器上产生数据时，才发送目标数据到服务器	
	const FGameplayAbilityActorInfo* Info = Ability->GetCurrentActorInfo();
	if (!Info->IsNetAuthority() && !TargetActor->ShouldProduceTargetDataOnServer)
	{
		return true;
	}

	return false;
}
