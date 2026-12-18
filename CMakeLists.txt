cmake_minimum_required(VERSION 3.16)
project(reaviutl LANGUAGES C)

# c standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
	add_compile_definitions(REAVIUTL_X64=1)
else()
	add_compile_definitions(REAVIUTL_X64=0)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)

if(WIN32)
	# core sources shared with 32-bit bridge
	set(REAVIUTL_CORE_SOURCES
		src/plugin_manager.c
		src/profile_cfg.c
		src/plugin_loader.c
		src/plugin_bridge_client.c
		src/builtin_filters.c
		src/color_plugin.c
		src/input_plugin.c
		src/video_export.c
		src/avi_tools.c
		src/aup_project.c
		src/debug_console.c
		src/exfunc.c
		src/editp.c
		src/yc48_convert.c
		src/vfw_input.c
		src/winsnap.c
		src/i18n.c
		src/darken_theme.c
		src/aviutl_dlg.c
		src/aviutl_resources.rc
	)

	# main executable
	add_executable(reaviutl
		src/gui_main.c
		src/preview.c
		src/keycfg.c
		${REAVIUTL_CORE_SOURCES}
	)

	if(CMAKE_SIZEOF_VOID_P EQUAL 8)
		set_target_properties(reaviutl PROPERTIES OUTPUT_NAME "reaviutl64")
	endif()

	# compiler and linker flags
	if(MSVC)
		target_compile_options(reaviutl
			PRIVATE
				/W3
				/O2
				/wd4819
				/wd5105
				/D_CRT_SECURE_NO_WARNINGS
		)

		target_compile_definitions(reaviutl
			PRIVATE
				$<$<CONFIG:Debug>:REAVIUTL_DEBUG_CONSOLE=1>
				$<$<NOT:$<CONFIG:Debug>>:REAVIUTL_DEBUG_CONSOLE=0>
		)

		target_link_options(reaviutl
			PRIVATE
				$<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>
				$<$<NOT:$<CONFIG:Debug>>:/SUBSYSTEM:WINDOWS>
				/ENTRY:WinMainCRTStartup
				$<$<EQUAL:${CMAKE_SIZEOF_VOID_P},4>:/LARGEADDRESSAWARE>
		)
	else()
		target_compile_options(reaviutl
			PRIVATE
				-Wall
				-O2
				-D_CRT_SECURE_NO_WARNINGS
		)
	endif()

	# link with required windows libraries
	target_link_libraries(reaviutl
		PRIVATE
			user32
			gdi32
			comdlg32
			comctl32
			shell32
			ole32
			version
			vfw32
			msacm32
			winmm
	)

	# 32-bit plugin bridge helper (built on x86)
	if(CMAKE_SIZEOF_VOID_P EQUAL 4)
		add_executable(reaviutl_bridge32
			src/bridge32.c
			${REAVIUTL_CORE_SOURCES}
		)

		if(MSVC)
			target_compile_options(reaviutl_bridge32
				PRIVATE
					/W3
					/O2
					/wd4819
					/wd5105
					/D_CRT_SECURE_NO_WARNINGS
			)
			target_link_options(reaviutl_bridge32
				PRIVATE
					/LARGEADDRESSAWARE
			)
		endif()

		target_link_libraries(reaviutl_bridge32
			PRIVATE
				user32
				gdi32
				comdlg32
				comctl32
				shell32
				ole32
				version
				vfw32
				msacm32
				winmm
		)
	endif()
