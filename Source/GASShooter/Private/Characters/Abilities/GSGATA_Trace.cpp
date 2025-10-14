// Copyright 2024 Dan Kestranek.

#include "Characters/Abilities/GSGATA_Trace.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemLog.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/PlayerController.h"
#include "GameplayAbilitySpec.h"

/**
 * 构造函数：初始化AGSGATA_Trace类的默认参数
 * 设置追踪相关的默认配置，包括命中结果数量、扩散值、追踪行为等
 */
AGSGATA_Trace::AGSGATA_Trace()
{
	bDestroyOnConfirmation = false;                   // 确认目标后不销毁
	PrimaryActorTick.bCanEverTick = true;              // 允许Actor Tick
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;    // 设置Tick组为后更新工作
	MaxHitResultsPerTrace = 1;                         // 每次追踪的最大命中结果数
	NumberOfTraces = 1;                                // 追踪次数
	bIgnoreBlockingHits = false;                       // 不忽略阻塞性碰撞
	bTraceAffectsAimPitch = true;                      // 追踪影响瞄准俯仰角
	bTraceFromPlayerViewPoint = false;                 // 不从玩家视角开始追踪
	MaxRange = 999999.0f;                              // 最大追踪范围
	bUseAimingSpreadMod = false;                       // 不使用瞄准扩散修正
	BaseSpread = 0.0f;                                 // 基础扩散值
	AimingSpreadMod = 0.0f;                            // 瞄准扩散修正值
	TargetingSpreadIncrement = 0.0f;                   // 目标扩散增量
	TargetingSpreadMax = 0.0f;                         // 目标扩散最大值
	CurrentTargetingSpread = 0.0f;                     // 当前目标扩散值
	bUsePersistentHitResults = false;                  // 不使用持久化命中结果
}

/**
 * 重置扩散相关参数到默认值
 */
void AGSGATA_Trace::ResetSpread()
{
	bUseAimingSpreadMod = false;
	BaseSpread = 0.0f;
	AimingSpreadMod = 0.0f;
	TargetingSpreadIncrement = 0.0f;
	TargetingSpreadMax = 0.0f;
	CurrentTargetingSpread = 0.0f;
}

/**
 * 获取当前的扩散值
 * 考虑基础扩散、当前扩散和瞄准状态的影响
 * 
 * @return 计算后的最终扩散值
 */
float AGSGATA_Trace::GetCurrentSpread() const
{
	float FinalSpread = BaseSpread + CurrentTargetingSpread;

	// 如果启用瞄准扩散修正且标签有效
	if (bUseAimingSpreadMod && AimingTag.IsValid() && AimingRemovalTag.IsValid())
	{
		UAbilitySystemComponent* ASC = OwningAbility->GetCurrentActorInfo()->AbilitySystemComponent.Get();
		// 检查是否处于瞄准状态
		if (ASC && (ASC->GetTagCount(AimingTag) > ASC->GetTagCount(AimingRemovalTag)))
		{
			FinalSpread *= AimingSpreadMod;
		}
	}

	return FinalSpread;
}

/**
 * 设置追踪起始位置
 * 
 * @param InStartLocation 新的起始位置信息
 */
void AGSGATA_Trace::SetStartLocation(const FGameplayAbilityTargetingLocationInfo& InStartLocation)
{
	StartLocation = InStartLocation;
}

/**
 * 设置是否在服务器上生成目标数据
 * 
 * @param bInShouldProduceTargetDataOnServer 新的设置值
 */
void AGSGATA_Trace::SetShouldProduceTargetDataOnServer(bool bInShouldProduceTargetDataOnServer)
{
	ShouldProduceTargetDataOnServer = bInShouldProduceTargetDataOnServer;
}

/**
 * 设置确认目标后是否销毁
 * 
 * @param bInDestroyOnConfirmation 新的设置值
 */
void AGSGATA_Trace::SetDestroyOnConfirmation(bool bInDestroyOnConfirmation)
{
	bDestroyOnConfirmation = bInDestroyOnConfirmation;
}

/**
 * 开始目标选择过程
 * 初始化追踪器并生成准星
 * 
 * @param Ability 拥有此追踪器的游戏能力
 */
