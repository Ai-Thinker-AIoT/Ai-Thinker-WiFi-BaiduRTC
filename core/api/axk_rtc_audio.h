/**
 * @file    axk_rtc_audio.h
 * @brief   百度 RTC 系统语音提示播报。
 * @author  Master-Yang
 * @date    2026-07-21
 * @version 1.0.0
 */

#ifndef AXK_RTC_AUDIO_H
#define AXK_RTC_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 系统语音提示播放状态标志。
 *
 *  @note       播放期间保存待播索引（非 0），播放完成后清 0；用于 ASR 互斥。
 *  @see        axk_audio_play_sys_voic()
 */
extern uint8_t g_axk_sys_voic_playing;

/** @brief 系统语音索引入口（ABI：预编译库调用，勿改名）。
 *
 *  @param[in]  index  语音提示索引。
 *  @note       定义由集成方提供（app/rtc/hw.c），转发到 axk_audio_set_sys_voic_index。
 */
void set_sys_voic_index(int index);

/** 系统语音提示条目：一段 Opus 帧数据及其字节长度。
 *  @note data 布局由 AXK_VOIC_PACKED 决定：0=固定 40 字节槽；
 *        1=变长帧（每帧 1 字节长度 + Opus 包，顺序排列）。 */
typedef struct {
    const uint8_t *data;   /**< Opus 帧数据指针 */
    uint32_t      len;     /**< 数据字节长度 */
} axk_voic_entry_t;

/**
 * @brief 注入系统语音提示表（index 1..count）。
 *
 *  @param[in]  table  语音条目数组（index 1 对应 table[0]）。
 *  @param[in]  count  条目数量。
 *  @return     N/A
 *  @retval     N/A
 *  @note       由集成方在启动时注入产品语音资源；核心库按 index 查表播放。
 *  @see        axk_audio_play_sys_voic()
 */
void axk_audio_set_voic_table(const axk_voic_entry_t *table, int count);

/**
 * @brief 查询某个语音索引是否有可播放音频。
 *
 * @param[in]  index  语音提示索引（1 起）。
 * @return     1=可播放，0=越界或空槽。
 * @note       9~19 中除对话状态提示音外为空槽；play-tone 等调试命令应先查询。
 */
int axk_audio_is_voic_available(int index);

/** 对话状态提示音在系统语音表中的固定索引。
 *  三个索引均为纯音资源，不改变 ASR 使能；表项由芯片配置注入。 */
#define AXK_VOIC_IDX_UI_FORWARD   11  /**< 正向提示：收到用户语音，开始等待回答 */
#define AXK_VOIC_IDX_UI_REVERSE   12  /**< 反向提示：回答播完，回到听音 */
#define AXK_VOIC_IDX_UI_TIMEOUT   13  /**< 超时提示：等待回答过久 */

/** 对话状态提示音类型。 */
typedef enum {
    AXK_AUDIO_UI_CUE_FORWARD = 0,  /**< 正向提示：收到，开始等待 */
    AXK_AUDIO_UI_CUE_REVERSE,      /**< 反向提示：说完，回到听音 */
    AXK_AUDIO_UI_CUE_TIMEOUT,      /**< 超时提示：等待回答过久 */
} axk_audio_ui_cue_t;

/**
 * @brief 尝试非阻塞地播报一段对话状态提示音。
 *
 * @param[in]  cue  提示音类型。
 * @return     1=已排入播放；0=当前不宜播放（音频忙/OTA/音色切换/表项缺失）。
 * @note       只排入播报任务，不等待、不阻塞调用上下文；与系统提示音和云端
 *             回答共用音频通道，任何提示音或异步请求排队时直接丢弃本次。
 */
int axk_audio_try_play_ui_cue(axk_audio_ui_cue_t cue);

/** @brief 激活提示音触发事件（非阻塞，仅置状态）。 */
typedef enum {
    AXK_AUDIO_PROMPT_GOT_IP = 0,   /**< Wi-Fi 拿到 IP */
    AXK_AUDIO_PROMPT_CONNECTING,   /**< 开始连接云端（清缺参数计时） */
    AXK_AUDIO_PROMPT_READY,        /**< 云端 READY（真正可对话） */
    AXK_AUDIO_PROMPT_CONN_FAIL,    /**< 连接失败/媒体就绪超时 */
    AXK_AUDIO_PROMPT_LICENSE_FAIL, /**< License 拒绝/永久失败 */
    AXK_AUDIO_PROMPT_WAIT_PARAM,   /**< 等待四元组 */
    AXK_AUDIO_PROMPT_DISCONNECTED, /**< 云端连接断开 */
    AXK_AUDIO_PROMPT_DIALOG_START, /**< 用户开始对话（唤醒） */
    AXK_AUDIO_PROMPT_DIALOG_END,   /**< 对话结束 */
    AXK_AUDIO_PROMPT_PROV_ENTER,   /**< 进入配网：重置首次联网/断连提示状态 */
    AXK_AUDIO_PROMPT_CANCEL,       /**< 取消待播的激活提示（进入配网等） */
} axk_audio_prompt_event_t;

/**
 * @brief 通知激活提示状态机一个事件。
 *
 * @param[in]  event  事件类型。
 * @note        只置标志/时间戳，不阻塞调用方；由提示音播放任务统一决策。
 */
void axk_audio_prompt_notify(axk_audio_prompt_event_t event);

/** @brief 系统语音提示播放任务（FreeRTOS）。
 *
 *  @param[in]  param   任务参数（未使用，传 NULL）。
 *  @return     N/A
 *  @retval     N/A
 *  @note       作为独立的 FreeRTOS 任务运行；解码 Opus 音频并经语音器件播放。
 *  @see        axk_audio_set_sys_voic_index()
 */
