# YomkPlugSysBuilder（门面服务）

YomkPlugSys 的唯一用户门面服务：按插件系统清单（manifest.yomk）驱动插件装载与实例创建、聚合内省、提供两种卸载语义。注册该服务即自动托管内部服务（解析层 ManifestParser / 机制层 Loader / 数据层 Manager）的注册与注销。全部请求经链式域入口 `yomk::plug_sys()` 发起，阻塞至服务应答。

## 适用与不适用

✅ 适合：
- 运行时按插件系统清单批量装载 so 插件并创建实例（自动化编排入口）
- 查询已加载插件 / 存活实例 / 最近构建信息
- 卸载插件（强制 / 有存活实例拒绝两种语义）

❌ 不适合：
- 单个实例的细粒度创建销毁（内部服务 `/YomkPluginManager/*` 仅白盒测试专用，见[生命周期](PluginLifecycle.md)）
- 跨进程使用（消息包经 shared_ptr 进程内持有传递，无序列化）
- 插件 so 的业务逻辑实现（见[插件开发指南](YomkPluginInterface.md)）

> 前置概念：[消息包](../../YomkServer/docs/YomkMsg.md)——入参与返回负载均为强类型消息包；服务注册方式见[快速开始](quickstart.md)。

## 域入口速查

| 场景 | 链 | 终结与返回 |
|---|---|---|
| 清单构建 | `yomk::plug_sys().manifest(manifestPath).build()` | → `Response`（data 为 `BuilderInfo`：清单条目/路径/结果/插件数/实例数） |
| 强制卸载 | `yomk::plug_sys().plugin_name(pluginName).unload()` | → `Response`（先清空该插件实例表再卸载；外部引用未释放时 `Failed`） |
| 尝试卸载 | `yomk::plug_sys().plugin_name(pluginName).try_unload()` | → `Response`（有存活实例 `Failed`，插件保持加载） |
| 最近构建 | `yomk::plug_sys().get_build_info()` | → `Response`（data 为 `BuilderInfo`） |
| 插件列表 | `yomk::plug_sys().list_plugins()` | → `Response`（data 为 `PluginInfoList`） |
| 插件信息 | `yomk::plug_sys().plugin_name(pluginName).get_info()` | → `Response`（data 为 `PluginInfo` 单条插件信息；未知插件 `Failed`） |
| 实例列表 | `yomk::plug_sys().list_instances()` | → `Response`（data 为 `InstanceInfoList` 全量实例明细） |
| 插件实例 | `yomk::plug_sys().plugin_name(pluginName).list_instances()` | → `Response`（data 为 `InstanceInfoList`，仅该插件下的实例；未知插件 `Failed`） |
| 实例查插件 | `yomk::plug_sys().instance_name(instanceName).get_info()` | → `Response`（data 为 `PluginInfo`；未知实例 `Failed`） |
| 实例配置 | `yomk::plug_sys().get_instance_cfg(instanceName)` | → `Response`（data 为 `String` 文件内容；未知实例/不可读 `Failed`） |
| 版本查询 | `yomk::plug_sys().get_version()` | → `Response`（data 为 `String`：`YomkPlugSys vX.Y.Z`） |

> `instanceName` 一律为限定名 `插件名.实例名`（全局唯一主键）；`pluginName` 为插件 meta 名。

## 使用示例

```cpp
#include <yomk/plug_sys/YomkPlugSysApi.h>
using namespace yomk;

yomk::server().init();
yomk::server().srv<yomk::service::plug_sys::YomkPlugSysBuilder>().create();

// 按清单构建（manifest 绑定清单路径，build 终结；插件系统清单见 PlugSysManifest.md；任一步失败 Failed 并指明清单行号）
auto build = yomk::plug_sys().manifest("examples/workflow/manifest.yomk").build();

// 内省：插件列表与实例列表
auto plugins = yomk::plug_sys().list_plugins();
auto instances = yomk::plug_sys().list_instances();                        // 全量实例明细
auto one = yomk::plug_sys().plugin_name("ConnectionService").list_instances(); // 仅该插件下的实例

// 卸载（有存活实例时 try_unload 拒绝；unload 先清空实例表再卸载，外部引用未释放同样拒绝）
auto r = yomk::plug_sys().plugin_name("ConnectionService").try_unload();
```

