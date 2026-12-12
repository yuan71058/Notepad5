/*
 * Notepad5 - Vim 模式（基础功能）
 *
 * 只在 Scintilla 的能力范围内实现：模态编辑 + 移动 + 操作符 + 文本对象 +
 * 寄存器 + 撤销重做 + 搜索 + 少量 : 命令。不含 Vimscript / :map / autocmd /
 * 插件体系，也不调用外部程序（:!cmd、:terminal、:make）。
 */

#ifndef NP2_VIM_MODE_H
#define NP2_VIM_MODE_H

#include <windows.h>

bool VimIsEnabled() noexcept;
void VimSetEnabled(bool bEnable) noexcept;
// 挂到编辑器窗口上（EditCreate() 里调用一次）
void VimInstall(HWND hwndEdit) noexcept;
// 主题变化后刷新模式角标
void VimRefreshTheme() noexcept;

#endif
