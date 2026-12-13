#!/usr/bin/env python

import os

base = Environment(tools=["default"], PLATFORM="")
if "SCONS_CACHE" in os.environ:
    CacheDir(os.environ["SCONS_CACHE"])
base["disable_exceptions"] = False

env = SConscript("thirdparty/godot-cpp/SConstruct", {"env": base, "api_version": "4.8"})

env["CXXFLAGS"] = [
    flag.replace("c++17", "c++20") if isinstance(flag, str) else flag for flag in env["CXXFLAGS"]
]

gekkolib = "thirdparty/GekkoNet/GekkoLib/"

env.Append(CPPPATH=["src/", gekkolib + "include", gekkolib + "include/private", gekkolib + "thirdparty", "thirdparty/xxHash"])
env.Append(CPPDEFINES=["GEKKONET_STATIC", "GEKKONET_NO_ASIO"])

sources = Glob("src/*.cpp") + Glob(gekkolib + "src/*.cpp")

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