void AGSGATA_Trace::StartTargeting(UGameplayAbility* Ability)
{
	// 不调用父类的StartTargeting，因为我们支持多个准星

	SetActorTickEnabled(true);

	OwningAbility = Ability;
	SourceActor = Ability->GetCurrentActorInfo()->AvatarActor.Get();

	// 销毁并重新生成准星Actor
	DestroyReticleActors();

	// 根据最大命中结果数和追踪次数生成准星
	if (ReticleClass)
	{
		for (int32 i = 0; i < MaxHitResultsPerTrace * NumberOfTraces; i++)
		{
			SpawnReticleActor(GetActorLocation(), GetActorRotation());
		}
	}

	// 清空持久化命中结果
	if (bUsePersistentHitResults)
	{
		PersistentHitResults.Empty();
	}
}

/**
 * 确认目标选择并继续执行能力
 * 执行追踪并广播目标数据
 */
void AGSGATA_Trace::ConfirmTargetingAndContinue()
{
	check(ShouldProduceTargetData());
	if (SourceActor)
	{
		// 执行追踪并生成目标数据
		TArray<FHitResult> HitResults = PerformTrace(SourceActor);
		FGameplayAbilityTargetDataHandle Handle = MakeTargetData(HitResults);
		TargetDataReadyDelegate.Broadcast(Handle);

#if ENABLE_DRAW_DEBUG
		// 显示调试追踪信息
		if (bDebug)
		{
			ShowDebugTrace(HitResults, EDrawDebugTrace::Type::ForDuration, 2.0f);
		}
#endif
	}

	// 清空持久化命中结果
	if (bUsePersistentHitResults)
	{
		PersistentHitResults.Empty();
	}
}

/**
 * 取消目标选择过程
 */
void AGSGATA_Trace::CancelTargeting()
{
	const FGameplayAbilityActorInfo* ActorInfo = (OwningAbility ? OwningAbility->GetCurrentActorInfo() : nullptr);
	UAbilitySystemComponent* ASC = (ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr);
	if (ASC)
	{
		// 移除通用取消事件的委托
		ASC->AbilityReplicatedEventDelegate(EAbilityGenericReplicatedEvent::GenericCancel, OwningAbility->GetCurrentAbilitySpecHandle(), OwningAbility->GetCurrentActivationInfo().GetActivationPredictionKey()).Remove(GenericCancelHandle);
	}
	else
	{
		ABILITY_LOG(Warning, TEXT("AGameplayAbilityTargetActor::CancelTargeting called with null ASC! Actor %s"), *GetName());
	}

	// 广播取消事件
	CanceledDelegate.Broadcast(FGameplayAbilityTargetDataHandle());

	// 禁用Tick
	SetActorTickEnabled(false);

	// 清空持久化命中结果
	if (bUsePersistentHitResults)
	{
		PersistentHitResults.Empty();
	}
}

/**
 * 当Actor开始播放时调用
 */
void AGSGATA_Trace::BeginPlay()
{
	Super::BeginPlay();

	// 初始禁用Tick，在StartTargeting中启用，在StopTargeting中禁用
	// 对于即时确认，Tick将永远不会执行，因为我们会立即完成StartTargeting()->ConfirmTargeting()->StopTargeting()流程
	SetActorTickEnabled(false);
}

/**
 * 当Actor结束播放时调用
 * 
 * @param EndPlayReason 结束播放的原因
 */
void AGSGATA_Trace::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 销毁所有准星Actor
	DestroyReticleActors();

	Super::EndPlay(EndPlayReason);
}

/**
 * Actor的每帧更新函数
 * 
 * @param DeltaSeconds 帧间隔时间
 */
void AGSGATA_Trace::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TArray<FHitResult> HitResults;
	// 只有在调试模式或使用持久化命中结果时才需要在Tick中执行追踪
	if (bDebug || bUsePersistentHitResults)
	{
		HitResults = PerformTrace(SourceActor);
	}

#if ENABLE_DRAW_DEBUG
	// 显示调试追踪信息
	if (SourceActor && bDebug)
	{
		ShowDebugTrace(HitResults, EDrawDebugTrace::Type::ForOneFrame);
	}
#endif
}

