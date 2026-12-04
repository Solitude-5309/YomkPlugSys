#pragma once
#include <string>
#include <vector>

// YomkPlugSys 扩展专属载荷（namespace yomk::payload）.
// 设计取舍: 数据与消息分离——结构体只承载业务字段,同名的消息包类（见 YomkPlugSysMsg.h）
// 负责跨请求传递;服务端与调用方共用同一结构体定义,字段语义即请求契约.

namespace yomk::payload::plug_sys
{
/**
 * @brief Plugin library load request
 */
// @zh: 插件库加载请求。
struct PluginLoadReq
{
    std::string path;   // 动态库文件路径
};

/**
 * @brief Plugin metadata as registered by the manager
 */
// @zh: Manager 登记后的插件元数据。
struct PluginInfo
{
    int abi_version = 0;   // ABI 契约版本
    std::string name;      // 插件名（全局唯一，不得含 '.'）
    std::string type;      // 插件类型
    std::string version;   // 插件版本
    std::string author;    // 作者
    std::string description;   // 说明
    std::string path;          // 动态库文件路径（Manager 登记时补充）
};

/**
 * @brief Instance creation request
 */
// @zh: 实例创建请求。
struct CreateInstanceReq
{
    std::string pluginName;   // 插件名
    // 调用方指定的实例裸名（同一插件内唯一）；Manager 拼接限定名 插件名.实例名 后传给插件
    std::string instanceName;
    std::string instanceCfgPath;   // 创建透传路径（绝对路径/调用方自定，可空）：创建链路不读取不解析；仅 /get_instance_cfg 内省读取文件内容
};

/**
 * @brief Instance destruction request
 */
// @zh: 实例销毁请求。
struct DestroyInstanceReq
{
    std::string pluginName;   // 插件名
    std::string instanceName;   // 实例裸名（同一插件内唯一）
};

/**
 * @brief Manifest build request
 */
// @zh: 清单构建请求。
struct BuildPlugSysReq
{
    std::string manifestPath;   // manifest.yomk 清单文件路径
};

/**
 * @brief Parsed manifest instance block (one [instanceName] block with lib/config)
 */
// @zh: 解析后的清单实例块（一个 [实例名] 块及其 lib/config）。
struct ManifestEntry
{
    int lineNo = 0;            // 块头行号（报错定位用）
    std::string instanceName;  // 实例裸名（同一插件内唯一）
    std::string libRelPath;    // 动态库相对清单目录的路径
    std::string configRelPath;   // 清单 config 原样值（相对清单目录的路径，写绝对路径则原样保留）
};

/**
 * @brief Manifest parse result: manifest directory plus parsed instance blocks
 */
// @zh: 清单解析结果：清单所在目录 + 解析出的实例块。
struct ManifestParseResult
{
    std::string dir;                     // 清单所在目录（绝对路径；条目内的相对路径以此为基准）
    std::vector<ManifestEntry> entries;  // 按块在清单中出现的顺序
};

/**
 * @brief Instance summary used by introspection and by build snapshots
 */
// @zh: 内省与构建快照使用的实例摘要。
struct InstanceInfo
{
    std::string pluginName;     // 所属插件名
    std::string instanceName;   // 限定名实例名（插件名.实例名）
    std::string instanceType;   // 实例类型
    std::string libPath;   // 实例所属插件库文件路径(= 清单 lib 值解析后的绝对路径)
    std::string configPath;   // 实例配置路径（= 创建时透传的 instanceCfgPath，可为空）
};

/**
 * @brief Latest build state recorded by the builder
 */
// @zh: Builder 记录的最新一次构建状态。
struct BuilderInfo
{
    std::vector<InstanceInfo> entries;   // 最近构建成功创建的实例条目（插件名/限定名/库文件/配置文件）
    std::string path;                     // 最近构建的清单路径（空 = 尚未构建）
    std::string result;                   // 最近构建结果："ok" 或失败原因（空 = 尚未构建）
    int plugins = 0;                      // 最近构建加载的插件数
    int instances = 0;                    // 最近构建创建的实例数
};
}  // namespace yomk::payload::plug_sys
