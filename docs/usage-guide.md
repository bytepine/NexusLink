# NexusLink 使用指南

**语言 / Language**: **简体中文** · [English](usage-guide.en.md)

[输入、性能与 UI 诊断](runtime-diagnostics.md)说明忙碌拒绝、玩家输入、实时耗时、CSV、UMG 属性来源与可选 CommonUI。

[独立引擎后端](toolset-backends.md)说明各接口如何直接调用引擎 API；NexusLink 自身不直接链接或调用官方 Toolset/Registry，无需启动官方 MCP 服务。标准领域插件依赖遵循引擎要求，例如 UE 5.9 PCG 须保留 Registry。

[编辑器兼容扩展](editor-compatibility.md)列出参数/UMG、网格生成、场景整理和蓝图图编辑的版本边界与调用方式。

[动画与领域动作专题](animation-niagara-gamefeatures-toolsets.md)覆盖 Sequencer / Control Rig、Niagara 深层写入、Game Features 和 NexusLink 自有动作发现。

[编辑器工具专题](editor-toolsets.md)还覆盖 Slate 进阶操作、UMG 结构、PCG 执行采样、Niagara 诊断与明确修复、语义搜索、项目技能、设置与插件发现。截图默认携带标准 MCP 图片块；仅需磁盘路径时传 `bIncludeImage=false`。领域能力只需启用其实际领域插件并重新编译；语义检索需要 SemanticSearch 索引与 Embedding 配置。

[文档导航](README.md) · [项目首页](../README.md)

面向最终用户：安装 UE 插件、选客户端、打开对应层开关、配置身份验证。Capability 参数见 [`tool-reference.zh.md`](./tool-reference.zh.md)（[English](./tool-reference.md)）；架构见 [`architecture.md`](./architecture.md)。

本文适用于任意 UE 4.26+ 工程；工程已集成插件时可直接启用 MCP。配图用于说明界面位置，截图中的版本号、项目名和旧版 snake_case 工具名仅为示例；工具名称与参数以当前连接返回的清单为准，本文使用当前 PascalCase 命名。

PCG 调参、物理资产编辑、GameplayTags 配置和 DataRegistry 接入条件见[参数与项目数据](pcg-physics-tags-dataregistry.md)。Tag 管理使用引擎编辑器立即写入配置，权限与回滚边界见专题。

## 本页目录