结果一律在 `Response.data` 中，按返回类型解包：

```cpp
auto arr = yomk::msgs::unpack<yomk::msgs::plug_sys::PluginInfoList>(plugins.data);
if (arr)
{
    for (const auto& m : arr->d)
        std::cout << m.name << " v" << m.version << std::endl;
}

auto info = yomk::msgs::unpack<yomk::msgs::plug_sys::BuilderInfo>(build.data);
if (info)
    std::cout << "built plugins:" << info->d.plugins << " instances:" << info->d.instances << std::endl;
```

> `unpack` 类型不匹配或 data 为空返回 `nullptr`（不抛异常），使用前须判空。

## 注意事项

- `build` 流程：清单解析委派 `/YomkManifestParser`（实例块 `[实例名]` + `lib` / `config` 键）→ 校验实例配置与动态库存在 → 加载（同一 so 路径已加载则幂等复用；另一个 so 文件导出同名 meta 会被拒绝）→ 按块名创建（登记为限定名）。任一步失败 `Failed` 并指明清单行号（清单不可读、首行标识缺失同样失败）。
- `unload` 与 `try_unload` 是两种语义：前者先清空该插件实例表再卸载（不等待实例自然销毁）；后者不动实例、有存活实例即拒绝。两者的最终卸载都经 Loader 判活，外部仍持有实例引用时都会 `Failed`（`instances still alive`），此时 `unload` 已清空实例表、插件仍加载。边界详见[插件生命周期](PluginLifecycle.md)。
- `BuilderInfo` 反映**最近一次**构建（清单路径/结果/实例条目（限定名、库文件、配置文件）/插件与实例数），空值 = 尚未构建；多次构建只保留最后一次。
- 门面服务注册后即可请求；未注册时请求返回 `Failed`。
- 版本值由 CMake 编译期注入（`project(VERSION)` 单一来源），运行时查询返回形如 `YomkPlugSys v3.0.0` 的描述（版本号随工程版本变化）。

## 常见问题 FAQ

- **请求阻塞吗？** 门面接口同步阻塞至服务应答，扩展本身不提供异步封装。需要非阻塞时可绕过门面，用底层通用通道 `yomk::server().url(...).msg(...).async(callback).request()` 自行投递：投递即返回，结果经回调送达，回调在异步池线程执行（不得在回调内同步等待同一请求）。此时要自行承担：请求顺序不再保证（如异步 `build` 与同步 `unload` 可能先到 `unload`）、投递被丢弃时无返回值可判（仅诊断日志）、在途消息包持有的实例引用同样会阻止卸载。
- **build 重复执行同一清单？** 已加载插件幂等跳过；实例重名拒绝，返回 `Failed` 并指明行号。
- **消息类型发错了会怎样？** 服务侧返回 `Failed`（`invalid request msg type`），报出期望与实际类型名。

## 相关跳转

- [插件生命周期](PluginLifecycle.md)：各接口的状态机语义与失败分支
- [插件系统清单](PlugSysManifest.md)：`build` 入参文件的完整语法
- [插件开发指南](YomkPluginInterface.md)：被装载 so 的开发规范

## 完整示例

完整可运行演示见 `examples/ExampleYomkPlugSysBuilder.cpp`（随扩展默认编译安装到 `<安装路径>/bin`）：以 `examples/workflow` 的两个示例插件串起 初始化 → 构建（含构建信息）→ 内省（插件/实例/按插件过滤/按实例查插件/实例配置）→ 卸载 全流程，每一步注释标明【接口 / 输入 / 输出】，运行即可观察实际结果。
