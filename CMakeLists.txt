cmake_minimum_required(VERSION 3.21 FATAL_ERROR)

if ("${APP_VERSION}" STREQUAL "")
	set(APP_VERSION "0.0.0" CACHE STRING "App version" FORCE)
endif()

string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" CMAKE_APP_VERSION "${APP_VERSION}")

project(qspgui-legacy VERSION ${CMAKE_APP_VERSION} HOMEPAGE_URL "https://qsp.org")

include(CMakePackageConfigHelpers)
include(GenerateExportHeader)
include(GNUInstallDirs)
include(FetchContent)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_CXX_STANDARD 20)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake/Modules)

if ("${CMAKE_C_COMPILER_ID}" STREQUAL "GNU")
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wno-char-subscripts -Wno-unused-variable")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
	set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g -D_DEBUG -DDEBUG")
	set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -D_DEBUG -DDEBUG")
	set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -Ofast -DNDEBUG")
	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Ofast -DNDEBUG")
elseif ("${CMAKE_C_COMPILER_ID}" STREQUAL "MSVC")
	set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} /D_DEBUG /DDEBUG")
	set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /D_DEBUG /DDEBUG")
	set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} /O2 /DNDEBUG")
	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /DNDEBUG")
	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
elseif ("${CMAKE_C_COMPILER_ID}" STREQUAL "Clang" OR "${CMAKE_C_COMPILER_ID}" STREQUAL "AppleClang")
	set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g -D_DEBUG -DDEBUG")
	set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -D_DEBUG -DDEBUG")
	set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -Ofast -DNDEBUG")
	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Ofast -DNDEBUG")
else()
	message(FATAL_ERROR "Compiler is not supported")
endif()

FetchContent_Declare(qsp-custom
	GIT_REPOSITORY https://github.com/QSPFoundation/qsp-legacy.git
	GIT_TAG master
	#GIT_SHALLOW true # it works only with branch names and tags
	GIT_PROGRESS true
	SUBBUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/qsp-legacy-download"
	SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/qsp-legacy-src"
	BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/qsp-legacy-build"
)
FetchContent_MakeAvailable(qsp-custom)

if (USE_INSTALLED_WX)
	find_package(wxWidgets REQUIRED base core adv aui html net)
	include(${wxWidgets_USE_FILE})
else()
	set(WX_LIBPNG_COMMIT 08e02464a8af6eaee70d2c74d4cdc733b79c8835)
	set(WX_PATCH "${CMAKE_CURRENT_SOURCE_DIR}/build_wx/wxPatch.diff")
	file(SHA256 "${WX_PATCH}" WX_PATCH_HASH)
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${WX_PATCH}")
	FetchContent_Declare(wxWidgets-custom
		GIT_REPOSITORY https://github.com/wxWidgets/wxWidgets.git
		GIT_TAG 670835aec7e54b9e9d5a50d6a1aea1e8ba0bcdb2
		#GIT_SHALLOW true # it works only with branch names and tags
		GIT_PROGRESS true
		SUBBUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/wxWidgets-download"
		SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/wxWidgets-src"
		BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/wxWidgets-build"
		PATCH_COMMAND "${CMAKE_COMMAND}" -E echo "Patching wxWidgets with wxPatch.diff ${WX_PATCH_HASH}"
			&& git checkout --recurse-submodules -- .
			&& git -C src/png fetch --depth 1 https://github.com/wxWidgets/libpng.git ${WX_LIBPNG_COMMIT}
			&& git -C src/png checkout --detach ${WX_LIBPNG_COMMIT}
			&& git apply --check --apply --ignore-whitespace "${WX_PATCH}"
	)
	# Disable wxWidgets features we don't need
	set(wxUSE_ACTIVEX OFF)
	set(wxUSE_LIBTIFF OFF)
	set(wxUSE_SECRETSTORE OFF)
	set(wxUSE_LIBSDL OFF)
	set(wxUSE_LIBMSPACK OFF)
	set(wxUSE_GSTREAMER OFF)
	set(wxUSE_OPENGL OFF)
	set(wxUSE_RICHTEXT OFF)
	set(wxUSE_RIBBON OFF)
	set(wxUSE_MEDIACTRL OFF)
	set(wxUSE_PROPGRID OFF)
	set(wxUSE_XRC OFF)
	set(wxUSE_DEBUGREPORT OFF)
	set(wxUSE_STC OFF)
	set(wxUSE_WEBVIEW OFF)

	set(wxBUILD_MONOLITHIC OFF)
	set(wxBUILD_SAMPLES OFF)
	set(wxBUILD_TESTS OFF)
	set(wxBUILD_DEMOS OFF)
	set(wxBUILD_BENCHMARKS OFF)
	set(wxBUILD_OPTIMISE ON)
	set(wxBUILD_STRIPPED_RELEASE ON)
	set(wxBUILD_SHARED OFF)

	if (MSVC)
		set(wxBUILD_USE_STATIC_RUNTIME ON)
	else()
		set(wxBUILD_USE_STATIC_RUNTIME OFF)
	endif()

	FetchContent_MakeAvailable(wxWidgets-custom)
