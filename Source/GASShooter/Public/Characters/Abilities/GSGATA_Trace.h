// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "Kismet/KismetSystemLibrary.h"
#include "WorldCollision.h"
#include "GSGATA_Trace.generated.h"

/**
 * 可重用、可配置的追踪目标Actor基类。设计用于被子类化以实现各种追踪形状。
 * 旨在与GSAT_WaitTargetDataUsingActor配合使用，而不是默认的WaitTargetData AbilityTask，因为默认任务会销毁TargetActor。
 * 作为线追踪(GSGATA_LineTrace)和球体追踪(GSGATA_SphereTrace)等具体实现的基类。
 */
UCLASS()
class GASSHOOTER_API AGSGATA_Trace : public AGameplayAbilityTargetActor
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数，初始化追踪目标Actor的基本属性
	 */
	AGSGATA_Trace();

	/**
	 * 基础瞄准扩散（单位：度）
	 * 控制武器或能力的初始精度，值越大精度越低
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Accuracy")
	float BaseSpread;

	/**
	 * 瞄准状态下的扩散修改器
	 * 当角色处于瞄准状态时应用于此扩散值的乘数
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Accuracy")
	float AimingSpreadMod;

	/**
	 * 持续瞄准的扩散增量
	 * 持续瞄准或射击时，扩散每秒增加的值
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Accuracy")
	float TargetingSpreadIncrement;

	/**
	 * 持续瞄准的最大扩散增量
	 * 持续瞄准或射击时，扩散可以增加的最大值
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Accuracy")
	float TargetingSpreadMax;

	/**
	 * 当前由持续瞄准产生的扩散值
	 * 内部跟踪的当前扩散增量，会随着持续瞄准时间增加
	 */
	float CurrentTargetingSpread;

	/**
	 * 是否使用瞄准扩散修改器
	 * 控制是否在瞄准状态下应用扩散修改器
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Accuracy")
	bool bUseAimingSpreadMod;

	/**
	 * 表示瞄准状态的GameplayTag
	 * 用于检测角色是否处于瞄准状态以应用扩散修改
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Accuracy")
	FGameplayTag AimingTag;

	/**
	 * 表示取消瞄准状态的GameplayTag
	 * 用于检测角色何时退出瞄准状态
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Accuracy")
	FGameplayTag AimingRemovalTag;

	/**
	 * 追踪的最大范围
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	float MaxRange;

	/**
	 * 用于追踪的碰撞配置文件名称
	 * 定义了追踪射线检测哪些类型的碰撞体
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, config, meta = (ExposeOnSpawn = true), Category = "Trace")
	FCollisionProfileName TraceProfile;

	/**
	 * 追踪是否影响瞄准俯仰角
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	bool bTraceAffectsAimPitch;

	/**
	 * 每次追踪返回的最大命中结果数。0表示只返回追踪终点。
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	int32 MaxHitResultsPerTrace;

	/**
	 * 一次执行的追踪次数。像步枪这样的单发射武器只做一次追踪。
	 * 像霰弹枪这样的多发射武器可以做多次追踪。不建议与PersistentHits一起使用。
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	int32 NumberOfTraces;

	/**
	 * 是否忽略阻挡碰撞命中
	 * 如果为true，可以穿过墙壁等阻挡物进行追踪
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	bool bIgnoreBlockingHits;

	/**
	 * 是否从玩家视角进行追踪
	 * 如果为true，则从玩家视角而不是武器位置进行追踪计算
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	bool bTraceFromPlayerViewPoint;

	/**
	 * 命中结果是否应该保持持久性
	 * 如果为true，HitResults将保持到确认/取消或被新的HitResult取代
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (ExposeOnSpawn = true), Category = "Trace")
	bool bUsePersistentHitResults;

	/**
	 * 重置扩散值到初始状态
	 */
	UFUNCTION(BlueprintCallable)
	virtual void ResetSpread();

	/**
	 * 获取当前的扩散值
	 * @return 考虑所有因素后的最终扩散值
	 */
	virtual float GetCurrentSpread() const;

	/**
	 * 设置追踪的起始位置
	 * @param InStartLocation 新的起始位置
	 */
	UFUNCTION(BlueprintCallable)
	void SetStartLocation(const FGameplayAbilityTargetingLocationInfo& InStartLocation);

	/**
	 * 设置是否在服务器上生成目标数据
	 * @param bInShouldProduceTargetDataOnServer 是否在服务器端生成目标数据
	 */
	UFUNCTION(BlueprintCallable)
	virtual void SetShouldProduceTargetDataOnServer(bool bInShouldProduceTargetDataOnServer);

	/**
	 * 设置是否在确认目标后销毁Actor
	 * @param bInDestroyOnConfirmation 是否在确认后销毁
	 */
	UFUNCTION(BlueprintCallable)
	void SetDestroyOnConfirmation(bool bInDestroyOnConfirmation = false);

	/**
	 * 开始目标追踪过程
	 * @param Ability 使用此TargetActor的GameplayAbility
	 */
	virtual void StartTargeting(UGameplayAbility* Ability) override;

	/**
	 * 确认目标选择并继续执行GameplayAbility
	 * 生成目标数据并传递给GameplayAbility
	 */
	virtual void ConfirmTargetingAndContinue() override;

	/**
	 * 取消目标选择过程
	 */
	virtual void CancelTargeting() override;

	/**
	 * Actor开始播放时调用
	 * 初始化追踪相关的组件和状态
	 */
	virtual void BeginPlay() override;

	/**
	 * Actor结束播放时调用
	 * 清理资源和停止追踪过程
	 * @param EndPlayReason 结束播放的原因
	 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * 每帧更新调用
	 * 处理持续瞄准扩散的更新和追踪逻辑
	 * @param DeltaSeconds 帧间隔时间（秒）
	 */
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * 执行带过滤器的线追踪
	 * 像普通线追踪一样工作，但会手动过滤所有命中的Actor
	 * @param OutHitResults 输出参数，存储符合过滤条件的命中结果
	 * @param World 执行追踪的世界指针
	 * @param FilterHandle 用于过滤命中结果的过滤器句柄
	 * @param Start 追踪起始点
	 * @param End 追踪结束点
	 * @param ProfileName 碰撞配置文件名称
	 * @param Params 碰撞查询参数
	 */
	virtual void LineTraceWithFilter(TArray<FHitResult>& OutHitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params);

	/**
	 * 使用玩家控制器进行瞄准
	 * 计算从源Actor到目标点的追踪轨迹
	 * @param InSourceActor 追踪的源Actor
	 * @param Params 碰撞查询参数
	 * @param TraceStart 追踪起始点
	 * @param OutTraceEnd 输出参数，追踪结束点
	 * @param bIgnorePitch 是否忽略俯仰角（只进行水平追踪）
	 */
	virtual void AimWithPlayerController(const AActor* InSourceActor, FCollisionQueryParams Params, const FVector& TraceStart, FVector& OutTraceEnd, bool bIgnorePitch = false);

	/**
	 * 将相机射线剪裁到能力范围内
	 * 计算能力范围内的相机射线交点
	 * @param CameraLocation 相机位置
	 * @param CameraDirection 相机方向
	 * @param AbilityCenter 能力中心位置
	 * @param AbilityRange 能力范围
	 * @param ClippedPosition 输出参数，剪裁后的位置
	 * @return 是否成功剪裁
	 */
	virtual bool ClipCameraRayToAbilityRange(FVector CameraLocation, FVector CameraDirection, FVector AbilityCenter, float AbilityRange, FVector& ClippedPosition);

	/**
	 * 停止目标追踪过程
	 * 清理资源并重置状态
	 */
	virtual void StopTargeting();

