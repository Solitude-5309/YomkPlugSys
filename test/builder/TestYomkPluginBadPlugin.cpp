// TestYomkPluginBadPlugin：坏插件失败路径测试（闭环4）
// 覆盖宿主加载/创建全部失败分支：缺符号、元数据三类（null meta/null name/空名）、
// abi 不匹配、插件名含 '.'、垃圾 so（dlopen 失败）、create 返回 nullptr、create 抛异常；
// 以及坏 create 后插件仍注册的内省侧效、部分成功后前序条目保留。
// 夹具模式同前：<测试可执行目录>/manifest，与工作目录无关。
#include <yomk/plug_sys/YomkPlugSysApi.h>
#include <yomk/server/YomkServerApi.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace yomk;

static int g_pass = 0;
static int g_fail = 0;

static void check(bool ok, const std::string& desc)
{
    if (ok)
    {
        g_pass++;
        std::cout << "[PASS] " << desc << std::endl;
    }
    else
    {
        g_fail++;
        std::cout << "[FAIL] " << desc << std::endl;
    }
}

static bool isOk(const yomk::payload::Response& r)
{
    return r.status == yomk::payload::ResStatus::Succeeded;
}
static bool isNo(const yomk::payload::Response& r)
{
    return r.status == yomk::payload::ResStatus::Failed;
}

// 组合断言：Failed 且错误文案含子串
static void expectNo(const yomk::payload::Response& r, const std::string& substr, const std::string& desc)
{
    check(isNo(r) && r.msg.find(substr) != std::string::npos, desc);
}

// 夹具根目录：<测试可执行目录>/manifest，跟随测试程序而非当前工作目录
static std::filesystem::path fixtureDir()
{
    namespace fs = std::filesystem;
    return fs::canonical("/proc/self/exe").parent_path() / "manifest";
}

// 夹具：夹具目录内文件完整路径
static std::string fp(const std::string& name)
{
    return (fixtureDir() / name).string();
}

// 夹具：写清单文件
static void writeManifest(const std::string& name, const std::string& content)
{
    std::ofstream f(fp(name));
    f << content;
}

// 夹具：符号链接插件 so 到夹具目录（清单 lib 段用相对路径引用）
static void linkLib(const char* compileTimePath, const std::string& linkName)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::remove(fp(linkName), ec);
    fs::create_symlink(compileTimePath, fp(linkName), ec);
    if (ec)
    {
        std::cout << "[FAIL] symlink " << linkName << " failed: " << ec.message() << std::endl;
        g_fail++;
    }
}

static std::vector<yomk::payload::plug_sys::PluginInfo> listPlugins()
{
    std::vector<yomk::payload::plug_sys::PluginInfo> out;
    yomk::payload::Response resp = yomk::plug_sys().list_plugins();
    if (resp.status == yomk::payload::ResStatus::Succeeded)
    {
        auto arr = yomk::msgs::unpack<yomk::msgs::plug_sys::PluginInfoList>(resp.data);
        out = arr->d;
    }
    return out;
}

// 最近构建信息（对账 recordBuild 侧效）
static yomk::payload::plug_sys::BuilderInfo builderInfo()
{
    yomk::payload::Response resp = yomk::plug_sys().get_build_info();
    if (resp.status == yomk::payload::ResStatus::Succeeded)
    {
        auto info = yomk::msgs::unpack<yomk::msgs::plug_sys::BuilderInfo>(resp.data);
        if (info)
        {
            return info->d;
        }
    }
    return yomk::payload::plug_sys::BuilderInfo{};
}

