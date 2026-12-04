#pragma once
#include <string_view>

// 扩展服务 URL 常量与语义描述常量.
// 设计取舍: 沿用 SDK 内置模块风格（参考 yomk/fn_pool/YomkFunctionPoolUrl.h）——
// URL 常量 inline constexpr std::string_view 编译期常量, 请求链全程 string_view 透传零堆分配;
// yomk::url::plug_sys 为扩展子命名空间, 不占 yomk::url 根;
// 常量名一律 k 前缀 + PascalCase, 域已由命名空间表达不再自我前缀（kBuild 而非 kPluginBuild）,
// 组域词 Mgr/Loader/Parser 保留以表达同一扩展内按服务分组的域归属;
// URL 常量集中在前, 语义描述常量集中在后按序一一对应, 描述常量取同名 + Desc（kBuildDesc）;
// 描述文案一律多行 R"(...)" 块固定五章节（# Overview/# Inputs/# Outputs/# Behavior/# Notes）,
// 失败按三态归因写在 Notes（错型/空包经 unpack 判空兜错回 Failed, 分发期不校验消息类型）;
// installFunc 第三参引用 T::kTypeName, 第四参仅引用描述常量, 请求链一律引用 URL 常量不裸写字符串字面量.
// yomk::url::plug_sys 为开放命名空间, 扩展常量按同风格直接追加, 不做集中注册.
namespace yomk::url::plug_sys
{
// ---- /YomkPlugSysBuilder/*（对外门面：编排与代理） ----
inline constexpr std::string_view kBuild = "/YomkPlugSysBuilder/build";
inline constexpr std::string_view kGetVersion = "/YomkPlugSysBuilder/get_version";
inline constexpr std::string_view kGetBuildInfo = "/YomkPlugSysBuilder/get_build_info";
inline constexpr std::string_view kListPlugins = "/YomkPlugSysBuilder/list_plugins";
inline constexpr std::string_view kGetPlugin = "/YomkPlugSysBuilder/get_plugin";
inline constexpr std::string_view kListInstances = "/YomkPlugSysBuilder/list_instances";
inline constexpr std::string_view kGetPluginByInstance = "/YomkPlugSysBuilder/get_plugin_by_instance";
inline constexpr std::string_view kGetInstanceCfg = "/YomkPlugSysBuilder/get_instance_cfg";
inline constexpr std::string_view kUnload = "/YomkPlugSysBuilder/unload";
inline constexpr std::string_view kTryUnload = "/YomkPlugSysBuilder/try_unload";

// ---- /YomkPluginManager/*（内部服务：插件/实例表管理） ----
inline constexpr std::string_view kMgrLoad = "/YomkPluginManager/load";
inline constexpr std::string_view kMgrTryUnload = "/YomkPluginManager/try_unload";
inline constexpr std::string_view kMgrForceUnload = "/YomkPluginManager/force_unload";
inline constexpr std::string_view kMgrCreateInstance = "/YomkPluginManager/create_instance";
inline constexpr std::string_view kMgrDestroyInstance = "/YomkPluginManager/destroy_instance";
inline constexpr std::string_view kMgrList = "/YomkPluginManager/list";
inline constexpr std::string_view kMgrGetPlugin = "/YomkPluginManager/get_plugin";
inline constexpr std::string_view kMgrListInstances = "/YomkPluginManager/list_instances";
inline constexpr std::string_view kMgrGetPluginByInstance = "/YomkPluginManager/get_plugin_by_instance";
inline constexpr std::string_view kMgrGetInstanceCfg = "/YomkPluginManager/get_instance_cfg";

// ---- /YomkPluginLoader/*（内部服务：so 加载/卸载/工厂，dl 层） ----
inline constexpr std::string_view kLoaderLoad = "/YomkPluginLoader/load";
inline constexpr std::string_view kLoaderUnload = "/YomkPluginLoader/unload";
inline constexpr std::string_view kLoaderGetMeta = "/YomkPluginLoader/get_meta";
inline constexpr std::string_view kLoaderCreate = "/YomkPluginLoader/create";
inline constexpr std::string_view kLoaderDelete = "/YomkPluginLoader/delete";

// ---- /YomkManifestParser/*（内部服务：清单解析，无状态） ----
inline constexpr std::string_view kParse = "/YomkManifestParser/parse";

// 语义描述常量：与上方 URL 常量按序一一对应（installFunc 第四参引用；格式惯例见 docs/YomkServer.md「内省描述惯例」）
// /YomkPlugSysBuilder/*
inline constexpr const char* kBuildDesc = R"(
# Overview
解析构建清单并编排插件加载与实例创建（清单解析委派 Parser，加载/创建委派 Manager）；与 /get_build_info 的边界：本端点执行构建动作，/get_build_info 仅回读最近一次构建快照。

# Inputs
data 为 BuildPlugSysReq 包（d.manifestPath 指向 manifest.yomk 清单文件）。

# Outputs
data 为 BuilderInfo 包（path 清单路径、result 构建结果、plugins/instances 计数、entries 已创建实例条目），msg "ok"。

# Behavior
同步执行；加载插件 so、创建实例并登记实例 cfgPath（仅登记不读取）；记录最近一次构建信息供 /get_build_info 查询；重复 build 对已加载 so 幂等跳过，仅补载缺失项。

# Notes
前置条件 manifestPath 指向合法清单文件；Failed=请求包非 BuildPlugSysReq（unpack 判空兜错）/清单解析失败/插件加载或实例创建失败（透传内部服务原因）。
)";

