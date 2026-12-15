cmake_minimum_required(VERSION 3.25)

project(CatVerlay VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(MINIAUDIO_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/miniaudio)
set(MINIAUDIO_VORBIS_DIR ${MINIAUDIO_DIR}/extras/decoders/libvorbis)
set(imgui_SOURCE_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/imgui)

# gonna switch to soup soon
option(CATVERLAY_WOOTING  "Wooting Analog SDK support" OFF)

set(CATVERLAY_BACKEND "GLFW_VULKAN" CACHE STRING "Window/render backend")
set_property(CACHE CATVERLAY_BACKEND PROPERTY STRINGS GLFW_VULKAN WIN32_VULKAN)

if(CATVERLAY_BACKEND STREQUAL "WIN32_VULKAN" AND NOT WIN32)
	message(FATAL_ERROR "WIN32_VULKAN backend is Windows-only")
endif()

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

if(CATVERLAY_BACKEND STREQUAL "GLFW_VULKAN")
	find_package(glfw3 CONFIG REQUIRED)
	find_package(Vulkan REQUIRED)
endif()

set(CATVERLAY_SOURCES
								src/main.cpp

								src/System/Tray.cpp
								src/System/Paths.cpp
								src/System/Helpers.cpp

								src/Configs/Config.cpp
								src/Configs/JsonParser.cpp

								src/Input/Hotkeys.cpp
								src/Input/Mouse.cpp
								src/Input/Keyboard.cpp
								src/Input/AnalogKeyboard.cpp

								src/Media/Sound.cpp
								src/Media/Fonts.cpp
								src/Media/Images.cpp

								src/UI/SettingsWindow.cpp
								src/UI/OverlayCore.cpp
								src/UI/Layouts.cpp
								src/UI/Render.cpp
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

if(CATVERLAY_BACKEND STREQUAL "GLFW_VULKAN")
	list(APPEND IMGUI_SOURCES
				${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
				${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
		)
else() # WIN32_VULKAN
	list(APPEND IMGUI_SOURCES
				${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
				${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
		)
endif()

if(WIN32)
	list(APPEND CATVERLAY_SOURCES
		Resource/app.rc
		src/Platforms/Win32_impl.cpp)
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
	target_compile_definitions(${PROJECT_NAME} PRIVATE CATVERLAY_WIN32)
elseif(UNIX)
	target_compile_definitions(${PROJECT_NAME} PRIVATE CATVERLAY_LINUX)
endif()

if(CATVERLAY_BACKEND STREQUAL "GLFW_VULKAN")
	target_compile_definitions(${PROJECT_NAME} PRIVATE CATVERLAY_BACKEND_VULKAN GLFW_INCLUDE_NONE)
else()
	target_compile_definitions(${PROJECT_NAME} PRIVATE CATVERLAY_BACKEND_VULKAN)
endif()


target_include_directories(${PROJECT_NAME} PRIVATE
								${CMAKE_SOURCE_DIR}
								${THIRD_PARTY_DIR}
								${CMAKE_SOURCE_DIR}/src
								${CMAKE_SOURCE_DIR}/src/Configs
								${CMAKE_SOURCE_DIR}/src/Input
								${CMAKE_SOURCE_DIR}/src/Media
								${CMAKE_SOURCE_DIR}/src/System
								${CMAKE_SOURCE_DIR}/src/Platforms
								${CMAKE_SOURCE_DIR}/src/UI
								${CMAKE_SOURCE_DIR}/Assets

								${imgui_SOURCE_DIR}
								${imgui_SOURCE_DIR}/backends

								${MINIAUDIO_DIR}
								${MINIAUDIO_VORBIS_DIR}
)

if(CATVERLAY_WOOTING)
	set(WOOTING_DIR  ${CMAKE_SOURCE_DIR}/ThirdParty/wooting-sdk)

	add_library(WootingAnalog SHARED IMPORTED)
	set_target_properties(WootingAnalog PROPERTIES
								IMPORTED_LOCATION "${WOOTING_DIR}/release/wooting_analog_sdk_dist.dll"
								IMPORTED_IMPLIB   "${WOOTING_DIR}/release/wooting_analog_sdk_dist.dll"
								INTERFACE_INCLUDE_DIRECTORIES "${WOOTING_DIR}/includes"
)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
		Vorbis::vorbisfile
		Threads::Threads
		${CMAKE_DL_LIBS}
)
if(UNIX)
	target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()

if(WIN32)
	target_link_libraries(${PROJECT_NAME} PRIVATE winmm dwmapi)
endif()

if(CATVERLAY_BACKEND STREQUAL "GLFW_VULKAN")
	target_link_libraries(${PROJECT_NAME} PRIVATE glfw Vulkan::Vulkan)
else()
	target_link_libraries(${PROJECT_NAME} PRIVATE Vulkan::Vulkan)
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

								COMMAND ${CMAKE_COMMAND} -E copy_if_different
								"${WOOTING_DIR}/release/wooting_analog_sdk_dist.dll"
								"$<TARGET_FILE_DIR:${PROJECT_NAME}>"
)

if(MINGW)
	target_link_options(${PROJECT_NAME} PRIVATE
																-static-libgcc
																-static-libstdc++
								)
endif()


# CPACK
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION .)
install(FILES ${WOOTING_DIR}/release/wooting_analog_sdk_dist.dll DESTINATION .)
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