endif()

option(QSP_VIDEO "Support the <video> tag (built-in WebM decoder plus the system decoders)" ON)
if (QSP_VIDEO)
	if (APPLE)
		enable_language(OBJCXX)
	endif()
	include(build_video/video_libs.cmake)
endif()

option(QSP_LITEHTML "Support the litehtml renderer for the HTML panes" ON)
if (QSP_LITEHTML)
	include(build_litehtml/litehtml.cmake)
endif()

configure_file(qspgui_legacy_config.h.cmakein qspgui_legacy_config.h @ONLY)

set(AUDIO_THIRDPARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/qspgui-legacy/sound/thirdparty")
set(AUDIO_PATCHED_DIR "${CMAKE_CURRENT_BINARY_DIR}/audio-patched")
file(GLOB AUDIO_THIRDPARTY_FILES "${AUDIO_THIRDPARTY_DIR}/*")
file(GLOB AUDIO_PATCHES "${CMAKE_CURRENT_SOURCE_DIR}/build_audio/*.diff")
list(SORT AUDIO_PATCHES)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${AUDIO_THIRDPARTY_FILES} ${AUDIO_PATCHES})

set(AUDIO_PATCH_STAMP "")
foreach(AUDIO_FILE IN LISTS AUDIO_THIRDPARTY_FILES AUDIO_PATCHES)
	file(SHA256 "${AUDIO_FILE}" AUDIO_FILE_HASH)
	string(APPEND AUDIO_PATCH_STAMP "${AUDIO_FILE} ${AUDIO_FILE_HASH}\n")
endforeach()
set(AUDIO_OLD_PATCH_STAMP "")
if (EXISTS "${AUDIO_PATCHED_DIR}/.stamp")
	file(READ "${AUDIO_PATCHED_DIR}/.stamp" AUDIO_OLD_PATCH_STAMP)
endif()
if (NOT AUDIO_PATCH_STAMP STREQUAL AUDIO_OLD_PATCH_STAMP)
	find_package(Git REQUIRED)
	file(REMOVE_RECURSE "${AUDIO_PATCHED_DIR}")
	file(COPY ${AUDIO_THIRDPARTY_FILES} DESTINATION "${AUDIO_PATCHED_DIR}")
	foreach(AUDIO_PATCH IN LISTS AUDIO_PATCHES)
		message(STATUS "Applying ${AUDIO_PATCH}")
		execute_process(
			COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}"
				"${GIT_EXECUTABLE}" apply --whitespace=nowarn "${AUDIO_PATCH}"
			WORKING_DIRECTORY "${AUDIO_PATCHED_DIR}"
			RESULT_VARIABLE AUDIO_PATCH_RESULT
		)
		if (NOT AUDIO_PATCH_RESULT EQUAL 0)
			message(FATAL_ERROR "Can't apply ${AUDIO_PATCH}")
		endif()
	endforeach()
	file(WRITE "${AUDIO_PATCHED_DIR}/.stamp" "${AUDIO_PATCH_STAMP}")
endif()

