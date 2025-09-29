// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Characters/GSCharacterBase.h"
#include "GSPlayerController.generated.h"

class UPaperSprite;

/**
 * 玩家控制器类，负责处理玩家输入、HUD更新和网络通信
 */
UCLASS()
class GASSHOOTER_API AGSPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	/**
	 * 创建玩家HUD界面
	 */
	void CreateHUD();

	/**
	 * 获取HUD组件实例
	 * @return HUD组件实例指针
	 */
	class UGSHUDWidget* GetGSHUD();


	/**
	 * 武器HUD信息相关方法
	 */

	/**
	 * 设置主武器图标
	 * @param InSprite 武器图标精灵
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|UI")
	void SetEquippedWeaponPrimaryIconFromSprite(UPaperSprite* InSprite);

	/**
	 * 设置武器状态文本
	 * @param StatusText 状态文本内容
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|UI")
	void SetEquippedWeaponStatusText(const FText& StatusText);

	/**
	 * 设置主武器弹夹弹药数量
	 * @param ClipAmmo 弹夹弹药数量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|UI")
	void SetPrimaryClipAmmo(int32 ClipAmmo);

	/**
	 * 设置主武器备用弹药数量
	 * @param ReserveAmmo 备用弹药数量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|UI")
	void SetPrimaryReserveAmmo(int32 ReserveAmmo);

	/**
	 * 设置副武器弹夹弹药数量
	 * @param SecondaryClipAmmo 副武器弹夹弹药数量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|UI")
	void SetSecondaryClipAmmo(int32 SecondaryClipAmmo);

	/**
	 * 设置副武器备用弹药数量
	 * @param SecondaryReserveAmmo 副武器备用弹药数量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|UI")
	void SetSecondaryReserveAmmo(int32 SecondaryReserveAmmo);

	/**
	 * 设置HUD准星
	 * @param ReticleClass 准星类类型
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|UI")
	void SetHUDReticle(TSubclassOf<class UGSHUDReticle> ReticleClass);


	/**
	 * 在目标角色上显示伤害数字
	 * @param DamageAmount 伤害数值
	 * @param TargetCharacter 目标角色
	 * @param DamageNumberTags 伤害数字标签容器
	 */
	UFUNCTION(Client, Reliable, WithValidation)
	void ShowDamageNumber(float DamageAmount, AGSCharacterBase* TargetCharacter, FGameplayTagContainer DamageNumberTags);
	void ShowDamageNumber_Implementation(float DamageAmount, AGSCharacterBase* TargetCharacter, FGameplayTagContainer DamageNumberTags);
	bool ShowDamageNumber_Validate(float DamageAmount, AGSCharacterBase* TargetCharacter, FGameplayTagContainer DamageNumberTags);

	/**
	 * 设置重生倒计时
	 * @param RespawnTimeRemaining 剩余重生时间
	 */
	UFUNCTION(Client, Reliable, WithValidation)
	void SetRespawnCountdown(float RespawnTimeRemaining);
	void SetRespawnCountdown_Implementation(float RespawnTimeRemaining);
	bool SetRespawnCountdown_Validate(float RespawnTimeRemaining);

	/**
	 * 客户端设置控制旋转角度
	 * @param NewRotation 新的旋转角度
	 */
	UFUNCTION(Client, Reliable, WithValidation)
	void ClientSetControlRotation(FRotator NewRotation);
	void ClientSetControlRotation_Implementation(FRotator NewRotation);
	bool ClientSetControlRotation_Validate(FRotator NewRotation);

protected:
	/** HUD界面组件类类型 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GASShooter|UI")
	TSubclassOf<class UGSHUDWidget> UIHUDWidgetClass;

	/** HUD界面组件实例 */
	UPROPERTY(BlueprintReadWrite, Category = "GASShooter|UI")
	class UGSHUDWidget* UIHUDWidget;

	/**
	 * 当控制器控制一个Pawn时调用
	 * @param InPawn 被控制的Pawn
	 */
	virtual void OnPossess(APawn* InPawn) override;

	/**
	 * 当PlayerState在客户端上复制时调用
	 */
	virtual void OnRep_PlayerState() override;

	/**
	 * 控制台命令：杀死当前控制的角色
	 */
	UFUNCTION(Exec)
	void Kill();

	/**
	 * 服务器端处理玩家自杀请求
	 */
	UFUNCTION(Server, Reliable)
	void ServerKill();
	void ServerKill_Implementation();
	bool ServerKill_Validate();
};
