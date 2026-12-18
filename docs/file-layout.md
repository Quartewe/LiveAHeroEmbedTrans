# Live A Hero Embed Trans 文件结构

示例使用 Android 主用户 `0`。实际根路径由 `getFilesDir()` 和 `ApplicationInfo.dataDir` 决定。业务文件随功能使用创建。

## 1. 两端根目录

| 所属端 | 示例根目录 | 用途 |
| --- | --- | --- |
| 翻译模块 | `/data/user/0/com.quarty.liveaheroembedtrans/files/` | 配置、Scene、Context、Group、任务及管理状态 |
| 游戏中的模块输出 | `/data/user/0/jp.co.lifewonders.liveahero/files/housamo_embed_trans/` | 正常 Scene 副本、日志与 PageRec 导出，作为 Native 的 `base_dir` |
| 游戏外部文件 | `/sdcard/Android/data/jp.co.lifewonders.liveahero/files/` | 游戏自身资源和缓存 |

模块的 `scenes/<scene>.json` 与游戏中的 `housamo_embed_trans/scenes/<scene>.json` 是两个文件，通过剧情同步端口交换。应用 ID 与源码中的 Java 命名空间 `com.quarty.housamoembedtrans` 不同。`housamo_embed_trans`、冲突副本 `het.json` 和日志压缩包中的 `het/` 沿用原名，便于读取已有数据。

## 2. 模块私有文件

游戏 APK 和 OBB 更新在 LAH 中停用。共享更新器的 `no_backup/game-update/` 不参与剧情捕获、应用版本检查或同步。

```text
files/
├── config.json                         # 用户设置
├── chardict.json                        # 用户角色字典
├── gameterms.json                       # 用户术语资源
├── prompt_drafts/
│   ├── translation.json                # 翻译提示词草稿
│   └── summary.json                    # 摘要提示词草稿
├── scenes/
│   ├── <scene>.json                    # 一个 Scene 一份 JSON，含正文、分支、译文等
│   ├── .annotations/<scene>.json       # 模块专用附加信息，不进入 Scene 导出/同步文档
│   ├── .incoming/                      # Scene 写入暂存
│   └── .pending_quarantine/            # 异常内容隔离
├── scene_contexts/
│   ├── index.json                      # ID 与内部文件名映射、活跃指针
│   ├── contexts/<storage_name>.json    # 单个 Context
│   ├── groups/<storage_name>.json      # 单个 Group
│   └── .txn/                           # 多文件事务恢复资料
├── translation_jobs/<requestId>/
│   ├── request.json
│   ├── state.json
│   ├── progress.json                   # 随执行阶段产生
│   ├── result.json                     # 随执行阶段产生
│   └── error.json                      # 随执行阶段产生
├── summary_jobs/<requestId>/
│   ├── request.json
│   └── state.json
├── pending_scene_apply/<scene>/
│   ├── scene.json                      # 待应用 Scene
│   └── state.json
├── scene_conflicts/                    # 条目含 game.json、het.json、state.json
├── scene_mutation_pool/
│   ├── meta.json
│   └── entries/                        # Scene 修改操作状态及适用的 Scene 数据
├── pending_process/
│   ├── index.json
│   ├── entries/
│   └── .txn/
├── rejected_api_results/               # 等待处理的完整 API 结果
├── bundled_preset_import.json          # 内置预设的一次性导入状态
└── logs/YYYY-MM-DD.log                 # 模块应用日志
```

这里只列主要业务文件，省略部分锁文件、恢复日志、备份和临时文件。各任务阶段的文件不保证同时存在；存在 `result.json` 不代表 Scene 已提交或游戏已 ACK。摘要成功写回目标后清理任务，不保留长期完成历史。

`storage_name` 是内部文件名，不应直接当作 Context/Group 的 ID 或显示名称，映射以 `scene_contexts/index.json` 为准。Group 有序引用 Context，Context 有序引用 Scene，正文仍保存在独立 Scene JSON 中；同一 Scene 可以被多个 Context 引用。