void axk_audio_play_sys_task(void *param);

/** @brief 设置待播放的系统语音提示索引。
 *
 *  @param[in]  index   语音提示索引（1 起，与注入的语音表一一对应）。
 *  @return     N/A
 *  @retval     N/A
 *  @note       必须在 axk_audio_play_sys_voic() 或 axk_audio_play_sys_task() 之前调用。
 *  @see        axk_audio_play_sys_voic(), axk_audio_play_sys_task()
 */
void axk_audio_set_sys_voic_index(int index);

/** @brief 设置待播放的系统语音提示索引（可选跳过 ASR 控制）。
 *
 *  @param[in]  index            语音提示索引（1 起，与注入的语音表一一对应）。
 *  @param[in]  skip_asr_ctrl    非 0 表示本次播报不改变 ASR 使能状态（测试音播报用）。
 *  @return     N/A
 *  @retval     N/A
 *  @note       测试音播报（play-tone）应传入 1，使本次播报不改变 ASR 状态。
 *  @see        axk_audio_set_sys_voic_index, axk_audio_play_sys_voic
 */
void axk_audio_set_sys_voic_index_ex(int index, uint8_t skip_asr_ctrl);

/** @brief 尝试设置待播放的系统语音提示索引，并返回是否真正排入播放。
 *
 *  @param[in]  index  语音提示索引（1 起，与注入的语音表一一对应）。
 *  @return     1 表示已排入播放；0 表示被 OTA 独占门控丢弃。
 *  @note       启动流程播上电提示音时使用：被门控丢弃时调用方不应记为
 *              “已播”，待 OTA 判定结束（无需升级/升级失败）后由联网入口补播。
 *  @see        axk_audio_set_sys_voic_index, axk_audio_set_ota_suspend
 */
int axk_audio_try_set_sys_voic_index(int index);

/** @brief 停止当前系统语音提示（OTA 等独占场景）。
 *
 *  @note   打断正在播放的上电/连接提示音，并清掉待播索引；等待播放任务退出后返回。
 */
void axk_audio_stop_sys_voic(void);

/** @brief 系统提示音是否正在播放或已排队待播。
 *
 *  @return true 表示有提示音在播；配网扫描等占用主机的动作应让路。
 */
bool axk_audio_is_playing(void);

/** @brief 系统提示音是否已进入实际播放循环（区别于仅排队未开始）。
 *
 *  @return true 表示播放任务已取到当前条目并开始出声。
 *  @note   音色切换需要确保旧角色提示音已按旧语音表取到数据，再切换语音表。
 */
bool axk_audio_is_voic_started(void);

/** @brief 暂停/恢复自动联网提示（音色切换专有流程使用）。
 *
 *  @param[in]  suspend  非 0 暂停，0 恢复。
 *  @note       暂停期间忽略连接/激活类事件并清掉已排队的 4/28/29 等自动提示，
 *              异步请求（axk_audio_request_voic）同时丢弃；由调用方自行播放切换
 *              提示，直接调用 axk_audio_set_sys_voic_index() 不受影响。对话状态
 *              事件仍会记录，恢复后生效。
 */
void axk_audio_prompt_suspend(uint8_t suspend);

/** @brief 异步请求播放一条系统语音（不等待、不阻塞调用上下文）。
 *
 *  @param[in]  index  语音提示索引（1 起，与注入的语音表一一对应）。
 *  @note   供 ASR/UART 回调等禁止阻塞的上下文使用；由系统播放任务在空闲时播放。
 *          同一时刻只保留最后一条请求。
 */
void axk_audio_request_voic(uint8_t index);

/** @brief 系统语音是否正在播放或存在待播请求。
 *
 *  @return true 表示音频忙；配网扫描等重射频动作应让位。
 */
bool axk_audio_is_busy(void);

/** @brief 激活提示（4 号“网络已连接”或 28 号“激活成功”）是否正在播放。
 *
 *  @return true 表示 4/28 正在播或已排队待播。
 *  @note   供配网收尾判断“语音是否已经响起”：先让用户听到结果，再关热点。
 */
bool axk_audio_activation_prompt_active(void);

/** @brief 设置 OTA 独占标志。
 *
 *  @param[in]  suspend  非 0 表示 OTA 独占：普通系统提示音不再排队，
 *                       OTA 提示音 22/23/24 仍允许。
 */
void axk_audio_set_ota_suspend(uint8_t suspend);

/** @brief 按索引播放系统语音提示，并带有 ASR 控制。
 *
 *  @param[in]  index   语音提示索引（1 起）。
 *  @return     N/A
 *  @retval     N/A
 *  @note       按索引控制 ASR 使能：index 8 播放前关闭 ASR，index 2/5 播放后开启；
 *              其余索引不改变 ASR 状态。
 *  @see        axk_audio_set_sys_voic_index(), axk_audio_play_sys_voic_with_pcm()
 */
void axk_audio_play_sys_voic(int index);

/** @brief 播放系统语音提示，并将 Opus 解码为 PCM。
 *
 *  @param[in]  index   语音提示索引（1 起）。
 *  @return     N/A
 *  @retval     N/A
 *  @note       播放前将 Opus 编码的语音提示解码为原始 PCM，再经语音器件播放。
 *  @see        axk_audio_play_sys_voic(), axk_audio_set_sys_voic_index()
 */
void axk_audio_play_sys_voic_with_pcm(int index);

#ifdef __cplusplus
}
#endif

#endif /* AXK_RTC_AUDIO_H */
