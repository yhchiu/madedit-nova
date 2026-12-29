cmake_minimum_required(VERSION 3.22)

# The OSXCross launcher supplies both the toolchain file and the SDK path.
if(DEFINED ENV{OSXCROSS_SDK})
    set(CMAKE_OSX_SYSROOT "$ENV{OSXCROSS_SDK}" CACHE PATH "macOS SDK")
endif()
find_program(HOST_PYTHON NAMES python3 NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION scripts/version.py)
execute_process(COMMAND "${HOST_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/version.py" get --build
                OUTPUT_VARIABLE nova_version OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY)
if(DEFINED MADEDIT_VERSION AND NOT "${MADEDIT_VERSION}" STREQUAL "${nova_version}")
    message(FATAL_ERROR "MADEDIT_VERSION conflicts with VERSION. Remove the cached override.")
endif()
if("$ENV{MADEDIT_TEST_BUILD}" STREQUAL "1")
    set(MADEDIT_TEST_BUILD 1 CACHE INTERNAL "Test packages only")
else()
    set(MADEDIT_TEST_BUILD 0 CACHE INTERNAL "Test packages only")
endif()
project(MadEditNova VERSION "${nova_version}" LANGUAGES C CXX)

if(MADEDIT_DEBIAN10)
    add_compile_options("-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.")
    # wx lists optional formats even when no handler is used. Newer systems
    # have dropped some of these SONAMEs, including libtiff.so.5.
    add_link_options("LINKER:--as-needed")
endif()

if(DEFINED MADEDIT_TARGET AND NOT MADEDIT_TARGET STREQUAL CMAKE_SYSTEM_NAME)
    message(FATAL_ERROR "Expected a ${MADEDIT_TARGET} toolchain, got ${CMAKE_SYSTEM_NAME}")
