# Generate include/ptlib_config.h from include/ptlib_config.h.in.
#
# The template uses Autoconf "#undef NAME" lines. tools/configure/configure.cpp
# rewrites those to "#define NAME value", so this generator does the same and
# leaves unknown #undef lines untouched. A trailer defines any enabled macro
# the nested template conditions did not reach.

function(ptlib_define name value)
  set_property(GLOBAL APPEND PROPERTY PTLIB_CONFIG_DEFINE_NAMES "${name}")
  set_property(GLOBAL PROPERTY "PTLIB_CONFIG_DEFINE_VALUE_${name}" "${value}")
endfunction()

function(ptlib_write_config_header input output)
  file(READ "${input}" content)
  get_property(names GLOBAL PROPERTY PTLIB_CONFIG_DEFINE_NAMES)
  if(names)
    list(REMOVE_DUPLICATES names)
  endif()

  foreach(name IN LISTS names)
    get_property(value GLOBAL PROPERTY "PTLIB_CONFIG_DEFINE_VALUE_${name}")
    string(REGEX REPLACE
      "(^|\r?\n)([ \t]*)#undef[ \t]+${name}[ \t]*(\r?\n)"
      "\\1\\2#define ${name} ${value}\\3"
      content "${content}")
  endforeach()

  set(trailer "\n/* Enabled by CMake when nested template conditions skip a #undef. */\n")
  foreach(name IN LISTS names)
    get_property(value GLOBAL PROPERTY "PTLIB_CONFIG_DEFINE_VALUE_${name}")
    string(APPEND trailer "#ifndef ${name}\n#define ${name} ${value}\n#endif\n")
  endforeach()

  string(REGEX REPLACE
    "(\r?\n#endif[ \t]*/\\*[ \t]*_PTLIB_CONFIG_H[ \t]*\\*/[ \t]*\r?\n)"
    "${trailer}\\1"
    content "${content}")

  file(WRITE "${output}" "${content}")
endfunction()

# Print the ptlib_config.h values of the named macros, in columns. A macro
# with a value other than 1 shows it, e.g. P_CXX_STANDARD=20.
function(ptlib_print_config_summary)
  set(width 24)
  set(columns 4)
  set(enabled "")
  set(disabled "")
  foreach(name IN LISTS ARGN)
    get_property(is_set GLOBAL PROPERTY "PTLIB_CONFIG_DEFINE_VALUE_${name}" SET)
    get_property(value GLOBAL PROPERTY "PTLIB_CONFIG_DEFINE_VALUE_${name}")
    if(NOT is_set OR "${value}" STREQUAL "0")
      list(APPEND disabled "${name}")
    elseif("${value}" STREQUAL "1")
      list(APPEND enabled "${name}")
    else()
      list(APPEND enabled "${name}=${value}")
    endif()
  endforeach()

  message(STATUS "")
  message(STATUS "PTLib ${PTLIB_VERSION} configuration summary")
  foreach(group IN ITEMS enabled disabled)
    list(LENGTH ${group} count)
    string(SUBSTRING "${group}" 0 1 first)
    string(TOUPPER "${first}" first)
    string(SUBSTRING "${group}" 1 -1 rest)
    message(STATUS "  ${first}${rest} (${count}):")
    set(line "")
    set(n 0)
    foreach(entry IN LISTS ${group})
      string(LENGTH "${entry}" len)
      math(EXPR pad "${width} - ${len}")
      if(pad LESS 1)
        set(pad 1)
      endif()
      string(REPEAT " " ${pad} spaces)
      string(APPEND line "${entry}${spaces}")
      math(EXPR n "${n} + 1")
      if(n EQUAL columns)
        string(STRIP "${line}" line)
        message(STATUS "    ${line}")
        set(line "")
        set(n 0)
      endif()
    endforeach()
    if(line)
      string(STRIP "${line}" line)
      message(STATUS "    ${line}")
    endif()
  endforeach()
  message(STATUS "")
endfunction()
