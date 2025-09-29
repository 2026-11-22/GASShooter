// Copyright 2020 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_MoveSceneCompRelLocation.h"
#include "Curves/CurveFloat.h"
#include "Curves/CurveVector.h"

/**
 * UGSAT_MoveSceneCompRelLocation类的构造函数
 * 初始化任务为需要Tick并设置初始状态为未完成
 */
UGSAT_MoveSceneCompRelLocation::UGSAT_MoveSceneCompRelLocation(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bTickingTask = true; // 标记任务需要Tick
	bIsFinished = false; // 初始化任务状态为未完成
}

/**
 * 创建并初始化一个移动场景组件相对位置的任务
 * 
 * @param OwningAbility 拥有此任务的能力
 * @param TaskInstanceName 任务实例名称
 * @param SceneComponent 要移动的场景组件
 * @param Location 目标相对位置
 * @param Duration 移动持续时间
 * @param OptionalInterpolationCurve 可选的插值曲线（单维度）
 * @param OptionalVectorInterpolationCurve 可选的插值曲线（三维向量）
 * @return 新创建的能力任务实例
 */
UGSAT_MoveSceneCompRelLocation* UGSAT_MoveSceneCompRelLocation::MoveSceneComponentRelativeLocation(UGameplayAbility* OwningAbility, FName TaskInstanceName, USceneComponent* SceneComponent, FVector Location, float Duration, UCurveFloat* OptionalInterpolationCurve, UCurveVector* OptionalVectorInterpolationCurve)
{
	// 创建新的任务实例
	UGSAT_MoveSceneCompRelLocation* MyObj = NewAbilityTask<UGSAT_MoveSceneCompRelLocation>(OwningAbility, TaskInstanceName);

	// 初始化任务参数
	MyObj->Component = SceneComponent; // 设置要移动的组件
	MyObj->StartLocation = SceneComponent->GetRelativeLocation(); // 记录起始位置
	MyObj->TargetLocation = Location; // 设置目标位置
	MyObj->DurationOfMovement = FMath::Max(Duration, 0.001f);		// 避免负值或除以零的情况
	MyObj->TimeMoveStarted = MyObj->GetWorld()->GetTimeSeconds(); // 记录开始时间
	MyObj->TimeMoveWillEnd = MyObj->TimeMoveStarted + MyObj->DurationOfMovement; // 计算结束时间
	MyObj->LerpCurve = OptionalInterpolationCurve; // 设置一维插值曲线
	MyObj->LerpCurveVector = OptionalVectorInterpolationCurve; // 设置三维插值曲线

	return MyObj; // 返回任务实例
}

/**
 * 激活任务
 * 此实现为空，因为任务的主要逻辑在TickTask中
 */
void UGSAT_MoveSceneCompRelLocation::Activate()
{
}

// Epic的注释
//TODO: 这仍然是一种不太理想的实现方式，我们应该废弃这个任务或者正确实现它
/**
 * 任务的Tick方法，处理场景组件的移动逻辑
 * 
 * @param DeltaTime 帧时间增量
 */
void UGSAT_MoveSceneCompRelLocation::TickTask(float DeltaTime)
{
	// 如果任务已完成，直接返回
	if (bIsFinished)
	{
		return;
	}

	Super::TickTask(DeltaTime);
	AActor* MyActor = GetAvatarActor(); // 获取拥有此能力的Actor
	if (MyActor)
	{
		// 检查组件是否有效
		if (!IsValid(Component))
		{
			EndTask(); // 如果组件无效，结束任务
		}

		// 获取当前时间
		float CurrentTime = GetWorld()->GetTimeSeconds();

		// 检查是否到达结束时间
		if (CurrentTime >= TimeMoveWillEnd)
		{
			bIsFinished = true; // 标记任务完成

			Component->SetRelativeLocation(TargetLocation); // 直接设置到目标位置

			if (!bIsSimulating) // 如果不是在模拟状态
			{
				// 如果应该广播委托
				if (ShouldBroadcastAbilityTaskDelegates())
				{
					OnFinishMove.Broadcast(); // 广播完成移动的委托
				}
				EndTask(); // 结束任务
			}
		}
		else
		{
			// 计算新位置
			FVector NewLocation;
			float MoveFraction = (CurrentTime - TimeMoveStarted) / DurationOfMovement; // 计算移动进度比例
			
			// 优先使用向量插值曲线
			if (LerpCurveVector)
			{
				// 获取向量插值因子
				const FVector ComponentInterpolationFraction = LerpCurveVector->GetVectorValue(MoveFraction);
				// 使用向量插值计算新位置
				NewLocation = FMath::Lerp<FVector, FVector>(StartLocation, TargetLocation, ComponentInterpolationFraction);
			}
			else
			{
				// 如果有一维插值曲线，使用它调整插值比例
				if (LerpCurve)
				{
					MoveFraction = LerpCurve->GetFloatValue(MoveFraction);
				}
				// 使用线性插值计算新位置
				NewLocation = FMath::Lerp<FVector, float>(StartLocation, TargetLocation, MoveFraction);
			}
			// 设置组件的新位置
			Component->SetRelativeLocation(NewLocation);
		}
	}
	else
	{
		// 如果Actor无效，标记任务完成并结束
		bIsFinished = true;
		EndTask();
	}
}

/**
 * 任务销毁时调用的清理函数
 * 
 * @param AbilityIsEnding 能力是否已结束
 */
void UGSAT_MoveSceneCompRelLocation::OnDestroy(bool AbilityIsEnding)
{
	// 可以检查bIsFinished来决定是否需要重置回起始位置

	Super::OnDestroy(AbilityIsEnding);
}
