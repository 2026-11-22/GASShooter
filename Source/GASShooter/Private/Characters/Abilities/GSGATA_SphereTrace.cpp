// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/GSGATA_SphereTrace.h"
#include "WorldCollision.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/PlayerController.h"

/**
 * 构造函数：初始化AGSGATA_SphereTrace类的默认值
 * 设置球形追踪的默认半径为100.0f
 */
AGSGATA_SphereTrace::AGSGATA_SphereTrace()
{
	TraceSphereRadius = 100.0f;
}

/**
 * 配置球形追踪参数
 * 
 * @param InStartLocation 追踪起始位置信息
 * @param InAimingTag 瞄准状态的游戏标签
 * @param InAimingRemovalTag 移除瞄准状态的游戏标签
 * @param InTraceProfile 碰撞配置文件名称
 * @param InFilter 目标数据过滤句柄
 * @param InReticleClass 世界范围的准星类
 * @param InReticleParams 准星参数
 * @param bInIgnoreBlockingHits 是否忽略阻塞性碰撞
 * @param bInShouldProduceTargetDataOnServer 服务器上是否应生成目标数据
 * @param bInUsePersistentHitResults 是否使用持久化命中结果
 * @param bInDebug 是否启用调试模式
 * @param bInTraceAffectsAimPitch 追踪是否影响瞄准俯仰角
 * @param bInTraceFromPlayerViewPoint 是否从玩家视角开始追踪
 * @param bInUseAimingSpreadMod 是否使用瞄准扩散修正
 * @param InMaxRange 最大追踪范围
 * @param InTraceSphereRadius 球形追踪半径
 * @param InBaseSpread 基础扩散值
 * @param InAimingSpreadMod 瞄准扩散修正值
 * @param InTargetingSpreadIncrement 目标扩散增量
 * @param InTargetingSpreadMax 目标扩散最大值
 * @param InMaxHitResultsPerTrace 每次追踪的最大命中结果数
 * @param InNumberOfTraces 追踪次数
 */
void AGSGATA_SphereTrace::Configure(
	const FGameplayAbilityTargetingLocationInfo& InStartLocation,
	FGameplayTag InAimingTag,
	FGameplayTag InAimingRemovalTag,
	FCollisionProfileName InTraceProfile,
	FGameplayTargetDataFilterHandle InFilter,
	TSubclassOf<AGameplayAbilityWorldReticle> InReticleClass,
	FWorldReticleParameters InReticleParams,
	bool bInIgnoreBlockingHits,
	bool bInShouldProduceTargetDataOnServer,
	bool bInUsePersistentHitResults,
	bool bInDebug,
	bool bInTraceAffectsAimPitch,
	bool bInTraceFromPlayerViewPoint,
	bool bInUseAimingSpreadMod,
	float InMaxRange,
	float InTraceSphereRadius,
	float InBaseSpread,
	float InAimingSpreadMod,
	float InTargetingSpreadIncrement,
	float InTargetingSpreadMax,
	int32 InMaxHitResultsPerTrace,
	int32 InNumberOfTraces)
{
	// 赋值所有配置参数
	StartLocation = InStartLocation;
	AimingTag = InAimingTag;
	AimingRemovalTag = InAimingRemovalTag;
	TraceProfile = InTraceProfile;
	Filter = InFilter;
	ReticleClass = InReticleClass;
	ReticleParams = InReticleParams;
	bIgnoreBlockingHits = bInIgnoreBlockingHits;
	ShouldProduceTargetDataOnServer = bInShouldProduceTargetDataOnServer;
	bUsePersistentHitResults = bInUsePersistentHitResults;
	bDebug = bInDebug;
	bTraceAffectsAimPitch = bInTraceAffectsAimPitch;
	bTraceFromPlayerViewPoint = bInTraceFromPlayerViewPoint;
	bUseAimingSpreadMod = bInUseAimingSpreadMod;
	MaxRange = InMaxRange;
	TraceSphereRadius = InTraceSphereRadius;
	BaseSpread = InBaseSpread;
	AimingSpreadMod = InAimingSpreadMod;
	TargetingSpreadIncrement = InTargetingSpreadIncrement;
	TargetingSpreadMax = InTargetingSpreadMax;
	MaxHitResultsPerTrace = InMaxHitResultsPerTrace;
	NumberOfTraces = InNumberOfTraces;

	// 如果使用持久化命中结果，则强制追踪次数为1
	if (bUsePersistentHitResults)
	{
		NumberOfTraces = 1;
	}
}

/**
 * 执行带过滤的球形追踪
 * 
 * @param OutHitResults 输出参数，存储追踪命中结果
 * @param World 世界指针
 * @param FilterHandle 目标过滤句柄
 * @param Start 追踪起始点
 * @param End 追踪结束点
 * @param Radius 追踪球体半径
 * @param ProfileName 碰撞配置文件名称
 * @param Params 碰撞查询参数
 */