elseif(UNIX AND NOT APPLE)
	find_package(Python3 COMPONENTS Interpreter REQUIRED)

	set(PAWIN32_DIR "" CACHE PATH "Path to pawin32 directory")
	set(REAVIUTL_AUL_FILE "" CACHE FILEPATH "Optional .aul language pack file to bake into Linux resources")

	find_path(PAWIN32_INCLUDE_DIR
		NAMES windows.h
		HINTS
			"${PAWIN32_DIR}/include"
			"${CMAKE_CURRENT_SOURCE_DIR}/../pawin32/include"
			"${CMAKE_CURRENT_SOURCE_DIR}/../linux/pawin32/include"
			"${CMAKE_CURRENT_SOURCE_DIR}/../../linux/pawin32/include"
	)

	find_library(PAWIN32_LIBRARY
		NAMES pawin32
		HINTS
			"${PAWIN32_DIR}/build"
			"${PAWIN32_DIR}"
			"${CMAKE_CURRENT_SOURCE_DIR}/../pawin32/build"
			"${CMAKE_CURRENT_SOURCE_DIR}/../linux/pawin32/build"
			"${CMAKE_CURRENT_SOURCE_DIR}/../../linux/pawin32/build"
	)

	find_file(PAWIN32_RC2C
		NAMES rc2c.py
		HINTS
			"${PAWIN32_DIR}/tools"
			"${CMAKE_CURRENT_SOURCE_DIR}/../pawin32/tools"
			"${CMAKE_CURRENT_SOURCE_DIR}/../linux/pawin32/tools"
			"${CMAKE_CURRENT_SOURCE_DIR}/../../linux/pawin32/tools"
	)

	if(NOT PAWIN32_INCLUDE_DIR OR NOT PAWIN32_LIBRARY OR NOT PAWIN32_RC2C)
		message(FATAL_ERROR "pawin32 not found. Set -DPAWIN32_DIR=/path/to/pawin32.")
	endif()

	set(REAVIUTL_RC_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/aviutl_resources.rc")
	if(REAVIUTL_AUL_FILE)
		find_file(PAWIN32_AUL2RC
			NAMES aul2rc.py
			HINTS
				"${PAWIN32_DIR}/tools"
				"${CMAKE_CURRENT_SOURCE_DIR}/../pawin32/tools"
				"${CMAKE_CURRENT_SOURCE_DIR}/../linux/pawin32/tools"
				"${CMAKE_CURRENT_SOURCE_DIR}/../../linux/pawin32/tools"
		)
		if(NOT PAWIN32_AUL2RC)
			message(FATAL_ERROR "aul2rc.py not found under pawin32/tools.")
		endif()
		set(REAVIUTL_LOC_RC "${CMAKE_CURRENT_BINARY_DIR}/aviutl_localized.rc")
		add_custom_command(
			OUTPUT "${REAVIUTL_LOC_RC}"
			COMMAND "${Python3_EXECUTABLE}" "${PAWIN32_AUL2RC}"
				"${REAVIUTL_AUL_FILE}"
				"${CMAKE_CURRENT_SOURCE_DIR}/src/aviutl_resources.rc"
				"${REAVIUTL_LOC_RC}"
			DEPENDS "${REAVIUTL_AUL_FILE}" "${CMAKE_CURRENT_SOURCE_DIR}/src/aviutl_resources.rc" "${PAWIN32_AUL2RC}"
			COMMENT "Extracting localized resources from ${REAVIUTL_AUL_FILE}"
		)
		set(REAVIUTL_RC_SRC "${REAVIUTL_LOC_RC}")
	endif()

	set(REAVIUTL_RES_C "${CMAKE_CURRENT_BINARY_DIR}/aviutl_res.c")
	add_custom_command(
		OUTPUT "${REAVIUTL_RES_C}"
		COMMAND "${Python3_EXECUTABLE}" "${PAWIN32_RC2C}"
			reaviutl64
			"${REAVIUTL_RC_SRC}"
			"${REAVIUTL_RES_C}"
		DEPENDS "${REAVIUTL_RC_SRC}" "${PAWIN32_RC2C}"
		COMMENT "Compiling AviUtl resources -> aviutl_res.c"
	)

	add_executable(reaviutl
		src/linux/linux_main.c
		src/linux/darken_theme_linux.c
		src/linux/debug_console_linux.c
		src/linux/bridge_stub_linux.c
		"${REAVIUTL_RES_C}"
		src/aup_project.c
		src/aviutl_dlg.c
		src/avi_tools.c
		src/builtin_filters.c
		src/color_plugin.c
		src/editp.c
		src/exfunc.c
		src/gui_main.c
		src/i18n.c
		src/input_plugin.c
		src/keycfg.c
		src/plugin_loader.c
		src/plugin_manager.c
		src/preview.c
		src/profile_cfg.c
		src/vfw_input.c
		src/video_export.c
		src/winsnap.c
		src/yc48_convert.c
	)

	target_include_directories(reaviutl PRIVATE
		"${PAWIN32_INCLUDE_DIR}"
		"${CMAKE_CURRENT_SOURCE_DIR}/include"
		"${CMAKE_CURRENT_SOURCE_DIR}/src"
	)

	target_compile_definitions(reaviutl PRIVATE
		REAVIUTL_X64=1
		_WIN32=1
		_WIN64=1
		_CRT_SECURE_NO_WARNINGS
		$<$<CONFIG:Debug>:REAVIUTL_DEBUG_CONSOLE=1>
		$<$<NOT:$<CONFIG:Debug>>:REAVIUTL_DEBUG_CONSOLE=0>
	)

	target_compile_options(reaviutl PRIVATE
		-O3
		-g
		-fshort-wchar
		-mavx2
		-mfma
		-include windows.h
		-Wno-multichar
		-Wno-unused-parameter
		-Wno-unused-variable
		-Wno-unused-function
		-Wno-sign-compare
		-Wno-pointer-sign
		-Wno-format
		-Wno-pointer-to-int-cast
		-Wno-int-to-pointer-cast
		-Wno-missing-braces
		-Wno-incompatible-pointer-types
		-Wno-discarded-qualifiers
		-Wno-stringop-truncation
		-Wno-stringop-overflow
	)

	target_link_libraries(reaviutl PRIVATE
		"${PAWIN32_LIBRARY}"
		pthread
		dl
		m
	)

	set_target_properties(reaviutl PROPERTIES
		OUTPUT_NAME "reaviutl64"
		ENABLE_EXPORTS ON
		BUILD_RPATH "$ORIGIN"
		INSTALL_RPATH "$ORIGIN"
	)
else()
	message(FATAL_ERROR "Unsupported platform")
endif()

# print build information
message(STATUS "Building reaviutl")
message(STATUS "Pointer size: ${CMAKE_SIZEOF_VOID_P}")