inline constexpr const char* kGetVersionDesc = R"(
# Overview
返回扩展版本号，用于确认当前加载的扩展构建版本（CMake 编译期注入，单一来源 project(VERSION)）。

# Inputs
无（不带请求包）。

# Outputs
data 为 String 包（"YomkPlugSys v<版本号>"），msg "ok"。

# Behavior
同步纯读，不修改任何状态；幂等。

# Notes
无失败分支。
)";

inline constexpr const char* kGetBuildInfoDesc = R"(
# Overview
返回最近一次 build 的清单路径与构建结果快照（path 为空 = 尚未执行过 build）。

# Inputs
无（不带请求包）。

# Outputs
data 为 BuilderInfo 包（path 清单路径、result 构建结果、plugins/instances 计数、entries 已创建实例条目），msg "ok"。

# Behavior
同步纯读，不修改任何状态；幂等。

# Notes
无失败分支。
)";

inline constexpr const char* kListPluginsDesc = R"(
# Overview
代理 Manager /list：列出全部已加载插件（只列举，按名查询走 /get_plugin）。

# Inputs
无（不带请求包）。

# Outputs
data 为 PluginInfoList 包（总数由 d.size() 承载），msg "ok"。

# Behavior
同步纯读（转发 Manager 插件表）；幂等。

# Notes
无失败分支。
)";

inline constexpr const char* kGetPluginDesc = R"(
# Overview
代理 Manager /get_plugin：按插件名查询单条 PluginInfo。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 PluginInfo 包（插件元数据），msg "ok"。

# Behavior
同步纯读（转发 Manager 插件表）；幂等。

# Notes
Failed=请求包非 String（unpack 判空兜错）/插件未加载。
)";

inline constexpr const char* kListInstancesDesc = R"(
# Overview
代理 Manager /list_instances：列出实例信息，入参插件名可选过滤。

# Inputs
可带 String 包作过滤插件名（不带包则列出全部实例；instanceName 为限定名"插件名.实例名"）。

# Outputs
data 为 InstanceInfoList 包，msg "ok"。

# Behavior
同步纯读（转发 Manager 实例表）；幂等。

# Notes
Failed=指定的过滤插件未加载；包为非 String 时不作过滤直接全量返回。
)";

inline constexpr const char* kGetPluginByInstanceDesc = R"(
# Overview
代理 Manager /get_plugin_by_instance：按实例限定名（插件名.实例名）反查所属插件。

# Inputs
data 为 String 包（d 为实例限定名）。

# Outputs
data 为 PluginInfo 包（插件元数据），msg "ok"。

# Behavior
同步纯读（转发 Manager 插件表）；幂等。

# Notes
Failed=请求包非 String（unpack 判空兜错）/实例不存在。
)";

inline constexpr const char* kGetInstanceCfgDesc = R"(
# Overview
代理 Manager /get_instance_cfg：按实例限定名读取实例配置文件内容（cfgPath 为创建时透传登记的路径，仅本端点读取）。

# Inputs
data 为 String 包（d 为实例限定名）。

# Outputs
data 为 String 包（文件原文），msg "ok"。

# Behavior
同步读文件（转发 Manager）；幂等。

# Notes
Failed=请求包非 String（unpack 判空兜错）/实例不存在/配置未登记/文件不可读。
)";

inline constexpr const char* kUnloadDesc = R"(
# Overview
强制卸载插件（代理 Manager /force_unload）：先析构其全部实例再卸载 so；与 /try_unload 的边界：不判活直接卸载。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 String 包（"ok"），msg "ok"。

# Behavior
同步执行；析构该插件全部实例（触发 delete_instance）并 unmap so；非幂等——未加载返回 Failed。

# Notes
前置条件插件已加载；Failed=请求包非 String（unpack 判空兜错）/插件未加载/卸载失败（透传内部服务原因）。
)";

inline constexpr const char* kTryUnloadDesc = R"(
# Overview
尝试卸载插件（代理 Manager /try_unload）：经 Loader weak 存活表全局判活，有存活持有者则拒绝。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 String 包（"ok"），msg "ok"。