/**
 * 执行带过滤条件的线条追踪
 * 
 * @param OutHitResults 输出参数，存储过滤后的命中结果
 * @param World 世界指针
 * @param FilterHandle 目标过滤句柄
 * @param Start 追踪起始点
 * @param End 追踪结束点
 * @param ProfileName 碰撞配置文件名称
 * @param Params 碰撞查询参数
 */
void AGSGATA_Trace::LineTraceWithFilter(TArray<FHitResult>& OutHitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params)
{
	check(World);

	// 执行线条追踪
	TArray<FHitResult> HitResults;
	World->LineTraceMultiByProfile(HitResults, Start, End, ProfileName, Params);

	TArray<FHitResult> FilteredHitResults;

	// 获取配置的起始位置（可能与传入的Start不同，用于显示一致性）
	FVector TraceStart = StartLocation.GetTargetingTransform().GetLocation();

	// 根据过滤条件筛选命中结果
	for (int32 HitIdx = 0; HitIdx < HitResults.Num(); ++HitIdx)
	{
		FHitResult& Hit = HitResults[HitIdx];

		if (!Hit.GetActor() || FilterHandle.FilterPassesForActor(Hit.GetActor()))
		{
			// 统一设置追踪起始点为配置的起始位置
			Hit.TraceStart = TraceStart;
			Hit.TraceEnd = End;

			FilteredHitResults.Add(Hit);
		}
	}

	// 输出过滤后的结果
	OutHitResults = FilteredHitResults;

	return;
}

/**
 * 使用玩家控制器进行瞄准
 * 计算追踪的终点位置，考虑扩散等因素
 * 
 * @param InSourceActor 源Actor
 * @param Params 碰撞查询参数
 * @param TraceStart 追踪起始点
 * @param OutTraceEnd 输出参数，追踪结束点
 * @param bIgnorePitch 是否忽略俯仰角
 */
void AGSGATA_Trace::AimWithPlayerController(const AActor* InSourceActor, FCollisionQueryParams Params, const FVector& TraceStart, FVector& OutTraceEnd, bool bIgnorePitch)
{
	if (!OwningAbility) // 仅在服务器和启动客户端上有效
	{
		return;
	}

	// AI控制器的默认值
	FVector ViewStart = TraceStart;
	FRotator ViewRot = StartLocation.GetTargetingTransform().GetRotation().Rotator();

	// 获取玩家视角
	if (PrimaryPC)
	{
		PrimaryPC->GetPlayerViewPoint(ViewStart, ViewRot);
	}

	const FVector ViewDir = ViewRot.Vector();
	FVector ViewEnd = ViewStart + (ViewDir * MaxRange);

	// 将相机射线裁剪到能力范围内
	ClipCameraRayToAbilityRange(ViewStart, ViewDir, TraceStart, MaxRange, ViewEnd);

	// 使用首次命中结果
	TArray<FHitResult> HitResults;
	LineTraceWithFilter(HitResults, InSourceActor->GetWorld(), Filter, ViewStart, ViewEnd, TraceProfile.Name, Params);

	// 更新当前目标扩散值
	CurrentTargetingSpread = FMath::Min(TargetingSpreadMax, CurrentTargetingSpread + TargetingSpreadIncrement);

	// 检查是否使用追踪结果
	const bool bUseTraceResult = HitResults.Num() > 0 && (FVector::DistSquared(TraceStart, HitResults[0].Location) <= (MaxRange * MaxRange));

	const FVector AdjustedEnd = (bUseTraceResult) ? HitResults[0].Location : ViewEnd;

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

	// 应用扩散
	const float CurrentSpread = GetCurrentSpread();

	const float ConeHalfAngle = FMath::DegreesToRadians(CurrentSpread * 0.5f);
	const int32 RandomSeed = FMath::Rand();
	FRandomStream WeaponRandomStream(RandomSeed);
	const FVector ShootDir = WeaponRandomStream.VRandCone(AdjustedAimDir, ConeHalfAngle, ConeHalfAngle);

	// 计算最终追踪终点
	OutTraceEnd = TraceStart + (ShootDir * MaxRange);
}

/**
 * 将相机射线裁剪到能力范围内
 * 
 * @param CameraLocation 相机位置
 * @param CameraDirection 相机方向
 * @param AbilityCenter 能力中心
 * @param AbilityRange 能力范围
 * @param ClippedPosition 输出参数，裁剪后的位置
 * @return 是否成功裁剪
 */
