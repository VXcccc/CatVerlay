cmake_minimum_required(VERSION 3.25)

project(CatVerlay VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(MINIAUDIO_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/miniaudio)
set(MINIAUDIO_VORBIS_DIR ${MINIAUDIO_DIR}/extras/decoders/libvorbis)
set(imgui_SOURCE_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/imgui)


if(WIN32)
	set(CATVERLAY_PLATFORM Windows)
elseif(UNIX AND NOT APPLE)
	set(CATVERLAY_PLATFORM Linux)
endif()

set(THIRD_PARTY_DIR        ${CMAKE_SOURCE_DIR}/ThirdParty)
set(MINIAUDIO_DIR          ${THIRD_PARTY_DIR}/miniaudio)
set(MINIAUDIO_VORBIS_DIR   ${MINIAUDIO_DIR}/extras/decoders/libvorbis)
set(imgui_SOURCE_DIR       ${THIRD_PARTY_DIR}/imgui)

# Deps
find_package(Vorbis CONFIG REQUIRED)
find_package(Threads REQUIRED)
find_package(glfw3 REQUIRED)



set(CATVERLAY_SOURCES
								src/main.cpp

								# src/System/Tray.cpp
								src/System/Paths.cpp
								src/System/Helpers.cpp

								src/Configs/Config.cpp
								src/Configs/JsonParser.cpp

								# src/Input/Hotkeys.cpp
								# src/Input/Mouse.cpp
								src/Input/Keyboard.cpp
								# src/Input/AnalogKeyboard.cpp

								# src/Media/Sound.cpp
								src/Media/Fonts.cpp
								# src/Media/Images.cpp

								# src/UI/SettingsWindow.cpp
								src/UI/Layouts.cpp

								src/Render/SoftRaster.cpp
								src/Render/MainWindow.cpp
)


set(IMGUI_SOURCES
		${imgui_SOURCE_DIR}/imgui.cpp
		${imgui_SOURCE_DIR}/imgui_draw.cpp
		${imgui_SOURCE_DIR}/imgui_tables.cpp
		${imgui_SOURCE_DIR}/imgui_widgets.cpp
		${imgui_SOURCE_DIR}/imgui_demo.cpp
		${imgui_SOURCE_DIR}/imsearch.cpp
		${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
)


if(WIN32)
	list(APPEND CATVERLAY_SOURCES
		Resource/app.rc
		src/Input/Platform/Windows.cpp
		)
elseif(UNIX)
	list(APPEND CATVERLAY_SOURCES src/Input/Platform/Linux.cpp)
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(WAYLAND_CLIENT IMPORTED_TARGET wayland-client)
	pkg_check_modules(XCB IMPORTED_TARGET xcb xcb-shape xcb-render)

	option(OVERLAY_WAYLAND "Build the Wayland backend" ON)
	option(OVERLAY_X11 "Build the X11 backend" ON)

	if(OVERLAY_WAYLAND AND WAYLAND_CLIENT_FOUND)
		pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols)
		pkg_get_variable(WL_PROTO_DIR wayland-protocols pkgdatadir)
		find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)

		set(WL_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/gen)
		file(MAKE_DIRECTORY ${WL_GEN_DIR})

		set(WL_GENERATED "")
		function(add_wl_protocol XML NAME)
			set(H ${WL_GEN_DIR}/${NAME}-client-protocol.h)
			set(C ${WL_GEN_DIR}/${NAME}-protocol.c)
			add_custom_command(
				OUTPUT ${H} ${C}
				COMMAND ${WAYLAND_SCANNER} client-header ${XML} ${H}
				COMMAND ${WAYLAND_SCANNER} private-code  ${XML} ${C}
				DEPENDS ${XML}
				VERBATIM)
			set(WL_GENERATED ${WL_GENERATED} ${H} ${C} PARENT_SCOPE)
		endfunction()

		add_wl_protocol(${WL_PROTO_DIR}/stable/xdg-shell/xdg-shell.xml xdg-shell)
		add_wl_protocol(${WL_PROTO_DIR}/stable/presentation-time/presentation-time.xml presentation-time)
		add_wl_protocol(${CMAKE_SOURCE_DIR}/src/Render/Platform/WaylandProtocols/wlr-layer-shell-unstable-v1.xml wlr-layer-shell-unstable-v1)

		list(APPEND CATVERLAY_SOURCES src/Render/Platform/Wayland.cpp ${WL_GENERATED})
	elseif(OVERLAY_X11 AND XCB_FOUND)
		list(APPEND CATVERLAY_SOURCES src/Render/Platform/X11.cpp)
	endif()
	if(NOT (WAYLAND_CLIENT_FOUND OR XCB_FOUND))
		message(FATAL_ERROR "need wayland-client or xcb development files")
	endif()
endif()

add_executable(${PROJECT_NAME}
		${CATVERLAY_SOURCES}
		${IMGUI_SOURCES}
		${MINIAUDIO_DIR}/miniaudio.c
		${MINIAUDIO_VORBIS_DIR}/miniaudio_libvorbis.c
)

option(CATVERLAY_PORTABLE "Portable build" OFF)
if(CATVERLAY_PORTABLE)
	target_compile_definitions(${PROJECT_NAME} PRIVATE CATVERLAY_PORTABLE)
endif()

math(EXPR APP_VERSION_INT_VALUE
										"${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")