protected:
	/**
	 * 追踪终点，用于调试绘图
	 */
	FVector CurrentTraceEnd;
	
	/**
	 * 当前生成的准星Actor集合
	 * 这些是在目标位置显示的视觉指示器
	 */
	TArray<TWeakObjectPtr<AGameplayAbilityWorldReticle>> ReticleActors;
	
	/**
	 * 持久化的命中结果集合
	 * 当bUsePersistentHitResults为true时存储命中结果
	 */
	TArray<FHitResult> PersistentHitResults;

	/**
	 * 根据命中结果创建目标数据句柄
	 * @param HitResults 命中结果数组
	 * @return 包含目标数据的句柄，用于传递给GameplayAbility
	 */
	virtual FGameplayAbilityTargetDataHandle MakeTargetData(const TArray<FHitResult>& HitResults) const;
	
	/**
	 * 执行实际的追踪计算
	 * @param InSourceActor 执行追踪的源Actor
	 * @return 追踪结果的命中数组
	 */
	virtual TArray<FHitResult> PerformTrace(AActor* InSourceActor);

	/**
	 * 执行具体的追踪逻辑（纯虚函数）
	 * 由子类实现以提供不同的追踪形状（如线追踪、球体追踪等）
	 * @param HitResults 输出参数，存储追踪命中结果
	 * @param World 执行追踪的世界指针
	 * @param FilterHandle 用于过滤命中结果的过滤器句柄
	 * @param Start 追踪起始点
	 * @param End 追踪结束点
	 * @param ProfileName 碰撞配置文件名称
	 * @param Params 碰撞查询参数
	 */
	virtual void DoTrace(TArray<FHitResult>& HitResults, const UWorld* World, const FGameplayTargetDataFilterHandle FilterHandle, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params) PURE_VIRTUAL(AGSGATA_Trace, return;);
	
	/**
	 * 显示追踪的调试可视化（纯虚函数）
	 * 由子类实现以提供不同追踪形状的调试显示
	 * @param HitResults 要可视化的命中结果
	 * @param DrawDebugType 调试绘制类型
	 * @param Duration 调试可视化持续时间（秒）
	 */
	virtual void ShowDebugTrace(TArray<FHitResult>& HitResults, EDrawDebugTrace::Type DrawDebugType, float Duration = 2.0f) PURE_VIRTUAL(AGSGATA_Trace, return;);

	/**
	 * 在指定位置生成准星Actor
	 * @param Location 准星位置
	 * @param Rotation 准星旋转
	 * @return 生成的准星Actor指针
	 */
	virtual AGameplayAbilityWorldReticle* SpawnReticleActor(FVector Location, FRotator Rotation);
	
	/**
	 * 销毁所有生成的准星Actor
	 */
	virtual void DestroyReticleActors();
};