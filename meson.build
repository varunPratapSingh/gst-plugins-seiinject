project('h264seiinject', 'c', version: '1.0')

gst_dep = dependency('gstreamer-1.0', version: '>=1.18')
gstbase_dep = dependency('gstreamer-base-1.0', version: '>=1.18')

shared_module('gsth264seiinject',
  sources: ['gsth264seiinject.c'],
  include_directories: [],
  dependencies: [gst_dep, gstbase_dep],
  install: true,
  install_dir: join_paths(get_option('libdir'), 'gstreamer-1.0'))

