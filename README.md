<!-- markdownlint-disable MD033 MD041 -->
<div align="center">

# LIVE A HERO EMBED TRANS

基于 **[ShadowHook](https://github.com/bytedance/android-inline-hook)**，支持 **[LSPosed](https://github.com/LSPosed/LSPosed)** 和普通 Root 接入的 Live A Hero（ライブ・ア・ヒーロー！）注入式剧情翻译

该项目旨在不破坏游戏体验的情况下尽可能的提供高质量的剧情翻译服务

该项目不收费 **<font color="red">不等于</font>** api调用不付费

[此处下载](https://github.com/Quartewe/LiveAHeroEmbedTrans/releases)

</div>

## 目录

- [快速开始](#快速开始)
- [功能亮点](#功能亮点)
- [安装包签名](#安装包签名)
- [开发文档](#开发文档)
- [问题反馈](#问题反馈)
- [构建](#构建)
- [许可证](#许可证)
- [致谢](#致谢)

## 快速开始

使用本项目前，请先阅读 Live A Hero 游戏内的官方利用规约。
本项目通过注入方式提取、翻译并修改游戏剧情文本，未经权利人许可的使用可能涉及以下风险：

| 涉及行为 | 风险说明 |
| --- | --- |
| 提取剧情、保存 Scene JSON、翻译正文并回写游戏内存 | 可能违反禁止未经许可加工、修改、编辑或复制游戏内容的相关条款 |
| LSPosed / LSPatch 注入、Root 挂载、ShadowHook 拦截与内存回写 | 可能被运营方视为程序修改或干扰服务运行的行为 |
| 剧情原文、译文或官方资料的二次传播 | 是否构成侵权取决于具体内容、授权及适用法律 |

依据官方利用规约，运营方可以在不事先通知的情况下 **<font color="red">限制、停止账号使用或删除账号</font>**。开源、免费及学习用途不等于获得官方授权，条款内容及解释以官方原文为准。

**<font color="red">本项目为非官方工具，使用本项目可能导致游戏账号受到限制、暂停或封禁。请在充分了解相关风险后，自行决定是否使用。项目作者不承诺账号安全，也无法协助解除游戏运营方实施的账号处罚。</font>**

### 1. 如何安装

从 [Releases](https://github.com/Quartewe/LiveAHeroEmbedTrans/releases) 下载发布附件：ARM64 手机使用 `LiveAHeroEmbedTrans-v版本号-arm64-v8a.apk`，x86_64 模拟器使用 `LiveAHeroEmbedTrans-v版本号-x86-houdini.apk`。`Source code` 是源码压缩包，不是安装包；若尚无 APK 附件，可参考下方构建说明自行构建。安装前请先阅读下方[安装包签名](#安装包签名)说明。

| 项目 | 当前要求与范围 |
| --- | --- |
| Android | 最低 Android 9（API 28） |
| 架构 | 游戏业务库为 ARM64；x86_64 模拟器使用系统已有的 ARM64 NativeBridge 转译能力 |
| 游戏 | Live A Hero（ライブ・ア・ヒーロー！），包名 `jp.co.lifewonders.liveahero`（已核对 4.17.2 / 975） |
| 模块包名 | `com.quarty.liveaheroembedtrans` |
| 游戏接口适配 | 启动时解析实际加载的 IL2CPP 镜像；必需接口、布局或调用点不匹配时报告启动失败 |
| 模块环境 | LSP 模式使用 LSPosed 或下文的 LSPatch；Root 模式使用普通 su，按设备选择对应发布包 |

按接入环境选择下面的安装方法，下称该应用（Live A Hero Embed Trans）为 `LAHET`。

### 运行时架构说明

游戏接口在启动时从当前加载的 IL2CPP 镜像解析并生成进程内快照，无需下载或导入运行时地址资源。接口、布局或调用点无法确认时，本次业务初始化会停止并在首页显示原因。

升级应用后，请完全退出并重启仍在运行的游戏，加载新版模块。新捕获的 Scene 和翻译请求省略 `game_version`，已有带版本字段的 Scene 仍可正常读取。

#### Root 环境 LSPosed 用户

1. 安装 LAHET APK，在 LSPosed 中启用 Live A Hero Embed Trans 模块。
2. 作用域勾选 Live A Hero（`jp.co.lifewonders.liveahero`）。
3. 完全退出并重新启动游戏，使模块生效；若框架提示重启，按其提示操作。
4. 打开 LAHET、授予通知权限，确认启动游戏后 LAHET 首页显示“游戏已连接”，再进行下面的接口配置。

#### 普通 Root 用户

1. 安装完整的 LAHET APK，在 **主页状态卡片下方 → 接入方式** 选择 **Root**，点选后自动保存。
2. 在 Root 管理器中允许 LAHET 使用 Root。这一步可以在游戏关闭时完成。
3. 授权通过后，正常打开游戏。如果游戏已经连接，切换设置后可以继续玩，下次打开游戏时会使用所选方式。
4. 在主页查看游戏连接状态，游戏端口就绪后显示已连接。未连接时，先检查 Root 管理器是否允许 LAHET 使用 Root；修正权限后再次进入 LAHET 重试。仍未连接时，可导出日志查看挂载原因。

关闭 LAHET 页面后，翻译服务仍在运行就会继续等待游戏；服务结束时 Root 辅助进程退出。LAHET 不代为启动或强制停止游戏。服务重连复用游戏中的现有运行时，不重复安装 Hook。

Root 模式通过 CMake FetchContent 引用 [AndKittyInjector](https://github.com/MJx0/AndKittyInjector) 核心，不需要 Magisk、Zygisk 或 LSPosed，不修改游戏 APK。它要求系统允许 su 访问目标进程。`arm64-v8a` 包使用 ARM64 挂载器和 ShadowHook 2.0.0；`x86-houdini` 包使用 x86_64 挂载器和 ShadowHook 1.0.10，通过模拟器已有的 NativeBridge 加载 ARM64 游戏模块。安装包与宿主架构不匹配时，LAHET 会提示安装对应版本。挂载失败会保留失败阶段；需要重启时界面会提示。

#### 非 Root 环境 LSPatch 用户

在安装 LAHET 之前，先完成安装 [Shizuku](https://shizuku.rikka.app/zh-hans/) 与 [LSPatch](https://github.com/JingMatrix/LSPatch) 这两个应用，并打开开发者模式。

**请在操作前务必在游戏内做好<u>账号引继或数据备份</u>，此过程会<u>重新安装</u>游戏本体，在以后每次更新游戏后也需要进行<u>相同操作</u>。**

1. 安装下载好的 LAHET APK。
2. 按照 `Shizuku` 的配置流程开启调试权限，完成 `Shizuku` 的启动。
3. 启动后在 `LSPatch` 里获取 `Shizuku` 授权。
4. 在 `LSPatch` 搜索并点击 `Live A Hero`（`jp.co.lifewonders.liveahero`）。
5. 进入页面后保持修补模式为 `本地模式`，点击修补，并按提示完成修补后 APK 的安装。
6. 完成修补后点击游戏条目，在模块下勾选 `Live A Hero Embed Trans`，然后点击应用。
7. 先打开 `LAHET`，**授予通知权限**（用于状态提示与交互操作），等待状态变成 `等待游戏连接`。
8. 打开游戏本体，等待 `LAHET` 首页状态变成 `游戏已连接`。

### 2. 如何使用

#### 配置翻译接口

进入 **LAHET → 设置 → 翻译服务**，填写以下内容，最后点击“保存设置”：

| 设置 | 如何填写 |
| --- | --- |
| 协议 | 按服务方提供的接口选择 OpenAI 兼容或 Anthropic Messages |
| Base URL | 填服务方提供的 API 基础地址，而非网页聊天地址。例如 OpenAI 兼容服务可能提供 `https://你的服务域名/v1`；LAHET 会补齐对应请求端点 |
| API Key | 填所选服务的调用凭据 |
| 模型 | 填服务方要求的完整模型 ID，也可以直接查询服务商模型列表后选择 |
| 目标语言 | 选择希望显示的译文语言，或填写自定义语言 |
| 输出长度与上下文上限 | 按模型及服务方实际限制设置，应用默认值不保证适合所有模型 |

使用会覆盖或丢弃 `system` 消息的中转服务时，可开启 **将系统提示词合并到用户消息**（默认关闭）。流式输出和结果修复等设置在“翻译与修复”中调整。初次使用可以先保留默认提示词；自定义时需保留要求的输出格式。API 请求、重试和摘要可能产生服务方费用。

在 **设置 → 剧情捕获与同步 → 剧情设置** 中可选择是否显示原文／译文切换按钮，以及正文溢出时增高对话框或调整字距、行距与字号（普通窗口和 Echo 窗口均已接入，重启游戏后生效；切换仅影响游戏显示，自动播放和回放由游戏原生提供）。

#### 完成第一次翻译

1. 在系统的 LAHET 应用信息中检查电池和后台活动限制，允许后台运行；系统提供自启动或后台锁定选项时，可按需开启。不同厂商入口不同，这些设置也不保证进程永远不被系统停止。
2. 打开 LAHET，再进入游戏，确认首页显示“游戏已连接”。
3. 进入需要翻译的剧情，到 LAHET“任务”页查看是否生成任务。若出现恢复或排序选择，先完成对应操作。
4. 任务进入翻译后，可回到游戏阅读。译文会尝试更新到游戏中，实际显示时机取决于模型输出进度和游戏运行状态；非流式模式可能要等待完整响应。
5. 若未出现译文，先查看任务详情中的状态与原因，再按下面的排查表处理，避免反复重跑。

#### 剧情与上下文

- **Scene（剧情）**：一段剧情及其译文，例如活动中的一节故事。
- **Context（剧情上下文）**：按顺序串联多个 Scene，为后续翻译提供前情，例如一整期活动。
- **Group（上下文分类）**：组织多个 Context，例如把同一系列的多期活动或主线归在一起。

Scene 由剧情捕获生成，不需要手工创建。单张游戏剧情表包含多段独立剧情时，模块会按标签跳转关系划分 Scene 并合并对应的战斗前后段；正文与选项逐条检查目标语言官译，仅在全部非空来源都已有官译时跳过翻译。首次体验单段翻译不必先创建 Context 和 Group；需要关联前情时，在管理页创建或选择对应上下文并“设为活跃”。“活跃”决定后续任务的关联方向，不代表正在运行任务；出现历史映射错误时，按任务详情检查关联关系。

LAHET 服务首次初始化会导入内置预设，可在“管理”页查看主线第 2 部第 4 章《灾蕾的繁茂篇》（含 13 话主线、3 篇支线及对应上下文），理解译文、摘要和关联关系。导入本身不会请求翻译 API；主动重跑或生成摘要仍可能产生费用。预设只初始化一次，覆盖安装不会自动恢复用户已删除的内容。当前版本的内置角色词典和游戏术语为空，社区译文入口暂未启用；可在管理页导入本地文件或自行维护。完整的设置用途、任务状态与操作说明见 [功能说明](docs/features.md)。

### 3. 常见问题

| 现象 | 优先检查 |
| --- | --- |
| 一直等待游戏连接 | 模块是否启用、作用域是否为 `jp.co.lifewonders.liveahero`、接入方式是否匹配，以及是否完全退出并重启游戏 |
| 首页提示游戏启动失败 | 检查首页显示的失败原因，保持游戏连接并从设置页导出日志，核对 IL2CPP 镜像解析是否异常 |
| 进入剧情没有新任务 | 查看捕获是否暂停、是否已有本地译文或全部已有目标语言官译；同时检查任务筛选和最近任务记录 |
| 任务一直等待 | 查看是否等待恢复排序、前序摘要、可用并发额度或用户处理；等待不一定表示请求已发出 |
| API 或校验失败 | 查看任务详情中的错误，核对协议、地址、凭据、模型及长度限制；使用中转服务时可尝试开启“将系统提示词合并到用户消息” |
| 等待保存到模块 | 根据详情处理原始剧情缺失或冲突；已有完整结果会重试保存，不必因此重新翻译 |
| 等待游戏同步 | 保持游戏连接并处理同步冲突；游戏确认保存不等于当前页面已经刷新 |
| 切换应用后进度停住 | 检查 LAHET 后台限制；游戏自身暂停或冻结也可能推迟画面回写 |

### 4. 如何更新

- **更新 LAHET**：应用内更新检查已启用，可在首页查看最新稳定版本并前往发布页下载。使用相同签名的新版 APK 覆盖安装即可保留应用数据；更新后完全退出并重启 LAHET 和游戏，确认模块仍启用。若遇到签名不一致或从公开测试签名切换到维护者私有签名，**请先导出需要保留的剧情、词典等数据，卸载旧版后再安装**。
- **更新游戏**：游戏本体及资源请通过官方渠道更新（应用内游戏／OBB 更新功能在 LAH 中停用）。由于模块在启动时动态解析 IL2CPP 接口，通常无需额外下载地址表；LSPosed 用户核对模块和作用域，LSPatch 用户需对新版游戏重新修补并安装。

## 功能亮点

- **游戏内显示译文与原文切换**：直接读取剧情正文和选项回写到原剧情窗口（支持普通窗口与 Echo 窗口），提供原文／译文一键切换，以及正文溢出时自动／手动增高对话框或调整字距、行距与字号。
- **单表多剧情拆分与官译过滤**：单表存在多段独立剧情时按跳转关系拆分 Scene 并合并战前战后段；逐条检查目标语言官译，避免误跳过仅含部分官译的剧情。
- **结合剧情上下文翻译**：整理选项、分支与合流关系，结合角色词典、术语和历史摘要，为模型提供理解剧情所需的背景。
- **自选模型与提示词**：支持 OpenAI 兼容接口和 Anthropic Messages 接口，可配置服务地址、模型、目标语言、提示词、输出长度上限，并支持“将系统提示词合并到用户消息”以兼容中转服务。
- **流式与非流式可选**：支持流式接收并逐块尝试回写已校验的译文，也可以等待完整响应后处理；实际显示时机取决于模型输出和游戏运行状态。
- **后台执行与并发任务**：翻译由 LAHET 服务执行，可配置 API 并发数；同一上下文可选择等待前序摘要、不等待，或携带尚未产生摘要的完整原文。后台运行仍受 Android 系统限制。
- **译文保存与复用**：剧情和译文保存到本地，重进剧情时可复用已有结果；完整结果保存或游戏同步失败时保留结果重试相应步骤，无需因此重新请求翻译。
- **任务与剧情管理**：支持任务取消、重跑、删除和启动恢复排序，以及剧情、上下文和分类管理；同步冲突可由用户确认处理。
- **输出校验与修复**：检查模型输出的结构与内容完整性，支持配置网络重试及结果修复次数，失败原因可在任务中查看。
- **批量获取与日志导出**：支持批量获取当前剧情资源中包含的其他话数（PageRec）；日志按日期保存，默认可导出近期 14 天的日志压缩包，便于反馈问题。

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

[发版工作流](.github/workflows/release.yml)由版本标签触发。四项全部为空时使用仓库内固定的 `tools/signing/lah-public-test.jks`；只填部分、密钥无效或两种 APK 的证书不一致时停止发布。两条签名路径都执行 `assembleRelease` 并保留 `RelWithDebInfo` 原生符号。本地 Debug 签名独立于该流程。

## 开发文档

- [功能与设置说明](docs/features.md)：剧情捕获、窗口排版、翻译配置、上下文摘要、任务与数据管理说明。
- [模块与游戏层文件结构](docs/file-layout.md)：两端存储目录、Group/Context/Scene 文件关系、PageRec 导出与保留的内部路径命名。
- [游戏层开发文档](docs/game-layer-development.md)：IL2CPP 运行时快照解析、Hook、剧情提取、Java/JNI 通信、回写与排版链路。
- [应用层开发文档](docs/het-layer-development.md)：应用服务、任务调度、翻译和摘要执行、持久化、Scene 同步与日志。

### 与上游仓库的关系

本项目与 [HousamoEmbedTrans](https://github.com/Quartewe/HousamoEmbedTrans) 共享 Git 历史，默认分支为 `lah`（共同起点 `067170a3`），独立维护游戏适配与数据（975 归档 Build ID 取证值：`0d28b22d6b945fb52304c9ad82a8b1fc300de140`）。

- 同步上游公共改动时，请先核对实际文件差异；`res:` 提交通常为 Housamo 数据，其他前缀也可能包含专属配置，需保留 LAH 包名、运行时契约、词典、预设和更新开关。
- 游戏私有目录（`housamo_embed_trans`）及共享 Java 命名空间（`com.quarty.housamoembedtrans`）保留历史名称，便于共享代码与兼容已有本地数据。
- [tools/wiki](tools/wiki/README.md) 仅存放 Housamo 上游工具，不能用于生成 LAH 角色数据。

## 问题反馈

- 请在 [GitHub Issues](https://github.com/Quartewe/LiveAHeroEmbedTrans/issues) 反馈，附上 LAHET / 游戏版本、设备与 Android 版本、LSPosed / Root / LSPatch 环境，以及操作步骤。
- 翻译问题请附 Scene 名称、任务请求 ID、发生时间和错误文字。在 **LAHET 设置页左上角的日志导出入口**选择保存位置，可导出默认近期 14 天的日志 ZIP。游戏闪退还需游戏或系统崩溃日志；公开上传前请检查日志中的隐私和请求正文。

## 构建

### 本地构建

安装 Git 及项目所需的 Android 构建工具后，在项目根目录运行：

```powershell
.\gradlew.bat :app:assembleDebug --console=plain
```

模拟器包使用 `-PhetVariant=x86-houdini`；默认值为 `arm64-v8a`。同一个参数同时选择 Root 挂载器架构和 ShadowHook 版本，两个包均保留 LSP / Root 设置：

```powershell
.\gradlew.bat :app:assembleDebug -PhetVariant=x86-houdini --console=plain
```

每次构建生成 `app/build/outputs/apk/debug/app-debug.apk`。AndKittyInjector 和 KittyMemoryEx 由 CMake FetchContent 准备。每次 CMake 配置时联网查询两者最新的 `main` 提交，再下载对应源码归档；提交未变化时复用缓存。普通增量编译使用已准备好的源码，需要更新依赖时重新运行 CMake 配置。

源码保存在已忽略的 `app/.cxx/.../_deps/` 构建缓存中，没有嵌套 Git 仓库，也不随主仓库提交。CI 沿用相同的下载和构建流程，无需初始化子模块。CMake 只编译所需核心源码，保留挂载器入口，不构建上游 CLI、不启用 Keystone。两个项目的许可证继续打包到 APK 的 `assets/licenses/`。

仓库保留一份小补丁，为 AndKittyInjector 增加指定 NativeBridge 加载环境的参数。CMake 将补丁应用到构建缓存；若最新上游接口变化使补丁无法应用，会中止构建并报告需要更新补丁。

### 云端构建

推送符合格式的版本标签（例如 `v1.0.0`）即可触发 GitHub Actions 自动构建并发布 Release（详见 [发版工作流](.github/workflows/release.yml) 与上方[安装包签名](#安装包签名)）。

## 许可证

本项目原创代码采用 **GNU Affero General Public License v3.0（AGPL-3.0-only）**，完整条款见 [LICENSE](LICENSE)。

第三方代码及依赖保留各自的许可证和版权声明；本许可证不授予游戏本体或其他第三方游戏资源的使用与分发权利。

## 致谢

### 开源项目

感谢以下开源项目为本项目提供支持：

| 项目 | 使用版本 | 用途 | 许可证 |
| --- | --- | --- | --- |
| [ShadowHook](https://github.com/bytedance/android-inline-hook) | 2.0.0（`x86-houdini` 为 1.0.10） | Android Native inline hook，拦截游戏原生函数 | [MIT](https://github.com/bytedance/android-inline-hook/blob/main/LICENSE) |
| [Xposed API / XposedBridge](https://github.com/rovo89/XposedBridge) | API 82 | Java 层 Hook 与模块入口；仅用于编译，运行时由框架提供 | [Apache-2.0](https://api.xposed.info/de/robv/android/xposed/api/82/api-82.pom) |
| [Material Components for Android](https://github.com/material-components/material-components-android) | 1.10.0 | Material 界面组件、主题与对话框 | [Apache-2.0](https://github.com/material-components/material-components-android/blob/master/LICENSE) |
| [AndroidX AppCompat](https://developer.android.com/jetpack/androidx/releases/appcompat) | 1.6.1 | Activity、主题和界面兼容支持 | [Apache-2.0](https://github.com/androidx/androidx/blob/androidx-main/LICENSE.txt) |
| [RapidJSON](https://github.com/Tencent/rapidjson) | 1.1.0 | C++ 层 JSON 解析与序列化，源码随仓库提供 | [MIT；附带组件许可见原文](app/src/main/jni/third_party/rapidjson/license.txt) |

上表列出直接引用的第三方库及随仓库提供的 RapidJSON。RapidJSON 内附的 `msinttypes` 头文件保留 BSD-3-Clause 声明，详见其原始许可证。各项目的版权与许可证归原作者所有。
