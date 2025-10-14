// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Abilities/GSGATA_Trace.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "WorldCollision.h"
#include "GSGATA_SphereTrace.generated.h"

/**
 * 可重用、可配置的球体追踪目标Actor类。
 * 设计用于与GSAT_WaitTargetDataUsingActor配合使用，而不是默认的WaitTargetData AbilityTask，因为默认任务会销毁TargetActor。
 * 球体追踪比线追踪提供了更大的碰撞体积，适用于需要检测特定半径内物体的场景，如霰弹枪、爆炸物等。
 */
UCLASS()
class GASSHOOTER_API AGSGATA_SphereTrace : public AGSGATA_Trace
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数，初始化球体追踪的基本属性和状态
	 */
	AGSGATA_SphereTrace();

	/**
	 * 球体追踪的半径设置
	 * 这个值决定了进行碰撞检测时的球体大小
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	float TraceSphereRadius;

	/**
	 * 配置TargetActor以供使用。由于此TargetActor可能会被多个能力使用且无法保证其状态，
	 * 因此必须确保同一时间只有一个能力在使用它。
	 *
	 * @param InStartLocation 追踪的起始位置
	 * @param InAimingTag 可选。用于瞄准状态的预测GameplayTag，仅在修改瞄准时的扩散时使用。
	 *                    如果使用，必须同时设置InAimingRemovalTag。
	 * @param InAimingRemovalTag 可选。用于移除瞄准状态的预测GameplayTag，仅在修改瞄准时的扩散时使用。
	 *                           如果使用，必须同时设置InAimingTag。
	 * @param InTraceProfile 用于追踪的碰撞配置文件
	 * @param InFilter 被击中的Actor必须通过此过滤器才能在TargetData中返回
	 * @param InReticleClass 将显示在被锁定目标上的准星。随着目标的获取/丢失，准星会被生成/销毁。
	 * @param InReticleParams 世界准星的参数。这些参数的使用取决于准星类型。
	 * @param bInIgnoreBlockingHits 是否忽略追踪中的阻挡碰撞命中。如果你希望能够穿过墙壁瞄准，这个选项很有用。
	 * @param bInShouldProduceTargetDataOnServer 如果设置为true，此TargetActor将在服务器上生成TargetData（客户端也会生成），
	 *                                           客户端只需向服务器发送一个通用的"确认"事件。如果为false，客户端将向服务器发送TargetData。
	 *                                           这部分由WaitTargetDataUsingActor AbilityTask处理。
	 * @param bInUsePersistentHitResults 命中结果是否应该在瞄准期间保持？命中结果会在确认/取消或被新的命中结果替换时清除。
	 * @param bInDebug 为true时，此TargetActor将显示追踪和命中结果的调试线。
	 * @param bInTraceAffectsAimPitch 追踪是否影响瞄准俯仰角？
	 * @param bInTraceFromPlayerViewPoint 是否应该从玩家视角而不是StartLocation开始追踪？
	 *                                    TargetData命中结果仍将保留StartLocation作为TraceStart。
	 *                                    这对FPS很有用，我们希望从玩家视角追踪，但从武器枪口绘制子弹轨迹。
	 *                                    TODO: AI控制器应该回退到枪口位置，但尚未实现。
	 * @param bInUseAImingSpreadMod 是否应该根据是否正在瞄准来修改扩散？如果为true，必须设置InAimingTag和InAimingRemovalTag。
	 * @param InMaxRange 此追踪的最大范围
	 * @param InTraceSphereRadius 球体追踪的半径
	 * @param InBaseSpread 基础瞄准扩散（度数）
	 * @param InAimingSpreadMod 可选。瞄准状态下扩散的乘性修改器。
	 * @param InTargetingSpreadIncrement 持续瞄准时扩散增加的量（度数）
	 * @param InTargetingSpreadMax 持续瞄准时扩散的最大量（度数）
	 * @param InMaxHitResultsPerTrace 一次追踪可以返回的最大命中结果数。< 1 仅返回追踪终点。
	 * @param InNumberOfTraces 要执行的追踪次数。旨在与BaseSpread一起用于霰弹枪等多发武器。
	 *                         不建议与PersistentHitsResults一起使用。如果使用PersistentHitResults，
	 *                         NumberOfTraces会被硬编码为1。如果项目需要此功能，你需要自行添加支持。
	 */	UFUNCTION(BlueprintCallable)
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
		UPARAM(DisplayName = "Trace Sphere Radius") float InTraceSphereRadius = 100.0f,
		UPARAM(DisplayName = "Base Targeting Spread") float InBaseSpread = 0.0f,
		UPARAM(DisplayName = "Aiming Spread Mod") float InAimingSpreadMod = 0.0f,
		UPARAM(DisplayName = "Targeting Spread Increment") float InTargetingSpreadIncrement = 0.0f,
		UPARAM(DisplayName = "Targeting Spread Max") float InTargetingSpreadMax = 0.0f,
		UPARAM(DisplayName = "Max Hit Results Per Trace") int32 InMaxHitResultsPerTrace = 1,
		UPARAM(DisplayName = "Number of Traces") int32 InNumberOfTraces = 1
	);

	/**
	 * 执行带过滤器的球体追踪
	 *
	 * @param OutHitResults 输出参数，存储追踪结果的命中信息数组
	 * @param World 执行追踪的世界上下文
	 * @param FilterHandle 用于过滤命中结果的过滤器句柄
	 * @param Start 追踪的起始点
	 * @param End 追踪的结束点
	 * @param Radius 球体追踪的半径
	 * @param ProfileName 碰撞配置文件名称
	 * @param Params 碰撞查询参数
	 */
	virtual void SphereTraceWithFilter(TArray<FHitResult>& OutHitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, float Radius, FName ProfileName, const FCollisionQueryParams Params);

