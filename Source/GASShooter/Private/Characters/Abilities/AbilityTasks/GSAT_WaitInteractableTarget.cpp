// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_WaitInteractableTarget.h"
#include "Characters/Abilities/GSInteractable.h"
#include "Characters/Heroes/GSHeroCharacter.h"
#include "DrawDebugHelpers.h"
#include "GSBlueprintFunctionLibrary.h"
#include "TimerManager.h"

/**
 * @brief 构造函数
 * @param ObjectInitializer 对象初始化器
 */
UGSAT_WaitInteractableTarget::UGSAT_WaitInteractableTarget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 设置追踪是否影响瞄准俯仰角
	bTraceAffectsAimPitch = true;
}

/**
 * @brief 静态方法，创建并初始化等待可交互目标的任务实例
 * @param OwningAbility 拥有此任务的游戏能力
 * @param TaskInstanceName 任务实例名称
 * @param TraceProfile 碰撞配置文件名称
 * @param MaxRange 最大追踪范围
 * @param TimerPeriod 追踪定时器周期
 * @param bShowDebug 是否显示调试信息
 * @return 任务实例指针
 */
UGSAT_WaitInteractableTarget* UGSAT_WaitInteractableTarget::WaitForInteractableTarget(UGameplayAbility* OwningAbility, FName TaskInstanceName, FCollisionProfileName TraceProfile, float MaxRange, float TimerPeriod, bool bShowDebug)
{
	// 创建任务实例并注册到任务列表
	UGSAT_WaitInteractableTarget* MyObj = NewAbilityTask<UGSAT_WaitInteractableTarget>(OwningAbility, TaskInstanceName);
	// 设置任务参数
	MyObj->TraceProfile = TraceProfile;
	MyObj->MaxRange = MaxRange;
	MyObj->TimerPeriod = TimerPeriod;
	MyObj->bShowDebug = bShowDebug;
	
	// 获取英雄角色
	AGSHeroCharacter* Hero = Cast<AGSHeroCharacter>(OwningAbility->GetCurrentActorInfo()->AvatarActor);

	// 初始化第一人称视角的起始位置
	MyObj->StartLocation1P = FGameplayAbilityTargetingLocationInfo();
	MyObj->StartLocation1P.LocationType = EGameplayAbilityTargetingLocationType::SocketTransform;
	MyObj->StartLocation1P.SourceComponent = Hero->GetFirstPersonMesh();
	MyObj->StartLocation1P.SourceSocketName = "WeaponPoint";
	MyObj->StartLocation1P.SourceAbility = OwningAbility;

	// 初始化第三人称视角的起始位置
	MyObj->StartLocation3P = FGameplayAbilityTargetingLocationInfo();
	MyObj->StartLocation3P.LocationType = EGameplayAbilityTargetingLocationType::SocketTransform;
	MyObj->StartLocation3P.SourceComponent = Hero->GetThirdPersonMesh();
	MyObj->StartLocation3P.SourceSocketName = "Head";
	MyObj->StartLocation3P.SourceAbility = OwningAbility;

	return MyObj;
}

/**
 * @brief 激活任务，设置定期追踪定时器
 */
void UGSAT_WaitInteractableTarget::Activate()
{
	UWorld* World = GetWorld();
	// 设置定时器，按指定周期执行追踪
	World->GetTimerManager().SetTimer(TraceTimerHandle, this, &UGSAT_WaitInteractableTarget::PerformTrace, TimerPeriod, true);
}

/**
 * @brief 任务销毁时调用，清理定时器
 * @param AbilityEnded 能力是否结束
 */
void UGSAT_WaitInteractableTarget::OnDestroy(bool AbilityEnded)
{
	UWorld* World = GetWorld();
	// 清除追踪定时器
	World->GetTimerManager().ClearTimer(TraceTimerHandle);

	Super::OnDestroy(AbilityEnded);
}