void AGSGATA_SphereTrace::SphereTraceWithFilter(TArray<FHitResult>& OutHitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, float Radius, FName ProfileName, const FCollisionQueryParams Params)
{
	// 确保世界指针有效
	check(World);

	// 执行球形扫描碰撞检测
	TArray<FHitResult> HitResults;
	World->SweepMultiByProfile(HitResults, Start, End, FQuat::Identity, ProfileName, FCollisionShape::MakeSphere(Radius), Params);

	TArray<FHitResult> FilteredHitResults;

	// 获取配置的起始位置（可能与传入的Start不同，用于显示一致性）
	FVector TraceStart = StartLocation.GetTargetingTransform().GetLocation();

	// 过滤符合条件的命中结果
	for (int32 HitIdx = 0; HitIdx < HitResults.Num(); ++HitIdx)
	{
		FHitResult& Hit = HitResults[HitIdx];

		// 如果没有Actor或Actor通过了过滤条件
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
 * 执行追踪的公共接口方法
 * 调用SphereTraceWithFilter执行实际的球形追踪
 */
void AGSGATA_SphereTrace::DoTrace(TArray<FHitResult>& HitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params)
{
	SphereTraceWithFilter(HitResults, World, FilterHandle, Start, End, TraceSphereRadius, ProfileName, Params);
}

/**
 * 显示调试追踪信息
 * 
 * @param HitResults 命中结果数组
 * @param DrawDebugType 调试绘制类型
 * @param Duration 调试信息显示持续时间
 */
void AGSGATA_SphereTrace::ShowDebugTrace(TArray<FHitResult>& HitResults, EDrawDebugTrace::Type DrawDebugType, float Duration)
{
#if ENABLE_DRAW_DEBUG
	// 仅在启用调试模式时执行
	if (bDebug)
	{
		// 获取追踪起始位置
		FVector ViewStart = StartLocation.GetTargetingTransform().GetLocation();
		FRotator ViewRot;
		// 如果需要从玩家视角追踪且玩家控制器有效
		if (PrimaryPC && bTraceFromPlayerViewPoint)
		{
			PrimaryPC->GetPlayerViewPoint(ViewStart, ViewRot);
		}

		// 确定追踪结束位置
		FVector TraceEnd = HitResults[0].TraceEnd;
		if (NumberOfTraces > 1 || bUsePersistentHitResults)
		{
			TraceEnd = CurrentTraceEnd;
		}

		// 绘制球形追踪的调试信息
		DrawDebugSphereTraceMulti(GetWorld(), ViewStart, TraceEnd, TraceSphereRadius, DrawDebugType, true, HitResults, FLinearColor::Green, FLinearColor::Red, Duration);
	}
#endif
}

#if ENABLE_DRAW_DEBUG
/**
 * 绘制调试扫过的球体
 * 从KismetTraceUtils.cpp复制的辅助函数
 */
void AGSGATA_SphereTrace::DrawDebugSweptSphere(const UWorld* InWorld, FVector const& Start, FVector const& End, float Radius, FColor const& Color, bool bPersistentLines, float LifeTime, uint8 DepthPriority)
{
	FVector const TraceVec = End - Start;
	float const Dist = TraceVec.Size();

	FVector const Center = Start + TraceVec * 0.5f;
	float const HalfHeight = (Dist * 0.5f) + Radius;

	FQuat const CapsuleRot = FRotationMatrix::MakeFromZ(TraceVec).ToQuat();
	::DrawDebugCapsule(InWorld, Center, HalfHeight, Radius, CapsuleRot, Color, bPersistentLines, LifeTime, DepthPriority);
}

/**
 * 绘制多条球形追踪的调试信息
 * 
 * @param World 世界指针
 * @param Start 追踪起始点
 * @param End 追踪结束点
 * @param Radius 球体半径
 * @param DrawDebugType 调试绘制类型
 * @param bHit 是否有命中结果
 * @param OutHits 命中结果数组
 * @param TraceColor 追踪线颜色
 * @param TraceHitColor 命中点颜色
 * @param DrawTime 绘制持续时间
 */
void AGSGATA_SphereTrace::DrawDebugSphereTraceMulti(const UWorld* World, const FVector& Start, const FVector& End, float Radius, EDrawDebugTrace::Type DrawDebugType, bool bHit, const TArray<FHitResult>& OutHits, FLinearColor TraceColor, FLinearColor TraceHitColor, float DrawTime)
{
	if (DrawDebugType != EDrawDebugTrace::None)
	{
		bool bPersistent = DrawDebugType == EDrawDebugTrace::Persistent;
		float LifeTime = (DrawDebugType == EDrawDebugTrace::ForDuration) ? DrawTime : 0.f;

		// 如果有命中且最后一次命中是阻塞性的
		if (bHit && OutHits.Last().bBlockingHit)
		{
			// 阻塞点之前显示红色，之后显示绿色
			FVector const BlockingHitPoint = OutHits.Last().Location;
			DrawDebugSweptSphere(World, Start, BlockingHitPoint, Radius, TraceColor.ToFColor(true), bPersistent, LifeTime);
			DrawDebugSweptSphere(World, BlockingHitPoint, End, Radius, TraceHitColor.ToFColor(true), bPersistent, LifeTime);
		}
		else
		{
			// 无命中则全部显示红色
			DrawDebugSweptSphere(World, Start, End, Radius, TraceColor.ToFColor(true), bPersistent, LifeTime);
		}

		// 绘制所有命中点
		for (int32 HitIdx = 0; HitIdx < OutHits.Num(); ++HitIdx)
		{
			FHitResult const& Hit = OutHits[HitIdx];
			::DrawDebugPoint(World, Hit.ImpactPoint, 16.0f, (Hit.bBlockingHit ? TraceColor.ToFColor(true) : TraceHitColor.ToFColor(true)), bPersistent, LifeTime);
		}
	}
}
#endif // ENABLE_DRAW_DEBUG