// Copyright 2024 Dan Kestranek.


#include "Characters/Animation/GSAnimNotify_PlaySoundForPerspective.h"
#include "Animation/AnimSequenceBase.h"
#include "Characters/Heroes/GSHeroCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

/**
 * 构造函数：初始化视角声音播放通知
 * 设置默认值，默认情况下为第一人称视角播放声音
 */
UGSAnimNotify_PlaySoundForPerspective::UGSAnimNotify_PlaySoundForPerspective()
{
    // 默认设置为第一人称视角播放声音
    bPlayForFirstPersonPerspective = true;
}

/**
 * 通知方法：当动画到达指定通知点时触发
 * 此方法实现了根据不同视角条件播放声音的逻辑
 * 
 * @param MeshComp 骨架网格组件，通常是角色的Mesh
 * @param Animation 当前播放的动画序列
 * @param EventReference 动画通知事件引用
 */
void UGSAnimNotify_PlaySoundForPerspective::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    // 不要调用父类的Notify方法，以避免回调到蓝图
	USoundBase* SoundToPlay = Sound;

    // 确保有声音要播放
    if (SoundToPlay)
    {
        // 安全性检查：防止播放无限循环的声音
        if (SoundToPlay->IsLooping())
        {
            UE_LOG(LogAudio, Warning, TEXT("PlaySound notify: Anim %s tried to spawn infinitely looping sound asset %s. Spawning suppressed."), *GetNameSafe(Animation), *GetNameSafe(SoundToPlay));
            return;
        }

        // 尝试将Mesh组件的所有者转换为英雄角色类
        AGSHeroCharacter* OwningHero = Cast<AGSHeroCharacter>(MeshComp->GetOwner());

        // 如果转换失败，可能是在动画编辑器窗口中预览
        if (!OwningHero)
        {
            // 在动画编辑器窗口中，始终播放声音

            if (bFollow)
            {
                // 如果设置了跟随，则将声音附加到Mesh组件上
                UGameplayStatics::SpawnSoundAttached(SoundToPlay, MeshComp, AttachName, FVector(ForceInit), EAttachLocation::SnapToTarget, false, VolumeMultiplier, PitchMultiplier);
            }
            else
            {
                // 否则在Mesh组件当前位置播放声音
                UGameplayStatics::PlaySoundAtLocation(MeshComp->GetWorld(), SoundToPlay, MeshComp->GetComponentLocation(), VolumeMultiplier, PitchMultiplier);
            }

            return;
        }

        // 网络逻辑处理：我们不会复制第一人称动画，但服务器（作为监听服务器的主机）仍会播放它们
        // 避免为监听服务器播放第一人称声音
        if (bPlayForFirstPersonPerspective && !OwningHero->IsLocallyControlled() && !OwningHero->IsPlayerControlled())
        {
            return;
        }

        // 声音播放决策逻辑：
        // 1. 除非自主客户端处于第一人称视角，否则始终播放第三人称声音
        // 2. 如果拥有者处于第一人称视角，则播放第一人称声音
        // 3. 模拟客户端不会播放第一人称动画，因此它们永远不会播放第一人称声音
        // 4. 由于上面的检查，监听服务器不会播放模拟的第一人称声音
        if ((!bPlayForFirstPersonPerspective && !OwningHero->IsLocallyControlled() && !OwningHero->IsPlayerControlled())
            || bPlayForFirstPersonPerspective == OwningHero->IsInFirstPersonPerspective())
        {
            if (bFollow)
            {
                // 如果设置了跟随，则将声音附加到Mesh组件上
                UGameplayStatics::SpawnSoundAttached(SoundToPlay, MeshComp, AttachName, FVector(ForceInit), EAttachLocation::SnapToTarget, false, VolumeMultiplier, PitchMultiplier);
            }
            else
            {
                // 否则在Mesh组件当前位置播放声音
                UGameplayStatics::PlaySoundAtLocation(MeshComp->GetWorld(), SoundToPlay, MeshComp->GetComponentLocation(), VolumeMultiplier, PitchMultiplier);
            }
        }
    }
}