bool AGSGATA_Trace::ClipCameraRayToAbilityRange(FVector CameraLocation, FVector CameraDirection, FVector AbilityCenter, float AbilityRange, FVector& ClippedPosition)
{
	FVector CameraToCenter = AbilityCenter - CameraLocation;
	float DotToCenter = FVector::DotProduct(CameraToCenter, CameraDirection);
	// 如果点积大于等于0，表示相机朝向能力中心
	if (DotToCenter >= 0) 
	{
		// 计算距离的平方
		float DistanceSquared = CameraToCenter.SizeSquared() - (DotToCenter * DotToCenter);
		float RadiusSquared = (AbilityRange * AbilityRange);
		// 检查是否在能力范围内
		if (DistanceSquared <= RadiusSquared)
		{
			// 计算从相机到裁剪点的距离
			float DistanceFromCamera = FMath::Sqrt(RadiusSquared - DistanceSquared);
			float DistanceAlongRay = DotToCenter + DistanceFromCamera;						//Subtracting instead of adding will get the other intersection point
			// 计算裁剪位置
			ClippedPosition = CameraLocation + (DistanceAlongRay * CameraDirection);
			return true;
		}
	}
	return false;
}

/**
 * 停止目标选择过程
 */
void AGSGATA_Trace::StopTargeting()
{
	SetActorTickEnabled(false);

	// 销毁所有准星Actor
	DestroyReticleActors();

	// 清除所有委托
	TargetDataReadyDelegate.Clear();
	CanceledDelegate.Clear();

	// 移除绑定的通用回调
	if (GenericDelegateBoundASC)
	{
		GenericDelegateBoundASC->GenericLocalConfirmCallbacks.RemoveDynamic(this, &AGameplayAbilityTargetActor::ConfirmTargeting);
		GenericDelegateBoundASC->GenericLocalCancelCallbacks.RemoveDynamic(this, &AGameplayAbilityTargetActor::CancelTargeting);
		GenericDelegateBoundASC = nullptr;
	}
}

/**
 * 从命中结果创建目标数据
 * 
 * @param HitResults 命中结果数组
 * @return 目标数据句柄
 */
FGameplayAbilityTargetDataHandle AGSGATA_Trace::MakeTargetData(const TArray<FHitResult>& HitResults) const
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	// 为每个命中结果创建单一目标命中数据
	for (int32 i = 0; i < HitResults.Num(); i++)
	{
		/** 注意：这些数据由FGameplayAbilityTargetDataHandle通过内部TSharedPtr管理清理 */
		FGameplayAbilityTargetData_SingleTargetHit* ReturnData = new FGameplayAbilityTargetData_SingleTargetHit();
		ReturnData->HitResult = HitResults[i];
		ReturnDataHandle.Add(ReturnData);
	}

	return ReturnDataHandle;
}

/**
 * 执行追踪
 * 核心方法，根据配置执行追踪并处理命中结果
 * 
 * @param InSourceActor 源Actor
 * @return 命中结果数组
 */
