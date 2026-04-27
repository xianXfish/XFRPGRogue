#include "XFRPGGameplayTag.h"       // 对应的头文件，里面声明了标签和函数
#include "XFRPGLogChannels.h"       // 项目自定义的日志通道

namespace XFRPGGameplayTags
{
    /** -------------------- Ability 行为类标签 -------------------- */
    // 定义标签：Ability.Behavior.SurvivesDeath
    // 含义：拥有该标签的技能在角色死亡时不会被取消
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Behavior_SurvivesDeath, "Ability.Behavior.SurvivesDeath",
        "An ability with this type tag should not be canceled due to death.");

    /** -------------------- 输入类标签 -------------------- */
    //参数: 标签名称，标签层级，标签描述
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Move, "InputTag.Move", "Move input.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Jump, "InputTag.Jump", "Move jump.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Look_Mouse, "InputTag.Look.Mouse", "Look (mouse) input.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Look_Stick, "InputTag.Look.Stick", "Look (stick) input.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Crouch, "InputTag.Crouch", "Crouch input.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_AutoRun, "InputTag.AutoRun", "Auto-run input.");

    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Melee, "InputTag.Melee", "Left Button Little Attack.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_AirAttack, "InputTag.AirAttack", "Right Button Air Attack");

    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Key_1, "InputTag.Key.1", "Keyboard 1");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Key_2, "InputTag.Key.2", "Keyboard 2");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Key_3, "InputTag.Key.3", "Keyboard 3");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Key_4, "InputTag.Key.4", "Keyboard 4");

    /** -------------------- Gameplay 事件类标签 -------------------- */
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEvent_Death, "GameplayEvent.Death",
        "Event that fires on death. This event only fires on the server.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEvent_Reset, "GameplayEvent.Reset",
        "Event that fires once a player reset is executed.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayEvent_RequestReset, "GameplayEvent.RequestReset",
        "Event to request a player's pawn to be instantly replaced with a new one at a valid spawn location.");

    /** -------------------- SetByCaller 参数类标签 -------------------- */
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage, "SetByCaller.Damage",
        "SetByCaller tag used by damage gameplay effects.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Heal, "SetByCaller.Heal",
        "SetByCaller tag used by healing gameplay effects.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_XP, "SetByCaller.XP",
        "SetByCaller tag used by XP reward gameplay effects.");

    /** -------------------- 状态类标签 -------------------- */
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Crouching, "Status.Crouching", "Target is crouching.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_AutoRunning, "Status.AutoRunning", "Target is auto-running.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Death, "Status.Death", "Target has the death status.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Death_Dying, "Status.Death.Dying", "Target has begun the death process.");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Death_Dead, "Status.Death.Dead", "Target has finished the death process.");

    /** -------------------- 标签查找工具函数 -------------------- */
    /**
     * 根据字符串查找 GameplayTag
     * @param TagString 标签字符串（如 "Status.Crouching"）
     * @param bMatchPartialString 是否允许部分匹配
     * @return 找到的标签，如果不存在则返回无效标签
     */
    FGameplayTag FindTagByString(const FString& TagString, bool bMatchPartialString)
    {
        // 获取全局标签管理器
        const UGameplayTagsManager& Manager = UGameplayTagsManager::Get();

        // 尝试精确匹配标签
        FGameplayTag Tag = Manager.RequestGameplayTag(FName(*TagString), false);

        // 如果精确匹配失败且允许部分匹配
        if (!Tag.IsValid() && bMatchPartialString)
        {
            FGameplayTagContainer AllTags;
            // 获取所有已注册的标签
            Manager.RequestAllGameplayTags(AllTags, true);

            // 遍历所有标签，查找包含 TagString 的标签
            for (const FGameplayTag& TestTag : AllTags)
            {
                if (TestTag.ToString().Contains(TagString))
                {
                    UE_LOG(LogXFRPG, Display,
                        TEXT("Could not find exact match for tag [%s] but found partial match on tag [%s]."),
                        *TagString, *TestTag.ToString());

                    Tag = TestTag;
                    break;
                }
            }
        }

        return Tag;
    }
}