protected:
	/**
	 * 重写父类方法，实现球体追踪逻辑
	 * 此方法将调用SphereTraceWithFilter来执行实际的球体碰撞检测
	 *
	 * @param HitResults 输出参数，存储追踪结果的命中信息数组
	 * @param World 执行追踪的世界上下文
	 * @param FilterHandle 用于过滤命中结果的过滤器句柄
	 * @param Start 追踪的起始点
	 * @param End 追踪的结束点
	 * @param ProfileName 碰撞配置文件名称
	 * @param Params 碰撞查询参数
	 */
	virtual void DoTrace(TArray<FHitResult>& HitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params) override;

	/**
	 * 重写父类方法，实现球体追踪的调试可视化
	 * 在调试模式下显示球体追踪路径和命中点
	 *
	 * @param HitResults 要可视化的命中结果数组
	 * @param DrawDebugType 调试绘制类型
	 * @param Duration 调试可视化持续时间（秒）
	 */
	virtual void ShowDebugTrace(TArray<FHitResult>& HitResults, EDrawDebugTrace::Type DrawDebugType, float Duration = 2.0f) override;

#if ENABLE_DRAW_DEBUG
	// 用于绘制多线追踪结果的工具函数（基于KismetTraceUtils.h）
	
	/**
	 * 绘制一个移动球体的调试可视化
	 *
	 * @param InWorld 要绘制的世界
	 * @param Start 球体起始位置
	 * @param End 球体结束位置
	 * @param Radius 球体半径
	 * @param Color 绘制颜色
	 * @param bPersistentLines 是否绘制持久线
	 * @param LifeTime 持续时间（-1表示永久）
	 * @param DepthPriority 深度优先级
	 */
	void DrawDebugSweptSphere(const UWorld* InWorld, FVector const& Start, FVector const& End, float Radius, FColor const& Color, bool bPersistentLines = false, float LifeTime = -1.f, uint8 DepthPriority = 0);

	/**
	 * 绘制多次球体追踪的调试可视化
	 *
	 * @param World 要绘制的世界
	 * @param Start 追踪起始点
	 * @param End 追踪结束点
	 * @param Radius 球体半径
	 * @param DrawDebugType 调试绘制类型
	 * @param bHit 是否命中
	 * @param OutHits 命中结果数组
	 * @param TraceColor 追踪线颜色
	 * @param TraceHitColor 命中点颜色
	 * @param DrawTime 绘制持续时间
	 */
	void DrawDebugSphereTraceMulti(const UWorld* World, const FVector& Start, const FVector& End, float Radius, EDrawDebugTrace::Type DrawDebugType, bool bHit, const TArray<FHitResult>& OutHits, FLinearColor TraceColor, FLinearColor TraceHitColor, float DrawTime);
#endif // ENABLE_DRAW_DEBUG
};