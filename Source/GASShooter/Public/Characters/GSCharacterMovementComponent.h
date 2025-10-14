// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTagContainer.h"
#include "GSCharacterMovementComponent.generated.h"

/**
 * 自定义角色移动组件，扩展了UE4标准CharacterMovementComponent，添加了冲刺、瞄准等功能
 * 实现了网络预测和移动状态的自定义处理
 */
UCLASS()
class GASSHOOTER_API UGSCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()
	
public:
	/**
	 * 自定义保存移动状态的类，用于网络同步和预测
	 * 继承自FSavedMove_Character，添加了额外的移动状态标志
	 */
	class FGSSavedMove : public FSavedMove_Character
	{
	public:

		typedef FSavedMove_Character Super;

		///@brief 重置所有保存的变量
		virtual void Clear() override;

		///@brief 将输入命令存储在压缩标志中
		virtual uint8 GetCompressedFlags() const override;

		///@brief 用于检查两个移动是否可以合并为一个
		///基本上只需要检查保存的变量是否相同
		virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override;

		///@brief 在发送到服务器之前设置移动数据
		virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel, class FNetworkPredictionData_Client_Character& ClientData) override;
		///@brief 在进行预测校正之前设置角色移动组件的变量
		virtual void PrepMoveFor(class ACharacter* Character) override;

		// 冲刺状态标志
		uint8 SavedRequestToStartSprinting : 1;

		// 瞄准状态标志
		uint8 SavedRequestToStartADS : 1;
	};

	/**
	 * 自定义客户端网络预测数据类
	 * 负责创建和管理自定义的FGSSavedMove实例
	 */
	class FGSNetworkPredictionData_Client : public FNetworkPredictionData_Client_Character
	{
	public:
		/**
		 * 构造函数
		 * @param ClientMovement 客户端移动组件的引用
		 */
		FGSNetworkPredictionData_Client(const UCharacterMovementComponent& ClientMovement);

		typedef FNetworkPredictionData_Client_Character Super;

		///@brief 分配新的自定义保存移动实例
		virtual FSavedMovePtr AllocateNewMove() override;
	};

public:
	/**
	 * 构造函数，初始化默认属性
	 */
	UGSCharacterMovementComponent();

	/**
	 * 冲刺速度倍数，控制角色冲刺时的移动速度
	 * 可以在蓝图和编辑器中调整
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed")
	float SprintSpeedMultiplier;

	/**
	 * 瞄准状态速度倍数，控制角色瞄准状态下的移动速度
	 * 通常小于1，用于模拟举枪瞄准降低移动速度的效果
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed")
	float ADSSpeedMultiplier;

	/**
	 * 击倒状态速度倍数，控制角色被击倒时的移动速度
	 * 通常很小，用于限制被击倒状态下的移动能力
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed")
	float KnockedDownSpeedMultiplier;

	/**
	 * 请求开始冲刺的标志位
	 * 单比特标志，节省内存空间
	 */
	uint8 RequestToStartSprinting : 1;
	
	/**
	 * 请求开始瞄准的标志位
	 * 单比特标志，节省内存空间
	 */
	uint8 RequestToStartADS : 1;

	/**
	 * 表示角色被击倒状态的游戏标签
	 * 用于与GAS系统交互，控制状态切换
	 */
	FGameplayTag KnockedDownTag;
	
	/**
	 * 表示角色正在交互状态的游戏标签
	 * 用于与GAS系统交互，控制状态切换
	 */
	FGameplayTag InteractingTag;
	
	/**
	 * 表示角色取消交互状态的游戏标签
	 * 用于与GAS系统交互，控制状态切换
	 */
	FGameplayTag InteractingRemovalTag;

	/**
	 * 重写获取最大移动速度的方法
	 * 根据当前状态（冲刺、瞄准、击倒等）动态调整角色的最大移动速度
	 * @return 当前状态下的最大移动速度
	 */
	virtual float GetMaxSpeed() const override;
	
	/**
	 * 从重写从压缩标志更新移动状态
	 * 用于网络同步过程中解析服务器发送的移动标志
	 * @param Flags 压缩的标志位数据
	 */
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	
	/**
	 * 获取客户端网络预测数据
	 * 创建并返回自定义的FGSNetworkPredictionData_Client实例
	 * @return 自定义的客户端网络预测数据对象
	 */
	virtual class FNetworkPredictionData_Client* GetPredictionData_Client() const override;

	// 冲刺相关方法
	/**
	 * 开始冲刺
	 * 可以在蓝图中调用，设置冲刺标志位
	 */
	UFUNCTION(BlueprintCallable, Category = "Sprint")
	void StartSprinting();
	
	/**
	 * 停止冲刺
	 * 可以在蓝图中调用，清除冲刺标志位
	 */
	UFUNCTION(BlueprintCallable, Category = "Sprint")
	void StopSprinting();

	// 瞄准相关方法
	/**
	 * 开始瞄准
	 * 可以在蓝图中调用，设置瞄准标志位
	 */
	UFUNCTION(BlueprintCallable, Category = "Aim Down Sights")
	void StartAimDownSights();
	
	/**
	 * 停止瞄准
	 * 可以在蓝图中调用，清除瞄准标志位
	 */
	UFUNCTION(BlueprintCallable, Category = "Aim Down Sights")
	void StopAimDownSights();
};