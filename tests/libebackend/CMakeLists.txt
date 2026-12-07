set(extra_deps
	ebackend
)

set(extra_defines)
set(extra_cflags)
set(extra_incdirs)
set(extra_ldflags)

set(TESTS
	e-collection-backend-test
)

foreach(_test ${TESTS})
	set(SOURCES ${_test}.c)

	add_installable_test(${_test}
		SOURCES
		extra_deps
		extra_defines
		extra_cflags
		extra_incdirs
		extra_ldflags
		"session-exclusive"
		"TEST_INSTALLED_SERVICES=1"
	)
endforeach(_test)

add_dependencies(e-collection-backend-test module-google-backend)

set_tests_properties(e-collection-backend-test PROPERTIES
	ENVIRONMENT "EDS_REGISTRY_MODULES=${CMAKE_BINARY_DIR}/src/modules/google-backend;GSETTINGS_SCHEMA_DIR=${CMAKE_BINARY_DIR}/data;EDS_CAMEL_PROVIDER_DIR=${CMAKE_BINARY_DIR}/src/camel/providers/local")
