# HarmonyOS 侧载与使用说明

本仓库 `hujinlong989/neogecomp-hmos` 是 [neogeocomp](https://github.com/tmcleroy/neogecomp) 的 HarmonyOS（鸿蒙）侧载移植：
`ohos/` 是一个鸿蒙工程，编出一个 HAP，里面是启动器 + 156 款游戏的信息，Metal Slug（`mslug`）内置可玩，
其他游戏用你自己的 MAME ROM 集导入。实验性、个人维护，不附带任何游戏文件。

本页只讲怎么装、怎么用。构建细节见 [`ohos/README.md`](ohos/README.md)，项目本身见 [README.md](README.md)。

## 一、准备

| 项目 | 要求 |
| --- | --- |
| 设备 | HarmonyOS 6.1（API 23）及以上，arm64-v8a 手机或平板。已在 Mate 70 Pro 优享版（HarmonyOS 7.0.0.130 / API 26）验证 |
| 电脑 | DevEco Studio 6.1 或更新版本（含 hdc、签名工具），Windows 或 macOS |
| ROM | 你自己的 MAME 集：`neogeo.zip`（MVS 的 BIOS，所有游戏都读它）+ 想玩的游戏集（如 `mslug.zip`） |
| 连接 | 能传数据的 USB 线（或无线调试） |

ROM 集是运行的前提：HAP 里没有 BIOS 就一个游戏都起不来，所以本项目不提供现成 HAP 下载，需要自己构建。

## 二、构建 HAP

1. 把 `mslug.zip` 和 `neogeo.zip` 放进 `ohos/roms/`。
2. 把它们打进应用的 rawfile：

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\ohos\prepare-roms.ps1
   ```

3. 用 DevEco Studio 打开 `ohos/`，配置一次签名：
   File > Project Structure > Signing Configs > Automatically generate signature（需要登录华为开发者账号）。
   仓库里不提交任何证书、私钥或密码。
4. 构建：

   ```powershell
   .\ohos\build.ps1          # 或 devecocli build
   ```

产物为 `ohos/entry/build/default/outputs/default/entry-default-signed.hap`。

自动签名会绑定你的证书和设备，换一台设备要重新签名；HAP 里带着你自己的 ROM 集，**不要外传**。

## 三、侧载（安装）

### 1. 手机准备

设置 > 关于手机，连点“版本号”7 次打开开发者模式；在“系统和更新 > 开发人员选项”里打开 **USB 调试**。
插上电脑后，手机上弹出“是否允许调试”时选允许。

### 2. 用 hdc 安装

```powershell
hdc list targets                                        # 出现设备序列号说明连上了
hdc install -r .\ohos\entry\build\default\outputs\default\entry-default-signed.hap
hdc shell aa start -a EntryAbility -b com.example.myapplication
```

- `-r` 是覆盖安装，保留应用数据（已导入的 ROM、存档）。
- 卸载：`hdc uninstall com.example.myapplication`，sandbox 里的 ROM 和存档一起删除。

### 3. 或者直接用 DevEco / devecocli

在 DevEco Studio 里直接 Run，或用命令行：

```powershell
devecocli run --skip-build --device <设备序列号>
```

装不上时先看这几点：HAP 没签名或签名与设备不匹配（重新自动签名）、手机没允许调试、存储空间不足、
HAP 与设备 ABI 不符（工程只编了 `arm64-v8a` 和 `x86_64`）。

> 包名沿用模板的 `com.example.myapplication`。想换成自己的，改 `ohos/AppScope/app.json5` 的 `bundleName`
> 后重新构建，上面的 `aa start`、`install`、`uninstall` 命令里的包名也要一起改。

## 四、使用

1. **启动器**：打开 App 后左边是 156 款游戏的列表，右边是所选游戏的详情和两个按钮。
2. **Metal Slug**：直接点 **Start game**，`mslug` 已内置；也可以用 Choose ROM 换成你自己的 `mslug.zip`。
3. **其他游戏**：先在左边选中游戏（右侧会显示它的 ROM 集名，如 `ROM set: mslug2`），点 **Choose ROM (.zip)**，
   在系统文件选择器里选这个游戏对应的 MAME 集 zip。文件会被拷贝到应用自己的沙箱，所以不需要存储权限，
   也不会一直占用原文件。状态变为 `ROM ready` 后点 **Start game**。选错集合会在加载时报缺文件。
4. **触屏操作**（横屏）：
   - 左侧虚拟摇杆：方向
   - 右侧按钮：游戏自己的按键（最多四个，名称随游戏而定，Metal Slug 是射击 / 跳跃 / 手雷）
   - **Coin**：投币；**Start**：开始 / 暂停
   - **MENU**：游戏内菜单——即时存档与读档、画面与声音设置、重置、退出
   - 触屏按键贴在画面两侧（应用锁定横屏）；5 秒不碰会自动隐藏，点一下再出现
   - 设置里的 `Touch movement` 可以改成“跟随手指”，直接拖着角色走
5. **退出**：MENU > `Quit game`，点两次确认（第二次才生效），App 进程结束；重新打开回到启动器。
6. **切后台**：切走会自动暂停，回来接着跑；游戏运行时屏幕常亮。

目前只有触屏：SDL 的 OpenHarmony 后端还没有手柄支持，蓝牙手柄插上也用不了。

界面语言跟随系统：中文系统上启动器全中文，游戏内菜单的标题、按钮和提示也是中文（长帮助段落暂时仍是英文）；
系统是其他语言时显示英文，菜单沿用原来的点阵字。`hdc` 里可以看当前识别的语言：`hdc hilog | Select-String neogeocomp`。

## 五、数据、存档与日志

应用的数据都在自己的沙箱里，`filesDir` 下：

```
/data/app/el2/100/base/com.example.myapplication/haps/entry/files/neogeocomp-mslug/
  launch.txt      启动器写的选择（id=… / rom=…）
  rom/            打包进来的 mslug.zip、neogeo.zip 和你导入的其他游戏集
  saves/          即时存档
  logs/           日志
```

debug 构建可以用 hdc 直接取（release 包读不到沙箱）：

```powershell
hdc shell ls /data/app/el2/100/base/com.example.myapplication/haps/entry/files/neogeocomp-mslug
hdc file recv /data/app/el2/100/base/com.example.myapplication/haps/entry/files/neogeocomp-mslug/logs .\logs
```

白屏、黑屏、闪退时先看日志：

```powershell
hdc hilog | Select-String "neogeocomp|NeoLauncher"
```

## 六、已知限制

- 只支持触屏操作；SDL 的 OpenHarmony 后端没有手柄后端。
- 在线对战在这个构建里关闭；回放、训练模式、作弊、着色器都还没在鸿蒙上验证过。
- 只在一台手机上验证过（Metal Slug 1/2、触屏、音频、59.2fps）；其他机型、平板、2-in-1、TV 和其余 154 款游戏都还没上机跑过。
- 最新 156 游戏构建的音频还没重新听过。
- 低端 GPU 掉帧时，可以进菜单的 Display 页，把 `Renderer` 从 GPU 换成 Software 试试。

## 七、反馈

在 [issues](https://github.com/hujinlong989/neogecomp-hmos/issues) 里写明机型、系统版本、ROM 集名和具体现象（能附上
`hdc hilog` 里的相关行最好）。项目是 GPL-3.0-only，改造后的二进制也要按同样许可证发布。