set(QSPGUI_LEGACY_SOURCES
	qspgui-legacy/animation.cpp
	qspgui-legacy/animwin.cpp
	qspgui-legacy/app.cpp
	qspgui-legacy/callbacks_gui.cpp
	qspgui-legacy/comtools.cpp
	qspgui-legacy/frame.cpp
	qspgui-legacy/htmltags.cpp
	qspgui-legacy/imgcanvas.cpp
	qspgui-legacy/inputbox.cpp
	qspgui-legacy/inputdlg.cpp
	qspgui-legacy/htmlview.cpp
	qspgui-legacy/listbox.cpp
	qspgui-legacy/msgdlg.cpp
	qspgui-legacy/renderdlg.cpp
	qspgui-legacy/textbox.cpp
	qspgui-legacy/transhelper.cpp
	qspgui-legacy/updateappdialog.cpp
	qspgui-legacy/sound/sound_engine.c
)
if (QSP_LITEHTML)
	list(APPEND QSPGUI_LEGACY_SOURCES
			qspgui-legacy/lite/lite_container.cpp
			qspgui-legacy/lite/lite_listbox.cpp
			qspgui-legacy/lite/lite_view.cpp
	)
	if (QSP_VIDEO)
		list(APPEND QSPGUI_LEGACY_SOURCES qspgui-legacy/lite/lite_video.cpp)
	endif()
endif()
if (QSP_VIDEO)
	list(APPEND QSPGUI_LEGACY_SOURCES
		qspgui-legacy/video/html_video.cpp
		qspgui-legacy/video/video_pool.cpp
		qspgui-legacy/video/video_decoder.cpp
		qspgui-legacy/video/video_player.cpp
		qspgui-legacy/video/webm_decoder.cpp
		qspgui-legacy/video/yuv.cpp
	)
	if (WIN32)
		list(APPEND QSPGUI_LEGACY_SOURCES qspgui-legacy/video/mf_decoder.cpp)
	elseif (APPLE)
		list(APPEND QSPGUI_LEGACY_SOURCES qspgui-legacy/video/avf_decoder.mm)
		set_source_files_properties(qspgui-legacy/video/avf_decoder.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
	else()
		list(APPEND QSPGUI_LEGACY_SOURCES qspgui-legacy/video/gst_decoder.cpp)
	endif()
endif()
if (WIN32)
	list(APPEND QSPGUI_LEGACY_SOURCES qspgui-legacy/rsc/res.rc)
	configure_file("${CMAKE_CURRENT_SOURCE_DIR}/misc/common/icons/logo.ico" "${CMAKE_BINARY_DIR}/misc/icons/logo.ico" COPYONLY)
	add_executable(qspgui-legacy WIN32 ${QSPGUI_LEGACY_SOURCES})
	target_compile_definitions(qspgui-legacy PRIVATE _CRT_SECURE_NO_WARNINGS)
	set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT qspgui-legacy)
	if (MSVC)
		target_link_options(qspgui-legacy PRIVATE /STACK:4194304)
	else()
		target_link_options(qspgui-legacy PRIVATE -Wl,--stack,4194304)
	endif()
elseif (APPLE)
	add_executable(qspgui-legacy MACOSX_BUNDLE ${QSPGUI_LEGACY_SOURCES} "${CMAKE_CURRENT_SOURCE_DIR}/misc/macos/icon.icns")
	set_target_properties(qspgui-legacy PROPERTIES
		OUTPUT_NAME "qspgui_legacy"
		MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/misc/macos/Info.plist.in"
		MACOSX_BUNDLE_BUNDLE_NAME "QSP Legacy Classic"
		MACOSX_BUNDLE_BUNDLE_VERSION "${CMAKE_PROJECT_VERSION}"
		MACOSX_BUNDLE_COPYRIGHT "(c) QSP Foundation"
		MACOSX_BUNDLE_GUI_IDENTIFIER "org.qsp.qspgui.legacy"
		MACOSX_BUNDLE_ICON_FILE "icon.icns"
		MACOSX_BUNDLE_INFO_STRING "QSP Legacy Classic"
		MACOSX_BUNDLE_LONG_VERSION_STRING "${CMAKE_PROJECT_VERSION}"
		MACOSX_BUNDLE_SHORT_VERSION_STRING "${CMAKE_PROJECT_VERSION}"
		RESOURCE "${CMAKE_CURRENT_SOURCE_DIR}/misc/macos/icon.icns")