/**
 * @brief 执行线追踪，检测碰撞并返回结果
 * @param OutHitResult 输出的命中结果
 * @param World 世界指针
 * @param Start 起始位置
 * @param End 结束位置
 * @param ProfileName 碰撞配置文件名称
 * @param Params 碰撞查询参数
 * @param bLookForInteractableActor 是否查找可交互的Actor
 */
void UGSAT_WaitInteractableTarget::LineTrace(FHitResult& OutHitResult, const UWorld* World, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params, bool bLookForInteractableActor) const
{
	check(World);

	TArray<FHitResult> HitResults;
	// 执行多线追踪
	World->LineTraceMultiByProfile(HitResults, Start, End, ProfileName, Params);

	OutHitResult.TraceStart = Start;
	OutHitResult.TraceEnd = End;

	for (int32 HitIdx = 0; HitIdx < HitResults.Num(); ++HitIdx)
	{
		const FHitResult& Hit = HitResults[HitIdx];

		// 跳过自身Actor
		if (!Hit.GetActor() || Hit.GetActor() != Ability->GetCurrentActorInfo()->AvatarActor.Get())
		{
			// 如果bLookForInteractableActor为false，我们只是寻找一个追踪终点
			if (bLookForInteractableActor && Hit.GetActor())
			{
				// 检查击中的组件是否与可交互通道重叠
				// 这允许大型Actor（如计算机）有小型的可交互按钮
				if (Hit.Component.IsValid() && Hit.Component.Get()->GetCollisionResponseToChannel(COLLISION_INTERACTABLE)
					== ECollisionResponse::ECR_Overlap)
				{
					// 检查组件/ Actor是否可交互
					bool bIsInteractable = Hit.GetActor()->Implements<UGSInteractable>();

					// 如果可交互且可用，则设置为有效击中结果
					if (bIsInteractable && IGSInteractable::Execute_IsAvailableForInteraction(Hit.GetActor(), Hit.Component.Get()))
					{
						OutHitResult = Hit;
						OutHitResult.bBlockingHit = true; // 标记为有效击中
						return;
					}
				}

				// 不是有效可交互对象，设置追踪终点但标记为无效
				OutHitResult.TraceEnd = Hit.Location;
				OutHitResult.bBlockingHit = false; // false表示不能与之交互
				return;
			}

			// 这是为了第一次线追踪获取追踪终点
			// 如果没有击中任何物体，返回终点作为有效击中
			// 或者如果击中了其他物体
			OutHitResult = Hit;
			OutHitResult.bBlockingHit = true; // 标记为有效击中
			return;
		}
	}
}

/**
 * @brief 使用玩家控制器进行瞄准计算
 * @param InSourceActor 源Actor
 * @param Params 碰撞查询参数
 * @param TraceStart 追踪起始点
 * @param OutTraceEnd 输出的追踪终点
 * @param bIgnorePitch 是否忽略俯仰角
 */
