// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_PlayMontageForMeshAndWaitForEvent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Animation/AnimInstance.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSGameplayAbility.h"
#include "GASShooter/GASShooter.h"
#include "GameFramework/Character.h"

/**
 * UGSAT_PlayMontageForMeshAndWaitForEvent类的构造函数
 * 初始化默认参数
 */
UGSAT_PlayMontageForMeshAndWaitForEvent::UGSAT_PlayMontageForMeshAndWaitForEvent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Rate = 1.f; // 默认播放速率
	bStopWhenAbilityEnds = true; // 当能力结束时停止播放
}

/**
 * 获取目标能力系统组件（转换为自定义的GSAbilitySystemComponent类型）
 * 
 * @return 转换后的GSAbilitySystemComponent指针
 */
UGSAbilitySystemComponent* UGSAT_PlayMontageForMeshAndWaitForEvent::GetTargetASC()
{
	return Cast<UGSAbilitySystemComponent>(AbilitySystemComponent);
}

/**
 * 蒙太奇混合结束时的回调函数
 * 当动画蒙太奇从一个动画过渡到另一个动画时调用
 * 
 * @param Montage 正在混合的蒙太奇
 * @param bInterrupted 是否被中断（true表示被其他动画或操作中断）
 */
void UGSAT_PlayMontageForMeshAndWaitForEvent::OnMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	// 确认当前正在播放的蒙太奇是我们要处理的蒙太奇
	if (Ability && Ability->GetCurrentMontage() == MontageToPlay)
	{
		if (Montage == MontageToPlay)
		{
			AbilitySystemComponent->ClearAnimatingAbility(Ability);

			// 重置动画根运动平移缩放
			ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
			if (Character && (Character->GetLocalRole() == ROLE_Authority ||
				(Character->GetLocalRole() == ROLE_AutonomousProxy && Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)))
			{
				Character->SetAnimRootMotionTranslationScale(1.f);	// 恢复默认根运动缩放

		}

		}
	}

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
 * 能力被取消时的回调函数
 * TODO: 将此修复合并回引擎，之前调用了错误的回调
 */
void UGSAT_PlayMontageForMeshAndWaitForEvent::OnAbilityCancelled()
{
	// TODO: 合并此修复到引擎，之前调用了错误的回调

	if (StopPlayingMontage(OverrideBlendOutTimeForCancelAbility))
	{
		// 让蓝图也处理中断
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnCancelled.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}
}

/**
 * 蒙太奇播放结束时的回调函数
 * 
 * @param Montage 播放结束的蒙太奇
 * @param bInterrupted 是否被中断
 */
void UGSAT_PlayMontageForMeshAndWaitForEvent::OnMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (!bInterrupted)
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnCompleted.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}

	EndTask(); // 结束任务
}

/**
 * 游戏事件触发时的回调函数
 * 
 * @param EventTag 触发的事件标签
 * @param Payload 事件数据
 */
void UGSAT_PlayMontageForMeshAndWaitForEvent::OnGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload)
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		FGameplayEventData TempData = *Payload;
		TempData.EventTag = EventTag;

		EventReceived.Broadcast(EventTag, TempData);
	}
}

/**
 * 创建并初始化一个为特定骨骼网格组件播放动画蒙太奇并等待游戏事件的任务
 * 
 * @param OwningAbility 拥有此任务的能力
 * @param TaskInstanceName 任务实例名称
 * @param InMesh 要播放动画的骨骼网格组件
 * @param MontageToPlay 要播放的动画蒙太奇
 * @param EventTags 要监听的事件标签容器
 * @param Rate 播放速率
 * @param StartSection 开始的动画片段名称
 * @param bStopWhenAbilityEnds 当能力结束时是否停止播放
 * @param AnimRootMotionTranslationScale 动画根运动平移缩放比例
 * @param bReplicateMontage 是否复制蒙太奇到网络上
 * @param OverrideBlendOutTimeForCancelAbility 取消能力时的覆盖混合时间
 * @param OverrideBlendOutTimeForStopWhenEndAbility 能力结束时停止的覆盖混合时间
 * @return 新创建的能力任务实例
 */
