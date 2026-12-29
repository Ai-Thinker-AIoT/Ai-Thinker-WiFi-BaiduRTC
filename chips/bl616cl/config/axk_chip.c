/**
 * @file      axk_chip.c
 * @brief     BL616CL 参考配置：初始化实现
 * @author    Master-Yang
 * @date      2026-09-15
 * @version   1.0.0
 *
 * 职责：向核心库注入三套角色语音资源表（index 1-50，11~13 为对话状态
 * 提示音，其余 9~19 为空槽），初始化状态指示灯，并提供 OTA 运行标志的兼容符号。
 */

#include <stdbool.h>
#include <stdint.h>

#include "axk_chip.h"
#include "axk_hw_cfg.h"
#include "axk_pal/axk_pal_gpio.h"
#include "axk_rtc_audio.h"
#include "axk_voic_cfg.h"
#include "voice/axk_ui_cue.h"
#include "kv.h"

/* ABI: 预编译库引用该符号，禁止改名。语音模块串口升级与联网 OTA 下载期间
 * 置 true，连接管理与状态灯据此推迟建连并闪烁。 */
bool ota_running = false;

#define AXK_VOIC_TABLE_COUNT   50

/* 每套角色语音均含 24 条系统提示（1~10、20~29、47~50）与 17 条命令回复
 * （30~46）。播报文案沿用现有产品口径。 */
