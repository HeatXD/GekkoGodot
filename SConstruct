#!/usr/bin/env python

import os

base = Environment(tools=["default"], PLATFORM="")
if "SCONS_CACHE" in os.environ:
    CacheDir(os.environ["SCONS_CACHE"])
base["disable_exceptions"] = False

env = SConscript("thirdparty/godot-cpp/SConstruct", {"env": base, "api_version": "4.8"})

env["CXXFLAGS"] = [
    flag.replace("-std=c++17", "-std=gnu++20").replace("c++17", "c++20") if isinstance(flag, str) else flag
    for flag in env["CXXFLAGS"]
]

gekkolib = "thirdparty/GekkoNet/GekkoLib/"
physics = "thirdparty/GekkoPhysics/"
fpm = "gen/fpm/"


def patch_fpm():
    source = physics + "thirdparty/fpm/include/fpm/"
    with open(source + "fixed.hpp") as file:
        fixed = file.read()

    float_constructor = (
        "constexpr inline explicit fixed(T val) noexcept\n"
        "        : m_value(static_cast<BaseType>((EnableRounding) ?\n"
        "\t\t       (val >= 0.0) ? (val * FRACTION_MULT + T{0.5}) : (val * FRACTION_MULT - T{0.5})\n"
        "\t\t      : (val * FRACTION_MULT)))\n"
        "    {}"
    )
    patches = [
        (float_constructor, "explicit fixed(T val) = delete;"),
        (
            "std::is_signed<IntermediateType>::value == std::is_signed<BaseType>::value",
            "std::numeric_limits<IntermediateType>::is_signed == std::numeric_limits<BaseType>::is_signed",
        ),
        ("val * FRACTION_MULT", "val * (BaseType(1) << FractionBits)"),
        (
            "static_cast<T>(m_value) / FRACTION_MULT",
            "static_cast<T>(m_value) / static_cast<T>(BaseType(1) << FractionBits)",
        ),
        (
            "auto value = (static_cast<IntermediateType>(m_value) * y.m_value) / (FRACTION_MULT / 2);",
            "auto value = ((static_cast<IntermediateType>(m_value) * y.m_value + FRACTION_MULT / 2) >> FractionBits) * 2;",
        ),
    ]
    for search, replacement in patches:
        if search not in fixed:
            print("fpm changed: '{}' is gone from fixed.hpp".format(search))
            Exit(1)
        fixed = fixed.replace(search, replacement)

    os.makedirs(fpm + "fpm", exist_ok=True)
    files = {"fixed.hpp": fixed}
    for name in ["math.hpp", "ios.hpp"]:
        with open(source + name) as file:
            files[name] = file.read()
    for name, text in files.items():
        target = fpm + "fpm/" + name
        if not os.path.exists(target) or open(target).read() != text:
            with open(target, "w") as file:
                file.write(text)


patch_fpm()

env.Append(CPPPATH=["src/", gekkolib + "include", gekkolib + "include/private", gekkolib + "thirdparty", "thirdparty/xxHash", physics + "include", fpm])
env.Append(CPPDEFINES=["GEKKONET_STATIC", "GEKKONET_NO_ASIO"])

sources = Glob("src/*.cpp") + Glob(gekkolib + "src/*.cpp") + Glob(physics + "src/*.cpp")

addon = "addons/gekkonet/"
name = "libgekkonet{}{}".format(env["suffix"], env["SHLIBSUFFIX"])

if env["platform"] == "macos":
    framework = "libgekkonet.{}.{}".format(env["platform"], env["target"])
    library = env.SharedLibrary(addon + "bin/{0}.framework/{0}".format(framework), source=sources)
else:
    library = env.SharedLibrary(addon + "bin/" + name, source=sources)

env.NoCache(library)
targets = [library]

for project in Glob("examples/*/project.godot") + Glob("tests/*/project.godot"):
    example_addon = os.path.join(os.path.dirname(project.abspath), "addons", "gekkonet")
    targets += env.Install(os.path.join(example_addon, "bin"), library)
    targets += env.Install(example_addon, Glob(addon + "*.gdextension") + Glob(addon + "*.cfg"))
    targets += env.Install(os.path.join(example_addon, "editor"), Glob(addon + "editor/*.gd"))

Default(targets)