elseif (UNIX)
	add_executable(qspgui-legacy ${QSPGUI_LEGACY_SOURCES})
else()
	message(FATAL_ERROR "Platform is not supported")
endif()

target_compile_definitions(qspgui-legacy PRIVATE _UNICODE)
target_include_directories(qspgui-legacy PRIVATE "${AUDIO_PATCHED_DIR}")
target_link_libraries(qspgui-legacy PRIVATE qsp-legacy wxbase wxcore wxadv wxaui wxnet wxhtml)
if (QSP_LITEHTML)
	target_compile_definitions(qspgui-legacy PRIVATE QSP_LITEHTML=1)
	target_link_libraries(qspgui-legacy PRIVATE litehtml)
endif()
if (QSP_VIDEO)
	target_compile_definitions(qspgui-legacy PRIVATE QSP_VIDEO=1)
	target_link_libraries(qspgui-legacy PRIVATE qsp_vpx qsp_nestegg opus)
	if (WIN32)
		target_link_libraries(qspgui-legacy PRIVATE mfplat mfreadwrite mfuuid ole32)
	elseif (APPLE)
		target_link_libraries(qspgui-legacy PRIVATE "-framework AVFoundation" "-framework CoreMedia" "-framework CoreVideo" "-framework Foundation")
	else()
		target_link_libraries(qspgui-legacy PRIVATE ${CMAKE_DL_LIBS})
	endif()
endif()

# Installation

if (WIN32)
	set(BUNDLE_NAME qspgui_legacy.exe)
	set(BINDIR ${CMAKE_INSTALL_BINDIR})
	set(LIBDIR ${CMAKE_INSTALL_LIBDIR})
	set(RLIBDIR ${CMAKE_INSTALL_BINDIR})
	set(HEADERDIR ${CMAKE_INSTALL_INCLUDEDIR})
	set(DATADIR ${CMAKE_INSTALL_BINDIR})
	set(INSTALL_RPATH "")
elseif (APPLE)
	set(BUNDLE_NAME qspgui_legacy.app)
	set(BINDIR ${BUNDLE_NAME}/Contents/MacOS)
	set(LIBDIR ${BUNDLE_NAME}/Contents/Frameworks)
	set(RLIBDIR ${BUNDLE_NAME}/Contents/Frameworks)
	set(HEADERDIR ${BUNDLE_NAME}/Contents/Frameworks)
	set(DATADIR ${BUNDLE_NAME}/Contents/Resources)
	set(INSTALL_RPATH "@loader_path;@loader_path/../Frameworks")
elseif (UNIX)
	set(BUNDLE_NAME qspgui_legacy)
	set(BINDIR ${CMAKE_INSTALL_BINDIR})
	set(LIBDIR ${CMAKE_INSTALL_LIBDIR})
	set(RLIBDIR ${CMAKE_INSTALL_LIBDIR})
	set(HEADERDIR ${CMAKE_INSTALL_INCLUDEDIR})
	set(DATADIR ${CMAKE_INSTALL_DATADIR}/qspgui-legacy)
	set(INSTALL_RPATH "$ORIGIN;$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
else()
	message(FATAL_ERROR "Platform is not supported")
endif()

set_target_properties(qspgui-legacy qsp-legacy PROPERTIES INSTALL_RPATH "${INSTALL_RPATH}")
install(TARGETS qspgui-legacy qsp-legacy
		COMPONENT Main
		RUNTIME DESTINATION ${BINDIR}
		LIBRARY DESTINATION ${RLIBDIR}
		ARCHIVE DESTINATION ${LIBDIR}
		PRIVATE_HEADER DESTINATION ${HEADERDIR}
		PUBLIC_HEADER DESTINATION ${HEADERDIR}
		BUNDLE DESTINATION .)

install(IMPORTED_RUNTIME_ARTIFACTS qspgui-legacy
		COMPONENT Main
		RUNTIME DESTINATION ${BINDIR}
		LIBRARY DESTINATION ${RLIBDIR}
		BUNDLE DESTINATION .)

if (NOT USE_INSTALLED_WX)
	set_target_properties(wxbase wxcore wxadv wxaui wxhtml wxnet PROPERTIES INSTALL_RPATH "${INSTALL_RPATH}")
	install(TARGETS wxbase wxcore wxadv wxaui wxhtml wxnet
			COMPONENT Libs
			RUNTIME DESTINATION ${BINDIR}
			LIBRARY DESTINATION ${RLIBDIR}
			ARCHIVE DESTINATION ${LIBDIR}
			PRIVATE_HEADER DESTINATION ${HEADERDIR}
			PUBLIC_HEADER DESTINATION ${HEADERDIR})
endif()

if (APPLE)
	set(DEP_DIRS "${CMAKE_INSTALL_PREFIX}/${RLIBDIR}")
	install(CODE
			"include(BundleUtilities)
			fixup_bundle(\"${CMAKE_INSTALL_PREFIX}/${BUNDLE_NAME}\" \"\" \"${DEP_DIRS}\")"
			COMPONENT Main)
elseif (UNIX)
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/misc/linux/qspgui_legacy.desktop" DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications" COMPONENT Main)
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/misc/common/icons/qsp.svg" DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps" COMPONENT Main)
endif()

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/misc/common/langs" DESTINATION "${DATADIR}" COMPONENT Main)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/misc/common/sound" DESTINATION "${DATADIR}" COMPONENT Main)