- [从 1.x 升级](#0-从-1x-升级到-20)
- [选端与开关](#1-选端与开关)：[身份验证](#11-身份验证)、[跨机接入](#12-跨机显式-ip不扫网段)
- [UE 插件](#2-nexuslinkue-插件)：[安装](#21-安装)、[启用服务](#22-启用-mcp-服务器必做)、[调试面板](#24-游戏内调试面板pie--独立包)、[危险能力](#210-危险-capability-与脚本执行)
- [NexusDesktop](#3-nexusdesktop) / [NexusRider](#4-nexusrider) / [NexusVSCode](#5-nexusvscode)
- [常见问题](#6-常见问题)

## 快速开始（推荐 NexusDesktop）

首次接入按[项目首页的快速开始](../README.md#快速开始)操作。本文提供详细设置和排障；NexusDesktop 配图见 [§3](#3-nexusdesktop)，其他接入方式见 [§1](#1-选端与开关)。

> **安全**：Token 是访问凭证，不要提交到仓库、贴到公开文档或暴露在截图中。写操作会真实修改资产或运行状态，提交前请检查版本管理差异。

编辑器 / PIE 与独立 Game / DS 的启用方式不同，见 [§2.2](#22-启用-mcp-服务器必做)。连接后需要资产预览、UMG 交互、编辑器自动化或诊断复测时，转到[专题文档](README.md#日常操作)。

---

## 0. 从 1.x 升级到 2.0

2.0 有两处不向下兼容，升级前先看这里。

**① 默认开启身份验证 —— 四端须同批升级。** 1.x 的中转不会发 WS 首帧 `auth`，连不上开着身份验证的 2.0 UE。UE 插件与 NexusDesktop / NexusRider / NexusVSCode 请一起升到 2.x；只能升一半时，临时在 UE 关掉 **MCP 身份验证** 顶一下，但别停在这个状态。

**② MCP/AI 可见文案全部英文化。** Capability 描述、报错文案、AIRules 等改为英文（源码注释、设置面板、UE_LOG 仍中文）。如果你有依赖中文报错串的自建脚本/提示词，需要同步改。

其他升级注意：

- **直连 UE 的 AI 配置须加 Bearer**：从 UE 设置面板复制 **MCP 身份验证 Token**（详见 [§1.1](#11-身份验证)）。经中转且中转在同机时无需配置。
- **额外身份验证 Token 从「单行逗号分隔」改为逐条列表**：升级后自动拆分；若一条合法 token 都解析不出会保留原值并在日志告警，不会静默清空。
- **危险 Capability 默认全部禁用**：设置按名称记录，不覆盖手动启用项；升级时若已有危险 cap 启用则迁到「自定义开启」。访问模式与会话覆盖见 [§2.10](#210-危险-capability-与脚本执行)。
- **用过 2.0.0-beta 的工程**：beta 曾往 `Engine.ini` 写全局键 `[HTTPServer.Listeners] DefaultBindAddress`。正式版只写本端口的 `ListenerOverrides`，检测到该残留键会在启动日志告警，可手动删除。

---

## 1. 选端与开关

```mermaid
flowchart TB
    AI[AI 客户端]

    subgraph Clients["客户端（任选其一）"]
        Desktop["NexusDesktop :6700"]
        Rider["NexusRider :6800"]
        VSCode["NexusVSCode :6900"]
    end

    subgraph UE["UE 进程"]
        Unreal["NexusLink :45000 / :55000"]
    end

    AI -->|MCP HTTP| Desktop
    AI -->|MCP HTTP| Rider
    AI -->|MCP HTTP| VSCode
    AI -.->|直连 MCP HTTP| Unreal
    Desktop -->|WebSocket JSON-RPC| Unreal
    Rider -->|WebSocket JSON-RPC| Unreal
    VSCode -->|WebSocket JSON-RPC| Unreal
```

| 接入 | 端点 | 适用 |
|------|------|------|
| **[NexusDesktop](https://github.com/bytepine/NexusDesktop)**（推荐） | `http://127.0.0.1:6700/stream` | 独立托盘程序，无需 IDE 插件 |
| **[NexusRider](https://github.com/bytepine/NexusRider)** | `http://127.0.0.1:6800/stream` | JetBrains Rider |
| **[NexusVSCode](https://github.com/bytepine/NexusVSCode)** | `http://127.0.0.1:6900/stream` | VSCode / Cursor / CodeBuddy / Windsurf |
| **直连 UE** | `http://127.0.0.1:45000/stream` | 不用代理；须自行指定 UE 端口 |

能力由 UE 里的 NexusLink 提供；Desktop / Rider / VSCode 负责发现、转发，以及 [代理会话层](./proxy-session.md)（TTL 缓存、编辑器不可达时的读快照、写入前确认、Pause）。直连 UE 没有会话层。

| 方式 | 须开启 |
|------|--------|
| 直连 UE | **一层**：UE **启用 MCP 服务器** + AI 配 `:45000` |
| NexusDesktop | **两层**：UE **启用 MCP 服务器** + 托盘 **启用中转服务器**（新安装默认关） + AI 配 `:6700` |
| Rider / VSCode | **三层**：UE **启用 MCP 服务器** + IDE 代理 **启用** + AI 配 `:6800` / `:6900` |

任一层关闭则不可用。端口冲突时各端会自动换成下一个端口，以界面显示的实际端口为准。

本机只开一个代理（Desktop `:6700` / Rider `:6800` / VSCode `:6900` 不要同时开）；同时开会重复扫描并各自连同一 UE。

默认只绑 loopback。带 `Origin` 的浏览器请求会被拒绝。`ExecCommand` / `ExecPython` 默认全部禁用（见危险 Capability 访问模式）。

### 1.1 身份验证

> Token 是访问凭证：不要提交 `mcp.json`、粘贴到公开文档或在截图中暴露完整值；分享日志和截图前先脱敏。

四端共用本机一份 token 文件（重启后不变）：

| 系统 | 路径 |
|------|------|
| Windows | `%LOCALAPPDATA%\NexusLink\mcp-auth-token` |
| macOS | `~/Library/Application Support/NexusLink/mcp-auth-token` |
| Linux | `~/.config/NexusLink/mcp-auth-token` |
| Android | `<应用内部 files 目录>/NexusLink/mcp-auth-token` |
| iOS | `<ProjectSavedDir>/NexusLink/mcp-auth-token` |

移动端使用各应用自己的目录，不与电脑代理共享 token 文件；Android 使用应用内部存储。

`GET /status` 只检查服务在不在，**不含 token**。本机代理连本机 UE 会自动读该文件（及 `{Temp}/NexusLink/{PID}.json`），**无需**再配 remoteUnreal。

实例发现和代理身份验证保持原协议字段（例如 `server`、`wsPort`、`authRequired`、`params.token`、`result.ok`）；Capability 的 PascalCase 命名不应用到这些字段。

| 开关 | 位置 | 默认 | 关闭后 |
|------|------|------|--------|
| **MCP 身份验证** | UE 编辑器偏好 | 开 | HTTP/WS 不校验；`/status.authRequired=false`（同旧版插件） |
| **启用 MCP 身份验证** | Desktop / Rider / VSCode | 开 | AI 连该中转无需 Bearer（同旧版中转）；连 UE 仍看对方 `/status.authRequired` |

两端开关独立：

| 中转 \ UE | UE 身份验证开 | UE 身份验证关 / 旧版 UE |
|-----------|-----------|---------------------|
| **中转身份验证开** | AI 须 Bearer；中转对 UE 发 WS auth | AI 须 Bearer；跳过 WS auth |
| **中转身份验证关** | AI 无需 Bearer；中转仍对 UE 发 WS auth | 两边都不做身份验证 |
| **旧版（1.x）中转** | **连不上**：1.x 不发 WS 首帧 auth → 升级中转，或临时关 UE 身份验证 | 两边都不做身份验证 |

多 token（连多台机器）：

- UE / Desktop / Rider 的 **额外身份验证 Token**：设置里逐条添加（VSCode 为 `extraAuthTokens` 数组）；本机 token 始终有效
- AI `mcp.json` 可写 `"Authorization": "Bearer <tok1>, <tok2>"`，对端命中任一项即可
- 远程 UE：`host:McpPort [token...]`，token 可省略并改用额外列表

### 1.2 跨机（显式 IP，不扫网段）

在**提供服务的那一端**复制跨机连接，选对网卡 IP，再到对端粘贴。复制出的 Bearer **只带本机 token**（不要把额外 token 打进 mcp.json）。

1. **UE**：勾选 **允许局域网绑定**（HTTP 绑 `0.0.0.0`），开系统防火墙入站；**不要**做公网端口映射。设置里选网卡 → **复制跨机连接**，得到 AI mcp.json、中转 `remoteUnreal` 一行、VSCode `remoteUnreal` 条目。未开 MCP 也可复制 token；端口未启动时暂用 `45000`，以标题栏实际端口为准。
2. **中转 → UE**：本机 UE 无需配置。把上一步的远程行粘进 `remoteUnreal`（token 可省略并改填 **额外身份验证 Token**）。只探这些地址的 `/status`。
3. **AI → 中转**：勾选 listenLan / 允许局域网接入，用命令/面板 **复制 MCP 客户端配置**（多网卡时先选 IP）。Bearer 用中转机本机 token。

局域网绑定且关闭身份验证时会弹出确认：同网段主机都能控制编辑器。

**WS 端口（`:55000`）的绑定地址受引擎版本限制**：UE 5.2+ 按「允许局域网绑定」绑 `127.0.0.1` 或 `0.0.0.0`；UE 4.26–5.1 的引擎接口不支持指定绑定地址，WS 一律绑全部网卡，只能靠首帧 auth 兜底 —— 这些版本上**不要关闭 MCP 身份验证**（关闭时启动日志会报 Error）。

```json
{
  "mcpServers": {
    "nexus-unreal": {
      "url": "http://192.168.1.20:6900/stream",
      "headers": { "Authorization": "Bearer <中转机本机 token>" }
    }
  }
}
```

VSCode 远程条目示例（也可从 UE「复制跨机连接」粘贴）：

```json
"nexusMcp.listenLan": true,
"nexusMcp.extraAuthTokens": ["<其他机器 token>"],
"nexusMcp.remoteUnreal": [
  { "host": "192.168.1.30", "McpPort": 45000, "AuthToken": "<UE 本机 token>" }
]
```

Rider / Desktop 远程列表每行：`192.168.1.30:45000` 或 `192.168.1.30:45000 <token>`。

---

## 2. NexusLink（UE 插件）

### 2.1 安装

1. 从 [NexusLink Releases](https://github.com/bytepine/NexusLink/releases) 下载 `nexus-mcp-unreal-*.zip`，解压到项目 `Plugins/NexusLink`
2. **Edit → Plugins → Developer → NexusLink** — 启用插件
3. 重启编辑器

解压后应能直接看到 `Plugins/NexusLink/NexusLink.uplugin`。启用插件不会自动启动 MCP，还须完成下一节的服务器开关设置。

插件安装包不附带 Python 命令行工具。需要 GAS / 行为树复测或 Trace 性能对比时，从对应版本 Release 下载 **Source code (zip / tar.gz)**，在解压后的源码仓库 `tools/` 目录运行；这些工具无需放入项目 `Plugins/`。

#### 可选：安装 NexusLinkExt（UnLua）

需要蓝图 Lua 绑定或运行时 Lua 调试时，再安装 [NexusLinkExt](https://github.com/bytepine/NexusLinkExt)：

1. 从 [NexusLinkExt Releases](https://github.com/bytepine/NexusLinkExt/releases) 下载 `nexus-mcp-ext-*.zip`，将其中的 `NexusLinkExt/` 目录放入项目 `Plugins/`
2. 确认工程已安装并启用 **UnLua**，在 `.uproject` 中启用 **NexusLinkExt**，然后重启编辑器
3. 用 `SearchCapabilities` 搜索 `lua` 验证注册结果；没有 UnLua 时，这些 Capability 不会注册

`HotReloadRuntimeLua` 需要 UnLua 2.x。`EvalRuntimeLua`、`DofileRuntimeLua` 默认禁用，访问模式统一在 NexusLink 的危险 Capability 设置中管理。

插件包含 `NexusLink`（Runtime）和 `NexusLinkEditor`（Editor）两个模块。项目启用的引擎插件决定编译哪些可选能力。MCP 可在 Editor / PIE、编辑器托管的 `-server` 和 Development/DebugGame 独立 Game/DS 中运行。Shipping 构建在编译时剔除服务器。

Shipping 中模块启动与退出不安装 MCP 日志捕获、控制台命令或初始化回调，不读写鉴权 token、不整理 token 配置、不枚举网卡；扩展插件也不读取指引文件。即使传入启用参数，也不会启动 MCP。

### 2.2 启用 MCP 服务器（必做）

MCP HTTP/WebSocket **默认不启动**。启停统一由三层来源解析，**优先级：控制台 > 启动参数 > Preferences 勾选**（仅编辑器进程且非 commandlet 时 Preferences 才生效；见下表「角色是否读 Preferences」）：

| 场景 | 启用方式 | 持久化 | 角色是否读 Preferences |
|---|---|---|---|
| 编辑器（含 PIE） | Preferences 勾选，或运行时控制台；PIE 内 `NexusLink.Mcp panel` 可开调试面板 | 勾选持久；控制台/面板会话级 | 是 |
| 编辑器二进制以 `-server` 启动（DS 模式） | 启动参数 `-EnableNexusMcp`；无视口，用 `Status` 不用 `panel` | 不持久 | **否**（须显式启动参数，不继承勾选） |
| 编辑器二进制以 `-game` 启动 | 启动参数 `-EnableNexusMcp`，或控制台；有视口时可用 `panel` | 不持久 | **否**（须显式启动参数/控制台，不继承勾选） |
| Development/DebugGame 独立 Game/DS | 启动参数 `-EnableNexusMcp`，或控制台；Game 包 `~` 后 `panel` 可开调试面板，DS 无视口用 `Status` | 不持久 | **否** |
| cook / commandlet 进程 | 启动参数 `-EnableNexusMcp` | 不持久 | **否** |
| Shipping | 不可用（编译期剔除） | — | — |

非编辑器角色不读 Preferences，避免这些子进程继承勾选各自抢起一份 MCP、把端口一个个占满、客户端要在多个实例里挑。

**方式 A — 设置面板（持久，仅编辑器角色生效）**

1. **Edit → Editor Preferences → Plugins → NexusLink**
2. 在 **服务器** 分类下勾选 **启用 MCP 服务器**；下方**运行状态**只读字段实时显示当前实际状态与生效来源
3. 保存后**即时生效**；取消勾选立即停止 HTTP/WebSocket 并注销实例

**方式 B — 命令行（仅本进程，不写盘，任何角色均可）**

```bat
UE4Editor.exe YourProject.uproject -EnableNexusMcp
YourGame.exe -log -EnableNexusMcp
UnrealEditor.exe YourProject.uproject -server -EnableNexusMcp
```

在**原有启动参数末尾追加** `-EnableNexusMcp`，保留原来的 `-log`、`-server` 等参数。新进程不会继承编辑器 Preferences 勾选；启动后在 NexusDesktop 的「选择 UE 实例」中按进程、PID 或端口选中目标 Game / DS。Shipping 中该参数无效。

可选：`-NexusMcpPort=45000` `-NexusWsPort=55000` `-NexusAllowLan`

**方式 C — 控制台（仅本进程，不写盘）**

编辑器输出日志，或独立 Game 包按 `~` 打开控制台：

```
NexusLink.Mcp on                              ; 开启（同 -EnableNexusMcp）
NexusLink.Mcp on Port=45001 Lan=1             ; 指定端口并允许 LAN
NexusLink.Mcp on -NexusMcpPort=45001 -NexusAllowLan
NexusLink.Mcp off                             ; 关闭（稳定压制，不受后续 Preferences 改动重新拉起）
NexusLink.Mcp status                          ; 查看 on/off、监听地址、身份验证开关、生效来源/未启动原因
NexusLink.Mcp restart                         ; 按当前已生效的覆盖重新启动
NexusLink.Mcp panel                           ; 打开/关闭游戏内调试面板（PIE / 独立包通用，无子参数 = toggle）
NexusLink.Mcp panel on|off                    ; 显式打开/关闭
```

控制台是最高优先级：`off` 会稳定压制后续任意 Preferences 改动重新拉起服务，直到再次 `on` 或用户在 Preferences 面板显式重新勾选。

编辑器偏好设置 → NexusLink 的**响应输出格式**默认是 `Content`，普通查询在 `content[0].text` 中返回紧凑 JSON。选择 `StructuredContent` 可同时获取等价的原生 JSON 对象。有输出契约的工具成功时总是同时提供两者。图片使用独立内容块；错误保留提示和可用的结构化详情。

### 2.3 确认运行状态

- **编辑器标题栏右侧**（与 FPS/内存/对象同一组）显示 MCP/WS 端口号（默认开启；关闭 MCP 后不显示）
- Preferences 面板「运行状态」只读字段：展示实际运行/停止状态、生效来源、未启动时的原因
- 控制台 `NexusLink.Mcp status`：额外显示绑定地址与身份验证开关
- 游戏内调试面板 `NexusLink.Mcp panel`（PIE / 独立 Game 包，见 [§2.4](#24-游戏内调试面板pie--独立包)）：可视化运行信息与 Capability 会话开关
- 输出日志可见 `NexusLink 服务器已启动`，或未启用时的提示

C++ 可包含 `NexusLinkSettings.h` 并调用 `UNexusLinkSettings::IsMcpEnabled()`；调用方模块需依赖 `NexusLink`。蓝图可在 `NexusLink|MCP` 分类下使用纯函数节点 **Is Mcp Enabled**。接口读取服务的实际运行状态，反映启动参数、控制台与 Preferences 最终生效的结果；未启动、启动失败或 Shipping 构建时返回 `false`，查询本身不会加载模块或启动服务。

### 2.4 游戏内调试面板（PIE / 独立包）

`~` 打开控制台执行 `NexusLink.Mcp panel`（或 `panel on`/`panel off`），挂一层 Slate 视口叠加层，不依赖任何 UMG 资产，Shipping 编译期整体剔除：

- **MCP 信息**：运行态、生效来源、监听地址、身份验证开关；面板内 **开启 / 关闭 / 重启** 按钮与控制台 `on`/`off`/`Restart` 走同一套 `FNexusMcpActivation` 会话覆盖
- **Capability 列表**：按当前宿主可见性过滤（独立包只见 Runtime cap；PIE 编辑器宿主同时见 Editor+Runtime），按源码目录分组折叠，支持名称/描述过滤
- 每条 cap 前的勾选框是**会话级临时开关**：不写 `DisabledCapabilities`、不 `SaveConfig`，退出进程即失效；「清除本会话覆盖」一键恢复到 Preferences 持久配置状态
- `Esc` 或点击「关闭」按钮退出；面板打开时临时切到 `FInputModeGameAndUI` 并显示鼠标，关闭后尽量还原

危险 Capability 的 Preferences 访问模式（全部禁用 / 确认 / 自定义）本身不改；面板勾选是**单条会话覆盖**：即使访问模式是「全部禁用」，仍可临时启用某一条（等同 `-NexusEnableDangerousCaps` 的单条版），不影响其他危险 cap，也不写 ini。退出进程或点「清除本会话覆盖」即恢复。

![PIE 中通过 NexusLink.Mcp panel 打开的 MCP 调试面板](images/runtime-debug-panel.png)

### 2.4.1 独立 Game / DS MCP debug 清单

Development/DebugGame 独立 Game 加载 `NexusLink`，其中包含本次构建启用的 Runtime 集成。`ControlPie`、`GetEditorContext` 和 `SearchAsset` 等工具限编辑器使用。下表列出现场排查可用的 Runtime 工具。

Dedicated Server 同样可使用 Runtime Capability 调试日志、Actor、动画 / AI / GAS 等运行时内容，但没有视口和 UMG：不能使用 `panel`、视口截图或 Widget 工具，状态检查用 `NexusLink.Mcp status`。

| 意图 | Capability | 说明 |
|------|------------|------|
| 读 Output Log | `GetOutputLog`（`Preset=diagnose`） | 环形缓冲本就在 Runtime；独立包可直接 MCP 读。连续相同行合并为 `Repeat` |
| 只看接下来的操作 | `GetOutputLog` 的 `Watch`，操作后再 `bCollectWatch=true` | 会话旁路缓冲，不写配置；Warning 也要命中筛选 |
| 收窄采集 | `SetLogCaptureFilter` | 持久分类白名单，会写配置；Warning/Error 始终写入 |
| 控制台命令 | `ExecCommand` | `GEngine->Exec`；**Dangerous**，默认不在 catalog |
| 视口截图 | `CaptureViewport` | `Target=pie` 为 Game 视口；`Editor`/`EditorDesktop` 为顶层窗口。面板 tab 与 `ViewAngle` 属编辑器专属，独立包没有 |
| 定位对象 | `ListRuntimeActors` / `ListRuntimeWidgets` | `ClassFilter` / `NameFilter` / `TagFilter` |
| Actor 现场 | `GetRuntimeActorProperty` | `Diagnose=visibility\|transform\|WorldTransform\|defaults`；改完用 `SetRuntimeActorProperty` 再 get |
| 动画 / AI / GAS | `GetRuntimeActorAnimation` / `_behavior_tree` / `_ability_system` | 写入走对应 `interact_*` |
| UnLua | 不在本插件 | 安装 [NexusLinkExt](https://github.com/bytepine/NexusLinkExt) 后用 `SearchCapabilities` 找 `get_runtime_lua_*` / `EvalRuntimeLua` |

**危险 cap**（`ExecCommand` / `ExecPython`）默认 `DangerousCapAccess=Disabled`，独立包 **Confirm 模式没有编辑器确认窗**，会被 deny。要开闸：面板会话勾选、Preferences **自定义开启**，或启动参数 `-NexusEnableDangerousCaps`。

调用链示例：看不见 → `ListRuntimeActors` → `GetRuntimeActorProperty Diagnose=visibility|transform`；已有报错 → `GetOutputLog Preset=diagnose`；只看接下来的操作 → `GetOutputLog` 先传 `Watch` 再 `bCollectWatch=true`；截图 → `CaptureViewport Target=pie`（可先 `bValidateOnly=true`）。

### 2.4.2 读取 Unreal Insights（编辑器，UE 4.26+）

UE4 Store 按 `TraceId` 直接分析数据流，返回的 `TracePath` 为空，不生成缓存文件。低版本没有的摘要字段会省略；其余参数、默认 Sections 和输出含义不变。

独立 Game / DS 没有这两个 Capability。只读已停录、文件已关闭的 `.utrace`，不跟着正在写的文件增长。UE5 录制示例：`Trace.File <path> cpu,frame,bookmark`，结束后 `Trace.Stop`。UE4 可用启动参数 `-trace=cpu,frame,bookmark -tracefile=<path>` 录制，进程退出后再读取；UE4 的 `Trace.Stop` 仅禁用通道，不关闭文件连接。

| 意图 | Capability | 说明 |
|------|------------|------|
| 找最近的 trace | `ListTraces` | `Saved/Profiling` 与本机 Trace Store。不打开文件。非空 `Path` 交给 `GetTrace` 的 `TracePath`；UE4 Store 的 `Path` 为空，改传 `TraceId` |
| 看卡顿 | `GetTrace` 的 `Summary` + `Frames` | 帧数、平均、P95、最慢若干帧。没有 `frame` 通道会报错 |
| 看那一帧的 CPU | 用卡顿帧的 `StartTime` / `EndTime` 再调 `Timers` + `Bookmarks` | 未给时间窗时，`Timers` 用最慢的一帧 Game 帧。分析还在跑时 `bAnalysisComplete=false`，再调一次 |

### 2.5 端口

- 默认 MCP HTTP `45000`，WebSocket `55000`；可用 `-NexusMcpPort=` / `-NexusWsPort=` 或控制台 `Port=` / `WsPort=` 指定起始端口
- 冲突时自动切到下一可用端口；设置面板只读显示实际端口
- 可开关「在状态栏显示端口号」（**默认开启**）

### 2.6 设置面板与反馈

入口：`Edit → Editor Preferences → Plugins → NexusLink`。反馈数据只落本地 `<ProjectRoot>/.nexus-feedback/`，零网络外发。

| 设置 | 说明 |
|------|------|
| 插件信息 | 当前版本；**检查更新**；**启动时自动检查更新**（默认开） |
| 启用 MCP 服务器 | 总开关，**默认关闭** |
| MCP 身份验证 | 默认开；关闭后 HTTP/WS 不校验 token（同旧版） |
| MCP 身份验证 Token | 本机唯一；旁有「复制」仅写入 token，「复制跨机连接」可选网卡并带出 mcp.json / remoteUnreal；未开 MCP 也可复制 |
| 额外身份验证 Token | 其他机器的 token，点 + 逐条添加；本机 token 无需再填 |
| 并发会话数上限 | 默认 16；0 = 不限制，达上限驱逐最久未活动的 HTTP 会话 |
| 工具列表模式 | **SearchMode**（默认，3 个元工具）或 **MultiTool**（各 Capability 独立 Tool） |
| Capabilities | 按目录折叠，可按组或单条启用/禁用 |
| 启用反馈采集 | 总开关；取消后 auto/manual 都丢弃 |
| Feedback Issue 仓库 | GitHub `owner/repo`，供「创建 GitHub Issue」预填 |
| 搜索过载阈值 / 最大搜索结果数 | 控制 `SearchOverflow` 与返回条数上限 |
| 慢调用阈值 (ms) | 超过则记 `SlowCall`（含最终报错的调用），同时驱动传输层慢调用告警日志 |
| 响应默认值压缩 | JSON 响应抽取重复字段到 `*_defaults`（缺省即默认） |
| 自动卸载读取引入的包 | 批量只读达阈值后整批卸载（默认开） |
| 卸载阈值（包数量） / 内存高水位（MB） | 默认 16 包 / 1024 MB |

控制台行按钮：**打开目录** / **导出 Markdown** / **创建 GitHub Issue**。批量读取后若需保留包，对 `CallCapability` 传 `bKeepLoaded=true`；立即释放用 `UnloadAsset`。

导出报告会展示 `Other` 补充意见及结构化错误，合并旧分类拼写后比较趋势；搜索平均命中数只统计实际带数值的记录，慢调用附脱敏参数摘要。Issue 草稿优先使用包含实际错误的反馈。

危险 Capability 的访问模式也在同一设置页，完整行为见 [§2.10](#210-危险-capability-与脚本执行)。

自动埋点与 `SubmitFeedback` 的 schema 见 [`tool-reference.zh.md`](./tool-reference.zh.md#submitfeedback)。

### 2.7 直连 UE

先完成 [§2.2](#22-启用-mcp-服务器必做)，再在 AI 客户端配置：

**Cursor**（`~/.cursor/mcp.json`）：

```json
{
  "mcpServers": {
    "nexus-link": {
      "url": "http://127.0.0.1:45000/stream",
      "headers": {
        "Authorization": "Bearer <token>"
      }
    }
  }
}
```

Token 从设置面板 **MCP 身份验证 Token** 旁的「复制」取得。可逗号分隔多个；也可把对方 token 填进 **额外身份验证 Token**。不要从 `GET /status` 猜。完整规则见 [§1.1](#11-身份验证)。

**CodeBuddy / Windsurf**：

```json
"nexus-link": {
  "url": "http://127.0.0.1:45000/stream",
  "transportType": "streamable-http",
  "headers": {
    "Authorization": "Bearer <token>"
  }
}
```

端口若自动切换，以编辑器标题栏/设置面板为准。

### 2.8 工具模型（SearchMode）

- **元工具（3 个）**：`SearchCapabilities`、`CallCapability`、`SubmitFeedback`。不要把元工具名当作 `Capability` 传入。
- **Capability**：原子工作单元，随宿主插件/引擎版本裁剪。完整清单见 [`tool-reference.zh.md`](./tool-reference.zh.md)。
- **SearchMode**（默认）：`tools/list` 仅 3 个元工具；先 `SearchCapabilities` 再 `CallCapability`。日常与长会话推荐。
- **MultiTool**：各已启用 Capability 为独立 Tool；仅当客户端必须一次枚举全 Tool 时使用。对比见 [architecture §暴露模式](./architecture.md#暴露模式toolslistmode)。

读资产时用 `SearchAsset` 指定 `AssetType` 和 `PathFilter`，再使用返回的 `Assets[].Path` 和 `RecommendedGet` / `RecommendedManage`。握手只给出跨工具的调用规则。领域参数和前置条件由 `SearchCapabilities` 精确查询返回，MultiTool 则从所选工具的描述和 `inputSchema` 读取。

已知动作时，用 `SearchCapabilities(CapabilityName="ManageAssetBlueprint", Action="DuplicateNodes")` 查询该动作的入参。`Action` 须与枚举值大小写一致。返回的 `Capability.Action` 确认动作名，`Capability.inputSchema` 保留调用所需的层级。本例的 `AssetPath` 在外层，`Action`、`GraphName` 和 `NodeIds` 在 `Operations[]` 内。`Capability.ParameterScope` 为 `ActionSpecific` 时按该动作列出字段，为 `Shared` 时保留多个动作共用的字段全集。另看 `Capability.ActionHint` 中的条件要求。省略 `Action` 可获取原有能力详情。

动画蓝图含有重名图表时，先用 `GetEditorGraph(AssetPath)` 列出图表。将嵌套图的相对 `GraphName` 或任一图的完整 `GraphPath` 传给 `GetAssetAnimBlueprint` 或 `ManageAssetAnimBlueprint` 的 `GraphName`。根图与嵌套图重名时，用根图的完整路径选择根图。

用 `GetAssetBlueprint` 的 `GraphType` 筛选图表，例如 `Macro`、`State`、`Transition` 或 `Conduit`。将 `GraphOverview` 返回的完整 `GraphPath` 作为 `GraphName`，即可预览或验证删除。普通蓝图与动画蓝图的图编辑会拒绝写入只读图。`RemoveNode` 保护函数入口、动画输出根节点等必需节点。删除可编辑图中的复合节点会同时移除它拥有的子图。`SetNode` 的引脚名或默认值无效时，节点位置和注释会保留原值。动画播放器也会先检查资产类型。预览删除关卡蓝图事件时，Actor 的委托绑定保持有效。

### 2.9 挂载 AIRules

插件 [`AIRules.mdc`](../Resources/AIRules.mdc) **不**经 MCP 注入，需复制到游戏项目 IDE Rules，与握手 Instructions 互补。

1. 复制 `Resources/AIRules.mdc` → 游戏项目 `.cursor/rules/nexuslink-workflow.mdc`
2. 编辑副本的项目定制节：填写默认 `PathFilter` 前缀
3. 插件升级后 diff 插件内 `AIRules.mdc`，将通用段合并进项目副本

项目规则只需补充调用流程和项目约束，工具清单以当前宿主为准。

### 2.10 危险 Capability 与脚本执行

**仅能执行任意代码的 capability 才标记 `Dangerous`**，包括任意控制台命令和脚本执行入口。带此标签的能力**默认全部禁用**。在 **Editor Preferences → Plugins → NexusLink → 危险 Capability → 访问模式** 中管理：

| 模式 | 行为 |
|------|------|
| **全部禁用**（默认） | search 报 `disabled`，调用失败。保留 Capability 树中的勾选记录，但置灰不可改 |
| **每次手动确认** | 沿用勾选记录并允许调整；勾选的能力可被发现和调用，每次执行前弹编辑器确认窗 |
| **自定义开启** | 在 Capability 树逐项勾选；勾选后始终允许，不弹窗 |

确认模式要求 AI 传 `Reason`，说明目的、预期效果，以及为何没有更安全的专用能力。允许仅针对本次请求；拒绝返回 `ErrorKind=UserDenied`，不要重试。默认 90 秒超时后自动拒绝；全屏 PIE 下若看不到弹窗，先退出沉浸模式。独立 Game / DS 没有编辑器确认窗，Confirm 模式会拒绝执行。

`SearchCapabilities` 返回 `TtlSeconds=0`，发现结果始终重新查询 UE。精确查询仍报 `disabled` 时，查看 `AccessStateSource=UE`、`DangerousCapAccess`、`bExplicitlyDisabled`、`bSessionDisabled`，区分危险访问模式、逐项关闭与会话临时关闭。

启动参数 `-NexusEnableDangerousCaps` 会在本会话中允许当前已注册的全部危险能力，覆盖访问模式但不写入设置。调试面板也可临时允许单条能力，见 [§2.4](#24-游戏内调试面板pie--独立包)。

![危险 Capability 的全部禁用、每次手动确认和自定义开启模式](images/dangerous-capability-mode.png)

**脚本入口与前提**：

- `ExecCommand`：执行 UE 控制台命令并捕获输出。
- `ExecPython`：在编辑器中执行 Python（`Exec` / `File` / `Eval`），返回 stdout 与 traceback；宿主须启用 **Python Editor Script Plugin**。
- NexusLinkExt 的 `EvalRuntimeLua` / `DofileRuntimeLua`：同样默认禁用，安装前提见 [§2.1](#可选安装-nexuslinkextunlua)。

编辑器 UI 输入、测试控制、编译及配置修改等专用能力，不因写入或不可撤销而列为危险能力；其参数、宿主、事务和长操作限制仍然适用，见[编辑器工具](editor-toolsets.md)。已有逐项禁用记录仍然保留。

只查询 `unreal.*` API 是否存在时，优先使用默认开启的只读 `GetPythonApi`。它同样需要 Python 插件，但只将白名单校验后的参数嵌入固定 `inspect` 脚本，不接受用户代码。

**脚本为何默认禁用**：Python 可读写文件、启动子进程，等价于进程内任意代码执行；脚本也可绕过专用能力的启用边界，触碰错误线程、失效对象或 GC 而导致崩溃。自由文本脚本须自行处理引擎 API 的版本差异、错误与输出大小。

专用能力使用 Schema 校验和结构化响应，并按支持的写路径记录事务；脚本则允许任意分支、循环和副作用。`ExecPython` 虽然开启事务，直接赋值与包级操作仍可能不可撤销，`bUndoRecorded=true` 也不保证全部可撤。具体写法见 [Python Undo 语义](#execpython-的-undo-语义与-bundorecorded)，批次边界见[写入与回滚](#修改了属性但-ue-中没有生效--磁盘未变化)。

先用 `SearchCapabilities` 找专用能力。仅在缺少对应能力、需要带分支或循环的批处理，或排查能力自身问题时使用脚本；缺失能力可通过 `SubmitFeedback` 反馈，用完后关闭临时授权。

---

## 3. NexusDesktop

独立托盘程序，**无需 IDE 插件**。默认 `:6700`。

### 3.1 安装并启用中转

1. 从 [NexusDesktop Releases](https://github.com/bytepine/NexusDesktop/releases) 下载：**Windows** `NexusDesktop-windows-amd64-v<版本>-setup.exe`，**macOS** `NexusDesktop-darwin-arm64.dmg`（仅 Apple Silicon）。不要下载 `*-update.zip`（应用内更新包）
2. 安装并启动，程序进入系统托盘（macOS 为菜单栏，不出现在 Dock）
3. 右键托盘图标，勾选 **启用中转服务器**（新安装默认关闭）
4. 确认状态行显示当前 UE 工程；多开编辑器或独立 Game / DS 时，通过 **选择 UE 实例** 切换目标

![NexusDesktop 托盘中的启用中转服务器与客户端配置入口](images/desktop-relay-tray.png)

安装范围、应用内更新、开机自启见 [NexusDesktop README](https://github.com/bytepine/NexusDesktop/blob/master/README.md)。

### 3.2 复制 MCP 客户端配置

1. 托盘选择 **MCP 客户端配置…**
2. 选择 **Streamable HTTP** 和 Cursor 或 CodeBuddy，再点击 **复制**
3. Cursor：把生成的 `nexus-unreal` 条目合并进 `~/.cursor/mcp.json` 的 `mcpServers`（Windows 为 `%USERPROFILE%\.cursor\mcp.json`）；保留已有的其他服务器条目
4. CodeBuddy：粘贴到自定义 MCP 配置中

![NexusDesktop 生成 Streamable HTTP 客户端配置，Token 已打码](images/desktop-client-config.png)

Cursor 完整配置结构示例（占位符须替换为客户端配置窗口复制的 Token）：

```json
{
  "mcpServers": {
    "nexus-unreal": {
      "url": "http://127.0.0.1:6700/stream",
      "headers": {
        "Authorization": "Bearer <Token>"
      }
    }
  }
}
```

![Cursor mcp.json 中的 nexus-unreal 配置，Token 已打码](images/cursor-mcp-config.png)

CodeBuddy / Windsurf 的服务器条目还包含 `"transportType": "streamable-http"`，使用窗口按客户端生成的配置即可。端口冲突时会自动顺延，URL 以 NexusDesktop 显示的实际端口为准；不要把 UE 的 `:45000` 或 WS 的 `:55000` 填成中转地址。

### 3.3 验证连接

1. 重启 MCP 会话或重新打开 AI 面板，确认 `nexus-unreal` 显示已连接
2. UE 默认 SearchMode 提供 `SearchCapabilities`、`CallCapability`、`SubmitFeedback` **3 个元工具**；NexusDesktop 还提供 `list_unreal_instances`、`connect_unreal_instance`，因此经中转通常显示 **5 个工具**。若首次连接只见两个实例工具，先发现并连接 UE，再刷新清单
3. 向 AI 输入：**「使用 MCP 告诉我当前 UE 编辑器信息。」**
4. 核对实际调用返回的引擎版本、工程和运行状态是否与目标编辑器一致；不要仅凭绿色连接状态判断 UE 已连通

以下是旧版 CodeBuddy 的调用与返回示例；实际信息应来自你当前连接的工程。

![CodeBuddy 通过 MCP 获取编辑器信息的示例](images/codebuddy-editor-info.png)

### 3.4 日常使用

直接描述目标并要求 AI 使用 MCP，无需记忆 Capability 名称。例如：

- 「使用 MCP 查看这个蓝图有哪些变量」
- 「使用 MCP 检查当前 PIE 中玩家角色的位置和可见性」
- 「使用 MCP 检查当前 DS 中指定 Actor、行为树或 GAS 的运行状态」
- 「使用 MCP 把这个 Widget 的文本改为指定内容，保存前先告诉我改动」
- 「使用 MCP 只看我接下来这次操作的 Output Log」
- 「使用 MCP 检查这个蓝图是否绑定了 Lua」（需要 NexusLinkExt）

涉及资产时让 AI 先搜索真实路径；写入后读回检查，并按需保存资产。托盘 **暂停 Agent 转发** 会让后续请求排队。删除、重命名、停止 PIE 等操作默认触发写入前确认，可在设置中选择关闭、仅破坏性操作或全部写操作；确认行为见 [代理会话层](proxy-session.md)。提交前检查版本管理差异，尤其是二进制资产。

---

## 4. NexusRider

1. Rider **Settings → Plugins → Marketplace** 搜索 **Nexus MCP**（或从 [Releases](https://github.com/bytepine/NexusRider/releases) 装 zip）
2. **打开一个项目**（须 Open Project 后服务才监听）
3. **Settings → Tools → Nexus MCP** — 勾选 **启用 Nexus MCP 服务器**（默认 `:6800`）
4. AI 客户端指向 `http://127.0.0.1:6800/stream`

设置项、状态栏、多窗口端口自动换成下一个见 [NexusRider README](https://github.com/bytepine/NexusRider/blob/master/README.md)。

---

## 5. NexusVSCode

1. 在 VSCode / Cursor / CodeBuddy / Windsurf 扩展面板搜索 **Nexus MCP** 并安装（[Open VSX](https://open-vsx.org/extension/byteyang/nexus-mcp-vscode) · [VS Marketplace](https://marketplace.visualstudio.com/items?itemName=byteyang.nexus-mcp-vscode)）。或从 [Releases](https://github.com/bytepine/NexusVSCode/releases) 装 `.vsix`
2. **Settings** → `nexusMcp.enabled` = `true`（默认 `:6900`）
3. AI 客户端指向 `http://127.0.0.1:6900/stream`，或命令面板 **Nexus MCP: 复制 MCP 客户端配置**

配置键与命令面板见 [NexusVSCode README](https://github.com/bytepine/NexusVSCode/blob/master/README.md)。

---

## 6. 常见问题

### AI 客户端「MCP 初始化超时」

- UE 已启动且 NexusLink 已加载；编辑器勾选 **启用 MCP 服务器**，独立 Game / DS 则追加 `-EnableNexusMcp`
- 代理模式下 Desktop 托盘已启用中转 / Rider 或 VSCode 总开关已开，且状态显示已连 UE
- AI 配置的端口与界面显示的实际端口一致
- 身份验证开启时 `mcp.json` 须带 `Authorization: Bearer`，且 token 是对端接受的那份（见 [§1.1](#11-身份验证)）

### 独立 Game / DS 启动后 NexusDesktop 中看不到

确认原有启动参数中已追加 `-EnableNexusMcp`，并检查启动日志是否出现 MCP 启动信息；Shipping 不支持 MCP。在托盘执行 **扫描 UE 实例**，再通过 **选择 UE 实例** 按进程、PID 或实际端口切换。独立进程不会继承编辑器的 Preferences 勾选。

### 搜不到 Lua / 蓝图绑定相关能力

确认已安装并启用 **NexusLinkExt** 和 **UnLua**，重启编辑器后用 `SearchCapabilities` 搜索 `lua`。这些能力不在 NexusLink 核心包中；`EvalRuntimeLua`、`DofileRuntimeLua` 默认禁用，须另行设置访问模式。安装步骤见 [§2.1](#21-安装)。

### 连接被拒（401 / `unauthorized`）

按报错方向排查：

| 现象 | 原因 | 处理 |
|------|------|------|
| AI → 中转/UE 报 401 | `mcp.json` 没带 Bearer，或 token 不是对端接受的那份 | 从对端设置面板复制 token（UE 是 **MCP 身份验证 Token**）；跨机用对端本机 token |
| 中转日志显示 WS auth 失败 | 中转拿不到 UE 的 token（多为跨机、或用了旧版中转） | 跨机在中转填 `remoteUnreal` 的 token，或把 UE token 加到中转 **额外身份验证 Token**；旧版中转须升级 |
| 填了额外 Token 仍被拒 | token 不合法（须 32–128 位十六进制），或粘贴了别的字段 | 逐条重新添加；UE 日志会打印「没有合法条目」告警 |

同机四端共用一份 token 文件，正常无需任何配置；出现 401 多半是跨机或版本不齐。

### 工具调用久不返回 / 代理报超时

`tools/call` 全程同步执行，UE 端没有请求级超时；代理里（Desktop/Rider/VSCode）统一 120s 超时且**不重试**，同一长连接上的请求还会串行排队——一个慢调用会连带堵住同会话后续请求。

- 优先避免触发慢调用：`SearchAsset` 不要用 `AssetType=all` 配 `PathFilter=/Game/` 之类的宽搜（已有的 arg-invalid 校验只挡最坏情形）；蓝图批量编译/存盘、`CaptureViewport` 等本身耗时随场景规模增长
- 直连 `:45000` 没有代理的 120s 限制，但编辑器仍会同帧掉帧到调用结束
- 排查数据来源：UE 输出日志按 `LogNexusMcpDispatcher` 过滤 Warning（超过慢调用阈值会打印耗时）；反馈报告（[§2.6](#26-设置面板与反馈)）的 `SlowCall`（含最终报错的慢调用）与代理里 `ProxyTimeout` 两个 category

### 多个 AI 客户端同时使用

UE 与各客户端均支持 per-session 隔离（`Mcp-Session-Id`）。可同时连同一 MCP 服务器。

### 多个 UE 实例同时运行

每个 UE 实例自动分配不同端口。代理可发现全部实例并在托盘/状态栏切换。直连须手动指定端口。

### 游戏里怎么看 MCP 状态 / 临时关某个 Capability

PIE 或 Development 独立包按 `~` 打开控制台，执行 `NexusLink.Mcp panel`。面板上半是运行信息与开启/关闭/重启，下半可按会话临时勾选 Capability（不写 Preferences）。Dedicated Server 无视口，改用 `NexusLink.Mcp status`。Shipping 编译期剔除 MCP，无此命令。详见 [§2.4](#24-游戏内调试面板pie--独立包)。

### 独立包搜不到 `GetOutputLog` / `CaptureViewport` / `ExecCommand`

这四个已迁到 Runtime，Development 独立包 catalog 里应能搜到（`ExecCommand` 除外：它带 `dangerous`，默认 Disabled）。不要按旧文档去 Editor 分类找。截图用 `Target=pie` 或 `Editor`/`EditorDesktop`。

LevelEditor 面板 tab（`ContentBrowser` / `details` / `OutputLog` …）与按 `ViewAngle` 环绕拍 Actor 改由 **`CaptureEditorPanel`** 提供，仅编辑器可见，独立包搜不到属预期。`CaptureEditorPanel Target=list` 可列出面板名、Tab ID 与当前是否打开；未登记的 Tab ID 也能直接传。

### 走代理时编辑器正在编译 / 重启

代理会尽量返回上次读快照（结果带 `_proxy.degraded: "unavailable"`）。**不要**循环调用 `list_unreal_instances`。写操作仍失败。约定见 [proxy-session.md](./proxy-session.md)。直连 `:45000` 没有该层。

### 代理弹出写操作确认

Desktop / Rider / VSCode 默认对删除、重命名、停止 PIE 等破坏性调用弹确认（`writeGate=destructive`）。可改为 `off` 或 `All`。Pause 会让后续远端调用在代理排队。

### 修改了属性但 UE 中没有生效 / 磁盘未变化

批量蓝图迁移可用嵌套默认值读取、自定义事件命名、继承成员引用重映射及类型化数组操作，见[迁移约束](asset-edit-preview.md#批量蓝图迁移)。`bRequiresCompile` / `GeneratedClassState` 区分源蓝图已修改与生成类已可用。保存前发现临时或无效 UFunction super 引用时，返回 `SaveDiagnostics` 并保留脏标记，不进入可能触发断言的 SavePackage；成功编译不保证第三方运行时函数绑定可序列化。

`set_*_property` 改的是内存；须 `SaveAsset` 或 manage 传 `bSaveToDisk=true`。BP/ABP/WBP 可再传 `bCompile=true`。

地图和已加载流送子关卡保存会验证包内的 `UWorld/PersistentLevel`，再走原生 `SaveLevel/SaveWorld`；无有效地图对象时返回结构化错误。`GetAssetLevel(Sections=["Navigation"])` 只读返回目标关卡的可见性、导航数据块数量及有界路径/类型列表，不加载或显示关卡。

蓝图原生组件可用 `SetComponentProperty` 的实际组件对象名或反射成员名定位。若复杂组件写入超时，先回读确认状态；可改用 `SetDefaults` 的成员路径（如 `Mesh.SkeletalMesh`、`Mesh.AnimClass`、`CapsuleComponent.BodyInstance`），不要自动重放整批写入。

Map 键含点时，使用形如 `Values["a.b"]` 的属性路径。读取蓝图 `Defaults`、比较蓝图 `Component` 或关卡 `ActorProperties` 时，将路径放进 `PropertyPaths`。普通 `SetDefaults` 写入、`ResetComponentPropertyToDefault` 和 `ResetActorPropertyToDefault` 使用单个 `PropertyPath`。对 `SetDefaults` 使用预览、`bVerify=true` 或 `ExpectedValue` 时仍会拒绝此类容器元素路径。

Set 元素按值定位。例如可用 `Ids[1]` 读取元素，修改时写入整个 `Ids`。`SetComponentProperty` 可修改组件和它拥有的子对象；指向共享材质等资产的引用可以替换，共享资产本身的属性须通过该资产的工具编辑。关卡组件中由构造脚本控制的值，应在蓝图或构造脚本的输入上调整。

`SetDefaults` 必须显式提供字符串 `Value`。例如，`Tags` 的 `Value=""` 会清空数组，省略 `Value` 则返回错误并保留原值。关卡 `SetProperty` 可修改 WorldSettings 及其自有子对象中可由编辑器事务记录的属性。成功时从编辑器回读实际值，包括 Lightmass 的数值钳制结果。失败批次会恢复已记录的写入。共享资产须通过相应资产工具编辑。

StateTree 的 `AddTransition` 要求源、目标状态名在树内分别唯一。目标改名后，`GetAssetStateTree` 按链接 GUID 显示新名称。`AddTask` 和 `AddEnterCondition` 的 `NodeType` 必须分别对应任务或条件类型，且须被该资产的 Schema 接受。禁用进入条件的 Schema 会拒绝添加条件。单任务 Schema 的任务在读写时使用索引 0，已有任务时再次添加会返回错误。

`CallCapability.Calls[]`（≥2）把自动编译和保存延迟到全部业务操作完成后；任一操作或自动编译失败会尝试回滚记录过的内存修改，并跳过自动保存。条目错误、section 错误、编译/保存错误均会返回 `isError=true`，详情保留在 `structuredContent`。`bRolledBack` / `UndoNote` 说明是否执行了内存回滚；保存阶段不保证磁盘原子性，显式 `SaveAsset` / 创建 / 删除 / 重命名以及运行时副作用也不在该回滚范围内。单次 manage 的部分成功操作仍保留，不要把整条请求盲目重试。

### MCP 搜不到 GAS / Niagara 等能力

在 **编辑 → 插件** 中启用所需的引擎插件（如 `GameplayAbilities` 或 `Niagara`），保存项目配置。重新编译项目并启动编辑器后，用 `SearchCapabilities` 查询对应工具。可用范围取决于引擎版本和构建目标。若使用预编译的 NexusLink 二进制，项目需要启用该二进制链接的引擎插件。项目插件配置变化时，用当前配置从源码重建 NexusLink。

升级时先用新包的 `NexusLink/` 替换旧目录，避免旧源码和二进制混入构建。从独立集成插件版本升级时，还需移除 `.uproject` 中的旧条目（如 `NexusLinkNiagara`）及 `Plugins/` 中对应的目录。保留项目在用的第三方扩展 `NexusLinkExt`。如果某个引擎插件以前只由旧集成间接启用，请在项目中启用它，再用新源码重新编译项目。

### `ExecPython` 报 Python plugin module not loaded

`ExecPython` 需要项目在编译时启用 **Edit → Plugins → Scripting → Python Editor Script Plugin**。启用后重新编译项目，再启动编辑器。该 cap 与 `ExecCommand` 一样**默认禁用**，须把访问模式改为「每次手动确认」或「自定义开启」并勾选对应 cap，或用 `-NexusEnableDangerousCaps` 启动。Confirm 模式还须传 `Reason`，由编辑器弹窗批准本次请求。跨版本写 Python 前先用只读 `GetPythonApi`（默认开）核对当前引擎的 `unreal.*` 签名，不要凭记忆套 5.x API。

UE 5.6+ 还会区分「已配置未启用」与「已启用未初始化」两种中间态，报错文案会直接说明该去 Project Settings 打开还是等编辑器启动完再重试。

### `ExecPython` 三种 mode 的差别

| mode | 传什么 | 作用域 |
|---|---|---|
| `Exec`（默认） | `Code`：多语句字面脚本 | 始终是 console 全局字典，**变量与 import 会在多次调用间保留** |
| `Eval` | `Code`：单个表达式，结果回 `Result` | 同上，可读到 `Exec` 留下的变量 |
| `File` | `ScriptPath`：相对 `Content/Python/` 的 `.py` | 默认隔离；`bPersistent=true` 才并入 console 字典 |

`File` 模式的路径在 C++ 里校验：必须相对、不含 `..`、以 `.py` 结尾且真实存在，否则直接 `ArgInvalid`——UE 原生的 `ExecuteFile` 靠「首 token 是不是 `.py`」自动分流，路径写错会被当字面代码执行，报出与真实原因无关的 `NameError`。

### `ExecPython` 的 Undo 语义与 `bUndoRecorded`

`ExecPython` 和其它写 cap 一样被 `FNexusEditorTransaction` 包了一笔事务，但 **UE 事务只记录调用过 `Modify()` 的对象**，而 Python 的两条写路径行为不同：

| 写法 | 底层 NotifyMode | 触发 `Modify()` | 可 Undo |
|---|---|---|---|
| `obj.foo = x` | `Never`（Python 属性 setter 的默认值） | 否 | **否** |
| `obj.set_editor_property("foo", x)` | `DEFAULT` → `PreEditChange` | 是 | 是 |
| 先 `obj.modify()` 再改 | 显式 | 是 | 是 |
| `unreal.XxxLibrary.foo()` | 看原生实现自己有没有 `Modify` | 不定 | 不定 |

**要能撤销就用 `set_editor_property`**。混用两种写法最危险：Ctrl+Z 回滚一部分、留下另一部分，资产落进一个从未存在过的中间态。

返回的 `bUndoRecorded` 是执行前后事务记录数的差值：`true` 表示本次确实产生了可回滚记录，`false` 表示 Ctrl+Z 撤不掉这次改动。注意它只说明「有没有」，不保证「全部」——脚本里一半走 `set_editor_property`、一半直接赋值时它同样是 `true`。若同一对象在本批 `calls[]` 中已被别的 cap 记录过，`Modify()` 不会新增记录，此时会偏保守地报 `false`。

还有三类改动无论怎么写都撤不了：

- **包级操作**：`create_asset` / `DeleteAsset` / `RenameAsset` / `SaveAsset` 不在事务范围内。脚本「建资产 + 改属性」后撤销，只回滚属性，资产还在。
- **脚本自己开事务**：Python 自带 `unreal.ScopedEditorTransaction`。它在我们已开的事务里属于嵌套，而 UE 的 `UTransBuffer::Cancel` 不支持部分取消（日志原话是 *Canceling transaction partially is unsupported. Canceling %s entirely.*）——脚本里一句 `tx.cancel()` 会取消整笔，`calls[]` 批量下会连带取消同批其它 cap 的写入。**不要在 `ExecPython` 里 cancel 事务**。
- **撑爆 undo 缓冲区**：上限来自 `GEditorPerProjectIni` 的 `[Undo] UndoBufferSize`，默认仅 16 MB，超出后会从头逐笔丢弃历史。循环 `Modify()` 上万个对象会把用户之前的手工操作历史一起挤掉；这类批量改写请拆批或改用声明式 cap。

[后续编辑器领域](editor-remaining-toolsets.md)说明 UMG 变量/事件、材质整理、设置与插件持久化、Sequencer 条件/FBX 及 AnimMixer 的版本边界。
