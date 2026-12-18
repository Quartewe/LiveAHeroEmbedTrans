# Live A Hero Embed Trans

[Live A Hero Embed Trans](https://github.com/Quartewe/LiveAHeroEmbedTrans) 是 Live A Hero 的 Android 剧情翻译模块。它在游戏内读取正文和选项，将译文写回原剧情窗口。项目与 [HousamoEmbedTrans](https://github.com/Quartewe/HousamoEmbedTrans) 共享 Git 历史，独立维护游戏适配和数据。

| 适配项 | 当前值 |
| --- | --- |
| 游戏 | `jp.co.lifewonders.liveahero`，4.17.2（975），arm64-v8a |
| 模块 | `com.quarty.liveaheroembedtrans` |
| 975 归档 Build ID（取证用） | `0d28b22d6b945fb52304c9ad82a8b1fc300de140` |

## 快速开始

1. 从[本仓库的发布页](https://github.com/Quartewe/LiveAHeroEmbedTrans/releases)选择对应安装包。ARM64 手机使用 `arm64-v8a`，使用 Houdini 的 x86_64 模拟器选 `x86-houdini`。安装前先查看下方的签名说明。
2. 打开模块，在首页选择接入方式。LSP 用户在 LSPosed 中启用模块并勾选 Live A Hero。Root 用户给模块授予 su 权限，保持翻译服务运行，再启动游戏。切换接入方式后请重启游戏。
3. 在设置中填写翻译接口、模型、凭据和目标语言。进入剧情后，可以在任务页查看翻译进度，在管理页查看已同步的剧情。使用会覆盖系统提示词的中转服务时，可开启「将系统提示词合并到用户消息」。默认关闭。
4. 在「剧情捕获与同步 → 剧情设置」中选择是否显示原文／译文按钮，以及正文溢出时增高窗口或调整间距与字号。重启游戏后生效。普通窗口和 Echo 窗口都已接入。切换仅影响游戏显示，自动播放和回放由游戏提供。

模块在游戏启动时从已加载的 IL2CPP 镜像解析接口和布局，生成进程内快照。无需导入版本地址表。启动失败时请检查首页原因，保持游戏连接并从设置页导出日志。升级模块后应重启游戏，让新代码生效。

[功能与设置](docs/features.md) · [数据目录](docs/file-layout.md) · [游戏层开发](docs/game-layer-development.md)

## 安装包签名

> [!WARNING]
> 未配置签名 Secrets 时，本仓库的 Release APK 使用**公开测试签名**，仅供社区测试。密钥随源码公开，任何人都可以签出相同指纹的安装包。请从可信的发布页下载，尤其是在授予 Root 权限前。证书指纹只能用于核对签名是否一致，不能证明包的来源。

发布说明会列出实际签名证书的 SHA-256。使用同一签名、包名和递增版本号时可以覆盖升级。切换到维护者自己的签名时，请**先导出需要保留的剧情、词典等数据，卸载旧版后重新安装**。卸载会清除模块私有数据。[Android 应用签名说明](https://developer.android.com/studio/publish/app-signing)

公开测试证书 SHA-256 为 `c4cf3c89d1ebaa0e27902f1118cb6fea09341948317ee1f3d0c87f8cc6e664c9`。

维护者在 GitHub Actions 的仓库 Secrets 中配置以下四项即可自动切换到私有签名。请自行保管正式密钥，勿将其加入仓库。

| Secret | 内容 |
| --- | --- |
| `SIGNING_KEYSTORE_BASE64` | 正式 keystore 文件的单行 Base64 |
| `SIGNING_STORE_PASSWORD` | keystore 密码 |
| `SIGNING_KEY_ALIAS` | 签名密钥别名 |
| `SIGNING_KEY_PASSWORD` | 签名密钥密码 |

[发版工作流](.github/workflows/release.yml)由版本标签触发。四项全部为空时使用仓库内固定的 `tools/signing/lah-public-test.jks`。只填部分、密钥无效或两种 APK 的证书不一致时停止发布。两条签名路径都执行 `assembleRelease` 并保留 `RelWithDebInfo` 原生符号。本地 Debug 签名独立于该流程。

## 本地开发

在 Windows 上按运行环境选择构建参数。

```powershell
.\gradlew.bat :app:assembleDebug -PhetVariant=arm64-v8a
.\gradlew.bat :app:assembleDebug -PhetVariant=x86-houdini
```

每次构建生成 `app/build/outputs/apk/debug/app-debug.apk`。两个版本都包含 ARM64 业务库和 bootstrap；ARM64 版携带 ARM64 helper 与 ShadowHook 2.0.0，x86-houdini 版携带 x86_64 helper 与 ShadowHook 1.0.10。CMake 配置时获取 AndKittyInjector、KittyMemoryEx 的 main，源码保存在构建缓存，网络可访问 GitHub 是配置依赖。

## 剧情与数据

- 单表存在多段独立剧情时，模块按标签跳转关系划分 Scene，合并对应的战斗前后段。无法确认独立入口时保留整表。已有整表译文在拆分后逐项匹配，匹配完整才复用。
- 正文和选项逐条检查目标语言官译。只有全部非空来源都已覆盖才跳过翻译。批量获取会展开当前剧情资源中的其他话，另一本活动、章节或单独打包的尾声需要分别进入。
- 内置角色词典、术语和剧情预设为空。可以导入本地文件。社区译文入口、模块更新检查和游戏更新均停用，GitHub 仓库入口可用。
- 新捕获的 Scene 和请求省略 `game_version`，已有文档仍可读取。游戏私有目录及共享 Java 命名空间保留历史名称。

### 验证记录

MuMu 上的 LAH 4.17.2 已有运行时快照初始化成功记录。《白羽の矢》曾验证正文、选项、换行和 ruby 回写。第 3 话只有 1/453 条官译，仍捕获 386 条正文和 67 个选项。批量获取 `event_battleship_1` 至 `event_battleship_8` 共 2854 项。

窗口排版、原文切换和 LSP 加载方式的最新改动仍需在目标设备上核对，特别是 Echo 窗口及 ARM64 真机。

## 同步上游

默认分支是 `lah`，与 HET 的共同起点为 `067170a3`。本分支已移植 `58efd1f2` 的 LSP 解压库加载修复和 `bbb531e1` 的提示词合并及输出协议提示。维护时先检查上游提交和实际文件，再挑选公共改动。`res:` 通常是 Housamo 数据，其他前缀也可能包含专属配置。保留 LAH 包名、运行时契约、词典、预设和更新开关。

[tools/wiki](tools/wiki/README.md) 仅存放 Housamo 上游工具，不能用于生成 LAH 角色数据。
