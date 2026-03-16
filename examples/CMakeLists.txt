build_lib_example(
  NAME dummy-switch-basic
  SOURCE_FILES dummy-switch-basic.cc
  LIBRARIES_TO_LINK
    ${libns3-base}
    ${libcsma}
    ${libnetwork}
)