endif()
if(APPLE AND CMAKE_CROSSCOMPILING AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    if(NOT EXISTS "${CMAKE_OSX_SYSROOT}/System/Library/Frameworks/AppKit.framework/Headers/AppKit.h")
        message(FATAL_ERROR "wxCocoa requires a macOS SDK with AppKit headers")
    endif()
endif()

set(WX_SOURCE_DIR "" CACHE PATH "Unpacked wxWidgets 3.4 source release")
if(NOT EXISTS "${WX_SOURCE_DIR}/include/wx/version.h")
    message(FATAL_ERROR "Set WX_SOURCE_DIR to an unpacked wxWidgets source release")
endif()

find_path(BOOST_INCLUDE_DIR boost/xpressive/xpressive_dynamic.hpp
          HINTS ENV BOOST_INCLUDE_DIR /usr/local/include /usr/include /opt/homebrew/include
          NO_CMAKE_FIND_ROOT_PATH REQUIRED)
if(NOT EXISTS "${BOOST_INCLUDE_DIR}/boost/xpressive/xpressive_dynamic.hpp")
    message(FATAL_ERROR "Set BOOST_INCLUDE_DIR to the directory containing the Boost headers")
endif()
# Expose just Boost to target compilers, even when installed under /usr/include.
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/headers")
file(CREATE_LINK "${BOOST_INCLUDE_DIR}/boost" "${CMAKE_CURRENT_BINARY_DIR}/headers/boost"
     SYMBOLIC)

set(wxBUILD_SHARED OFF)
set(wxBUILD_INSTALL OFF)
set(wxUSE_WEBVIEW OFF)
set(wxUSE_STC OFF)
if(WIN32 OR APPLE)
    set(wxUSE_REGEX builtin)
    set(wxUSE_ZLIB builtin)
    set(wxUSE_EXPAT builtin)
    set(wxUSE_LIBJPEG builtin)
    set(wxUSE_LIBPNG builtin)
    set(wxUSE_LIBTIFF builtin)
    set(wxUSE_LIBWEBP OFF)
endif()
add_subdirectory("${WX_SOURCE_DIR}" wx EXCLUDE_FROM_ALL)
if(wxVERSION VERSION_LESS 3.4.0)
    message(FATAL_ERROR "MadEdit Nova requires wxWidgets 3.4.0 or newer")
endif()

file(GLOB detector_sources CONFIGURE_DEPENDS charset-detector/src/*.cpp)
add_library(madedit_core OBJECT
    src/MadAboutDialog.cpp
    src/MadConvEncDialog.cpp
    src/MadEditFrame.cpp
    src/MadFindInFilesDialog.cpp
    src/MadHighlightingDialog.cpp
    src/MadOptionsDialog.cpp
    src/MadPlugin.cpp
    src/MadPrintout.cpp
    src/MadQuickPanel.cpp
    src/MadTasks.cpp
    src/MadGit.cpp
    src/MadChanges.cpp
    src/MadRevision.cpp
    src/MadDisplay.cpp
    src/MadProject.cpp
    src/MadSettings.cpp
    src/MadPaths.cpp
    src/MadShortcuts.cpp
    src/MadCompletion.cpp
    src/MadFolding.cpp
    src/MadRecovery.cpp
    src/MadExternalCommands.cpp
    src/MadBuild.cpp
    src/MadProcess.cpp
    src/MadWorkspace.cpp
    src/MadSideBar.cpp
    src/MadSymbolIndex.cpp
    src/MadSymbols.cpp
    src/MadSymbolNavigation.cpp
    src/MadDiff.cpp
    src/MadCompare.cpp
    src/MadSession.cpp
    src/MadReplaceDialog.cpp
    src/MadSearchDialog.cpp
    src/MadSortDialog.cpp
    src/MadUtils.cpp
    src/MadWordCountDialog.cpp
    src/MadEdit/MadEdit.cpp
    src/MadEdit/MadEditAdvanced.cpp
    src/MadEdit/MadEditBasic.cpp
    src/MadEdit/MadEditCommand.cpp
    src/MadEdit/MadEditSearch.cpp
    src/MadEdit/MadEncoding.cpp
    src/MadEdit/MadLines.cpp
    src/MadEdit/MadSyntax.cpp
    src/MadEdit/MadUndo.cpp
    src/MadEdit/TradSimp.cpp
    charset-detector/src/entry/impl.cpp
    ${detector_sources}
)
target_compile_features(madedit_core PUBLIC cxx_std_17)
set_source_files_properties(src/MadEditFrame.cpp PROPERTIES
    COMPILE_DEFINITIONS "MADEDIT_VERSION=\"${PROJECT_VERSION}\"")
target_include_directories(madedit_core PUBLIC
    charset-detector/include charset-detector/src charset-detector/src/tables
    "${CMAKE_CURRENT_BINARY_DIR}/headers")
target_link_libraries(madedit_core PUBLIC wx::aui wx::core wx::net wx::base)
if(wxBUILD_TOOLKIT STREQUAL "gtk3")
    set_property(SOURCE src/MadEditFrame.cpp APPEND PROPERTY INCLUDE_DIRECTORIES "${GTK3_INCLUDE_DIRS}")
endif()

add_executable(madedit-nova WIN32 MACOSX_BUNDLE src/MadEditApp.cpp)
target_link_libraries(madedit-nova PRIVATE madedit_core)

if(WIN32)
    target_link_libraries(madedit_core PUBLIC imm32)
    target_sources(madedit_core PRIVATE src/MadFileAssociationDialog.cpp)
    target_include_directories(madedit_core PRIVATE src)
    target_sources(madedit-nova PRIVATE src/MadEditApp.rc)
    set_property(SOURCE src/MadEditApp.rc APPEND PROPERTY OBJECT_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/images/madedit-nova.ico")
    target_include_directories(madedit-nova PRIVATE src)
    if(MINGW)
        # Restrict application code to the Windows 7 API. wxWidgets probes
        # optional newer APIs at runtime and needs its own header defaults.
        target_compile_definitions(madedit_core PUBLIC WINVER=0x0601 _WIN32_WINNT=0x0601)
        target_compile_options(madedit_core PUBLIC
            "$<$<COMPILE_LANGUAGE:CXX>:-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.>")
        target_link_options(madedit-nova PRIVATE -static
            "LINKER:--major-os-version,6,--minor-os-version,1"
            "LINKER:--major-subsystem-version,6,--minor-subsystem-version,1")
    endif()
    set_target_properties(madedit-nova PROPERTIES OUTPUT_NAME MadEditNova)
    set_property(SOURCE src/MadEditApp.rc PROPERTY COMPILE_DEFINITIONS
        NOVA_VERSION=${PROJECT_VERSION}
        NOVA_MAJOR=${PROJECT_VERSION_MAJOR}
        NOVA_MINOR=${PROJECT_VERSION_MINOR}
        NOVA_PATCH=${PROJECT_VERSION_PATCH})
endif()

set(resources "")
if(APPLE)
    target_sources(madedit-nova PRIVATE images/madedit-nova.icns)
    set_source_files_properties(images/madedit-nova.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(madedit-nova PROPERTIES
        MACOSX_BUNDLE_ICON_FILE "madedit-nova.icns"
        OUTPUT_NAME "MadEdit Nova"
        MACOSX_BUNDLE_BUNDLE_NAME "MadEdit Nova"
        MACOSX_BUNDLE_GUI_IDENTIFIER example.madedit.MadEditNova
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
    set(resources "MadEdit Nova.app/Contents/Resources/")
endif()
# Generate static resources on the build host, including for cross builds.
set(help_dir "${CMAKE_CURRENT_BINARY_DIR}/help")
add_custom_target(manual
    COMMAND "${HOST_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/manual-keys.py" --check
    COMMAND "${HOST_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/manual.py" "${help_dir}"
    COMMENT "Building the offline MadEdit Nova manuals" VERBATIM)
add_dependencies(madedit-nova manual)

install(TARGETS madedit-nova RUNTIME DESTINATION . BUNDLE DESTINATION .)
install(FILES LICENSE DESTINATION "${resources}.")
# Install only the documentation assets tracked by the source tree.
set(help_files en/index.html zh-TW/index.html manual.css)
file(GLOB_RECURSE help_assets CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/docs/manual"
     docs/manual/images/*.png docs/manual/examples/*.txt docs/manual/examples/*.ini
     docs/manual/examples/*.mad-project docs/manual/examples/*.py docs/manual/examples/*.json)
foreach(asset IN LISTS help_files help_assets)
    get_filename_component(subdir "${asset}" DIRECTORY)
    install(FILES "${help_dir}/${asset}" DESTINATION "${resources}help/${subdir}")
endforeach()
install(DIRECTORY syntax/ DESTINATION "${resources}syntax"
        FILES_MATCHING PATTERN "*.syn" PATTERN "*.sch" PATTERN "*.list")
foreach(locale it_IT ja_JP zh_CN zh_TW)
    install(FILES "po/${locale}.gmo" DESTINATION "${resources}locale/${locale}/LC_MESSAGES"
            RENAME madedit-nova.mo)
endforeach()

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    enable_testing()
    if(MINGW OR NOT CMAKE_CROSSCOMPILING)
        add_test(NAME manual-offline COMMAND "${HOST_PYTHON}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/manual.py" --install)
        add_executable(process-tests tests/process.cpp src/MadProcess.cpp)
        target_compile_features(process-tests PRIVATE cxx_std_17)
        target_include_directories(process-tests PRIVATE src)
        add_dependencies(madedit-nova process-tests)
    endif()
    if(MINGW)
        target_link_options(process-tests PRIVATE -static -municode)
        target_compile_definitions(process-tests PRIVATE WINVER=0x0601 _WIN32_WINNT=0x0601)
        add_test(NAME windows7-runtime COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/windows7-runtime.sh"
                 $<TARGET_FILE:madedit-nova>)
        add_test(NAME wine-smoke COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/wine-smoke.sh" win7)
        add_test(NAME wine-nt62-smoke COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/wine-smoke.sh" win8)
        set_tests_properties(wine-smoke wine-nt62-smoke PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 140)
    elseif(NOT CMAKE_CROSSCOMPILING)
        add_test(NAME manual-smoke COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/manual-smoke.sh"
                 "$<TARGET_FILE_DIR:madedit-nova>")
        set_tests_properties(manual-smoke PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 55)
        if(MADEDIT_DEBIAN10)
            add_test(NAME debian10-sysroot COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/tests/debian10-sysroot.py")
            add_test(NAME debian10-runtime COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/debian10-runtime.sh"
                     "${CMAKE_SYSROOT}" $<TARGET_FILE:madedit-nova>)
            add_test(NAME debian10-smoke COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/debian10-smoke.sh"
                     "${CMAKE_SYSROOT}")
            set_tests_properties(debian10-smoke PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 110)
        endif()
        add_test(NAME process COMMAND process-tests)
        set_tests_properties(process PROPERTIES TIMEOUT 20)
        add_executable(git-tests tests/git.cpp src/MadGit.cpp src/MadProcess.cpp)
        target_compile_features(git-tests PRIVATE cxx_std_17)
        target_include_directories(git-tests PRIVATE src)
        add_dependencies(madedit-nova git-tests)
        add_test(NAME git COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/git.sh" $<TARGET_FILE:git-tests>)
        set_tests_properties(git PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 45)
        add_executable(symbol-tests tests/symbols.cpp src/MadSymbols.cpp)
        target_compile_features(symbol-tests PRIVATE cxx_std_17)
        target_include_directories(symbol-tests PRIVATE src)
        add_dependencies(madedit-nova symbol-tests)
        add_test(NAME symbols COMMAND symbol-tests)
        add_executable(diff-tests tests/diff.cpp src/MadDiff.cpp)
        target_compile_features(diff-tests PRIVATE cxx_std_17)
        target_include_directories(diff-tests PRIVATE src)
        add_dependencies(madedit-nova diff-tests)
        add_test(NAME diff COMMAND diff-tests)
        add_executable(fuzzy-match-tests tests/fuzzy-match.cpp)
        target_compile_features(fuzzy-match-tests PRIVATE cxx_std_17)
        target_include_directories(fuzzy-match-tests PRIVATE src)
        add_dependencies(madedit-nova fuzzy-match-tests)
        add_test(NAME fuzzy-match COMMAND fuzzy-match-tests)
        add_executable(match-state-tests tests/match-state.cpp)
        target_compile_features(match-state-tests PRIVATE cxx_std_17)
        target_include_directories(match-state-tests PRIVATE src)
        target_link_libraries(match-state-tests PRIVATE wx::base)
        add_dependencies(madedit-nova match-state-tests)
        add_test(NAME match-state COMMAND match-state-tests)
        add_executable(paths-tests tests/paths.cpp src/MadPaths.cpp)
        target_compile_features(paths-tests PRIVATE cxx_std_17)
        target_include_directories(paths-tests PRIVATE src)
        target_link_libraries(paths-tests PRIVATE wx::base)
        add_dependencies(madedit-nova paths-tests)
        add_test(NAME paths COMMAND paths-tests)
        add_executable(session-tests tests/session.cpp src/MadSession.cpp)
        target_compile_features(session-tests PRIVATE cxx_std_17)
        target_include_directories(session-tests PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/headers")
        target_link_libraries(session-tests PRIVATE wx::base)
        add_dependencies(madedit-nova session-tests)
        add_test(NAME session COMMAND session-tests)
        add_executable(performance-tests tests/performance-policy.cpp)
        target_compile_features(performance-tests PRIVATE cxx_std_17)
        target_include_directories(performance-tests PRIVATE src)
        target_link_libraries(performance-tests PRIVATE wx::base)
        add_dependencies(madedit-nova performance-tests)
        add_test(NAME performance-policy COMMAND performance-tests)
        add_executable(madedit-performance EXCLUDE_FROM_ALL tests/performance.cpp src/MadEditApp.cpp)
        target_include_directories(madedit-performance PRIVATE src)
        target_compile_definitions(madedit-performance PRIVATE MADEDIT_INTEGRATION_TEST)
        target_link_libraries(madedit-performance PRIVATE madedit_core)
        add_test(NAME syntax-performance-policy COMMAND "${HOST_PYTHON}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_syntax_performance.py")
        add_test(NAME syntax-performance-schedule COMMAND "${HOST_PYTHON}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_syntax_schedule.py")
        if(MADEDIT_DEBIAN10)
            # GNU ld wrappers are specific to our x86-64 libstdc++ test toolchain.
            # Do not instrument madedit_core or the shipped executable.
            target_sources(madedit-performance PRIVATE tests/syntax-performance.cpp)
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                         tests/performance.cpp tests/syntax-performance.cpp)
            file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/tests/performance.cpp" driver_hash)
            file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/tests/syntax-performance.cpp" workload_hash)
            target_compile_definitions(madedit-performance PRIVATE MADEDIT_SYNTAX_BENCH
                MADEDIT_BENCHMARK_ID="madedit-bench:${driver_hash}:${workload_hash}")
            foreach(symbol _Znwm _Znam _ZN8MadLines8ReformatESt14_List_iteratorI7MadLineES2_
                           _ZN9MadSyntax8NextWordERi)
                target_link_options(madedit-performance PRIVATE "LINKER:--wrap=${symbol}")
            endforeach()
        endif()
        add_executable(madedit-integration tests/integration.cpp src/MadEditApp.cpp)
        target_include_directories(madedit-integration PRIVATE src)
        target_compile_definitions(madedit-integration PRIVATE MADEDIT_INTEGRATION_TEST)
        target_link_libraries(madedit-integration PRIVATE madedit_core)
        add_dependencies(madedit-nova madedit-integration)
        add_test(NAME syntax-resources COMMAND "${HOST_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/syntax_resources.py")
        add_test(NAME wxgtk-syntax COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration.sh" syntax)
        set_tests_properties(wxgtk-syntax PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
        add_test(NAME wxgtk-integration COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration.sh")
        set_tests_properties(wxgtk-integration PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60)
        add_executable(madedit-hot-exit tests/hot-exit.cpp src/MadEditApp.cpp)
        target_include_directories(madedit-hot-exit PRIVATE src)
        target_compile_definitions(madedit-hot-exit PRIVATE MADEDIT_INTEGRATION_TEST)
        target_link_libraries(madedit-hot-exit PRIVATE madedit_core)
        add_dependencies(madedit-nova madedit-hot-exit)
        add_test(NAME wxgtk-hot-exit COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/hot-exit.sh")
        set_tests_properties(wxgtk-hot-exit PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 100)
        add_test(NAME wxgtk-smoke COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/wxgtk-smoke.sh")
        set_tests_properties(wxgtk-smoke PROPERTIES SKIP_RETURN_CODE 77)
    endif()
endif()