void UGSAT_WaitInteractableTarget::AimWithPlayerController(const AActor* InSourceActor, FCollisionQueryParams Params, const FVector& TraceStart, FVector& OutTraceEnd, bool bIgnorePitch) const
{
	if (!Ability) // 仅在服务器和发起客户端有效
	{
		return;
	}

	APlayerController* PC = Ability->GetCurrentActorInfo()->PlayerController.Get();

	// 如果没有PlayerController，默认使用TraceStart
	FVector ViewStart = TraceStart;
	FRotator ViewRot(0.0f);
	if (PC)
	{
		// 获取玩家视角
		PC->GetPlayerViewPoint(ViewStart, ViewRot);
	}

	const FVector ViewDir = ViewRot.Vector();
	FVector ViewEnd = ViewStart + (ViewDir * MaxRange);

	// 裁剪相机射线到能力范围
	ClipCameraRayToAbilityRange(ViewStart, ViewDir, TraceStart, MaxRange, ViewEnd);

	FHitResult HitResult;
	// 执行线追踪以获取实际终点
	LineTrace(HitResult, InSourceActor->GetWorld(), ViewStart, ViewEnd, TraceProfile.Name, Params, false);

	// 检查是否使用追踪结果
	const bool bUseTraceResult = HitResult.bBlockingHit && (FVector::DistSquared(TraceStart, HitResult.Location) <= (MaxRange * MaxRange));

	// 计算调整后的终点
	const FVector AdjustedEnd = (bUseTraceResult) ? HitResult.Location : ViewEnd;

	// 计算调整后的瞄准方向
	FVector AdjustedAimDir = (AdjustedEnd - TraceStart).GetSafeNormal();
	if (AdjustedAimDir.IsZero())
	{
		AdjustedAimDir = ViewDir;
	}

	// 如果追踪不影响瞄准俯仰角，则保持原始俯仰角
	if (!bTraceAffectsAimPitch && bUseTraceResult)
	{
		FVector OriginalAimDir = (ViewEnd - TraceStart).GetSafeNormal();

		if (!OriginalAimDir.IsZero())
		{
			// 转换为角度并使用原始俯仰角
			const FRotator OriginalAimRot = OriginalAimDir.Rotation();

			FRotator AdjustedAimRot = AdjustedAimDir.Rotation();
			AdjustedAimRot.Pitch = OriginalAimRot.Pitch;

			AdjustedAimDir = AdjustedAimRot.Vector();
		}
	}

	// 计算最终的追踪终点
	OutTraceEnd = TraceStart + (AdjustedAimDir * MaxRange);
}

/**
 * @brief 裁剪相机射线到能力范围
 * @param CameraLocation 相机位置
 * @param CameraDirection 相机方向
 * @param AbilityCenter 能力中心位置
 * @param AbilityRange 能力范围
 * @param ClippedPosition 输出的裁剪位置
 * @return 是否成功裁剪
 */
bool UGSAT_WaitInteractableTarget::ClipCameraRayToAbilityRange(FVector CameraLocation, FVector CameraDirection, FVector AbilityCenter, float AbilityRange, FVector& ClippedPosition) const
{
	FVector CameraToCenter = AbilityCenter - CameraLocation;
	float DotToCenter = FVector::DotProduct(CameraToCenter, CameraDirection);
	// 如果点积小于0，表示我们朝向远离中心的方向
	// 但我们可能在球内并能找到一个好的出口点
	if (DotToCenter >= 0) 
	{
		// 计算相机到中心向量在相机方向上的垂直分量的平方长度
		float DistanceSquared = CameraToCenter.SizeSquared() - (DotToCenter * DotToCenter);
		float RadiusSquared = (AbilityRange * AbilityRange);
		
		// 检查是否在能力范围内
		if (DistanceSquared <= RadiusSquared)
		{
			// 计算从相机到球体表面的距离
			float DistanceFromCamera = FMath::Sqrt(RadiusSquared - DistanceSquared);
			// 计算沿射线的总距离（减去而不是加上将得到另一个交点）
			float DistanceAlongRay = DotToCenter + DistanceFromCamera; 
			// 计算裁剪后的相机瞄准点
			ClippedPosition = CameraLocation + (DistanceAlongRay * CameraDirection);
			return true;
		}
	}
	return false;
}

/**
 * @brief 执行追踪逻辑，检测可交互目标
 */
