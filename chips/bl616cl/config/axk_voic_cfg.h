/**
 * @file      axk_voic_cfg.h
 * @brief     角色语音资源选择器
 * @author    AXK Team
 * @date      2025-11-18
 * @version   0.1
 *
 * @copyright Ai-Thinker co.,ltd (c) 2025
 *
 * BL616CL 编入三套角色语音，运行时按角色编号切换（见 axk_chip.c）。
 * 每套均为 10 kbps 变长帧（每帧 1 字节长度 + Opus 包）。
 */

#ifndef AXK_VOIC_CFG_H
#define AXK_VOIC_CFG_H

#include "voice/WWXH_Zh_voic.h"
#include "voice/XZPQ_Zh_voic.h"
#include "voice/HLXNH_Zh_voic.h"

#endif /* AXK_VOIC_CFG_H */