# Behavior
同步执行；成功时清空实例表并 unmap so；非幂等——未加载或存在存活持有者返回 Failed。

# Notes
前置条件插件已加载且无任何存活实例/外部持有者；Failed=请求包非 String（unpack 判空兜错）/插件未加载/存在存活实例或外部持有者。
)";
// /YomkPluginManager/*
inline constexpr const char* kMgrLoadDesc = R"(
# Overview
加载插件并登记元信息（委托 Loader dlopen，meta 实时获取不缓存）。

# Inputs
data 为 PluginLoadReq 包（d.path 指向合法插件 so）。

# Outputs
data 为 String 包（插件名），msg "ok"。

# Behavior
同步执行；写插件表/实例表；映射 so；meta 校验失败或插件名含 '.' 时回滚卸载 so；非幂等——已加载返回 Failed。

# Notes
前置条件 path 指向合法插件 so 且插件未加载；Failed=请求包非 PluginLoadReq（unpack 判空兜错）/Loader 加载失败/插件名含 '.'/插件已加载。
)";

inline constexpr const char* kMgrTryUnloadDesc = R"(
# Overview
尝试卸载插件，委托 Loader weak 存活表做全局判活（覆盖 Manager 之外的持有者）。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 String 包（"ok"），msg "ok"。

# Behavior
同步执行；成功时清空实例表/插件表并 unmap so；非幂等——未加载或存在存活持有者返回 Failed。

# Notes
前置条件插件已加载且无任何存活持有者；Failed=请求包非 String（unpack 判空兜错）/插件未加载/存在存活实例或外部持有者。
)";

inline constexpr const char* kMgrForceUnloadDesc = R"(
# Overview
强制卸载插件：锁外析构其全部实例（触发 delete_instance）后再委托 Loader 卸载 so。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 String 包（"ok"），msg "ok"。

# Behavior
同步执行；析构该插件全部实例；写插件表/实例表；unmap so；非幂等——未加载返回 Failed。

# Notes
前置条件插件已加载；Failed=请求包非 String（unpack 判空兜错）/插件未加载/Loader 卸载失败。
)";

inline constexpr const char* kMgrCreateInstanceDesc = R"(
# Overview
为已加载插件创建实例，以限定名（插件名.实例名）传给插件并登记实例表。

# Inputs
data 为 CreateInstanceReq 包（d.pluginName 插件名、d.instanceName 实例裸名非空且组内唯一、d.instanceCfgPath 可选配置路径）。

# Outputs
data 为 String 包（实例裸名，非限定名），msg "ok"。

# Behavior
同步执行；写实例表；执行插件工厂；instanceCfgPath 仅透传登记不读取；非幂等——每次调用创建新实例，重名返回 Failed。

# Notes
Failed=请求包非 CreateInstanceReq（unpack 判空兜错）/instanceName 为空/插件未加载/实例重名/创建期间插件被卸载。
)";

inline constexpr const char* kMgrDestroyInstanceDesc = R"(
# Overview
按插件名+实例裸名移出实例表，锁外析构实例（触发 delete_instance）。

# Inputs
data 为 DestroyInstanceReq 包（d.pluginName 插件名、d.instanceName 实例裸名）。

# Outputs
data 为 String 包（"ok"），msg "ok"。

# Behavior
同步执行；写实例表；析构插件实例；非幂等——实例不存在返回 Failed。

# Notes
前置条件实例存在；Failed=请求包非 DestroyInstanceReq（unpack 判空兜错）/实例不存在。
)";

inline constexpr const char* kMgrListDesc = R"(
# Overview
列出全部已加载插件的 PluginInfo（只列举，按名查询走 /get_plugin）。

# Inputs
无（不带请求包）。

# Outputs
data 为 PluginInfoList 包（总数由 d.size() 承载），msg "ok"。

# Behavior
同步纯读（读插件表）；幂等。

# Notes
无失败分支。
)";

inline constexpr const char* kMgrGetPluginDesc = R"(
# Overview
按插件名查询单条 PluginInfo。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 PluginInfo 包（插件元数据），msg "ok"。

# Behavior
同步纯读（读插件表）；幂等。

# Notes
Failed=请求包非 String（unpack 判空兜错）/插件未加载。
)";

inline constexpr const char* kMgrListInstancesDesc = R"(
# Overview
列出实例信息，入参插件名可选过滤（instanceName 为限定名"插件名.实例名"）。

# Inputs
可带 String 包作过滤插件名（不带包则列出全部实例）。

# Outputs
data 为 InstanceInfoList 包，msg "ok"。

# Behavior
同步纯读（读实例表）；幂等。

