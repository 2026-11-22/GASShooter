// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_PlayMontageAndWaitForEvent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Animation/AnimInstance.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSGameplayAbility.h"
#include "GASShooter/GASShooter.h"
#include "GameFramework/Character.h"

/**
 * @brief UGSAT_PlayMontageAndWaitForEvent类的构造函数
 * @param ObjectInitializer 对象初始化器
 * @note 初始化默认参数，如播放速率和能力结束时是否停止播放
 */
UGSAT_PlayMontageAndWaitForEvent::UGSAT_PlayMontageAndWaitForEvent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Rate = 1.f; // 默认播放速率
	bStopWhenAbilityEnds = true; // 当能力结束时停止播放
}

/**
 * @brief 获取目标能力系统组件（转换为自定义的GSAbilitySystemComponent类型）
 * @return 转换后的GSAbilitySystemComponent指针，如果转换失败则返回nullptr
 */
UGSAbilitySystemComponent* UGSAT_PlayMontageAndWaitForEvent::GetTargetASC()
{
	// 将基类AbilitySystemComponent转换为自定义的GSAbilitySystemComponent类型
	return Cast<UGSAbilitySystemComponent>(AbilitySystemComponent);
}

/**
 * @brief 蒙太奇混合结束时的回调函数
 * @param Montage 正在混合的蒙太奇
 * @param bInterrupted 是否被中断
 */
void UGSAT_PlayMontageAndWaitForEvent::OnMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	// 检查是否是当前正在播放的蒙太奇
	if (Ability && Ability->GetCurrentMontage() == MontageToPlay)
	{
		if (Montage == MontageToPlay)
		{
			// 清除动画能力关联
			AbilitySystemComponent->ClearAnimatingAbility(Ability);

			// 重置动画根运动平移缩放
			ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
			if (Character && (Character->GetLocalRole() == ROLE_Authority ||
				(Character->GetLocalRole() == ROLE_AutonomousProxy && Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)))
			{
				Character->SetAnimRootMotionTranslationScale(1.f);
			}

		}
	}

	// 根据是否被中断广播不同的委托
	if (bInterrupted)
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnInterrupted.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}
	else
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnBlendOut.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}
}

/**
 * @brief 能力被取消时的回调函数
 * @note TODO: 将此修复合并回引擎，之前调用了错误的回调
 */
void UGSAT_PlayMontageAndWaitForEvent::OnAbilityCancelled()
{
	// TODO: 合并此修复到引擎，之前调用了错误的回调

	// 停止播放蒙太奇
	if (StopPlayingMontage())
	{
		// 让蓝图也处理中断
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnCancelled.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}
}

/**
 * @brief 蒙太奇播放结束时的回调函数
 * @param Montage 播放结束的蒙太奇
 * @param bInterrupted 是否被中断
 */
void UGSAT_PlayMontageAndWaitForEvent::OnMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 如果没有被中断，广播完成委托
	if (!bInterrupted)
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnCompleted.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}

	// 结束任务
	EndTask();
}

/**
 * @brief 游戏事件触发时的回调函数
 * @param EventTag 触发的事件标签
 * @param Payload 事件数据
 */
void UGSAT_PlayMontageAndWaitForEvent::OnGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload)
{
	// 广播接收到的游戏事件
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		// 复制事件数据并设置事件标签
		FGameplayEventData TempData = *Payload;
		TempData.EventTag = EventTag;

		// 广播事件委托
		EventReceived.Broadcast(EventTag, TempData);
	}
}

/**
 * @brief 创建并初始化一个播放动画蒙太奇并等待游戏事件的任务
 * @param OwningAbility 拥有此任务的能力
 * @param TaskInstanceName 任务实例名称
 * @param MontageToPlay 要播放的动画蒙太奇
 * @param EventTags 要监听的事件标签容器
 * @param Rate 播放速率
 * @param StartSection 开始的动画片段名称
 * @param bStopWhenAbilityEnds 当能力结束时是否停止播放
 * @param AnimRootMotionTranslationScale 动画根运动平移缩放比例
 * @return 新创建的能力任务实例
 */
