# Umicom GTK
# File: demos/meson.build
#
# PURPOSE:
#   Share application metadata and build options across the GTK demos.
#
# AUTHOR AND ORGANISATION:
# Sammy Hegab
# Umicom Foundation (Meson compatibility)
#
# LICENCE:
# LGPL-2.1-or-later

# appdata

appdata_config = configuration_data()
appdata_config.set('BUILD_VERSION', meson.project_version())

gmodule_headers_dep = gmodule_dep.partial_dependency(includes: true)

# The root project already requires Meson 1.8. Preserve the earlier guard
# for older branches while applying the same application setting directly.
# demo_kwargs = {}
# if meson.version().version_compare('>= 1.8.0')
#   demo_kwargs += { 'android_exe_type': 'application' }
# endif
demo_kwargs = { 'android_exe_type': 'application' }

subdir('gtk-demo')
subdir('node-editor')
subdir('widget-factory')
subdir('print-editor')
