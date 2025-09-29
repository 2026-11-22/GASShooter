// Copyright 2024 Dan Kestranek.


#include "Player/GSPlayerController.h"
#include "Characters/Abilities/AttributeSets/GSAmmoAttributeSet.h"
#include "Characters/Abilities/AttributeSets/GSAttributeSetBase.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Heroes/GSHeroCharacter.h"
#include "Player/GSPlayerState.h"
#include "UI/GSHUDWidget.h"
#include "Weapons/GSWeapon.h"

/**
 * 创建玩家HUD界面，初始化所有UI元素和属性显示
 */
void AGSPlayerController::CreateHUD()
{
	// 防止重复创建HUD
	if (UIHUDWidget)
	{
		return;
	}

	// 检查是否设置了HUD类，如果没有则输出错误日志
	if (!UIHUDWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("%s() Missing UIHUDWidgetClass. Please fill in on the Blueprint of the PlayerController."), *FString(__FUNCTION__));
		return;
	}

	// 只为本地玩家创建HUD
	if (!IsLocalPlayerController())
	{
		return;
	}

	// 需要有效的PlayerState来获取属性
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	if (!PS)
	{
		return;
	}

	// 创建HUD组件并添加到视口
	UIHUDWidget = CreateWidget<UGSHUDWidget>(this, UIHUDWidgetClass);
	UIHUDWidget->AddToViewport();

	// 设置HUD的各种属性值
	UIHUDWidget->SetCurrentHealth(PS->GetHealth());
	UIHUDWidget->SetMaxHealth(PS->GetMaxHealth());
	UIHUDWidget->SetHealthPercentage(PS->GetHealth() / PS->GetMaxHealth());
	UIHUDWidget->SetCurrentMana(PS->GetMana());
	UIHUDWidget->SetMaxMana(PS->GetMaxMana());
	UIHUDWidget->SetManaPercentage(PS->GetMana() / PS->GetMaxMana());
	UIHUDWidget->SetHealthRegenRate(PS->GetHealthRegenRate());
	UIHUDWidget->SetManaRegenRate(PS->GetManaRegenRate());
	UIHUDWidget->SetCurrentStamina(PS->GetStamina());
	UIHUDWidget->SetMaxStamina(PS->GetMaxStamina());
	UIHUDWidget->SetStaminaPercentage(PS->GetStamina() / PS->GetMaxStamina());
	UIHUDWidget->SetStaminaRegenRate(PS->GetStaminaRegenRate());
	UIHUDWidget->SetCurrentShield(PS->GetShield());
	UIHUDWidget->SetMaxShield(PS->GetMaxShield());
	UIHUDWidget->SetShieldRegenRate(PS->GetShieldRegenRate());
	UIHUDWidget->SetShieldPercentage(PS->GetShield() / PS->GetMaxShield());
	UIHUDWidget->SetExperience(PS->GetXP());
	UIHUDWidget->SetGold(PS->GetGold());
	UIHUDWidget->SetHeroLevel(PS->GetCharacterLevel());

	// 如果玩家拥有英雄角色，更新武器相关信息
	AGSHeroCharacter* Hero = GetPawn<AGSHeroCharacter>();
	if (Hero)
	{
		AGSWeapon* CurrentWeapon = Hero->GetCurrentWeapon();
		if (CurrentWeapon)
		{
			// 设置武器图标、状态文本、弹夹弹药数量和准星
			UIHUDWidget->SetEquippedWeaponSprite(CurrentWeapon->PrimaryIcon);
			UIHUDWidget->SetEquippedWeaponStatusText(CurrentWeapon->GetDefaultStatusText());
			UIHUDWidget->SetPrimaryClipAmmo(Hero->GetPrimaryClipAmmo());
			UIHUDWidget->SetReticle(CurrentWeapon->GetPrimaryHUDReticleClass());

			// 由于PlayerState的Pawn可能尚未设置，需要通过属性系统获取备用弹药
			if (PS->GetAmmoAttributeSet())
			{
				FGameplayAttribute Attribute = PS->GetAmmoAttributeSet()->GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType);
				if (Attribute.IsValid())
				{
					UIHUDWidget->SetPrimaryReserveAmmo(PS->GetAbilitySystemComponent()->GetNumericAttribute(Attribute));
				}
			}
		}
	}
}

/**
 * 获取HUD组件实例
 * @return HUD组件实例指针
 */
UGSHUDWidget* AGSPlayerController::GetGSHUD()
{
	return UIHUDWidget;
}

/**
 * 设置主武器图标
 * @param InSprite 武器图标精灵
 */
void AGSPlayerController::SetEquippedWeaponPrimaryIconFromSprite(UPaperSprite* InSprite)
{
	if (UIHUDWidget)
	{
		UIHUDWidget->SetEquippedWeaponSprite(InSprite);
	}
}

/**
 * 设置武器状态文本
 * @param StatusText 状态文本内容
 */
void AGSPlayerController::SetEquippedWeaponStatusText(const FText& StatusText)
{
	if (UIHUDWidget)
	{
		UIHUDWidget->SetEquippedWeaponStatusText(StatusText);
	}
}

