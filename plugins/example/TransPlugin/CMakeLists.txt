option( PLUGIN_TRANS_STANDARD "Install example plugin" OFF )

if ( PLUGIN_TRANS_STANDARD )
	project( TransPlugin )
	 
	AddPlugin( NAME ${PROJECT_NAME} )
		
	add_subdirectory( include )
	add_subdirectory( src )
	
	find_package(Eigen3 REQUIRED)

	target_include_directories(${PROJECT_NAME} PRIVATE ${EIGEN3_INCLUDE_DIRS})
endif()