TArray<FHitResult> AGSGATA_Trace::PerformTrace(AActor* InSourceActor)
{
	bool bTraceComplex = false;
	TArray<AActor*> ActorsToIgnore;

	// 添加源Actor到忽略列表，避免自身碰撞
	ActorsToIgnore.Add(InSourceActor);

	// 设置碰撞查询参数
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AGSGATA_LineTrace), bTraceComplex);
	Params.bReturnPhysicalMaterial = true;
	Params.AddIgnoredActors(ActorsToIgnore);
	Params.bIgnoreBlocks = bIgnoreBlockingHits;

	// 获取追踪起始点
	FVector TraceStart = StartLocation.GetTargetingTransform().GetLocation();
	FVector TraceEnd;

	// 如果启用了从玩家视角追踪，则使用玩家视角
	if (PrimaryPC)
	{
		FVector ViewStart;
		FRotator ViewRot;
		PrimaryPC->GetPlayerViewPoint(ViewStart, ViewRot);

		TraceStart = bTraceFromPlayerViewPoint ? ViewStart : TraceStart;
	}

	// 清理持久化命中结果中的无效条目
	if (bUsePersistentHitResults)
	{
		// 移除阻塞性命中、无效Actor或超出范围的Actor
		//TODO 未来添加AIPerceptionComponent时检查可见性
		for (int32 i = PersistentHitResults.Num() - 1; i >= 0; i--)
		{
			FHitResult& HitResult = PersistentHitResults[i];

			if (HitResult.bBlockingHit || !HitResult.GetActor() || FVector::DistSquared(TraceStart, HitResult.GetActor()->GetActorLocation()) > (MaxRange * MaxRange))
			{
				PersistentHitResults.RemoveAt(i);
			}
		}
	}

	TArray<FHitResult> ReturnHitResults;

	// 执行多次追踪
	for (int32 TraceIndex = 0; TraceIndex < NumberOfTraces; TraceIndex++)
	{
		// 使用玩家控制器进行瞄准
		AimWithPlayerController(InSourceActor, Params, TraceStart, TraceEnd);

		// 更新Actor位置和旋转
		SetActorLocationAndRotation(TraceEnd, SourceActor->GetActorRotation());

		CurrentTraceEnd = TraceEnd;

		// 执行具体的追踪（由子类实现）
		TArray<FHitResult> TraceHitResults;
		DoTrace(TraceHitResults, InSourceActor->GetWorld(), Filter, TraceStart, TraceEnd, TraceProfile.Name, Params);

		// 处理命中结果
		for (int32 j = TraceHitResults.Num() - 1; j >= 0; j--)
		{
			// 限制每次追踪的最大命中结果数
			if (MaxHitResultsPerTrace >= 0 && j + 1 > MaxHitResultsPerTrace)
			{
				TraceHitResults.RemoveAt(j);
				continue;
			}

			FHitResult& HitResult = TraceHitResults[j];

			// 如果使用持久化命中结果
			if (bUsePersistentHitResults)
			{
				// 反向循环以便远处的对象先加入队列
				// 这样近处的对象会优先保留，远处的对象会被移出队列
				if (HitResult.GetActor() && (!HitResult.bBlockingHit || PersistentHitResults.Num() < 1))
				{
					bool bActorAlreadyInPersistentHits = false;

					// 检查持久化命中结果中是否已包含此Actor
					for (int32 k = 0; k < PersistentHitResults.Num(); k++)
					{
						FHitResult& PersistentHitResult = PersistentHitResults[k];

						if (PersistentHitResult.GetActor() == HitResult.GetActor())
						{
							bActorAlreadyInPersistentHits = true;
							break;
						}
					}

					if (bActorAlreadyInPersistentHits)
					{
						continue;
					}

					// 如果达到最大数量，移除最早的条目
					if (PersistentHitResults.Num() >= MaxHitResultsPerTrace)
					{
						PersistentHitResults.RemoveAt(0);
					}

					// 添加到持久化命中结果
					PersistentHitResults.Add(HitResult);
				}
			}
			else
			{
				// 处理非持久化命中结果的准星
				int32 ReticleIndex = TraceIndex * MaxHitResultsPerTrace + j;
				if (ReticleIndex < ReticleActors.Num())
				{
					if (AGameplayAbilityWorldReticle* LocalReticleActor = ReticleActors[ReticleIndex].Get())
					{
						const bool bHitActor = HitResult.GetActor() != nullptr;

						if (bHitActor && !HitResult.bBlockingHit)
						{
							LocalReticleActor->SetActorHiddenInGame(false);

							const FVector ReticleLocation = (bHitActor && LocalReticleActor->bSnapToTargetedActor) ? HitResult.GetActor()->GetActorLocation() : HitResult.Location;

							LocalReticleActor->SetActorLocation(ReticleLocation);
							LocalReticleActor->SetIsTargetAnActor(bHitActor);
						}
						else
						{
							LocalReticleActor->SetActorHiddenInGame(true);
						}
					}
				}
			}
		}

		// 隐藏多余的准星
		if (!bUsePersistentHitResults)
		{
			if (TraceHitResults.Num() < ReticleActors.Num())
			{
				for (int32 j = TraceHitResults.Num(); j < ReticleActors.Num(); j++)
				{
					if (AGameplayAbilityWorldReticle* LocalReticleActor = ReticleActors[j].Get())
					{
						LocalReticleActor->SetIsTargetAnActor(false);
						LocalReticleActor->SetActorHiddenInGame(true);
					}
				}
			}
		}

		// 如果没有命中结果，添加默认命中结果到追踪终点
		if (TraceHitResults.Num() < 1)
		{
			FHitResult HitResult;
			HitResult.TraceStart = StartLocation.GetTargetingTransform().GetLocation();
			HitResult.TraceEnd = TraceEnd;
			HitResult.Location = TraceEnd;
			HitResult.ImpactPoint = TraceEnd;
			TraceHitResults.Add(HitResult);

			if (bUsePersistentHitResults && PersistentHitResults.Num() < 1)
			{
				PersistentHitResults.Add(HitResult);
			}
		}

		// 将当前追踪的命中结果添加到返回列表
		ReturnHitResults.Append(TraceHitResults);
	}

	// 处理持久化命中结果的准星
	if (bUsePersistentHitResults && MaxHitResultsPerTrace > 0)
	{
		for (int32 PersistentHitResultIndex = 0; PersistentHitResultIndex < PersistentHitResults.Num(); PersistentHitResultIndex++)
		{
			FHitResult& HitResult = PersistentHitResults[PersistentHitResultIndex];

			// 更新TraceStart，因为玩家可能已移动
			HitResult.TraceStart = StartLocation.GetTargetingTransform().GetLocation();

			if (AGameplayAbilityWorldReticle* LocalReticleActor = ReticleActors[PersistentHitResultIndex].Get())
			{
				const bool bHitActor = HitResult.GetActor() != nullptr;

				if (bHitActor && !HitResult.bBlockingHit)
				{
					LocalReticleActor->SetActorHiddenInGame(false);

					const FVector ReticleLocation = (bHitActor && LocalReticleActor->bSnapToTargetedActor) ? HitResult.GetActor()->GetActorLocation() : HitResult.Location;

					LocalReticleActor->SetActorLocation(ReticleLocation);
					LocalReticleActor->SetIsTargetAnActor(bHitActor);
				}
				else
				{
					LocalReticleActor->SetActorHiddenInGame(true);
				}
			}
		}

		// 隐藏多余的准星
		if (PersistentHitResults.Num() < ReticleActors.Num())
		{
			for (int32 PersistentHitResultIndex = PersistentHitResults.Num(); PersistentHitResultIndex < ReticleActors.Num(); PersistentHitResultIndex++)
			{
				if (AGameplayAbilityWorldReticle* LocalReticleActor = ReticleActors[PersistentHitResultIndex].Get())
				{
					LocalReticleActor->SetIsTargetAnActor(false);
					LocalReticleActor->SetActorHiddenInGame(true);
				}
			}
		}

		return PersistentHitResults;
	}

	return ReturnHitResults;
}

