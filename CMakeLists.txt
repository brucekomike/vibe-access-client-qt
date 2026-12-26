cmake_minimum_required(VERSION 3.21)

project(VibeAccessClient VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Quick QuickControls2 Test)
find_package(OpenSSL 3 REQUIRED)
qt_standard_project_setup(REQUIRES 6.5)

set(VIBE_BOOTSTRAP_URL_DEFAULT "https://cdn.example.com/brand/v1/brand.json" CACHE STRING
    "Bootstrap URL for brand.json, baked into the build")
set(VIBE_TRUSTED_PUBLIC_KEYS "" CACHE STRING
    "Semicolon- or comma-separated base64 Ed25519 public keys baked into the build")

add_library(vibe_core STATIC
    src/core/semver.cpp
    src/core/brand.cpp
    src/core/catalog.cpp
    src/core/downloadoptions.cpp
    src/core/applocale.cpp
    src/core/http.cpp
    src/core/accountclient.cpp
    src/core/indexverifier.cpp
    src/core/ossv1.cpp
    src/core/receipts.cpp
    src/core/installer.cpp
    src/core/secretstore.cpp
)
target_include_directories(vibe_core PUBLIC src/core)
target_compile_definitions(vibe_core PRIVATE
    VIBE_TRUSTED_PUBLIC_KEYS_DEFAULT="${VIBE_TRUSTED_PUBLIC_KEYS}")
target_link_libraries(vibe_core PUBLIC Qt6::Core Qt6::Network OpenSSL::Crypto)

if(APPLE)
    target_link_libraries(vibe_core PRIVATE "-framework Security" "-framework CoreFoundation")
elseif(WIN32)
    target_link_libraries(vibe_core PRIVATE Advapi32)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBSECRET REQUIRED IMPORTED_TARGET libsecret-1)
    target_link_libraries(vibe_core PRIVATE PkgConfig::LIBSECRET)
endif()

qt_add_executable(vibe-access
    src/app/main.cpp
    src/app/appcontroller.cpp
    src/app/catalogmodel.cpp
)
target_include_directories(vibe-access PRIVATE src/app)
target_compile_definitions(vibe-access PRIVATE
    VIBE_BOOTSTRAP_URL_DEFAULT="${VIBE_BOOTSTRAP_URL_DEFAULT}")
target_link_libraries(vibe-access PRIVATE
    vibe_core Qt6::Gui Qt6::Quick Qt6::QuickControls2)

qt_add_resources(vibe-access vibe_resources FILES resources/logo.svg PREFIX /)

qt_policy(SET QTP0004 NEW)
qt_add_qml_module(vibe-access
    URI VibeAccess
    VERSION 1.0
    QML_FILES
        src/app/qml/Main.qml
        src/app/qml/SignInPage.qml
        src/app/qml/CatalogPage.qml
        src/app/qml/SettingsPage.qml
        src/app/qml/DownloadOptionsDialog.qml
)

set_target_properties(vibe-access PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE)

enable_testing()
foreach(name IN ITEMS semver brand catalog ed25519 oss installer downloadoptions applocale)
    qt_add_executable(vibe_test_${name} tests/test_${name}.cpp)
    target_link_libraries(vibe_test_${name} PRIVATE vibe_core Qt6::Test)
    add_test(NAME ${name} COMMAND vibe_test_${name})
endforeach()

install(TARGETS vibe-access
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin)
