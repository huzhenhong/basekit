from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain
from conan.tools.files import save
import os


class BasekitConan(ConanFile):
    name = "basekit"
    version = "0.1.0"
    package_type = "library"
    test_type = "explicit"

    license = "Proprietary"
    author = "basekit"
    url = "https://example.invalid/basekit"
    description = "Industrial C++ base toolkit"
    topics = ("cpp", "cmake", "conan", "sdk")

    settings = "os", "compiler", "build_type", "arch"
    options = {
        "shared": [True, False],
        "fPIC": [True, False],
    }
    default_options = {
        "shared": True,
        "fPIC": True,
    }

    exports_sources = (
        "CMakeLists.txt",
        "cmake/*",
        "include/*",
        "src/*",
    )

    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")

    def layout(self):
        self.folders.source = "."
        build_type = str(self.settings.build_type)
        self.folders.build = os.path.join("conan", build_type)
        self.folders.generators = os.path.join("conan", build_type, "generators")
        self.cpp.source.includedirs = ["include"]

        source_include_dir = os.path.join(self.recipe_folder, "include")
        generated_includedirs = [
            "src/core/generated",
            "src/log/generated",
            "src/config/generated",
            "src/xlog/generated",
        ]

        self.cpp.build.includedirs = [source_include_dir, *generated_includedirs]
        self.cpp.build.libdirs = ["lib"]
        self.cpp.build.bindirs = ["bin"]

        self.cpp.build.components["core"].includedirs = [
            source_include_dir,
            "src/core/generated",
        ]
        self.cpp.build.components["core"].libdirs = ["lib"]
        self.cpp.build.components["core"].bindirs = ["bin"]

        self.cpp.build.components["log"].includedirs = [
            source_include_dir,
            "src/log/generated",
        ]
        self.cpp.build.components["log"].libdirs = ["lib"]
        self.cpp.build.components["log"].bindirs = ["bin"]

        self.cpp.build.components["config"].includedirs = [
            source_include_dir,
            "src/config/generated",
        ]
        self.cpp.build.components["config"].libdirs = ["lib"]
        self.cpp.build.components["config"].bindirs = ["bin"]

        self.cpp.build.components["xlog"].includedirs = [
            source_include_dir,
            "src/xlog/generated",
        ]
        self.cpp.build.components["xlog"].libdirs = ["lib"]
        self.cpp.build.components["xlog"].bindirs = ["bin"]

    def requirements(self):
        self.requires("fmt/[>=10 <12]")
        self.requires("quill/[>=8 <10]")
        self.requires("tomlplusplus/[>=3 <4]")
        self.requires("nlohmann_json/[>=3.11 <4]")
        self.requires("cli11/[>=2.4 <3]")
        self.requires("tracy/[>=0.13 <0.14]")

    def build_requirements(self):
        self.test_requires("catch2/[>=3 <4]")
        self.test_requires("benchmark/[>=1.8 <2]")

    def validate(self):
        check_min_cppstd(self, 17)

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()

        toolchain = CMakeToolchain(self)
        toolchain.cache_variables["CMAKE_EXPORT_COMPILE_COMMANDS"] = True
        toolchain.variables["BUILD_SHARED_LIBS"] = self.options.shared
        toolchain.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()
        extras_path = os.path.join(self.package_folder, "lib", "cmake", "basekit", "basekitExtras.cmake")
        save(self, extras_path, self._render_extras_module())

    def _render_extras_module(self):
        def _normalize_paths(dep_name, paths):
            root = str(self.dependencies[dep_name].package_path)
            normalized = [os.path.join(root, path).replace("\\", "/") for path in paths]
            return ";".join(normalized)

        def _render_header_only_alias(alias_name, dep_name):
            dep_cpp_info = self.dependencies[dep_name].cpp_info.aggregated_components()
            include_dirs = _normalize_paths(dep_name, dep_cpp_info.includedirs)
            return f"""if(NOT TARGET {alias_name})
    add_library({alias_name} INTERFACE IMPORTED)
    set_property(TARGET {alias_name} PROPERTY INTERFACE_INCLUDE_DIRECTORIES "{include_dirs}")
endif()
"""

        def _render_library_alias(alias_name, dep_name):
            dep_cpp_info = self.dependencies[dep_name].cpp_info.aggregated_components()
            include_dirs = _normalize_paths(dep_name, dep_cpp_info.includedirs)
            lib_dirs = _normalize_paths(dep_name, dep_cpp_info.libdirs)
            libs = list(dep_cpp_info.libs)
            # 透传编译选项（如 fmt 在 MSVC 上要求 /utf-8），与 CMakeDeps 正常消费时的行为一致
            cxxflags = list(getattr(dep_cpp_info, "cxxflags", None) or [])

            lines = [f"if(NOT TARGET {alias_name})", f"    add_library({alias_name} INTERFACE IMPORTED)"]
            if include_dirs:
                lines.append(
                    f'    set_property(TARGET {alias_name} PROPERTY INTERFACE_INCLUDE_DIRECTORIES "{include_dirs}")'
                )
            if cxxflags:
                joined_flags = ";".join(cxxflags)
                lines.append(
                    f'    set_property(TARGET {alias_name} PROPERTY INTERFACE_COMPILE_OPTIONS "{joined_flags}")'
                )
            if lib_dirs:
                lines.append(f'    set(_{dep_name}_lib_dirs "{lib_dirs}")')
            resolved = []
            for index, lib_name in enumerate(libs):
                var_name = f"_{dep_name}_lib_{index}"
                lines.append(
                    f'    find_library({var_name} NAMES {lib_name} PATHS ${{_{dep_name}_lib_dirs}} NO_DEFAULT_PATH REQUIRED)'
                )
                resolved.append(f"${{{var_name}}}")
            if resolved:
                joined = ";".join(resolved)
                lines.append(
                    f'    set_property(TARGET {alias_name} PROPERTY INTERFACE_LINK_LIBRARIES "{joined}")'
                )
            lines.append("endif()")
            return "\n".join(lines) + "\n"

        def _render_xlog_bridge():
            # basekit::xlog 的公开头（xlog.h/detail/*.h）直接使用 <fmt/*.h>，
            # 而 package 模式下消费方拿不到 fmt 的 CMakeDeps 配置，
            # 这里把 basekit::xlog 桥接到 basekit::fmt（同文件内已渲染好 include 与库路径）
            return """if(TARGET basekit::xlog AND TARGET basekit::fmt AND NOT TARGET fmt::fmt)
    set_property(TARGET basekit::xlog APPEND PROPERTY INTERFACE_LINK_LIBRARIES basekit::fmt)
endif()
"""

        return (
            _render_header_only_alias("basekit::cli11", "cli11")
            + "\n"
            + _render_library_alias("basekit::fmt", "fmt")
            + "\n"
            + _render_library_alias("basekit::tracy", "tracy")
            + "\n"
            + _render_xlog_bridge()
        )

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "basekit")
        self.cpp_info.set_property("cmake_target_name", "basekit::basekit")
        self.cpp_info.set_property(
            "cmake_build_modules",
            [os.path.join("lib", "cmake", "basekit", "basekitExtras.cmake")],
        )
        self.cpp_info.requires = ["fmt::fmt", "cli11::cli11", "tracy::TracyClient"]

        self.cpp_info.components["core"].set_property("cmake_target_name", "basekit::core")
        self.cpp_info.components["core"].libs = ["basekit_core"]

        self.cpp_info.components["log"].set_property("cmake_target_name", "basekit::log")
        self.cpp_info.components["log"].libs = ["basekit_log"]
        self.cpp_info.components["log"].requires = ["core", "fmt::fmt", "quill::quill"]

        self.cpp_info.components["config"].set_property("cmake_target_name", "basekit::config")
        self.cpp_info.components["config"].libs = ["basekit_config"]
        self.cpp_info.components["config"].requires = [
            "core",
            "tomlplusplus::tomlplusplus",
            "nlohmann_json::nlohmann_json",
        ]

        self.cpp_info.components["xlog"].set_property("cmake_target_name", "basekit::xlog")
        self.cpp_info.components["xlog"].libs = ["basekit_xlog"]
        self.cpp_info.components["xlog"].requires = ["core", "fmt::fmt"]