# Packaging

if (WIN32)
	set(CPACK_PACKAGE_NAME "QSP Legacy Classic")
else()
	set(CPACK_PACKAGE_NAME "${CMAKE_PROJECT_NAME}")
endif()
set(CPACK_PACKAGE_FILE_NAME "${CMAKE_PROJECT_NAME}-${CMAKE_PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "QSP Legacy Classic player")
set(CPACK_PACKAGE_VENDOR "QSP Foundation")
set(CPACK_PACKAGE_CONTACT "byte@qsp.org")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")

set(CPACK_VERBATIM_VARIABLES ON)
set(CPACK_STRIP_FILES ON)
set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
	OWNER_READ OWNER_WRITE OWNER_EXECUTE
	GROUP_READ GROUP_EXECUTE
	WORLD_READ WORLD_EXECUTE
)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
if (QSP_VIDEO AND UNIX AND NOT APPLE)
	# GStreamer is loaded at runtime to play the videos the built-in decoder can't handle
	set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "gstreamer1.0-plugins-base, gstreamer1.0-plugins-good, gstreamer1.0-libav")
	set(CPACK_RPM_PACKAGE_SUGGESTS "gstreamer1-plugins-base, gstreamer1-plugins-good, gstreamer1-libav")
endif()

set(CPACK_PACKAGE_EXECUTABLES qspgui-legacy "QSP Legacy Classic")
set(CPACK_CREATE_DESKTOP_LINKS qspgui-legacy)
set(CPACK_NSIS_INSTALLED_ICON_NAME "${BINDIR}\\qspgui_legacy.exe")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH ON)
set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)

set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
     WriteRegStr HKCR '.qsp' '' 'QSPLegacyClassic'
     WriteRegStr HKCR '.gam' '' 'QSPLegacyClassic'
     WriteRegStr HKCR 'QSPLegacyClassic' '' 'QSP Game'
     WriteRegStr HKCR 'QSPLegacyClassic\\shell' '' 'open'
     WriteRegStr HKCR 'QSPLegacyClassic\\DefaultIcon' \\
                      '' '$INSTDIR\\${BINDIR}\\qspgui_legacy.exe,0'
     WriteRegStr HKCR 'QSPLegacyClassic\\shell\\open\\command' \\
                      '' '$INSTDIR\\${BINDIR}\\qspgui_legacy.exe \"%1\"'
     System::Call \\
       'Shell32::SHChangeNotify(i 0x8000000, i 0, i 0, i 0)'
     ")
set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "
     DeleteRegKey HKCR '.qsp'
     DeleteRegKey HKCR '.gam'
     DeleteRegKey HKCR 'QSPLegacyClassic'
     ")

set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_ALL Main)

include(CPack)

cpack_add_component(Main DISPLAY_NAME "QSP Legacy Player" REQUIRED)
