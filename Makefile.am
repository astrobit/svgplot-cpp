AUTOMAKE_OPTIONS = foreign subdir-objects
ACLOCAL_AMFLAGS = -I ../m4
AM_CPPFLAGS = -I${srcdir}/include ${xio_CFLAGS} ${xstdlib_CFLAGS}

lib_LTLIBRARIES = libsvgplot-cpp.la
libsvgplot_cpp_la_SOURCES =  \
src/svg_axis.cpp \
src/svg_color.cpp \
src/svg_svgfile.cpp \
src/svg_errorbar.cpp \
src/svg_lineplot.cpp \
src/svg_plot3d.cpp \
src/svg_rectangle.cpp \
src/svg_plot.cpp \
src/svg_stipple.cpp \
src/svg_symbol.cpp \
src/svg_text.cpp \
src/svg_legend.cpp \
src/svg_legend_entry.cpp \
src/svg_text_processing.cpp \
src/svg_color_class.cpp \
src/svg_symbol_type.cpp \
src/svg_stipple_class.cpp
libsvgplot_cpp_la_LDFLAGS = -version-info 1:0:1


bin_PROGRAMS = testsvg
testsvg_SOURCES = src/testsvg.cpp
testsvg_LDADD = libsvgplot-cpp.la ${xio_LIBS} ${xstdlib_LIBS}

include_HEADERS = include/svg_plot.h

# Install the pkg-config file; the directory is set using
# PKG_INSTALLDIR in configure.ac.
pkgconfig_DATA = ${PACKAGE_NAME}-${API_VERSION}.pc