/**
 * 设置主武器弹夹弹药数量
 * @param ClipAmmo 弹夹弹药数量
 */
void AGSPlayerController::SetPrimaryClipAmmo(int32 ClipAmmo)
{
	if (UIHUDWidget)
	{
		UIHUDWidget->SetPrimaryClipAmmo(ClipAmmo);
	}
}

/**
 * 设置主武器备用弹药数量
 * @param ReserveAmmo 备用弹药数量
 */
void AGSPlayerController::SetPrimaryReserveAmmo(int32 ReserveAmmo)
{
	if (UIHUDWidget)
	{
		UIHUDWidget->SetPrimaryReserveAmmo(ReserveAmmo);
	}
}

/**
 * 设置副武器弹夹弹药数量
 * @param SecondaryClipAmmo 副武器弹夹弹药数量
 */
void AGSPlayerController::SetSecondaryClipAmmo(int32 SecondaryClipAmmo)
{
	if (UIHUDWidget)
	{
		UIHUDWidget->SetSecondaryClipAmmo(SecondaryClipAmmo);
	}
}

/**
 * 设置副武器备用弹药数量
 * @param SecondaryReserveAmmo 副武器备用弹药数量
 */
void AGSPlayerController::SetSecondaryReserveAmmo(int32 SecondaryReserveAmmo)
{
	if (UIHUDWidget)
	{
		UIHUDWidget->SetSecondaryReserveAmmo(SecondaryReserveAmmo);
	}
}

/**
 * 设置HUD准星
 * @param ReticleClass 准星类类型
 */
void AGSPlayerController::SetHUDReticle(TSubclassOf<UGSHUDReticle> ReticleClass)
{
	// 防止在游戏关闭时设置准星导致错误
	if (UIHUDWidget && GetWorld() && !GetWorld()->bIsTearingDown)
	{
		UIHUDWidget->SetReticle(ReticleClass);
	}
}

/**
 * 客户端实现：在目标角色上显示伤害数字
 * @param DamageAmount 伤害数值
 * @param TargetCharacter 目标角色
 * @param DamageNumberTags 伤害数字标签容器
 */
void AGSPlayerController::ShowDamageNumber_Implementation(float DamageAmount, AGSCharacterBase* TargetCharacter, FGameplayTagContainer DamageNumberTags)
{
	if (IsValid(TargetCharacter))
	{
		TargetCharacter->AddDamageNumber(DamageAmount, DamageNumberTags);
	}
}

/**
 * 验证：显示伤害数字的RPC调用验证
 * @param DamageAmount 伤害数值
 * @param TargetCharacter 目标角色
 * @param DamageNumberTags 伤害数字标签容器
 * @return 验证是否通过
 */
bool AGSPlayerController::ShowDamageNumber_Validate(float DamageAmount, AGSCharacterBase* TargetCharacter, FGameplayTagContainer DamageNumberTags)
{
	return true;
}

/**
 * 客户端实现：设置重生倒计时
 * @param RespawnTimeRemaining 剩余重生时间
 */
void AGSPlayerController::SetRespawnCountdown_Implementation(float RespawnTimeRemaining)
{
	if (UIHUDWidget)
	{
		UIHUDWidget->SetRespawnCountdown(RespawnTimeRemaining);
	}
}

/**
 * 验证：设置重生倒计时的RPC调用验证
 * @param RespawnTimeRemaining 剩余重生时间
 * @return 验证是否通过
 */
bool AGSPlayerController::SetRespawnCountdown_Validate(float RespawnTimeRemaining)
{
	return true;
}

/**
 * 客户端实现：设置控制旋转角度
 * @param NewRotation 新的旋转角度
 */
void AGSPlayerController::ClientSetControlRotation_Implementation(FRotator NewRotation)
{
	SetControlRotation(NewRotation);
}

/**
 * 验证：设置控制旋转角度的RPC调用验证
 * @param NewRotation 新的旋转角度
 * @return 验证是否通过
 */
bool AGSPlayerController::ClientSetControlRotation_Validate(FRotator NewRotation)
{
	return true;
}

/**
 * 当控制器控制一个Pawn时调用，初始化能力系统
 * @param InPawn 被控制的Pawn
 */
void AGSPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	if (PS)
	{
		// 初始化能力系统组件，设置拥有者(PS)和化身(Pawn)
		PS->GetAbilitySystemComponent()->InitAbilityActorInfo(PS, InPawn);
	}
}

/**
 * 当PlayerState在客户端上复制时调用
 */
void AGSPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// 处理边缘情况：PlayerState可能在Hero被控制之前就已经复制完成
	CreateHUD();
}

/**
 * 控制台命令：杀死当前控制的角色
 */
void AGSPlayerController::Kill()
{
	ServerKill();
}

/**
 * 服务器实现：处理玩家自杀请求
 */
void AGSPlayerController::ServerKill_Implementation()
{
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	if (PS)
	{
		// 将玩家的生命值设置为0来实现自杀效果
		PS->GetAttributeSetBase()->SetHealth(0.0f);
	}
}

/**
 * 验证：玩家自杀请求的RPC调用验证
 * @return 验证是否通过
 */
bool AGSPlayerController::ServerKill_Validate()
{
	return true;
}