void UGSAT_WaitInteractableTarget::PerformTrace()
{
	bool bTraceComplex = false;
	TArray<AActor*> ActorsToIgnore;

	// 获取源Actor（玩家角色）
	AActor* SourceActor = Ability->GetCurrentActorInfo()->AvatarActor.Get();
	if (!SourceActor)
	{
		// 英雄已死亡
		return;
	}

	// 添加自身到忽略列表
	ActorsToIgnore.Add(SourceActor);

	// 检查玩家视角，可能是第一人称或第三人称
	AGSHeroCharacter* Hero = Cast<AGSHeroCharacter>(SourceActor);
	if (Hero->IsInFirstPersonPerspective())
	{
		StartLocation = StartLocation1P;
	}
	else
	{
		StartLocation = StartLocation3P;
	}

	// 设置碰撞查询参数
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AGameplayAbilityTargetActor_SingleLineTrace), bTraceComplex);
	Params.bReturnPhysicalMaterial = true;
	Params.AddIgnoredActors(ActorsToIgnore);

	// 计算追踪终点
	FVector TraceStart = StartLocation.GetTargetingTransform().GetLocation();
	FVector TraceEnd;
	// 使用玩家控制器进行瞄准计算（仅在服务器和发起客户端有效）
	AimWithPlayerController(SourceActor, Params, TraceStart, TraceEnd);

	// 执行线追踪，寻找可交互对象
	FHitResult ReturnHitResult;
	LineTrace(ReturnHitResult, GetWorld(), TraceStart, TraceEnd, TraceProfile.Name, Params, true);
	
	// 如果没有击中有效、可用的可交互Actor，默认使用追踪线终点
	// bBlockingHit = 有效、可用的可交互Actor
	if (!ReturnHitResult.bBlockingHit)
	{
		// 没有有效、可用的可交互Actor

		ReturnHitResult.Location = TraceEnd;
		// 如果之前有有效的可交互Actor，但现在没有了，广播丢失目标事件
		if (TargetData.Num() > 0 && TargetData.Get(0)->GetHitResult()->GetActor())
		{
			// 之前的追踪有有效的可交互Actor，现在没有了
			// 广播最后一个有效目标
			LostInteractableTarget.Broadcast(TargetData);
		}

		// 更新目标数据
		TargetData = MakeTargetData(ReturnHitResult);
	}
	else
	{
		// 找到有效、可用的可交互Actor

		bool bBroadcastNewTarget = true;

		// 检查是否需要广播新目标
		if (TargetData.Num() > 0)
		{
			const AActor* OldTarget = TargetData.Get(0)->GetHitResult()->GetActor();

			// 如果新旧目标相同，不广播
			if (OldTarget == ReturnHitResult.GetActor())
			{
				bBroadcastNewTarget = false;
			}
			// 如果新旧目标不同，广播丢失旧目标
			else if (OldTarget)
			{
				// 旧目标存在且与新目标不同
				// 广播最后一个有效目标
				LostInteractableTarget.Broadcast(TargetData);
			}
		}

		// 如果需要广播新目标
		if (bBroadcastNewTarget)
		{
			// 更新目标数据并广播新目标事件
			TargetData = MakeTargetData(ReturnHitResult);
			FoundNewInteractableTarget.Broadcast(TargetData);
		}
	}

#if ENABLE_DRAW_DEBUG
	// 如果启用调试，绘制追踪线和击中球体
	if (bShowDebug)
	{
		DrawDebugLine(GetWorld(), TraceStart, TraceEnd, FColor::Green, false, TimerPeriod);
		
		if (ReturnHitResult.bBlockingHit)
		{
			// 绘制红色球体表示有效可交互目标
			DrawDebugSphere(GetWorld(), ReturnHitResult.Location, 20.0f, 16, FColor::Red, false, TimerPeriod);
		}
		else
		{
			// 绘制绿色球体表示无效目标或追踪终点
			DrawDebugSphere(GetWorld(), ReturnHitResult.TraceEnd, 20.0f, 16, FColor::Green, false, TimerPeriod);
		}
	}
#endif // ENABLE_DRAW_DEBUG
}

/**
 * @brief 从命中结果创建目标数据
 * @param HitResult 命中结果
 * @return 目标数据句柄
 * @note 这将由FGameplayAbilityTargetDataHandle（通过内部TSharedPtr）清理
 */
FGameplayAbilityTargetDataHandle UGSAT_WaitInteractableTarget::MakeTargetData(const FHitResult& HitResult) const
{
	return StartLocation.MakeTargetDataHandleFromHitResult(Ability, HitResult);
}
