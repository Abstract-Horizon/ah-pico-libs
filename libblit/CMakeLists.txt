add_library(libblit INTERFACE)
target_sources(libblit INTERFACE
	${CMAKE_CURRENT_LIST_DIR}/blit.h
	${CMAKE_CURRENT_LIST_DIR}/blit.c
	${CMAKE_CURRENT_LIST_DIR}/blit.S
	${CMAKE_CURRENT_LIST_DIR}/font.h
	${CMAKE_CURRENT_LIST_DIR}/font.c
#	${CMAKE_CURRENT_LIST_DIR}/font24_fw.c
	${CMAKE_CURRENT_LIST_DIR}/font24_fw_console.c
#	${CMAKE_CURRENT_LIST_DIR}/font_arial_128.c
	)

target_include_directories(libblit INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(libblit INTERFACE pico_base_headers)
