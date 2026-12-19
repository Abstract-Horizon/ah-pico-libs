add_library(libconsole INTERFACE)
target_sources(libconsole INTERFACE
	${CMAKE_CURRENT_LIST_DIR}/console.h
	${CMAKE_CURRENT_LIST_DIR}/console.c
	)

target_include_directories(libconsole INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(libconsole INTERFACE pico_base_headers)