#define AXK_VOIC_ROLE_TABLE(p) {                                             \
    { p##_wo_zai_opus, sizeof(p##_wo_zai_opus) },                           /* 1: 你好呀 */ \
    { p##_kai_shi_pei_wang_opus, sizeof(p##_kai_shi_pei_wang_opus) },       /* 2: 加开始配网来配置WiFi */ \
    { p##_lian_wang_zhong_opus, sizeof(p##_lian_wang_zhong_opus) },         /* 3: 正在连接 */ \
    { p##_wang_luo_yi_lian_jie_she_bei_ji_huo_zhong_opus,                   \
      sizeof(p##_wang_luo_yi_lian_jie_she_bei_ji_huo_zhong_opus) },         /* 4: 网络已连接，设备激活中 */ \
    { p##_huan_xing_wo_opus, sizeof(p##_huan_xing_wo_opus) },               /* 5: 唤醒我 */ \
    { p##_tui_xia_le_opus, sizeof(p##_tui_xia_le_opus) },                   /* 6: 待会聊，我时刻等你 */ \
    { p##_wang_luo_yi_chang_opus, sizeof(p##_wang_luo_yi_chang_opus) },     /* 7: 网络异常，正在重连 */ \
    { p##_shang_dian_ti_shi_opus, sizeof(p##_shang_dian_ti_shi_opus) },     /* 8: 我是小安，你可以用你好小安 */ \
    { p##_switching_please_wait_opus,                                       \
      sizeof(p##_switching_please_wait_opus) },                             /* 9: 正在切换，请稍候 */ \
    { p##_switch_success_opus, sizeof(p##_switch_success_opus) },           /* 10: 切换成功 */ \
    { axk_ui_cue_forward_opus, sizeof(axk_ui_cue_forward_opus) },           /* 11: 对话正向提示音 */ \
    { axk_ui_cue_reverse_opus, sizeof(axk_ui_cue_reverse_opus) },           /* 12: 对话反向提示音 */ \
    { axk_ui_cue_timeout_opus, sizeof(axk_ui_cue_timeout_opus) },           /* 13: 对话超时提示音 */ \
    { 0, 0 },                                                               /* 14: 空槽 */ \
    { 0, 0 },                                                               /* 15: 空槽 */ \
    { 0, 0 },                                                               /* 16: 空槽 */ \
    { 0, 0 },                                                               /* 17: 空槽 */ \
    { 0, 0 },                                                               /* 18: 空槽 */ \
    { 0, 0 },                                                               /* 19: 空槽 */ \
    { p##_kai_shi_pei_wang_lian_jie_re_dian_opus,                           \
      sizeof(p##_kai_shi_pei_wang_lian_jie_re_dian_opus) },                 /* 20: 开始配网，请连接设备热点 */ \
    { p##_lian_wang_shi_bai_opus, sizeof(p##_lian_wang_shi_bai_opus) },     /* 21: 联网失败了 */ \
    { p##_updatting_please_wait_opus, sizeof(p##_updatting_please_wait_opus) }, /* 22: 开始更新版本，请耐心等待 */ \
    { p##_update_success_opus, sizeof(p##_update_success_opus) },           /* 23: 更新成功 */ \
    { p##_update_fail_opus, sizeof(p##_update_fail_opus) },                 /* 24: 更新失败 */ \
    { p##_Turn_on_continuous_conversation_mode_opus,                        \
      sizeof(p##_Turn_on_continuous_conversation_mode_opus) },              /* 25: 开启连续对话 */ \
    { p##_Turn_off_continuous_conversation_mode_opus,                       \
      sizeof(p##_Turn_off_continuous_conversation_mode_opus) },             /* 26: 关闭连续对话模式 */ \
    { p##_lian_wang_shi_bai_qing_chu_li_opus,                               \
      sizeof(p##_lian_wang_shi_bai_qing_chu_li_opus) },                     /* 27: 联网失败，请重新配网 */ \
    { p##_ji_huo_cheng_gong_ke_yi_liao_tian_opus,                           \
      sizeof(p##_ji_huo_cheng_gong_ke_yi_liao_tian_opus) },                 /* 28: 激活成功，可以开始聊天了 */ \
    { p##_ji_huo_shi_bai_jian_cha_pei_zhi_opus,                             \
      sizeof(p##_ji_huo_shi_bai_jian_cha_pei_zhi_opus) },                   /* 29: 激活失败，请检查配置 */ \
    { p##_reply_30_hao_de_yi_da_kai, sizeof(p##_reply_30_hao_de_yi_da_kai) }, /* 30: 好的，已打开 */ \
    { p##_reply_31_hao_de_yi_guan_bi, sizeof(p##_reply_31_hao_de_yi_guan_bi) }, /* 31: 好的，已关闭 */ \
    { p##_reply_32_hao_de_yi_diao_gao, sizeof(p##_reply_32_hao_de_yi_diao_gao) }, /* 32: 好的，已调高 */ \
    { p##_reply_33_hao_de_yi_diao_di, sizeof(p##_reply_33_hao_de_yi_diao_di) }, /* 33: 好的，已调低 */ \
    { p##_reply_34_hao_de_yi_qie_huan, sizeof(p##_reply_34_hao_de_yi_qie_huan) }, /* 34: 好的，已切换 */ \
    { p##_reply_35_hao_de_yi_kai_shi_qing_sao,                              \
      sizeof(p##_reply_35_hao_de_yi_kai_shi_qing_sao) },                    /* 35: 好的，已开始清扫 */ \
    { p##_reply_36_hao_de_yi_ting_zhi_qing_sao,                             \
      sizeof(p##_reply_36_hao_de_yi_ting_zhi_qing_sao) },                   /* 36: 好的，已停止清扫 */ \
    { p##_reply_37_hao_de_kai_shi_bo_fang,                                  \
      sizeof(p##_reply_37_hao_de_kai_shi_bo_fang) },                        /* 37: 好的，开始播放 */ \
    { p##_reply_38_hao_de_yi_zan_ting, sizeof(p##_reply_38_hao_de_yi_zan_ting) }, /* 38: 好的，已暂停 */ \
    { p##_reply_39_hao_de_xia_yi_shou, sizeof(p##_reply_39_hao_de_xia_yi_shou) }, /* 39: 好的，下一首 */ \
    { p##_reply_40_hao_de_shang_yi_shou,                                    \
      sizeof(p##_reply_40_hao_de_shang_yi_shou) },                          /* 40: 好的，上一首 */ \
    { p##_reply_41_hao_de_yi_kai_shi_qing_xi,                               \
      sizeof(p##_reply_41_hao_de_yi_kai_shi_qing_xi) },                     /* 41: 好的，已开始清洗 */ \
    { p##_reply_42_hao_de_zheng_zai_chong_shui,                             \
      sizeof(p##_reply_42_hao_de_zheng_zai_chong_shui) },                   /* 42: 好的，正在冲水 */ \
    { p##_reply_43_hao_de_yi_kai_shi_hong_gan,                              \
      sizeof(p##_reply_43_hao_de_yi_kai_shi_hong_gan) },                    /* 43: 好的，已开始烘干 */ \
    { p##_reply_44_hao_de_yi_ting_zhi_qing_xi,                              \
      sizeof(p##_reply_44_hao_de_yi_ting_zhi_qing_xi) },                    /* 44: 好的，已停止清洗 */ \
    { p##_reply_45_she_bei_pei_wang_zhong,                                  \
      sizeof(p##_reply_45_she_bei_pei_wang_zhong) },                        /* 45: 设备配网中，请先完成配网哦 */ \
    { p##_reply_46_cao_zuo_shi_bai, sizeof(p##_reply_46_cao_zuo_shi_bai) }, /* 46: 操作失败 */ \
    { p##_factory_need_prov_opus, sizeof(p##_factory_need_prov_opus) },     /* 47: 请先完成配网 */ \
    { p##_factory_starting_opus, sizeof(p##_factory_starting_opus) },       /* 48: 恢复出厂中，请勿断电 */ \
    { p##_factory_done_opus, sizeof(p##_factory_done_opus) },               /* 49: 已恢复出厂 */ \
    { p##_factory_fail_opus, sizeof(p##_factory_fail_opus) },               /* 50: 恢复出厂失败 */ \
}

static const axk_voic_entry_t s_sys_voic_table_wwxh[] = AXK_VOIC_ROLE_TABLE(wwxh);
static const axk_voic_entry_t s_sys_voic_table_xzpq[] = AXK_VOIC_ROLE_TABLE(xzpq);
static const axk_voic_entry_t s_sys_voic_table_hlxnh[] = AXK_VOIC_ROLE_TABLE(hlxnh);

static const axk_voic_entry_t *const s_sys_voic_tables[AXK_VOIC_ROLE_COUNT] = {
    s_sys_voic_table_wwxh,
    s_sys_voic_table_xzpq,
    s_sys_voic_table_hlxnh,
};

static int s_voic_role = AXK_VOIC_ROLE_WWXH_ZH;

static void axk_chip_apply_voice_role(int role)
{
    s_voic_role = role;
    axk_audio_set_voic_table(s_sys_voic_tables[role], AXK_VOIC_TABLE_COUNT);
}

int axk_chip_voice_role_count(void)
{
    return AXK_VOIC_ROLE_COUNT;
}

int axk_chip_voice_role(void)
{
    return s_voic_role;
}

int axk_chip_set_voice_role(int role)
{
    if (role < 0 || role >= AXK_VOIC_ROLE_COUNT) {
        return -1;
    }
    if (role != s_voic_role) {
        if (!ef_set_u8(voic_role_key, (uint8_t)role)) {
            return -1;
        }
    }
    axk_chip_apply_voice_role(role);
    return 0;
}

/**
 * @brief 芯片参考配置初始化：恢复已保存角色、注入系统语音资源表并初始化状态指示灯。
 */
int axk_chip_init(void)
{
    uint8_t saved = AXK_VOIC_ROLE_WWXH_ZH;
    if (!ef_get_u8(voic_role_key, &saved) ||
        saved >= AXK_VOIC_ROLE_COUNT) {
        saved = AXK_VOIC_ROLE_WWXH_ZH;
    }
    axk_chip_apply_voice_role((int)saved);
    axk_pal_gpio_init(AXK_HW_PIN_LED_STATUS, AXK_GPIO_DIR_OUTPUT);
    axk_pal_gpio_set(AXK_HW_PIN_LED_STATUS, 0);
    return 0;
}
