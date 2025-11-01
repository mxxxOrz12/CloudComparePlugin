
target_sources( ${PROJECT_NAME}
	PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/ActionA.h
		${CMAKE_CURRENT_LIST_DIR}/SlamPlugin.h
		${CMAKE_CURRENT_LIST_DIR}/SlamConfigDialog.h
		${CMAKE_CURRENT_LIST_DIR}/SlamProcessThread.h

)

target_include_directories( ${PROJECT_NAME}
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
)
