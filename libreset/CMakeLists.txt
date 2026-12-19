add_library(libreset INTERFACE)
target_sources(libreset INTERFACE
	${CMAKE_CURRENT_LIST_DIR}/check_bootsel_reset.h
	${CMAKE_CURRENT_LIST_DIR}/check_bootsel_reset.c
	)

target_include_directories(libreset INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(libreset INTERFACE pico_base_headers)
