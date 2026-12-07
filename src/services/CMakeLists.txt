add_subdirectory(evolution-addressbook-factory)
add_subdirectory(evolution-calendar-factory)
add_subdirectory(evolution-source-registry)

if(HAVE_GTK)
	add_subdirectory(evolution-alarm-notify)
endif(HAVE_GTK)
