// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "GSAT_WaitChangeFOV.generated.h"

/** FOV变化完成委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChangeFOVDelegate);

/**
 * 用于平滑改变摄像机视场角(FOV)的能力任务
 * 可以在指定的时间内将摄像机的FOV从当前值过渡到目标值
 */
UCLASS()
class GASSHOOTER_API UGSAT_WaitChangeFOV : public UAbilityTask
{
	GENERATED_UCLASS_BODY()
	
	/** 当达到目标FOV时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FChangeFOVDelegate OnTargetFOVReached;

	/**
	 * 平滑改变摄像机的FOV到指定值
	 * 如果指定了浮点曲线（范围0-1），则使用该曲线；否则使用线性插值
	 *
	 * @param OwningAbility 拥有此任务的能力
	 * @param TaskInstanceName 设置为覆盖此任务的名称，用于以后查询
	 * @param CameraComponent 要修改FOV的摄像机组件
	 * @param TargetFOV 目标FOV值
	 * @param Duration FOV变化的持续时间（秒）
	 * @param OptionalInterpolationCurve 可选的插值曲线，控制FOV变化的速率
	 * @return 能力任务对象指针
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UGSAT_WaitChangeFOV* WaitChangeFOV(UGameplayAbility* OwningAbility, FName TaskInstanceName, class UCameraComponent* CameraComponent, float TargetFOV, float Duration, UCurveFloat* OptionalInterpolationCurve);

	/** 激活任务，开始改变FOV */
	virtual void Activate() override;

	/** 任务的Tick函数，处理FOV的平滑过渡 */
	virtual void TickTask(float DeltaTime) override;

	/** 任务销毁时调用的清理函数
	 * @param AbilityIsEnding 能力是否已结束
	 */
	virtual void OnDestroy(bool AbilityIsEnding) override;

protected:
	/** 任务是否已完成 */
	bool bIsFinished;

	/** 起始FOV值 */
	float StartFOV;

	/** 目标FOV值 */
	float TargetFOV;

	/** FOV变化持续时间 */
	float Duration;

	/** FOV变化开始时间 */
	float TimeChangeStarted;

	/** FOV变化结束时间 */
	float TimeChangeWillEnd;

	/** 要修改FOV的摄像机组件 */
	class UCameraComponent* CameraComponent;

	/** 控制FOV变化速率的插值曲线 */
	UCurveFloat* LerpCurve;
};