UGSAT_PlayMontageAndWaitForEvent* UGSAT_PlayMontageAndWaitForEvent::PlayMontageAndWaitForEvent(UGameplayAbility* OwningAbility,
	FName TaskInstanceName, UAnimMontage* MontageToPlay, FGameplayTagContainer EventTags, float Rate, FName StartSection, bool bStopWhenAbilityEnds, float AnimRootMotionTranslationScale)
{
	// 应用全局能力缩放器到播放速率（非发布版本）
	UAbilitySystemGlobals::NonShipping_ApplyGlobalAbilityScaler_Rate(Rate);

	// 创建新的任务实例
	UGSAT_PlayMontageAndWaitForEvent* MyObj = NewAbilityTask<UGSAT_PlayMontageAndWaitForEvent>(OwningAbility, TaskInstanceName);
	// 初始化任务参数
	MyObj->MontageToPlay = MontageToPlay;
	MyObj->EventTags = EventTags;
	MyObj->Rate = Rate;
	MyObj->StartSection = StartSection;
	MyObj->AnimRootMotionTranslationScale = AnimRootMotionTranslationScale;
	MyObj->bStopWhenAbilityEnds = bStopWhenAbilityEnds;

	// 返回任务实例
	return MyObj;
}

/**
 * @brief 激活任务，开始播放蒙太奇并设置事件监听
 */
void UGSAT_PlayMontageAndWaitForEvent::Activate()
{
	// 检查能力是否有效
	if (Ability == nullptr)
	{
		return;
	}

	bool bPlayedMontage = false;
	// 获取自定义的能力系统组件
	UGSAbilitySystemComponent* GSAbilitySystemComponent = GetTargetASC();

	if (GSAbilitySystemComponent)
	{
		// 获取角色信息和动画实例
		const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
		UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();
		if (AnimInstance != nullptr)
		{
			// 绑定游戏事件回调
			EventHandle = GSAbilitySystemComponent->AddGameplayEventTagContainerDelegate(EventTags, FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &UGSAT_PlayMontageAndWaitForEvent::OnGameplayEvent));

			// 尝试播放蒙太奇
			if (GSAbilitySystemComponent->PlayMontage(Ability, Ability->GetCurrentActivationInfo(), MontageToPlay, Rate, StartSection) > 0.f)
			{
				// 播放蒙太奇可能会触发回调到游戏代码，这可能会终止这个能力！如果我们正在等待销毁，提前退出。
				if (ShouldBroadcastAbilityTaskDelegates() == false)
				{
					return;
				}

				// 绑定能力取消事件回调
				CancelledHandle = Ability->OnGameplayAbilityCancelled.AddUObject(this, &UGSAT_PlayMontageAndWaitForEvent::OnAbilityCancelled);

				// 绑定蒙太奇混合结束委托
				BlendingOutDelegate.BindUObject(this, &UGSAT_PlayMontageAndWaitForEvent::OnMontageBlendingOut);
				AnimInstance->Montage_SetBlendingOutDelegate(BlendingOutDelegate, MontageToPlay);

				// 绑定蒙太奇结束委托
				MontageEndedDelegate.BindUObject(this, &UGSAT_PlayMontageAndWaitForEvent::OnMontageEnded);
				AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, MontageToPlay);

				// 设置根运动缩放（仅在权威或本地预测的自主代理角色上）
				ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
				if (Character && (Character->GetLocalRole() == ROLE_Authority ||
					(Character->GetLocalRole() == ROLE_AutonomousProxy && Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)))
				{
					Character->SetAnimRootMotionTranslationScale(AnimRootMotionTranslationScale);
				}

				// 标记蒙太奇播放成功
				bPlayedMontage = true;
			}
		}
		else
		{
			// 动画实例无效，输出警告日志
			UE_LOG(LogTemp, Warning, TEXT("UGSAbilityTask_PlayMontageAndWaitForEvent调用PlayMontage失败!"));
		}
	}
	else
	{
		// 能力系统组件无效，输出警告日志
		UE_LOG(LogTemp, Warning, TEXT("UGSAbilityTask_PlayMontageAndWaitForEvent调用了无效的AbilitySystemComponent"));
	}

	// 如果蒙太奇播放失败，触发取消委托
	if (!bPlayedMontage)
	{
		UE_LOG(LogTemp, Warning, TEXT("UGSAbilityTask_PlayMontageAndWaitForEvent在能力%s中调用失败，无法播放蒙太奇%s; 任务实例名称%s."), *Ability->GetName(), *GetNameSafe(MontageToPlay), *InstanceName.ToString());
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnCancelled.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}

	// 设置任务等待角色
	SetWaitingOnAvatar();
}

