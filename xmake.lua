set_xmakever("3.0.0")

set_project("mkdata")
set_version("0.1.0", { build = "%Y%m%d%H%M" })

add_rules("mode.debug", "mode.release")

set_languages("c++17")
set_warnings("all", "extra", "error")

option("dev", { default = false })
option("enable_tests", { default = false })

if has_config("dev") then
    if is_mode("debug") and is_plat("linux") then
        set_policy("build.sanitizer.address", true)
        set_policy("build.sanitizer.leak", true)
        set_policy("build.sanitizer.undefined", true)
    end
end

target("mkdata")
    set_kind("binary")
    add_includedirs("include")
    add_files("src/*.cpp")
    set_rundir("$(projectdir)")