例如「第二部」分类可以引用「第四章」上下文，后者再按顺序引用各话的 Scene。每话的正文独立保存。当前 `assets/preset/manifest.json` 的文件列表为空，`assets/term/chardict.json` 和 `gameterms.json` 也没有内置条目。

## 3. 游戏进程中的模块输出

```text
/data/user/0/jp.co.lifewonders.liveahero/files/housamo_embed_trans/
├── logs/YYYY-MM-DD.log                # 游戏侧模块 Java / Native 日志
├── scenes/
│   ├── event_battleship_1.json         # 正常捕获或同步的剧情副本
│   └── <scene>.json
└── page_rec/
    └── <首次导出时间戳毫秒>-<游戏进程PID>/
        ├── event_battleship_1.json     # 每个逻辑 Scene 一份文件
        ├── event_battleship_2.json
        ├── event_battleship_3.json
        └── <scene>.json
```

PageRec 按逻辑 Scene 导出，正文和分支在同一个文件中。单段剧情沿用原表名，多段独立剧情可按入口标签分文件。批量获取的范围是本次进入的合集，同一游戏资源中可能有多张表。

会话目录在该进程首次导出时创建，后续章节可以写入同一目录。同名 Scene 内容相同时跳过重复写入；变化时先写 `<scene>.json.tmp`，再重命名替换该会话中的正式文件。新游戏进程创建新会话目录，不自动清理旧导出。

开启批量获取后，导出保存在 `page_rec/`。只开启批量获取时，目标语言官译完整覆盖的剧情只导出，部分覆盖的剧情仍进入正常处理。已有完整译文从 `scenes/` 读取回写，新翻译也保存到正常副本。再开启「仅解析诊断」时只导出，不为本次捕获创建正常副本、任务或回写目标。修改后需重启游戏，旧会话不会被重新扫描。

游戏端通过模块的用户文件 Provider 读取启动设置和词典。确认没有覆盖文件时读取模块 APK 的 assets。通信失败时等待模块在线信号。运行时快照只保存在游戏进程内，`ConfigStore` 会清理过时的 `runtime.json` 及其 `.new`、`.bak` 文件。

## 4. 游戏原生资源

`/sdcard/Android/data/jp.co.lifewonders.liveahero/files/` 下的资源由游戏管理。游戏资源包、内存中的 `AdvScenarioData` 和导出的 Scene JSON 分属不同阶段。导出的剧情不包含游戏音乐、立绘或原始资源包。

两端日志按天写入各自的 `logs/`。从设置导出时，`lah_日期时间.zip` 中的 `het/` 保存模块日志，`game/` 保存游戏侧日志，范围是当天及此前 13 天。游戏离线时只包含模块日志及缺少游戏日志的说明。

## 5. 源码入口

| 文件结构 | 实现入口 |
| --- | --- |
| 游戏根目录、配置读取、端口注册 | [MainHook.java](../app/src/main/java/com/quarty/housamoembedtrans/MainHook.java) |
| 游戏正常 Scene | [scene_store.cpp](../app/src/main/jni/translation/store/scene_store.cpp) |
| PageRec 会话及文件写入 | [page_rec.cpp](../app/src/main/jni/scene/page_rec.cpp) |
| 模块 Scene、附加信息、冲突、待应用 | [scene/store](../app/src/main/java/com/quarty/housamoembedtrans/scene/store/) |
| Context、Group、索引 | [context/store](../app/src/main/java/com/quarty/housamoembedtrans/context/store/) |
| 配置和提示词 | [storage/config](../app/src/main/java/com/quarty/housamoembedtrans/storage/config/) |
| 翻译任务 | [TranslationJobStore.java](../app/src/main/java/com/quarty/housamoembedtrans/translation/job/TranslationJobStore.java) |
| 摘要任务 | [SummaryJobStore.java](../app/src/main/java/com/quarty/housamoembedtrans/summary/job/SummaryJobStore.java) |

业务生命周期见 [应用层开发文档](het-layer-development.md) 与 [游戏层开发文档](game-layer-development.md)。
