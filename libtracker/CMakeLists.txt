add_library(libtracker INTERFACE)
target_sources(libtracker INTERFACE
	${CMAKE_CURRENT_LIST_DIR}/tracker.h
	${CMAKE_CURRENT_LIST_DIR}/tracker.c
)

target_include_directories(libtracker INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(libtracker INTERFACE pico_base_headers)