/**
 * 生成准星Actor
 * 
 * @param Location 准星位置
 * @param Rotation 准星旋转
 * @return 生成的准星Actor指针
 */
AGameplayAbilityWorldReticle* AGSGATA_Trace::SpawnReticleActor(FVector Location, FRotator Rotation)
{
	if (ReticleClass)
	{
		// 生成准星Actor
		AGameplayAbilityWorldReticle* SpawnedReticleActor = GetWorld()->SpawnActor<AGameplayAbilityWorldReticle>(ReticleClass, Location, Rotation);
		if (SpawnedReticleActor)
		{
			// 初始化准星
			SpawnedReticleActor->InitializeReticle(this, PrimaryPC, ReticleParams);
			SpawnedReticleActor->SetActorHiddenInGame(true);
			ReticleActors.Add(SpawnedReticleActor);

			// 处理在监听服务器上使用可复制准星的情况
			// 在客户端控制的玩家上，这只会在客户端运行，因此永远不会复制
			if (!ShouldProduceTargetDataOnServer)
			{
				SpawnedReticleActor->SetReplicates(false);
			}

			return SpawnedReticleActor;
		}
	}

	return nullptr;
}

/**
 * 销毁所有准星Actor
 */
void AGSGATA_Trace::DestroyReticleActors()
{
	// 从后往前遍历，安全销毁所有准星Actor
	for (int32 i = ReticleActors.Num() - 1; i >= 0; i--)
	{
		if (ReticleActors[i].IsValid())
		{
			ReticleActors[i].Get()->Destroy();
		}
	}

	// 清空准星数组
	ReticleActors.Empty();
}