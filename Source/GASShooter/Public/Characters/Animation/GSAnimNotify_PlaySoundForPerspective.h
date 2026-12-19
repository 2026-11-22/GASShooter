// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify_PlaySound.h"
#include "GSAnimNotify_PlaySoundForPerspective.generated.h"

/**
 * 动画通知类，根据角色的视角（第一人称或第三人称）来播放声音
 * 可用于为不同视角提供不同的音效体验，增强沉浸感
 */
UCLASS(meta = (DisplayName = "Play Sound For Perspective"))
class GASSHOOTER_API UGSAnimNotify_PlaySoundForPerspective : public UAnimNotify_PlaySound
{
	GENERATED_BODY()

public:
	/** 构造函数 */
	UGSAnimNotify_PlaySoundForPerspective();

	/** 
	 * 控制是否为第一人称视角播放声音的标志
	 * 如果为 true，则只在第一人称视角下播放声音
	 * 如果为 false，则只在第三人称视角下播放声音
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "AnimNotify", meta = (ExposeOnSpawn = true))
	bool bPlayForFirstPersonPerspective;

	/**
	 * 重写的通知执行方法
	 * 当动画播放到通知点时触发，会根据当前角色的视角决定是否播放声音
	 * 
	 * @param MeshComp 角色的骨骼网格组件，用于获取角色信息
	 * @param Animation 当前播放的动画序列
	 * @param EventReference 动画通知事件引用（UE 5.9 起 Notify 签名新增）
	 */
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};