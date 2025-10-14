// Copyright 2024 Dan Kestranek.

// 包含必要的头文件
#include "Characters/Abilities/GSGATA_LineTrace.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/PlayerController.h"

/**
 * AGSGATA_LineTrace类构造函数
 * 这是一个自定义的游戏能力目标获取器，专门用于实现线条追踪功能
 */
AGSGATA_LineTrace::AGSGATA_LineTrace()
{
}

/**
 * 配置线条追踪的各种参数
 * 
 * @param InStartLocation 追踪起始位置信息
 * @param InAimingTag 瞄准状态标签
 * @param InAimingRemovalTag 移除瞄准状态的标签
 * @param InTraceProfile 碰撞配置文件名
 * @param InFilter 目标数据过滤器句柄
 * @param InReticleClass 准星类
 * @param InReticleParams 准星参数
 * @param bInIgnoreBlockingHits 是否忽略阻塞命中
 * @param bInShouldProduceTargetDataOnServer 服务器是否应生成目标数据
 * @param bInUsePersistentHitResults 是否使用持久化命中结果
 * @param bInDebug 是否启用调试模式
 * @param bInTraceAffectsAimPitch 追踪是否影响瞄准俯仰角
 * @param bInTraceFromPlayerViewPoint 是否从玩家视角进行追踪
 * @param bInUseAimingSpreadMod 是否使用瞄准扩散修改器
 * @param InMaxRange 最大追踪范围
 * @param InBaseSpread 基础扩散值
 * @param InAimingSpreadMod 瞄准扩散修改值
 * @param InTargetingSpreadIncrement 目标扩散增量
 * @param InTargetingSpreadMax 目标扩散最大值
 * @param InMaxHitResultsPerTrace 每条追踪的最大命中结果数
 * @param InNumberOfTraces 追踪数量（用于实现霰弹效果等）
 */
void AGSGATA_LineTrace::Configure(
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
	float InBaseSpread,
	float InAimingSpreadMod,
	float InTargetingSpreadIncrement,
	float InTargetingSpreadMax,
	int32 InMaxHitResultsPerTrace,
	int32 InNumberOfTraces)
{
	// 赋值各种配置参数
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
	BaseSpread = InBaseSpread;
	AimingSpreadMod = InAimingSpreadMod;
	TargetingSpreadIncrement = InTargetingSpreadIncrement;
	TargetingSpreadMax = InTargetingSpreadMax;
	MaxHitResultsPerTrace = InMaxHitResultsPerTrace;
	NumberOfTraces = InNumberOfTraces;

	// 如果使用持久化命中结果，则强制设置追踪数量为1
	if (bUsePersistentHitResults)
	{
		NumberOfTraces = 1;
	}
}

/**
 * 执行线条追踪操作
 * 
 * @param HitResults 存储命中结果的数组（输出参数）
 * @param World 世界指针
 * @param FilterHandle 过滤器句柄
 * @param Start 起始点
 * @param End 结束点
 * @param ProfileName 碰撞配置文件名
 * @param Params 碰撞查询参数
 */
void AGSGATA_LineTrace::DoTrace(TArray<FHitResult>& HitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params)
{
	// 调用父类方法执行带过滤器的线条追踪
	LineTraceWithFilter(HitResults, World, FilterHandle, Start, End, ProfileName, Params);
}

/**
 * 显示调试追踪线
 * 
 * @param HitResults 命中结果数组
 * @param DrawDebugType 调试绘制类型
 * @param Duration 调试线显示持续时间
 */
void AGSGATA_LineTrace::ShowDebugTrace(TArray<FHitResult>& HitResults, EDrawDebugTrace::Type DrawDebugType, float Duration)
{
#if ENABLE_DRAW_DEBUG
	// 仅在启用调试模式时执行
	if (bDebug)
	{
		// 获取起始位置
		FVector ViewStart = StartLocation.GetTargetingTransform().GetLocation();
		FRotator ViewRot;
		// 如果设置了从玩家视角追踪，则获取玩家视角位置
		if (PrimaryPC && bTraceFromPlayerViewPoint)
		{
			PrimaryPC->GetPlayerViewPoint(ViewStart, ViewRot);
		}

		// 确定追踪结束点
		FVector TraceEnd = HitResults[0].TraceEnd;
		if (NumberOfTraces > 1 || bUsePersistentHitResults)
		{
			TraceEnd = CurrentTraceEnd;
		}

		// 绘制调试线条和命中点
		DrawDebugLineTraceMulti(GetWorld(), ViewStart, TraceEnd, DrawDebugType, true, HitResults, FLinearColor::Green, FLinearColor::Red, Duration);
	}
#endif
}

#if ENABLE_DRAW_DEBUG
/**
 * 绘制多条调试追踪线（从KismetTraceUtils.cpp复制）
 * 
 * @param World 世界指针
 * @param Start 起始点
 * @param End 结束点
 * @param DrawDebugType 调试绘制类型
 * @param bHit 是否命中
 * @param OutHits 命中结果数组
 * @param TraceColor 追踪线颜色
 * @param TraceHitColor 命中部分颜色
 * @param DrawTime 绘制持续时间
 */
void AGSGATA_LineTrace::DrawDebugLineTraceMulti(const UWorld* World, const FVector& Start, const FVector& End, EDrawDebugTrace::Type DrawDebugType, bool bHit, const TArray<FHitResult>& OutHits, FLinearColor TraceColor, FLinearColor TraceHitColor, float DrawTime)
{
	if (DrawDebugType != EDrawDebugTrace::None)
	{
		bool bPersistent = DrawDebugType == EDrawDebugTrace::Persistent;
		float LifeTime = (DrawDebugType == EDrawDebugTrace::ForDuration) ? DrawTime : 0.f;

		// @fixme, draw line with thickness = 2.f?
		// 如果命中且最后一个命中是阻塞命中，则分两部分绘制线条
		if (bHit && OutHits.Last().bBlockingHit)
		{
			// 红色到阻塞命中点，绿色从阻塞命中点到终点
			FVector const BlockingHitPoint = OutHits.Last().ImpactPoint;
			::DrawDebugLine(World, Start, BlockingHitPoint, TraceColor.ToFColor(true), bPersistent, LifeTime);
			::DrawDebugLine(World, BlockingHitPoint, End, TraceHitColor.ToFColor(true), bPersistent, LifeTime);
		}
		else
		{
			// 无命中则整条线都为红色
			::DrawDebugLine(World, Start, End, TraceColor.ToFColor(true), bPersistent, LifeTime);
		}

		// 绘制每个命中点
		for (int32 HitIdx = 0; HitIdx < OutHits.Num(); ++HitIdx)
		{
			FHitResult const& Hit = OutHits[HitIdx];
			::DrawDebugPoint(World, Hit.ImpactPoint, 16.0f, (Hit.bBlockingHit ? TraceColor.ToFColor(true) : TraceHitColor.ToFColor(true)), bPersistent, LifeTime);
		}
	}
}
#endif // ENABLE_DRAW_DEBUG