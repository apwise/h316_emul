# Generate version.h.  Run in script mode (cmake -P) at build time, so
# that DATE and GITVERSION are current, as in the autotools build.
#
# Expects: SRC_DIR, OUTPUT, NAME, VERSION, COPYRIGHT

string(TIMESTAMP date "%a %d %b %H:%M:%S %Z %Y")

execute_process(
  COMMAND git describe HEAD
  WORKING_DIRECTORY "${SRC_DIR}"
  OUTPUT_VARIABLE gitversion
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET)

file(WRITE "${OUTPUT}"
  "#define NAME \"${NAME}\"\n"
  "#define VERSION \"${VERSION}\"\n"
  "#define COPYRIGHT \"${COPYRIGHT}\"\n"
  "#define DATE \"${date}\"\n"
  "#define GITVERSION \"${gitversion}\"\n")
