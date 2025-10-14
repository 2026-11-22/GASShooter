// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSHUDWidget.generated.h"

class UPaperSprite;
class UTexture2D;

/**
 * 游戏主HUD（平视显示器）组件基类
 * 提供了一套完整的蓝图可实现事件接口，用于更新游戏中的各种HUD元素
 */
UCLASS()
class GASSHOOTER_API UGSHUDWidget : public UUserWidget
{
	GENERATED_BODY()
    
public:
    /**
     * 显示或隐藏技能确认提示文本
     * 
     * @param bShowText 是否显示提示文本
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void ShowAbilityConfirmPrompt(bool bShowText);

    /**
     * 设置重生倒计时显示
     * 
     * @param RespawnTimeRemaining 剩余重生时间（秒）
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetRespawnCountdown(float RespawnTimeRemaining);

    /**
     * 显示交互提示
     * 
     * @param InteractionDuration 交互所需持续时间（秒）
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void ShowInteractionPrompt(float InteractionDuration);

    /**
     * 隐藏交互提示
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void HideInteractionPrompt();

    /**
     * 开始显示交互进度计时器
     * 
     * @param InteractionDuration 交互所需持续时间（秒）
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void StartInteractionTimer(float InteractionDuration);

    /**
     * 停止并隐藏交互计时器
     * 用于交互被中断的情况
     */
    // Interaction interrupted, cancel and hide HUD interact timer
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void StopInteractionTimer();


    /**
    * Weapon info
    */

    /**
     * 设置当前装备武器的图标
     * 
     * @param Sprite 武器图标资源引用
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetEquippedWeaponSprite(UPaperSprite* Sprite);

    /**
     * 设置当前装备武器的状态文本
     * 例如步枪的射击模式等信息
     * 
     * @param StatusText 要显示的状态文本
     */
    // Things like fire mode for rifle
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetEquippedWeaponStatusText(const FText& StatusText);

    /**
     * 设置主武器弹夹内弹药数量
     * 
     * @param ClipAmmo 弹夹内剩余弹药数
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetPrimaryClipAmmo(int32 ClipAmmo);

    /**
     * 设置主武器后备弹药数量
     * 
     * @param ReserveAmmo 后备弹药总数
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetPrimaryReserveAmmo(int32 ReserveAmmo);

    /**
     * 设置副武器弹夹内弹药数量
     * 
     * @param SecondaryClipAmmo 副武器弹夹内剩余弹药数
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetSecondaryClipAmmo(int32 SecondaryClipAmmo);

    /**
     * 设置副武器后备弹药数量
     * 
     * @param SecondaryReserveAmmo 副武器后备弹药总数
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetSecondaryReserveAmmo(int32 SecondaryReserveAmmo);

    /**
     * 设置HUD准星样式
     * 
     * @param ReticleClass 要使用的准星类
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetReticle(TSubclassOf<class UGSHUDReticle> ReticleClass);


    /**
    * Attribute setters
    */

    /**
     * 设置最大生命值
     * 
     * @param MaxHealth 最大生命值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetMaxHealth(float MaxHealth);

    /**
     * 设置当前生命值
     * 
     * @param CurrentHealth 当前生命值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetCurrentHealth(float CurrentHealth);

    /**
     * 设置生命值百分比
     * 
     * @param HealthPercentage 生命值百分比 (0.0-1.0)
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetHealthPercentage(float HealthPercentage);

    /**
     * 设置生命值回复速率
     * 
     * @param HealthRegenRate 每秒生命值回复数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetHealthRegenRate(float HealthRegenRate);

    /**
     * 设置最大耐力值
     * 
     * @param MaxStamina 最大耐力值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetMaxStamina(float MaxStamina);

    /**
     * 设置当前耐力值
     * 
     * @param CurrentStamina 当前耐力值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetCurrentStamina(float CurrentStamina);

    /**
     * 设置耐力值百分比
     * 
     * @param StaminaPercentage 耐力值百分比 (0.0-1.0)
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetStaminaPercentage(float StaminaPercentage);

    /**
     * 设置耐力值回复速率
     * 
     * @param StaminaRegenRate 每秒耐力值回复数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetStaminaRegenRate(float StaminaRegenRate);

    /**
     * 设置最大魔力值
     * 
     * @param MaxMana 最大魔力值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetMaxMana(float MaxMana);

    /**
     * 设置当前魔力值
     * 
     * @param CurrentMana 当前魔力值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetCurrentMana(float CurrentMana);

    /**
     * 设置魔力值百分比
     * 
     * @param ManaPercentage 魔力值百分比 (0.0-1.0)
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetManaPercentage(float ManaPercentage);

    /**
     * 设置魔力值回复速率
     * 
     * @param ManaRegenRate 每秒魔力值回复数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetManaRegenRate(float ManaRegenRate);

    /**
     * 设置最大护盾值
     * 
     * @param MaxShield 最大护盾值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetMaxShield(float MaxShield);

    /**
     * 设置当前护盾值
     * 
     * @param CurrentShield 当前护盾值数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetCurrentShield(float CurrentShield);

    /**
     * 设置护盾值百分比
     * 
     * @param ShieldPercentage 护盾值百分比 (0.0-1.0)
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetShieldPercentage(float ShieldPercentage);

    /**
     * 设置护盾值回复速率
     * 
     * @param ShieldRegenRate 每秒护盾值回复数值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetShieldRegenRate(float ShieldRegenRate);

    /**
     * 设置当前经验值
     * 
     * @param Experience 当前总经验值
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetExperience(int32 Experience);

    /**
     * 设置角色等级
     * 
     * @param HeroLevel 当前角色等级
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetHeroLevel(int32 HeroLevel);

    /**
     * 设置当前金币数量
     * 
     * @param Gold 当前金币数量
     */
    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetGold(int32 Gold);
};