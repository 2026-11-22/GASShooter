// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Abilities/GSGATA_Trace.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "WorldCollision.h"
#include "GSGATA_LineTrace.generated.h"

/**
 * 可重用、可配置的线追踪目标Actor类
 * 设计用于与GSAT_WaitTargetDataUsingActor配合使用，而不是默认的WaitTargetData AbilityTask
 * 因为默认的Task会销毁TargetActor，而本类设计为可重复使用
 */
UCLASS()
class GASSHOOTER_API AGSGATA_LineTrace : public AGSGATA_Trace
{
	GENERATED_BODY()

public:
	/**
	 * 构造函数
	 * 初始化线追踪目标Actor的基本属性和状态
	 */
	AGSGATA_LineTrace();

	/**
	 * 配置目标Actor以供使用
	 * 此TargetActor可用于多个能力，但无法保证其状态，因此需要确保同一时间只有一个能力使用它
	 *
	 * @param InStartLocation 追踪的起始位置
	 * @param InAimingTag 可选。用于瞄准状态的预测性GameplayTag，仅在修改瞄准时的扩散度时使用
	 *                    如果使用，必须同时设置InAimingRemovalTag
	 * @param InAimingRemovalTag 可选。用于移除瞄准状态的预测性GameplayTag，仅在修改瞄准时的扩散度时使用
	 *                           如果使用，必须同时设置InAimingTag
	 * @param InTraceProfile 用于追踪的碰撞配置文件
	 * @param InFilter 命中的Actor必须通过此过滤器才会被返回在TargetData中
	 * @param InReticleClass 显示在已获取目标上的准星类。准星会随着目标的获取/丢失而生成/销毁
	 * @param InReticleParams 世界准星的参数。这些参数的使用取决于准星类型
	 * @param bInIgnoreBlockingHits 是否忽略碰撞中的阻挡命中。如果需要穿墙瞄准，此选项很有用
	 * @param bInShouldProduceTargetDataOnServer 如果设置，TargetActor将在服务器上生成TargetData（除了客户端）
	 *                                           客户端只需向服务器发送通用的"确认"事件。如果为false，客户端将
	 *                                           向服务器发送TargetData。这由WaitTargetDataUsingActor AbilityTask处理
	 * @param bInUsePersistentHitResults 命中结果在瞄准过程中是否应该保持持久性？命中结果在确认/取消时或被新结果替代时清除
	 * @param bInDebug 为true时，TargetActor将显示追踪和命中结果的调试线
	 * @param bInTraceAffectsAimPitch 追踪是否影响瞄准俯仰角
	 * @param bInTraceFromPlayerViewPoint 是否应该从玩家视角而不是起始位置开始追踪？TargetData命中结果仍会使用
	 *                                    StartLocation作为TraceStart。这对FPS游戏很有用，可以从玩家视角追踪但从武器枪口绘制子弹轨迹
	 * @param bInUseAImingSpreadMod 是否应该根据是否瞄准修改扩散度？如果为true，必须设置InAimingTag和InAimingRemovalTag
	 * @param InMaxRange 此追踪的最大范围
	 * @param InBaseSpread 基础瞄准扩散度（度）
	 * @param InAimingSpreadMod 可选。瞄准时扩散度的乘法修饰符
	 * @param InTargetingSpreadIncrement 连续瞄准过程中扩散度的增量（度）
	 * @param InTargetingSpreadMax 连续瞄准过程中扩散度的最大值（度）
	 * @param InMaxHitResultsPerTrace 一次追踪可返回的最大命中结果数。< 1仅返回追踪终点
	 * @param InNumberOfTraces 要执行的追踪次数。旨在与BaseSpread一起用于霰弹枪等多发射武器
	 *                         不建议与PersistentHitsResults一起使用。如果使用PersistentHitResults，
	 *                         NumberOfTraces会被硬编码为1。如果项目需要此功能，需要自行添加支持
	 */
	UFUNCTION(BlueprintCallable)
	void Configure(
		UPARAM(DisplayName = "Start Location") const FGameplayAbilityTargetingLocationInfo& InStartLocation,
		UPARAM(DisplayName = "Aiming Tag") FGameplayTag InAimingTag,
		UPARAM(DisplayName = "Aiming Removal Tag") FGameplayTag InAimingRemovalTag,
		UPARAM(DisplayName = "Trace Profile") FCollisionProfileName InTraceProfile,
		UPARAM(DisplayName = "Filter") FGameplayTargetDataFilterHandle InFilter,
		UPARAM(DisplayName = "Reticle Class") TSubclassOf<AGameplayAbilityWorldReticle> InReticleClass,
		UPARAM(DisplayName = "Reticle Params") FWorldReticleParameters InReticleParams,
		UPARAM(DisplayName = "Ignore Blocking Hits") bool bInIgnoreBlockingHits = false,
		UPARAM(DisplayName = "Should Produce Target Data on Server") bool bInShouldProduceTargetDataOnServer = false,
		UPARAM(DisplayName = "Use Persistent Hit Results") bool bInUsePersistentHitResults = false,
		UPARAM(DisplayName = "Debug") bool bInDebug = false,
		UPARAM(DisplayName = "Trace Affects Aim Pitch") bool bInTraceAffectsAimPitch = true,
		UPARAM(DisplayName = "Trace From Player ViewPoint") bool bInTraceFromPlayerViewPoint = false,
		UPARAM(DisplayName = "Use Aiming Spread Mod") bool bInUseAimingSpreadMod = false,
		UPARAM(DisplayName = "Max Range") float InMaxRange = 999999.0f,
		UPARAM(DisplayName = "Base Targeting Spread") float InBaseSpread = 0.0f,
		UPARAM(DisplayName = "Aiming Spread Mod") float InAimingSpreadMod = 0.0f,
		UPARAM(DisplayName = "Targeting Spread Increment") float InTargetingSpreadIncrement = 0.0f,
		UPARAM(DisplayName = "Targeting Spread Max") float InTargetingSpreadMax = 0.0f,
		UPARAM(DisplayName = "Max Hit Results Per Trace") int32 InMaxHitResultsPerTrace = 1,
		UPARAM(DisplayName = "Number of Traces") int32 InNumberOfTraces = 1
	);

protected:

	/**
	 * 执行线追踪操作
	 * 重写自AGSGATA_Trace基类，实现具体的线追踪逻辑
	 *
	 * @param HitResults 存储追踪命中结果的数组
	 * @param World 执行追踪的世界指针
	 * @param FilterHandle 用于过滤命中结果的过滤器句柄
	 * @param Start 追踪的起始点
	 * @param End 追踪的结束点
	 * @param ProfileName 碰撞配置文件名
	 * @param Params 碰撞查询参数
	 */
	virtual void DoTrace(TArray<FHitResult>& HitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params) override;
	
	/**
	 * 显示追踪的调试信息
	 * 重写自AGSGATA_Trace基类，实现线追踪的可视化调试
	 *
	 * @param HitResults 要显示的命中结果数组
	 * @param DrawDebugType 调试绘制类型
	 * @param Duration 调试信息显示的持续时间（秒）
	 */
	virtual void ShowDebugTrace(TArray<FHitResult>& HitResults, EDrawDebugTrace::Type DrawDebugType, float Duration = 2.0f) override;

#if ENABLE_DRAW_DEBUG
	/**
	 * 用于绘制多线追踪结果的工具函数
	 * 源自KismetTraceUtils.h
	 *
	 * @param World 执行调试绘制的世界指针
	 * @param Start 追踪起始点
	 * @param End 追踪结束点
	 * @param DrawDebugType 调试绘制类型
	 * @param bHit 是否有命中
	 * @param OutHits 命中结果数组
	 * @param TraceColor 追踪线颜色
	 * @param TraceHitColor 命中点颜色
	 * @param DrawTime 绘制持续时间
	 */
	void DrawDebugLineTraceMulti(const UWorld* World, const FVector& Start, const FVector& End, EDrawDebugTrace::Type DrawDebugType, bool bHit, const TArray<FHitResult>& OutHits, FLinearColor TraceColor, FLinearColor TraceHitColor, float DrawTime);
#endif // ENABLE_DRAW_DEBUG
};