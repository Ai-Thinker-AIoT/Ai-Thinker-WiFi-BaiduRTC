/**
 * @file      axk_hal_factory_ota.h
 * @brief     恢复出厂 HAL —— 出厂固件包下载与启动槽提交契约。
 * @author    Master-Yang
 * @date      2026-11-30
 * @version   1.0.0
 *
 * 恢复出厂需要把平台登记的出厂固件写回设备并切换启动槽。下载与校验、
 * 启动槽提交拆成两步：提交成功并回读确认后由 app 层清理配置，保证重启后
 * 直接运行出厂固件（只重启一次）。
 *
 * 约束：
 * - download 阻塞执行，内部完成整包重试；只接受剥离平台包头后为合法
 *   BFNP/FCFG 镜像的固件，调用方需先进入 OTA 独占并停止会话业务；
 * - commit 只接受同一次启动内 download 成功后的调用，并在切槽后从 Flash
 *   回读分区表确认活动槽翻转、条目长度一致；
 * - 下载只写 FW 分区的非活动槽，不碰当前运行槽与 media。
 */

#ifndef AXK_HAL_FACTORY_OTA_H
#define AXK_HAL_FACTORY_OTA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 返回值约定：0 成功，负值为错误码。 */
#define AXK_HAL_FACTORY_OTA_OK               0
#define AXK_HAL_FACTORY_OTA_ERR_UNSUPPORTED  (-1)  /* 目标芯片不支持 */
#define AXK_HAL_FACTORY_OTA_ERR_NET          (-2)  /* 建连、收发或响应异常 */
#define AXK_HAL_FACTORY_OTA_ERR_NO_PACKAGE   (-3)  /* 平台无出厂包 */
#define AXK_HAL_FACTORY_OTA_ERR_BAD_PACKAGE  (-4)  /* 包头或长度不合法 */
#define AXK_HAL_FACTORY_OTA_ERR_NO_SPACE     (-5)  /* 固件超出备份槽容量 */
#define AXK_HAL_FACTORY_OTA_ERR_FLASH        (-6)  /* 擦除、写入或回读失败 */
#define AXK_HAL_FACTORY_OTA_ERR_VERIFY       (-7)  /* MD5 校验不一致 */
#define AXK_HAL_FACTORY_OTA_ERR_NOT_READY    (-8)  /* 未完成有效下载 */
#define AXK_HAL_FACTORY_OTA_ERR_COMMIT       (-9)  /* 启动槽切换失败 */

/**
 * @brief  下载平台登记的出厂固件到非活动 FW 槽并校验（阻塞）。
 *
 * 请求参数使用产品 Key、设备 MAC 与当前固件版本；平台返回的包在剥离
 * 一层 169 字节平台头后必须以 BFNP/FCFG 开头，否则按坏包拒绝，不写槽。
 *
 * @return  AXK_HAL_FACTORY_OTA_OK 成功；负值为上列错误码
 */
int axk_hal_factory_ota_download(void);

/**
 * @brief  把本次已下载校验的备份槽切换为启动槽并回读确认；不重启。
 *
 * 须在同一次启动内、download 成功之后调用。切换前清除与 FW 备份槽
 * 重叠的 mfg 分区条目；切换后回读分区表，只有活动槽确实切到备份槽
 * 且条目长度一致才返回成功。
 *
 * @return  AXK_HAL_FACTORY_OTA_OK 成功；负值错误码
 */
int axk_hal_factory_ota_commit(void);

#ifdef __cplusplus
}
#endif

#endif /* AXK_HAL_FACTORY_OTA_H */
