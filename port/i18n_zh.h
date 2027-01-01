// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogeocomp.
//
// The port's words in Chinese (port/i18n.h): each English text, then what it is in Simplified Chinese. The common
// items (rows, values, hints); a text left out stays as it is. The long descriptions are left in English for now.
#pragma once

#include "../recomp-common/i18n.h"

namespace port {

inline constexpr recomp::i18n::Entry kChinese[] = {
    // Online (the match's own menu and its rows)
    {"Online match", "联机对局"},
    {"Match", "对局"},
    {"Leave the match", "离开对局"},
    {"Leave the match (play alone)", "离开对局（单人游玩）"},
    {"Stop watching", "停止观战"},
    {"Preferred side", "优先位置"},
    {"No preference", "无偏好"},
    {"Player 1", "1P"},
    {"Player 2", "2P"},
    {"Training (for both)", "训练（双方）"},
    {"Back to Versus", "返回对战"},
    {"Rematch", "再战一场"},
    {"Rematch: asked", "已请求再战"},
    // Input latency
    {"Input latency", "输入延迟"},
    {"Early frame (experimental)", "提前一帧（实验性）"},
    {"One frame less (experimental)", "少一帧（实验性）"},
    // The sound's own
    {"From a Neo Geo CD…", "来自 Neo Geo CD…"},
    // View in 3D
    {"VIEW IN 3D", "3D 查看"},
    {"What is in the picture", "画面内容"},
    {"The board's layers", "基板图层"},
    {"hidden", "隐藏"},
    {"Players", "玩家"},
    {"Enemies", "敌人"},
    {"Characters", "角色"},
    {"Shots", "弹丸"},
    {"Stage in front", "前景舞台"},
    {"Stage behind", "背景舞台"},
    {"Shadows and the rest", "阴影及其他"},
    {"Readout", "读数"},
    {"Panel", "面板"},
    {"Objects", "物体"},
    {"Left stick / arrows / drag: turn", "左摇杆 / 方向键 / 拖动：旋转"},
    {"Right stick / WASD / right drag: move", "右摇杆 / WASD / 右键拖动：移动"},
    {"Triggers / Q E / wheel: zoom", "扳机键 / Q E / 滚轮：缩放"},
    {"Up Down / PgUp PgDn: choose a layer", "上下键 / PgUp PgDn：选择图层"},
    {"A / Space: hide or show it", "A / 空格：显示或隐藏"},
    {"Left Right / - =: spread", "左右键 / - =：展开"},
    {"X / Tab: other layers", "X / Tab：其他图层"},
    {"Y / R: from the front", "Y / R：正面"},
    {"RB / F12: photo", "RB / F12：截图"},
    {"LB / H: hide this list", "LB / H：隐藏此列表"},
    {"B / Esc: back", "B / Esc：返回"},
    {"Start / P: play in 3D", "Start / P：以 3D 游玩"},
    {"Scenery", "景物"},
    {"Fix layer", "固定层"},
    {"Backdrop", "背景"},
};

} // namespace port