# Notes
Failed=指定的过滤插件未加载；包为非 String 时不作过滤直接全量返回。
)";

inline constexpr const char* kMgrGetPluginByInstanceDesc = R"(
# Overview
按实例限定名反查所属插件（按组前缀+组内裸名查找，不做字符串反解析）。

# Inputs
data 为 String 包（d 为实例限定名）。

# Outputs
data 为 PluginInfo 包（插件元数据），msg "ok"。

# Behavior
同步纯读（读插件表/实例表）；幂等。

# Notes
Failed=请求包非 String（unpack 判空兜错）/实例不存在。
)";

inline constexpr const char* kMgrGetInstanceCfgDesc = R"(
# Overview
按实例限定名读取实例配置文件内容（创建时登记的路径）。

# Inputs
data 为 String 包（d 为实例限定名）。

# Outputs
data 为 String 包（文件原文），msg "ok"。

# Behavior
同步读文件；幂等。

# Notes
Failed=请求包非 String（unpack 判空兜错）/实例不存在/配置未登记/文件不可读。
)";
// /YomkPluginLoader/*
inline constexpr const char* kLoaderLoadDesc = R"(
# Overview
dlopen 插件 so，校验三个导出符号与 ABI 版本后登记入插件表。

# Inputs
data 为 PluginLoadReq 包（d.path 指向含 meta/create_instance/delete_instance 导出的合法插件 so）。

# Outputs
data 为 String 包（插件名，取自插件 meta），msg "ok"。

# Behavior
同步执行；写插件表；映射 so 进程地址空间；非幂等——同名插件已加载返回 Failed。

# Notes
前置条件插件未加载；Failed=请求包非 PluginLoadReq（unpack 判空兜错）/dlopen 失败/缺导出符号/meta 无效/ABI 不匹配/插件已加载。
)";

inline constexpr const char* kLoaderUnloadDesc = R"(
# Overview
dlclose 插件 so；卸载前先清理失效存活项并要求存活表为空（weak 判活）。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 String 包（"ok"），msg "ok"。

# Behavior
同步执行；写插件表/存活表；unmap so（此后插件代码不可执行）；非幂等——未加载或有存活实例返回 Failed。

# Notes
前置条件插件已加载且存活实例表为空；Failed=请求包非 String（unpack 判空兜错）/插件未加载/仍有存活实例。
)";

inline constexpr const char* kLoaderGetMetaDesc = R"(
# Overview
实时调用插件 meta 导出函数返回元信息（不缓存）。

# Inputs
data 为 String 包（d 为插件名）。

# Outputs
data 为 PluginInfo 包（插件元数据），msg "ok"。

# Behavior
同步纯读（执行插件导出函数）；幂等。

# Notes
Failed=请求包非 String（unpack 判空兜错）/插件未加载/meta 无效。
)";

inline constexpr const char* kLoaderCreateDesc = R"(
# Overview
调用插件工厂创建实例（限定名+cfgPath 透传），登记存活表（weak 引用）后随响应返回。

# Inputs
data 为 CreateInstanceReq 包（d.pluginName 插件名、d.instanceName 限定名、d.instanceCfgPath 可选配置路径）。

# Outputs
data 为 PluginInstance 包（持有实例智能指针，deleter 绑定该库 delete_instance），msg "ok"。

# Behavior
同步执行；写存活表；持锁执行插件工厂代码（与 unload 的 dlclose 互斥）；非幂等——每次调用产生新实例。

# Notes
前置条件插件已加载；Failed=请求包非 CreateInstanceReq（unpack 判空兜错）/插件未加载/工厂返回空。
)";

inline constexpr const char* kLoaderDeleteDesc = R"(
# Overview
销毁传入实例（入参拷贝随请求结束释放，触发 delete_instance），并回收存活表中的失效项；实例引用归 Manager 持有。

# Inputs
data 为 PluginInstance 包（待销毁实例）。

# Outputs
data 为 String 包（"ok"），msg "ok"。

# Behavior
同步执行；写存活表；析构传入实例；幂等——重复调用仅重复触发失效项回收。

# Notes
Failed=请求包非 PluginInstance（unpack 判空兜错）。
)";
// /YomkManifestParser/*
inline constexpr const char* kParseDesc = R"(
# Overview
解析构建清单文件为结构化结果（纯解析无状态）。

# Inputs
data 为 BuildPlugSysReq 包（d.manifestPath 指向 manifest.yomk 清单文件）。

# Outputs
data 为 ManifestParseResult 包（dir=清单所在目录，entries=实例块表），msg "ok"。

# Behavior
同步纯读（读文件+解析），不修改任何状态；幂等。

# Notes
Failed=请求包非 BuildPlugSysReq（unpack 判空兜错）/清单不可读/格式非法。
)";
}  // namespace yomk::url::plug_sys
