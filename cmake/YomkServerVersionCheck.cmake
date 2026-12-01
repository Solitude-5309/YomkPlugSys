# ============================================================
# YomkServer 版本检测模块
#
# 用途：YomkPlugSys 依赖 YomkServer 3.9.0 及以上（消息类静态成员
#   kTypeName、unpack 返回 UnpackResult、服务函数只读消息签名
#   Response(YomkConstMsgPtr) 自该版本提供），版本过低时在 configure
#   阶段立即报错终止，阻止编译。
# 用法：find_package(YomkServer REQUIRED) 之后调用一次
#   yomk_server_version_check()
# ============================================================

# 最低支持版本：与 YomkPlugSys 使用的框架 API 对齐
set(YOMK_SERVER_MIN_VERSION "3.9.0")

function(yomk_server_version_check)
    # YomkServer_VERSION 由 YomkServerConfig.cmake 导出（find_package 时设置）
    if(YomkServer_VERSION VERSION_LESS YOMK_SERVER_MIN_VERSION)
        message(FATAL_ERROR
            "YomkPlugSys 依赖 YomkServer ${YOMK_SERVER_MIN_VERSION} 及以上，当前检测到版本: '${YomkServer_VERSION}'，"
            "请升级 YomkServer 后重新配置")
    endif()
endfunction()
