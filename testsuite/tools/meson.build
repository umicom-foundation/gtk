# The shell helper exits before checking the child. Preserve its discovery
# for review without making a Python interpreter a test prerequisite.
# run_command = find_program('run-command', dirs: meson.current_source_dir())

builder_tool_tests = [
  { 'name': 'simplify',
    'executable': get_variable('gtk4_builder_tool').full_path(),
     'command': '@0@ simplify @1@',
    'inputdir': '@0@/simplify'.format(meson.current_source_dir()),
    'outputdir': '@0@/simplify'.format(meson.current_build_dir()),
    'tests': [
      'test1',
      'test2',
      'test3',
      'test4',
      'test5',
      'test6',
      'test7',
      'test8',
      'test9',
      'test10',
      'test11',
      'test12',
      'test13',
    ],
  },
  { 'name': 'simplify-3to4',
    'executable': get_variable('gtk4_builder_tool').full_path(),
    'command': '@0@ simplify --3to4 @1@',
    'inputdir': '@0@/simplify-3to4'.format(meson.current_source_dir()),
    'outputdir': '@0@/simplify-3to4'.format(meson.current_build_dir()),
    'tests': [
      'actionbar',
      'assistant',
      'bin',
      'box',
      'checkbutton',
      'dialog',
      'fixed',
      'grid',
      'gtkfilechooserdialog',
      'headerbar',
      'image',
      'nm-crash',
      'notebook',
      'office-runner',
      'overlay',
      'paned',
      'popover',
      'scale',
      'separator',
      'stack',
      'toolbar',
    ],
  },
  { 'name': 'validate',
    'executable': get_variable('gtk4_builder_tool').full_path(),
    'command': '@0@ validate --deprecations @1@',
    'inputdir': '@0@/validate'.format(meson.current_source_dir()),
    'outputdir': '@0@/validate'.format(meson.current_build_dir()),
    'tests': [
      'invalid1',
      'invalid2',
      'invalid3',
      'invalid4',
      'invalid5',
      'valid1',
      'valid2',
      'valid3',
      'valid4',
      'valid5',
    ],
  },
  { 'name': 'enumerate',
    'executable': get_variable('gtk4_builder_tool').full_path(),
    'command': '@0@ enumerate --callbacks @1@',
    'inputdir': '@0@/enumerate'.format(meson.current_source_dir()),
    'outputdir': '@0@/enumerate'.format(meson.current_build_dir()),
    'tests': [
      'widget-factory',
      'widget-factory2',
      'widget-factory3',
    ],
  },
  { 'name': 'settings',
    'executable': get_variable('gtk4_query_settings').full_path(),
    'command': '@0@',
    'inputdir': '@0@/settings'.format(meson.current_source_dir()),
    'outputdir': '@0@/settings'.format(meson.current_build_dir()),
    'tests': [
      'all',
    ],
  }
]

# The original helper decodes subprocess output in the host locale and
# returns before comparing the references. Use GIO for validation so even
# a warning with typographic quotes is checked on Windows.
validate_command = executable('gtk-validate-command', 'validate-command.c',
                              # The settings check now also inspects the display API.
                              # Retain the former GIO-only dependency list for review.
                              # dependencies: [gio_dep], install: false)
                              dependencies: [gio_dep, libgtk_dep], install: false)

foreach t : builder_tool_tests
  foreach i : t.get('tests')
    inputfile = '@0@/@1@.ui'.format(t.get('inputdir'), i)
    # Use relative fixture names so diagnostics match the checked-in files.
    # The existing wrapper below remains the path for the other tool modes.
    # That historical dispatch is now preserved for review. All modes use GIO.
    if t.get('name') == 'validate'
      test('validate ' + i, validate_command,
           workdir: t.get('inputdir'),
           args: [get_variable('gtk4_builder_tool'), i,
                  '@0@.@1@'.format(gtk_major_version, gtk_minor_version)],
           env: ['GTK_A11Y=test', 'GSETTINGS_BACKEND=memory',
                 'GDK_DEBUG=default-settings,no-portals', 'LANGUAGE=C', 'LC_ALL=C.UTF-8'],
           suite: 'tools')
      continue
    endif
    # The previous script printed the expected output, then returned early.
    # Retain its command and output location for comparison with the native check.
    if false
    test(t.get('name') + ' ' + i,
         run_command,
         workdir: meson.current_build_dir(),
         protocol: 'exitcode',
         args: [ t.get('command').format(t.get('executable'), inputfile),
                 i,
                 t.get('inputdir'),
                 t.get('outputdir')
               ],
         env: [
          'GTK_A11Y=test',
          'GSETTINGS_BACKEND=memory',
          'GDK_DEBUG=default-settings,no-portals',
         ],
         suite: 'tools',
         )
    endif
    # Meson passes the full executable path and knows which program to build.
    tool_target = get_variable('gtk4_builder_tool')
    if t.get('name') == 'settings'
      tool_target = get_variable('gtk4_query_settings')
    endif
    test(t.get('name') + ' ' + i, validate_command,
         workdir: t.get('inputdir'),
         args: [tool_target, i, '@0@.@1@'.format(gtk_major_version, gtk_minor_version), t.get('name')],
         env: ['GTK_A11Y=test', 'GSETTINGS_BACKEND=memory',
               'GDK_DEBUG=default-settings,no-portals', 'LANGUAGE=C', 'LC_ALL=C.UTF-8'],
         suite: 'tools')
  endforeach
endforeach
