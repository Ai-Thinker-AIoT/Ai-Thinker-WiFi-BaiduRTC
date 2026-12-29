/**
 * @file      axk_chip.h
 * @brief     BL616CL 参考配置：初始化接口
 * @author    Master-Yang
 * @date      2026-09-11
 * @version   1.0.0
 *
 * 芯片参考配置统一初始化入口：负责注入产品语音资源，
 * 参考硬件的外设初始化（LED/按键等）挂载于此。
 */

#ifndef AXK_CHIP_H
#define AXK_CHIP_H

/** 本地离线音色套数。 */
#define AXK_VOIC_ROLE_COUNT 3

/** 本地音色编号（与语音资源表一一对应）。 */
typedef enum {
    AXK_VOIC_ROLE_WWXH_ZH = 0,   /**< 湾湾女孩（默认） */
    AXK_VOIC_ROLE_XZPQ_ZH = 1,   /**< 小猪佩奇 */
    AXK_VOIC_ROLE_HLXNH_ZH = 2,  /**< 活力小男孩 */
} axk_voic_role_t;

/**
 * @brief  芯片参考配置初始化。
 * @return  0 成功；负值错误码
 */
int axk_chip_init(void);

/**
 * @brief  查询本地音色套数。
 * @return  音色套数
 */
int axk_chip_voice_role_count(void);

/**
 * @brief  查询当前本地音色编号。
 * @return  当前音色编号（0 起）
 */
int axk_chip_voice_role(void);

/**
 * @brief  切换本地音色并持久化。
 * @param[in]  role  音色编号（0 起）
 * @return  0 成功；-1 编号非法或存储失败
 */
int axk_chip_set_voice_role(int role);

#endif /* AXK_CHIP_H */
