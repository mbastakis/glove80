if(CONFIG_ZMK_HOST_STATUS)
  target_sources(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/host_status.c)
endif()
