// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "GSAT_PlayMontageForMeshAndWaitForEvent.generated.h"

class UGSAbilitySystemComponent;

/** 
 * 为特定网格播放动画蒙太奇和等待事件委托类型
 * EventTag和Payload可能为空，如果它们来自蒙太奇回调
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGSPlayMontageForMeshAndWaitForEventDelegate, FGameplayTag, EventTag, FGameplayEventData, EventData);

/**
 * 为特定骨架网格组件播放动画蒙太奇并等待游戏事件的能力任务
 * 这个任务将PlayMontageAndWait和WaitForEvent合并为一个任务，可以等待多种类型的激活事件，如近战连击
 * 与普通版本不同，此任务允许指定特定的骨架网格组件来播放蒙太奇
 */
UCLASS()
class GASSHOOTER_API UGSAT_PlayMontageForMeshAndWaitForEvent : public UAbilityTask
{
	GENERATED_BODY()
	
public:
	// 构造函数和重写方法
	UGSAT_PlayMontageForMeshAndWaitForEvent(const FObjectInitializer& ObjectInitializer);

	/**
	 * 激活任务，开始为指定网格播放蒙太奇并监听事件
	 * 在蓝图中使用时会自动调用，C++中需要手动调用
	 */
	virtual void Activate() override;
	
	/**
	 * 外部取消任务，中断蒙太奇播放
	 */
	virtual void ExternalCancel() override;
	
	/**
	 * 获取调试信息字符串
	 * @return 包含任务当前状态的调试字符串
	 */
	virtual FString GetDebugString() const override;
	
	/**
	 * 任务销毁时调用的清理函数
	 * @param AbilityEnded 能力是否已结束
	 */
	virtual void OnDestroy(bool AbilityEnded) override;

	/** 蒙太奇完全播放完成时触发 */
	UPROPERTY(BlueprintAssignable)
	FGSPlayMontageForMeshAndWaitForEventDelegate OnCompleted;

	/** 蒙太奇开始淡出时触发 */
	UPROPERTY(BlueprintAssignable)
	FGSPlayMontageForMeshAndWaitForEventDelegate OnBlendOut;

	/** 蒙太奇被中断时触发 */
	UPROPERTY(BlueprintAssignable)
	FGSPlayMontageForMeshAndWaitForEventDelegate OnInterrupted;

	/** 能力任务被另一个能力显式取消时触发 */
	UPROPERTY(BlueprintAssignable)
	FGSPlayMontageForMeshAndWaitForEventDelegate OnCancelled;

	/** 触发了匹配的游戏事件时触发 */
	UPROPERTY(BlueprintAssignable)
	FGSPlayMontageForMeshAndWaitForEventDelegate EventReceived;

	/**
	 * 为指定的骨架网格组件播放蒙太奇并等待其结束或游戏事件触发
	 * 如果发生匹配EventTags的游戏事件（或EventTags为空），EventReceived委托将触发并带有标签和事件数据
	 * 如果StopWhenAbilityEnds为true，则当能力正常结束时，此蒙太奇将被中止
	 *
	 * @param TaskInstanceName 设置为覆盖此任务的名称，用于以后查询
	 * @param Mesh 要播放蒙太奇的骨架网格组件，必须由AvatarActor拥有
	 * @param MontageToPlay 要播放的蒙太奇
	 * @param EventTags 任何匹配此标签的游戏事件都将激活EventReceived回调。如果为空，所有事件都将触发回调
	 * @param Rate 改变蒙太奇的播放速度
	 * @param StartSection 开始播放的蒙太奇段落
	 * @param bStopWhenAbilityEnds 如果为true，当能力正常结束时，此蒙太奇将被中止
	 * @param AnimRootMotionTranslationScale 更改根运动的大小或将其设置为0以完全阻止根运动
	 * @param bReplicateMontage 是否在网络上复制蒙太奇播放
	 * @param OverrideBlendOutTimeForCancelAbility 取消能力时覆盖的淡出时间，如果为-1则使用默认值
	 * @param OverrideBlendOutTimeForStopWhenEndAbility 能力结束时覆盖的淡出时间，如果为-1则使用默认值
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UGSAT_PlayMontageForMeshAndWaitForEvent* PlayMontageForMeshAndWaitForEvent(
			UGameplayAbility* OwningAbility,
			FName TaskInstanceName,
			USkeletalMeshComponent* Mesh,
			UAnimMontage* MontageToPlay,
			FGameplayTagContainer EventTags,
			float Rate = 1.f,
			FName StartSection = NAME_None,
			bool bStopWhenAbilityEnds = true,
			float AnimRootMotionTranslationScale = 1.f,
			bool bReplicateMontage = true,
			float OverrideBlendOutTimeForCancelAbility = -1.f,
			float OverrideBlendOutTimeForStopWhenEndAbility = -1.f);

private:
	/** 播放蒙太奇的骨架网格组件，必须由AvatarActor拥有 */
	UPROPERTY()
	USkeletalMeshComponent* Mesh;

	/** 当前播放的动画蒙太奇 */
	UPROPERTY()
	UAnimMontage* MontageToPlay;

	/** 要匹配游戏事件的标签列表 */
	UPROPERTY()
	FGameplayTagContainer EventTags;

	/** 播放速度 */
	UPROPERTY()
	float Rate;

	/** 开始播放的蒙太奇段落 */
	UPROPERTY()
	FName StartSection;

	/** 根运动平移缩放因子 */
	UPROPERTY()
	float AnimRootMotionTranslationScale;

	/** 当能力结束时是否中止蒙太奇 */
	UPROPERTY()
	bool bStopWhenAbilityEnds;

	/** 是否在网络上复制蒙太奇播放 */
	UPROPERTY()
	bool bReplicateMontage;

	/** 取消能力时覆盖的淡出时间 */
	UPROPERTY()
	float OverrideBlendOutTimeForCancelAbility;

	/** 能力结束时覆盖的淡出时间 */
	UPROPERTY()
	float OverrideBlendOutTimeForStopWhenEndAbility;

	/** 检查能力是否正在播放蒙太奇并停止该蒙太奇
	 * @param OverrideBlendOutTime 覆盖的淡出时间，如果为-1则使用默认值
	 * @return 如果蒙太奇被停止则返回true，否则返回false
	 */
	bool StopPlayingMontage(float OverrideBlendOutTime = -1.f);

	/** 获取目标能力系统组件
	 * @return 能力系统组件的指针
	 */
	UGSAbilitySystemComponent* GetTargetASC();

	/** 蒙太奇开始淡出时的回调函数
	 * @param Montage 正在淡出的蒙太奇
	 * @param bInterrupted 是否被中断
	 */
	void OnMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);
	
	/** 能力被取消时的回调函数 */
	void OnAbilityCancelled();
	
	/** 蒙太奇结束时的回调函数
	 * @param Montage 结束的蒙太奇
	 * @param bInterrupted 是否被中断
	 */
	void OnMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	
	/** 游戏事件触发时的回调函数
	 * @param EventTag 触发的事件标签
	 * @param Payload 事件数据
	 */
	void OnGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload);

	/** 蒙太奇淡出委托 */
	FOnMontageBlendingOutStarted BlendingOutDelegate;
	/** 蒙太奇结束委托 */
	FOnMontageEnded MontageEndedDelegate;
	/** 取消处理委托句柄 */
	FDelegateHandle CancelledHandle;
	/** 事件处理委托句柄 */
	FDelegateHandle EventHandle;
	
};