/**
 * @brief 外部取消任务
 */
void UGSAT_PlayMontageAndWaitForEvent::ExternalCancel()
{
	check(AbilitySystemComponent.IsValid());

	// 调用能力取消处理
	OnAbilityCancelled();

	// 调用父类的外部取消方法
	Super::ExternalCancel();
}

/**
 * @brief 任务销毁时的清理函数
 * @param AbilityEnded 能力是否已结束
 */
void UGSAT_PlayMontageAndWaitForEvent::OnDestroy(bool AbilityEnded)
{
	// 注意：清除蒙太奇结束委托不是必需的，因为它不是多播的，会在播放下一个蒙太奇时被清除。
	// （如果我们被销毁，它会检测到这一点并不会做任何事情）

	// 然而，这个委托应该被清除，因为它是多播的
	if (Ability)
	{
		// 移除能力取消委托
		Ability->OnGameplayAbilityCancelled.Remove(CancelledHandle);
		// 如果能力已结束且设置了能力结束时停止播放，则停止播放蒙太奇
		if (AbilityEnded && bStopWhenAbilityEnds)
		{
			StopPlayingMontage();
		}
	}

	// 获取自定义能力系统组件并移除游戏事件委托
	UGSAbilitySystemComponent* GSAbilitySystemComponent = GetTargetASC();
	if (GSAbilitySystemComponent)
	{
		GSAbilitySystemComponent->RemoveGameplayEventTagContainerDelegate(EventTags, EventHandle);
	}

	// 调用父类的销毁方法
	Super::OnDestroy(AbilityEnded);
}

/**
 * @brief 停止播放蒙太奇
 * @return 是否成功停止播放
 */
bool UGSAT_PlayMontageAndWaitForEvent::StopPlayingMontage()
{
	// 获取角色信息
	const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
	if (!ActorInfo)
	{
		return false;
	}

	// 获取动画实例
	UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return false;
	}

	// 检查蒙太奇是否仍在播放
	// 如果能力已被中断，我们应该自动停止蒙太奇
	if (AbilitySystemComponent.IsValid() && Ability)
	{
		// 确认当前动画能力是本能力且当前蒙太奇是要停止的蒙太奇
		if (AbilitySystemComponent->GetAnimatingAbility() == Ability
			&& AbilitySystemComponent->GetCurrentMontage() == MontageToPlay)
		{
			// 解绑委托，这样它们就不会被调用
			FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageToPlay);
			if (MontageInstance)
			{
				// 解绑混合开始和结束的委托
				MontageInstance->OnMontageBlendingOutStarted.Unbind();
				MontageInstance->OnMontageEnded.Unbind();
			}

			// 停止当前蒙太奇
			AbilitySystemComponent->CurrentMontageStop();
			return true;
		}
	}

	// 蒙太奇未在播放或无法停止
	return false;
}

/**
 * @brief 获取调试信息字符串
 * @return 包含任务状态信息的调试字符串
 */
FString UGSAT_PlayMontageAndWaitForEvent::GetDebugString() const
{
	// 获取当前正在播放的蒙太奇
	UAnimMontage* PlayingMontage = nullptr;
	if (Ability)
	{
		const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
		UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();

		if (AnimInstance != nullptr)
		{
			// 检查目标蒙太奇是否在播放，如果不是，获取当前激活的蒙太奇
			PlayingMontage = AnimInstance->Montage_IsActive(MontageToPlay) ? MontageToPlay : AnimInstance->GetCurrentActiveMontage();
		}
	}

	// 返回调试信息字符串
	return FString::Printf(TEXT("PlayMontageAndWaitForEvent. MontageToPlay: %s  (Currently Playing): %s"), *GetNameSafe(MontageToPlay), *GetNameSafe(PlayingMontage));
}



