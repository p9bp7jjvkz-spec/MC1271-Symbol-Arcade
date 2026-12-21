# 龙马 · MC1271 STUDIO 符号街机

一款用点、表情和字符拼出场景的离线 Windows x64 小游戏合集。小人的脸、身体和手脚逐帧组合，迷宫怪物也是字符拼出来的。没有贴图、联网账号或外部游戏运行库。

[下载 Windows 版 / Download](https://github.com/p9bp7jjvkz-spec/MC1271-Symbol-Arcade/releases/latest)

## 12 个玩法

1. **霓虹迷宫**：程序生成可达路线，收集芯片，放出脉冲暂时冻结怪物，再找出口。
2. **像素贪吃蛇**：让蛇增长，避开墙和尾巴。
3. **光轨乒乓**：用球拍角度打败电脑。
4. **棱镜打砖块**：反弹清掉 25 块砖。
5. **星舰防线**：射击敌机，别让它们越线。
6. **流星躲避**：在越来越密的流星雨中存活。
7. **晶矿快递**：限时收集，躲避会扣时间的警戒球。
8. **记忆矩阵**：复现亮灯顺序。
9. **闪电反应**：等绿灯，记录五轮平均反应时间。
10. **熄灯回路**：翻转对应灯和相邻灯。
11. **八格拼图**：把数字排到正确位置。
12. **跃过天际线**：跳过不断加速靠近的障碍。

## 操作

双击 EXE，开场过后用方向键加 Enter 或鼠标选关。移动常用 WASD 或方向键；空格用于发射、跳跃或迷宫脉冲。P 暂停、R 重开、Esc 返回、F11 全屏。最高分只保存在本机 `%LOCALAPPDATA%\MC1271-Neon-Arcade\scores.dat`。

## 构建 / Build

Windows 10/11 x64；需 PowerShell 和 Zig 0.13.0（提供 Clang、链接器和目标环境）。

```powershell
pwsh -NoProfile -File .\build.ps1
```

C++20 实现 12 种规则、Win32 窗口与字符渲染；`kernel.S` 是实际链接并调用的 x64 ASM（随机数和区间碰撞）。构建脚本会走程序自测入口。个人编译结果默认无签名。官方发行的 EXE 带 Authenticode 签名，仓库与源码 ZIP 不包含任何证书文件、签名私钥或签名工具。

离线单人游玩 · Portable single-player games

玩法参考：[SUPER PAC-MAN 官方演示](https://www.youtube.com/watch?v=jhRcedWChOc) 的追逐与道具节奏、[哔哩哔哩的电路贪吃蛇](https://www.bilibili.com/video/av887383278/) 的格点移动与自碰逻辑。没有复制原游戏地图、角色、视频、声音或代码。


## 实机渲染 / In-engine preview

![菜单](menu-preview.png)
![霓虹迷宫](maze-preview.png)