UGSAT_PlayMontageForMeshAndWaitForEvent* UGSAT_PlayMontageForMeshAndWaitForEvent::PlayMontageForMeshAndWaitForEvent(UGameplayAbility* OwningAbility,
	FName TaskInstanceName, USkeletalMeshComponent* InMesh, UAnimMontage* MontageToPlay, FGameplayTagContainer EventTags, float Rate, FName StartSection,
	bool bStopWhenAbilityEnds, float AnimRootMotionTranslationScale, bool bReplicateMontage, float OverrideBlendOutTimeForCancelAbility,
	float OverrideBlendOutTimeForStopWhenEndAbility)
{
	UAbilitySystemGlobals::NonShipping_ApplyGlobalAbilityScaler_Rate(Rate); // 应用全局能力缩放器到播放速率

	// 创建新的任务实例
	UGSAT_PlayMontageForMeshAndWaitForEvent* MyObj = NewAbilityTask<UGSAT_PlayMontageForMeshAndWaitForEvent>(OwningAbility, TaskInstanceName);
	// 初始化任务参数
	MyObj->Mesh = InMesh;
	MyObj->MontageToPlay = MontageToPlay;
	MyObj->EventTags = EventTags;
	MyObj->Rate = Rate;
	MyObj->StartSection = StartSection;
	MyObj->AnimRootMotionTranslationScale = AnimRootMotionTranslationScale;
	MyObj->bStopWhenAbilityEnds = bStopWhenAbilityEnds;
	MyObj->bReplicateMontage = bReplicateMontage;
	MyObj->OverrideBlendOutTimeForCancelAbility = OverrideBlendOutTimeForCancelAbility;
	MyObj->OverrideBlendOutTimeForStopWhenEndAbility = OverrideBlendOutTimeForStopWhenEndAbility;

	return MyObj; // 返回任务实例
}

/**
 * 激活任务，开始为特定骨骼网格组件播放蒙太奇并设置事件监听
 */
void UGSAT_PlayMontageForMeshAndWaitForEvent::Activate()
{
	if (Ability == nullptr)
	{
		return;
	}

	if (Mesh == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%s 无效的Mesh"), *FString(__FUNCTION__));
		return;
	}

	bool bPlayedMontage = false;
	UGSAbilitySystemComponent* GSAbilitySystemComponent = GetTargetASC();

	if (GSAbilitySystemComponent)
	{
		const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
		UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
		if (AnimInstance != nullptr)
		{
			// 为指定的事件标签容器注册回调函数，监听游戏事件
			EventHandle = GSAbilitySystemComponent->AddGameplayEventTagContainerDelegate(EventTags, FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &UGSAT_PlayMontageForMeshAndWaitForEvent::OnGameplayEvent));

			// 尝试为指定网格组件播放蒙太奇
			if (GSAbilitySystemComponent->PlayMontageForMesh(Ability, Mesh, Ability->GetCurrentActivationInfo(), MontageToPlay, Rate, StartSection, bReplicateMontage) > 0.f)
			{
				// 播放蒙太奇可能会触发回调到游戏代码，这可能会终止这个能力！如果我们正在等待销毁，提前退出。
				if (ShouldBroadcastAbilityTaskDelegates() == false)
				{
					return;
				}

				// 绑定能力取消事件
				CancelledHandle = Ability->OnGameplayAbilityCancelled.AddUObject(this, &UGSAT_PlayMontageForMeshAndWaitForEvent::OnAbilityCancelled);

				// 绑定蒙太奇混合结束委托
				BlendingOutDelegate.BindUObject(this, &UGSAT_PlayMontageForMeshAndWaitForEvent::OnMontageBlendingOut);
				AnimInstance->Montage_SetBlendingOutDelegate(BlendingOutDelegate, MontageToPlay);

				// 绑定蒙太奇结束委托
				MontageEndedDelegate.BindUObject(this, &UGSAT_PlayMontageForMeshAndWaitForEvent::OnMontageEnded);
				AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, MontageToPlay);

				// 设置根运动缩放（仅在权威或本地预测的自主代理角色上）
				ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
				if (Character && (Character->GetLocalRole() == ROLE_Authority ||
					(Character->GetLocalRole() == ROLE_AutonomousProxy && Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)))
				{
					Character->SetAnimRootMotionTranslationScale(AnimRootMotionTranslationScale);
				}

				bPlayedMontage = true;
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("UGSAbilityTask_PlayMontageForMeshAndWaitForEvent调用PlayMontage失败!"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UGSAbilityTask_PlayMontageForMeshAndWaitForEvent调用了无效的AbilitySystemComponent"));
	}

	// 如果蒙太奇播放失败，触发取消委托
	if (!bPlayedMontage)
	{
		UE_LOG(LogTemp, Warning, TEXT("UGSAbilityTask_PlayMontageForMeshAndWaitForEvent在能力%s中调用失败，无法播放蒙太奇%s; 任务实例名称%s."), *Ability->GetName(), *GetNameSafe(MontageToPlay), *InstanceName.ToString());
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			//ABILITY_LOG(Display, TEXT("%s: OnCancelled"), *GetName());
			OnCancelled.Broadcast(FGameplayTag(), FGameplayEventData());
		}
	}

	SetWaitingOnAvatar(); // 设置任务等待角色
}