int main()
{
    yomk::server().init();
    check(yomk::server().srv<yomk::service::plug_sys::YomkPlugSysBuilder>().create() == 0, "register YomkPlugSysBuilder");

    namespace fs = std::filesystem;
    std::error_code ec;
    fs::remove_all(fixtureDir(), ec);
    fs::create_directories(fixtureDir(), ec);
    check(fs::is_directory(fixtureDir()), "fixture dir prepared under test executable");

    linkLib(TEST_PLUGIN_BUILD_PATH, "libTestPlugin.so");
    linkLib(BAD_NO_SYMBOL_PATH, "libBadNoSymbol.so");
    linkLib(BAD_NULL_META_PATH, "libBadNullMeta.so");
    linkLib(BAD_NULL_NAME_PATH, "libBadNullName.so");
    linkLib(BAD_EMPTY_NAME_PATH, "libBadEmptyName.so");
    linkLib(BAD_DOT_NAME_PATH, "libBadDotName.so");
    linkLib(BAD_ABI_PATH, "libBadAbi.so");
    linkLib(BAD_CREATE_NULL_PATH, "libBadCreateNull.so");
    linkLib(BAD_CREATE_THROW_PATH, "libBadCreateThrow.so");
    {
        // 垃圾 so：非 ELF 文本文件，零编译覆盖 dlopen 失败分支
        std::ofstream f(fp("garbage.so"));
        f << "this is not an elf file";
    }
    {
        std::ofstream f(fp("inst.txt"));
    }

    // ---------- 加载失败分支（build 包装为 load failed） ----------
    writeManifest("b1.yomk", "#! yomk_plug_sys\n[x1]\nlib = libBadNoSymbol.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b1.yomk")).build(), "manifest line 2: load failed: missing plugin export symbols",
        "B1 missing export symbols rejects");

    writeManifest("b2.yomk", "#! yomk_plug_sys\n[x1]\nlib = libBadNullMeta.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b2.yomk")).build(), "manifest line 2: load failed: invalid plugin meta",
        "B2 null meta rejects");

    writeManifest("b3.yomk", "#! yomk_plug_sys\n[x1]\nlib = libBadNullName.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b3.yomk")).build(), "manifest line 2: load failed: invalid plugin meta",
        "B3 null meta name rejects");

    writeManifest("b4.yomk", "#! yomk_plug_sys\n[x1]\nlib = libBadEmptyName.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b4.yomk")).build(), "manifest line 2: load failed: invalid plugin meta",
        "B4 empty meta name rejects");

    const std::string abiErr = "manifest line 2: load failed: abi version mismatch: plugin " +
        std::to_string(YOMK_PLUGIN_ABI_VERSION + 1) + ", host " + std::to_string(YOMK_PLUGIN_ABI_VERSION);
    writeManifest("b5.yomk", "#! yomk_plug_sys\n[x1]\nlib = libBadAbi.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b5.yomk")).build(), abiErr, "B5 abi version mismatch rejects");

    writeManifest("b6.yomk", "#! yomk_plug_sys\n[x1]\nlib = garbage.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b6.yomk")).build(), "manifest line 2: load failed: dlopen failed:",
        "B6 garbage so dlopen rejects");

    // ---------- 创建失败分支（build 包装为 create failed） ----------
    writeManifest("b7.yomk", "#! yomk_plug_sys\n[x1]\nlib = libBadCreateNull.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b7.yomk")).build(), "manifest line 2: create failed: create instance failed: BadCreateNull",
        "B7 create returns nullptr rejects");

    bool registered = false;
    for (const auto& m : listPlugins())
    {
        if (m.name == "BadCreateNull")
        {
            registered = true;
        }
    }
    check(registered, "B8 bad-create plugin still registered after failed build");

    writeManifest("b8.yomk", "#! yomk_plug_sys\n[x1]\nlib = libBadCreateThrow.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b8.yomk")).build(), "manifest line 2: create failed: create exception: bad create boom",
        "B10 create exception caught and reported");

    // ---------- 部分成功：前序条目保留、失败行号短路 ----------
    writeManifest("b9.yomk", "#! yomk_plug_sys\n[tp1]\nlib = libTestPlugin.so\nconfig = inst.txt\n[x1]\nlib = libBadNoSymbol.so\nconfig = inst.txt\n");
    expectNo(yomk::plug_sys().manifest(fp("b9.yomk")).build(), "manifest line 5: load failed: missing plugin export symbols",
        "B11 build stops at failed line 5");
    const yomk::payload::plug_sys::BuilderInfo b12Info = builderInfo();
    const bool b12Kept =
        std::any_of(
            b12Info.entries.begin(),
            b12Info.entries.end(),
            [](const yomk::payload::plug_sys::InstanceInfo& e) {
                return e.instanceName == "TestPlugin.tp1" && e.libPath == fp("libTestPlugin.so") &&
                       e.configPath == fp("inst.txt");
            });
    check(b12Kept, "B12 builder info keeps earlier successful entries");

    // ---------- B13 插件名含 '.'：限定名拼接唯一性防护 ----------
    writeManifest("b13.yomk", "#! yomk_plug_sys\n[bd1]\nlib = libBadDotName.so\nconfig = inst.txt\n");
    expectNo(
        yomk::plug_sys().manifest(fp("b13.yomk")).build(),
        "load failed: plugin name must not contain '.'",
        "B13 dot in plugin name rejects");

    // ---------- 清理现场 ----------
    check(isOk(yomk::plug_sys().plugin_name("TestPlugin").unload()), "cleanup: force_unload TestPlugin");
    check(isOk(yomk::plug_sys().plugin_name("BadCreateNull").unload()), "cleanup: force_unload BadCreateNull");
    check(isOk(yomk::plug_sys().plugin_name("BadCreateThrow").unload()), "cleanup: force_unload BadCreateThrow");
    check(listPlugins().empty(), "cleanup: plugins empty after unloads");
    yomk::payload::Response inst = yomk::plug_sys().list_instances();
    bool instEmpty = false;
    if (isOk(inst))
    {
        auto arr = yomk::msgs::unpack<yomk::msgs::plug_sys::InstanceInfoList>(inst.data);
        instEmpty = arr->d.empty();
    }
    check(instEmpty, "cleanup: instances empty after unloads");

    std::cout << "\n========== Test Summary ==========" << std::endl;
    std::cout << "PASS: " << g_pass << std::endl;
    std::cout << "FAIL: " << g_fail << std::endl;

    return g_fail > 0 ? 1 : 0;
}
