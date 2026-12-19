add_library(libhtml INTERFACE)
target_sources(libhtml INTERFACE
	${CMAKE_CURRENT_LIST_DIR}/hdmi_defs.c
	${CMAKE_CURRENT_LIST_DIR}/hdmi_defs.h
	${CMAKE_CURRENT_LIST_DIR}/hdmi_hstx.h
	${CMAKE_CURRENT_LIST_DIR}/hdmi_hstx.c
	${CMAKE_CURRENT_LIST_DIR}/hdmi_hstx.S
	${CMAKE_CURRENT_LIST_DIR}/hstx_data_island_queue.c
	${CMAKE_CURRENT_LIST_DIR}/hstx_data_island_queue.h
	${CMAKE_CURRENT_LIST_DIR}/hstx_packet.c
	${CMAKE_CURRENT_LIST_DIR}/hstx_packet.h
)

target_include_directories(libhtml INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(libhtml INTERFACE pico_base_headers)