/**
 * 外部取消任务
 */
void UGSAT_PlayMontageForMeshAndWaitForEvent::ExternalCancel()
{
	check(AbilitySystemComponent.IsValid());

	OnAbilityCancelled(); // 调用能力取消处理

	Super::ExternalCancel();
}

/**
 * 任务销毁时的清理函数
 * 
 * @param AbilityEnded 能力是否已结束
 */
void UGSAT_PlayMontageForMeshAndWaitForEvent::OnDestroy(bool AbilityEnded)
{
	// 注意：清除蒙太奇结束委托不是必需的，因为它不是多播的，会在播放下一个蒙太奇时被清除。
	// （如果我们被销毁，它会检测到这一点并不会做任何事情）

	// 然而，这个委托应该被清除，因为它是多播的
	if (Ability)
	{
		Ability->OnGameplayAbilityCancelled.Remove(CancelledHandle); // 移除能力取消委托
		if (AbilityEnded && bStopWhenAbilityEnds)
		{
			StopPlayingMontage(OverrideBlendOutTimeForStopWhenEndAbility); // 使用指定的混合时间停止播放蒙太奇
		}
	}

	UGSAbilitySystemComponent* GSAbilitySystemComponent = GetTargetASC();
	if (GSAbilitySystemComponent)
	{
		GSAbilitySystemComponent->RemoveGameplayEventTagContainerDelegate(EventTags, EventHandle); // 移除游戏事件委托
	}

	Super::OnDestroy(AbilityEnded);
}

/**
 * 停止为指定骨骼网格组件播放蒙太奇
 * 
 * @param OverrideBlendOutTime 覆盖混合时间
 * @return 是否成功停止播放
 */
bool UGSAT_PlayMontageForMeshAndWaitForEvent::StopPlayingMontage(float OverrideBlendOutTime)
{
	if (Mesh == nullptr)
	{
		return false;
	}

	UGSAbilitySystemComponent* GSAbilitySystemComponent = GetTargetASC();
	if (!GSAbilitySystemComponent)
	{
		return false;
	}

	const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
	if (!ActorInfo)
	{
		return false;
	}

	UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return false;
	}

	// 检查蒙太奇是否仍在播放
	// 如果能力已被中断，我们应该自动停止蒙太奇
	if (GSAbilitySystemComponent && Ability)
	{
		if (GSAbilitySystemComponent->GetAnimatingAbilityFromAnyMesh() == Ability
			&& GSAbilitySystemComponent->GetCurrentMontageForMesh(Mesh) == MontageToPlay)
		{
			// 解绑委托，这样它们就不会被调用
			FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageToPlay);
			if (MontageInstance)
			{
				MontageInstance->OnMontageBlendingOutStarted.Unbind();
				MontageInstance->OnMontageEnded.Unbind();
			}

			GSAbilitySystemComponent->CurrentMontageStopForMesh(Mesh, OverrideBlendOutTime); // 停止指定网格组件的当前蒙太奇
			return true;
		}
	}

	return false;
}

/**
 * 获取调试信息字符串
 * 
 * @return 包含任务状态信息的调试字符串
 */
FString UGSAT_PlayMontageForMeshAndWaitForEvent::GetDebugString() const
{
	UAnimMontage* PlayingMontage = nullptr;
	if (Ability && Mesh)
	{
		UAnimInstance* AnimInstance = Mesh->GetAnimInstance();

		if (AnimInstance != nullptr)
		{
			PlayingMontage = AnimInstance->Montage_IsActive(MontageToPlay) ? MontageToPlay : AnimInstance->GetCurrentActiveMontage();
		}
	}

	return FString::Printf(TEXT("PlayMontageAndWaitForEvent. MontageToPlay: %s  (Currently Playing): %s"), *GetNameSafe(MontageToPlay), *GetNameSafe(PlayingMontage));
}