target_compile_definitions(${PROJECT_NAME} PRIVATE
				APP_VERSION_STR="${PROJECT_VERSION}"
				APP_VERSION_INT=${APP_VERSION_INT_VALUE}
)

if(WIN32)
	target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE)
	target_compile_definitions(${PROJECT_NAME} PRIVATE CATVERLAY_WIN)
elseif(UNIX)
	target_compile_definitions(${PROJECT_NAME} PRIVATE CATVERLAY_LINUX)
	if(OVERLAY_WAYLAND AND WAYLAND_CLIENT_FOUND)
		target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_WAYLAND)
		target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::WAYLAND_CLIENT)
		target_include_directories(${PROJECT_NAME} PRIVATE ${WL_GEN_DIR})
	endif()
	if(OVERLAY_X11 AND XCB_FOUND)
		target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_X11)
		target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::XCB)
	endif()
endif()



target_include_directories(${PROJECT_NAME} PRIVATE
								${CMAKE_SOURCE_DIR}
								${THIRD_PARTY_DIR}
								${CMAKE_SOURCE_DIR}/src
								${CMAKE_SOURCE_DIR}/src/Configs
								${CMAKE_SOURCE_DIR}/src/Input
								${CMAKE_SOURCE_DIR}/src/Media
								${CMAKE_SOURCE_DIR}/src/System
								${CMAKE_SOURCE_DIR}/src/Render
								${CMAKE_SOURCE_DIR}/src/Render/Platform
								${CMAKE_SOURCE_DIR}/src/UI
								${CMAKE_SOURCE_DIR}/Assets

								${imgui_SOURCE_DIR}
								${imgui_SOURCE_DIR}/backends

								${MINIAUDIO_DIR}
								${MINIAUDIO_VORBIS_DIR}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
		Vorbis::vorbisfile
		Threads::Threads
		glfw
		${CMAKE_DL_LIBS}
)
if(UNIX)
	target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()

if(WIN32)
	target_link_libraries(${PROJECT_NAME} PRIVATE winmm dwmapi)
endif()

set(ASSETS_DEST Assets)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
								COMMAND ${CMAKE_COMMAND} -E copy_directory
								"${CMAKE_SOURCE_DIR}/Assets/Layouts"
								"$<TARGET_FILE_DIR:${PROJECT_NAME}>/${ASSETS_DEST}/Layouts"
								COMMAND ${CMAKE_COMMAND} -E copy_directory
																"${CMAKE_SOURCE_DIR}/Assets/Sounds"
																"$<TARGET_FILE_DIR:${PROJECT_NAME}>/${ASSETS_DEST}/Sounds"
								COMMAND ${CMAKE_COMMAND} -E copy_directory
												"${CMAKE_SOURCE_DIR}/Assets/Images"
												"$<TARGET_FILE_DIR:${PROJECT_NAME}>/${ASSETS_DEST}/Images"
								COMMAND ${CMAKE_COMMAND} -E copy_directory
								"${CMAKE_SOURCE_DIR}/Assets/Configs"
								"$<TARGET_FILE_DIR:${PROJECT_NAME}>/${ASSETS_DEST}/Configs"

)

if(MINGW)
	target_link_options(${PROJECT_NAME} PRIVATE
																-static-libgcc
																-static-libstdc++
								)
endif()


# CPACK
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION .)
install(DIRECTORY
								${CMAKE_SOURCE_DIR}/Assets/Layouts
								${CMAKE_SOURCE_DIR}/Assets/Sounds
								${CMAKE_SOURCE_DIR}/Assets/Images
								${CMAKE_SOURCE_DIR}/Assets/Configs
								DESTINATION ${ASSETS_DEST}
)

set(CPACK_PACKAGE_NAME "CatVerlay")
set(CPACK_PACKAGE_VENDOR "VXcccc")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_FILE_NAME "CatVerlay-${PROJECT_VERSION}-windows-x64")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "CatVerlay")
set(CPACK_STRIP_FILES ON)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

# NSIS SETUP
set(CPACK_NSIS_INSTALL_ROOT "$USERLOCALAPPDATA\\\\Programs")
set(CPACK_NSIS_DISPLAY_NAME "CatVerlay")
set(CPACK_NSIS_PACKAGE_NAME "CatVerlay")
set(CPACK_NSIS_INSTALLED_ICON_NAME "CatVerlay.exe")
set(CPACK_NSIS_EXECUTABLES_DIRECTORY ".")
set(CPACK_PACKAGE_EXECUTABLES "CatVerlay" "CatVerlay")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH OFF)
set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)

file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}/Resource/icon.ico" _ico)
string(REPLACE "\\" "\\\\" _ico "${_ico}")
set(CPACK_NSIS_MUI_ICON "${_ico}")
set(CPACK_NSIS_MUI_UNIICON "${_ico}")

set(CPACK_NSIS_MUI_FINISHPAGE_RUN "CatVerlay.exe")

set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
				MessageBox MB_YESNO|MB_ICONQUESTION 'Create a desktop shortcut?' /SD IDNO IDNO +2
				CreateShortCut '$DESKTOP\\\\CatVerlay.lnk' '$INSTDIR\\\\CatVerlay.exe'
")

set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "
				SetShellVarContext current
				Delete '$DESKTOP\\\\CatVerlay.lnk'
				MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 'Also delete your user Assets?' /SD IDNO IDNO +2
				RMDir /r '$APPDATA\\\\CatVerlay'
")

include(CPack)
