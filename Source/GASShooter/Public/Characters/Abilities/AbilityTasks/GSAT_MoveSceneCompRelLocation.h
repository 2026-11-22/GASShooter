// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "GSAT_MoveSceneCompRelLocation.generated.h"

class UCurveFloat;
class UCurveVector;

/** 场景组件相对位置移动委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMoveSceneCompRelLocationDelegate);

/**
 * 在一段时间内移动场景组件（通常是网格组件）的能力任务
 * 这不是一个模拟任务，因此不会在所有客户端上运行
 * 仅适用于本地玩家的视觉效果变化
 */
UCLASS()
class GASSHOOTER_API UGSAT_MoveSceneCompRelLocation : public UAbilityTask
{
	GENERATED_UCLASS_BODY()
	
	/** 当场景组件完成移动时触发的委托 */
	UPROPERTY(BlueprintAssignable)
	FMoveSceneCompRelLocationDelegate OnFinishMove;

	/** 将场景组件移动到指定位置
	 * 如果指定了向量曲线（范围0-1），则使用向量曲线；否则使用浮点曲线（范围0-1）或回退到线性插值
	 *
	 * @param OwningAbility 拥有此任务的能力
	 * @param TaskInstanceName 设置为覆盖此任务的名称，用于以后查询
	 * @param SceneComponent 要移动的场景组件
	 * @param Location 目标相对位置
	 * @param Duration 移动持续时间（秒）
	 * @param OptionalInterpolationCurve 可选的浮点插值曲线
	 * @param OptionalVectorInterpolationCurve 可选的向量插值曲线
	 * @return 能力任务对象指针
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UGSAT_MoveSceneCompRelLocation* MoveSceneComponentRelativeLocation(UGameplayAbility* OwningAbility, FName TaskInstanceName, USceneComponent* SceneComponent, FVector Location, float Duration, UCurveFloat* OptionalInterpolationCurve, UCurveVector* OptionalVectorInterpolationCurve);

	/** 激活任务，开始移动场景组件 */
	virtual void Activate() override;

	/** 任务的Tick函数，如果bTickingTask == true */
	virtual void TickTask(float DeltaTime) override;

	/** 任务销毁时调用的清理函数
	 * @param AbilityIsEnding 能力是否已结束
	 */
	virtual void OnDestroy(bool AbilityIsEnding) override;

protected:
	/** 任务是否已完成 */
	bool bIsFinished;

	/** 起始位置 */
	FVector StartLocation;

	/** 目标位置 */
	FVector TargetLocation;

	/** 移动持续时间 */
	float DurationOfMovement;

	/** 移动开始时间 */
	float TimeMoveStarted;

	/** 移动结束时间 */
	float TimeMoveWillEnd;

	/** 要移动的场景组件 */
	UPROPERTY()
	USceneComponent* Component;

	/** 浮点插值曲线 */
	UPROPERTY()
	UCurveFloat* LerpCurve;

	/** 向量插值曲线 */
	UPROPERTY()
	UCurveVector* LerpCurveVector;
};
