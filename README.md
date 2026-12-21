# WoWS Linux

《战舰世界》Steam 版中文聊天兼容工具。适用于 Linux 上使用 Proton、XWayland 和 Fcitx5 的玩家。

**适用症状**：能看到输入法候选框，选择汉字后，游戏输入框仍然是空的，但手动粘贴中文有效。已在 NixOS、Hyprland、Fcitx5 Rime 和 Proton Experimental 的港口聊天框验证。候选框位置仍由 XIM 决定。

## 先检查游戏设置

1. Steam 库 → 战舰世界 → 属性 → 通用 → 语言，选择简体中文，等 Steam 完成更新后重新启动游戏。游戏内部的简体中文资源名是 `zh_sg`。
2. 如果队友的文字仍然不显示，检查游戏语言、中文字体和 `user_preferences.xml` 中已有的 `enableLanguageBar` 设置。需要修改时先退出游戏并备份，将该项设为 `1`。
3. 确认 Fcitx5 已启动，游戏继承 `XMODIFIERS=@im=fcitx`，并且 `LC_CTYPE=zh_CN.UTF-8 locale charmap` 输出 `UTF-8`。NixOS 可在 `i18n.supportedLocales` 中保留原有语言并加入 `zh_CN.UTF-8/UTF-8`。若 Steam 使用的语言库缺失中文，可单独设置启动选项：

   ```sh
   nix-build '<nixpkgs>' -A glibcLocales -o "$HOME/.local/share/wows-locales"
   ```

   ```text
   LOCALE_ARCHIVE_2_27="$HOME/.local/share/wows-locales/lib/locale/locale-archive" %command%
   ```

## 安装 Fcitx5 模块（NixOS）

在仓库根目录构建：

```sh
nix-build -E 'with import <nixpkgs> {}; callPackage ./wows-ime {}'
```

把仓库放到 NixOS 配置目录下的 `wows-linux/`。以下为配置片段；已有输入法配置时，只需把模块追加到现有 `addons`，保留原输入法。使用 Git flake 时确保源码包含在 flake 输入中。

```nix
{ pkgs, ... }:
{
  i18n.inputMethod = {
    enable = true;
    type = "fcitx5";
    fcitx5.addons = [
      pkgs.fcitx5-rime
      (pkgs.callPackage ./wows-linux/wows-ime { })
    ];
  };
}
```

应用系统配置并重新登录桌面。启用时先在港口打开聊天输入框，用自己的输入法切换键输入 `zhongwen`，选中“中文”，确认文本出现在草稿中，再用退格清除。模块不会按回车、加入对局或发送消息。

## 剪贴板和隐私

如果当前剪贴板带有 `x-kde-passwordManagerHint` 敏感标记，模块会跳过本次上屏，不读取或替换剪贴板内容。请先复制一段普通文字再选词。

模块只接管 `wine64-preloader` 的 XIM 提交，且焦点窗口的 `WM_CLASS` 必须是 `steam_app_552990`。它跳过标记为密码或敏感的输入上下文，通过本地套接字将选词交给后台进程，并模拟 Ctrl+V。单次不处理换行或超过 4096 字节的文本。

**临时文本会经过系统剪贴板。** 进程会标记敏感数据，粘贴后在内容仍匹配时恢复原来的一个 MIME 表示。富文本、多格式和剪贴板所有权不能完整还原。其他剪贴板管理器仍可能保存选词。切换窗口或同时复制可能中断上屏；不要用它输入秘密。

使用 Clipse 的玩家可用 `clipse-watch.nix` **替换** `clipse -listen`，而不是同时运行两者。需要 `clipse --wl-store` 可用且 `clipse` 在 PATH 中。过滤器在游戏粘贴和恢复期间暂停保存历史，也会跳过这个短窗口内的其他复制。它不清理已有记录。

```sh
nix-build -E 'with import <nixpkgs> {}; callPackage ./clipse-watch.nix {}' -o result-watch
./result-watch
```

可将该可执行文件加入桌面自启动。历史快捷键由桌面决定，例如 Hyprland Lua 配合 Ghostty：

```lua
hl.bind("ALT + v", hl.dsp.exec_cmd("ghostty --class=clipse --title=clipse -e clipse"))
```

## 卸载

移除 Fcitx5 addon，恢复原有剪贴板监听命令，重新应用配置并登录。若使用了可选的 Steam 启动选项，也请移除。

## 许可证

[GNU General Public License v3.0 only](LICENSE)（`GPL-3.0-only`）。非官方项目，不包含客户端或游戏资源。
