// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "Engine/CollisionProfile.h"
#include "GSAT_WaitInteractableTarget.generated.h"

/** 可交互目标等待委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWaitInteractableTargetDelegate, const FGameplayAbilityTargetDataHandle&, Data);

/**
 * 在计时器上执行线条追踪，寻找实现了IGSInteractable接口且可交互的Actor
 * 由于GASShooter支持第一人称和第三人称视角，因此起始位置是硬编码的，每次追踪时都需要检查
 * 如果您只有一个起始位置，应该使用更通用的方式，在能力任务节点上添加参数
 */
UCLASS()
class GASSHOOTER_API UGSAT_WaitInteractableTarget : public UAbilityTask
{
	GENERATED_UCLASS_BODY()
	
	/** 当找到新的可交互目标时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FWaitInteractableTargetDelegate FoundNewInteractableTarget;

	/** 当丢失可交互目标时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FWaitInteractableTargetDelegate LostInteractableTarget;

	/**
	* 在计时器上执行线条追踪，寻找可交互目标
	*
	* @param OwningAbility 拥有此任务的能力
	* @param TaskInstanceName 设置为覆盖此任务的名称，用于以后查询
	* @param TraceProfile 碰撞配置文件名称
	* @param MaxRange 追踪的最大距离
	* @param TimerPeriod 追踪计时器的周期
	* @param bShowDebug 是否绘制追踪的调试线条
	* @return 能力任务对象指针
	*/
	UFUNCTION(BlueprintCallable, meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true", HideSpawnParms = "Instigator"), Category = "Ability|Tasks")
	static UGSAT_WaitInteractableTarget* WaitForInteractableTarget(UGameplayAbility* OwningAbility, FName TaskInstanceName, FCollisionProfileName TraceProfile, float MaxRange = 200.0f, float TimerPeriod = 0.1f, bool bShowDebug = true);

	/** 激活任务，开始定期执行追踪 */
	virtual void Activate() override;

protected:
	/** 追踪起始位置 */
	FGameplayAbilityTargetingLocationInfo StartLocation;
	/** 第一人称视角追踪起始位置 */
	FGameplayAbilityTargetingLocationInfo StartLocation1P;
	/** 第三人称视角追踪起始位置 */
	FGameplayAbilityTargetingLocationInfo StartLocation3P;

	/** 追踪的最大距离 */
	float MaxRange;

	/** 追踪计时器的周期 */
	float TimerPeriod;

	/** 是否显示调试信息 */
	bool bShowDebug;

	/** 追踪是否影响瞄准俯仰角 */
	bool bTraceAffectsAimPitch;

	/** 碰撞配置文件名称 */
	FCollisionProfileName TraceProfile;

	/** 目标数据句柄 */
	FGameplayAbilityTargetDataHandle TargetData;

	/** 追踪计时器句柄 */
	FTimerHandle TraceTimerHandle;

	/** 任务销毁时调用的清理函数
	* @param AbilityEnded 能力是否已结束
	*/
	virtual void OnDestroy(bool AbilityEnded) override;

	/** 执行正常的线条追踪，但会手动过滤所有命中的Actor
	* @param OutHitResult 输出的命中结果
	* @param World 世界指针
	* @param Start 追踪的起点
	* @param End 追踪的终点
	* @param ProfileName 碰撞配置文件名称
	* @param Params 碰撞查询参数
	* @param bLookForInteractableActor 是否寻找可交互的Actor
	*/
	void LineTrace(FHitResult& OutHitResult, const UWorld* World, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params, bool bLookForInteractableActor) const;

	/** 使用玩家控制器进行瞄准
	* @param InSourceActor 源Actor
	* @param Params 碰撞查询参数
	* @param TraceStart 追踪起点
	* @param OutTraceEnd 输出的追踪终点
	* @param bIgnorePitch 是否忽略俯仰角
	*/
	void AimWithPlayerController(const AActor* InSourceActor, FCollisionQueryParams Params, const FVector& TraceStart, FVector& OutTraceEnd, bool bIgnorePitch = false) const;

	/** 将摄像机射线裁剪到能力范围内
	* @param CameraLocation 摄像机位置
	* @param CameraDirection 摄像机方向
	* @param AbilityCenter 能力中心
	* @param AbilityRange 能力范围
	* @param ClippedPosition 输出的裁剪位置
	* @return 是否成功裁剪
	*/
	bool ClipCameraRayToAbilityRange(FVector CameraLocation, FVector CameraDirection, FVector AbilityCenter, float AbilityRange, FVector& ClippedPosition) const;

	/** 执行追踪操作的函数 */
	UFUNCTION()
	void PerformTrace();

	/** 根据命中结果创建目标数据
	* @param HitResult 命中结果
	* @return 目标数据句柄
	*/
	FGameplayAbilityTargetDataHandle MakeTargetData(const FHitResult& HitResult) const;
};
