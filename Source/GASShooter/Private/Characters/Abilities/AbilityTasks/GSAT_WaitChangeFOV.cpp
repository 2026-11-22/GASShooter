// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_WaitChangeFOV.h"
#include "Camera/CameraComponent.h"
#include "Curves/CurveFloat.h"
#include "GASShooter/GASShooter.h"

/**
 * UGSAT_WaitChangeFOV类的构造函数
 * 初始化任务为需要Tick并设置初始状态为未完成
 */
UGSAT_WaitChangeFOV::UGSAT_WaitChangeFOV(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bTickingTask = true;
	bIsFinished = false;
}

/**
 * 创建并初始化一个平滑改变相机FOV(视场角)的任务
 * 
 * @param OwningAbility 拥有此任务的能力
 * @param TaskInstanceName 任务实例名称
 * @param CameraComponent 要修改FOV的相机组件
 * @param TargetFOV 目标FOV值
 * @param Duration 改变FOV的持续时间
 * @param OptionalInterpolationCurve 可选的插值曲线，用于控制FOV变化的速率
 * @return 新创建的能力任务实例
 */
UGSAT_WaitChangeFOV* UGSAT_WaitChangeFOV::WaitChangeFOV(UGameplayAbility* OwningAbility, FName TaskInstanceName, class UCameraComponent* CameraComponent, float TargetFOV, float Duration, UCurveFloat* OptionalInterpolationCurve)
{
	UGSAT_WaitChangeFOV* MyObj = NewAbilityTask<UGSAT_WaitChangeFOV>(OwningAbility, TaskInstanceName);

	MyObj->CameraComponent = CameraComponent;
	if (CameraComponent != nullptr)
	{
		// 记录相机当前的FOV值作为起始值
		MyObj->StartFOV = MyObj->CameraComponent->FieldOfView;
	}

	MyObj->TargetFOV = TargetFOV;
	// 确保持续时间不为负且不会导致除零错误
	MyObj->Duration = FMath::Max(Duration, 0.001f);		// 避免负值或除零情况
	MyObj->TimeChangeStarted = MyObj->GetWorld()->GetTimeSeconds();
	MyObj->TimeChangeWillEnd = MyObj->TimeChangeStarted + MyObj->Duration;
	MyObj->LerpCurve = OptionalInterpolationCurve;

	return MyObj;
}

/**
 * 激活任务
 * 此任务在激活时不需要特殊处理，主要逻辑在TickTask中执行
 */
void UGSAT_WaitChangeFOV::Activate()
{
}

/**
 * 任务的每帧更新函数，处理FOV的平滑过渡
 * 
 * @param DeltaTime 帧时间增量
 */
void UGSAT_WaitChangeFOV::TickTask(float DeltaTime)
{
	if (bIsFinished)
	{
		return;
	}

	Super::TickTask(DeltaTime);

	if (CameraComponent)
	{
		float CurrentTime = GetWorld()->GetTimeSeconds();

		// 检查是否已达到目标时间
		if (CurrentTime >= TimeChangeWillEnd)
		{
			bIsFinished = true;

			// 确保相机FOV设置为最终目标值
			CameraComponent->SetFieldOfView(TargetFOV);
			
			if (ShouldBroadcastAbilityTaskDelegates())
			{
				// 广播已达到目标FOV的事件
				OnTargetFOVReached.Broadcast();
			}
			EndTask();
		}
		else
		{
			float NewFOV;

			// 计算当前的插值比例
			float MoveFraction = (CurrentTime - TimeChangeStarted) / Duration;
			// 如果提供了插值曲线，则使用曲线值来控制插值速率
			if (LerpCurve)
			{
				MoveFraction = LerpCurve->GetFloatValue(MoveFraction);
			}

			// 根据插值比例计算新的FOV值
			NewFOV = FMath::Lerp<float, float>(StartFOV, TargetFOV, MoveFraction);

			// 应用新的FOV值
			CameraComponent->SetFieldOfView(NewFOV);
		}
	}
	else
	{
		// 如果相机组件无效，则结束任务
		bIsFinished = true;
		EndTask();
	}
}

/**
 * 任务销毁时的清理函数
 * 
 * @param AbilityIsEnding 能力是否已结束
 */
void UGSAT_WaitChangeFOV::OnDestroy(bool AbilityIsEnding)
{
	Super::OnDestroy(AbilityIsEnding);
}
