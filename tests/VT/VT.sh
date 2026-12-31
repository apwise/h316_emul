#! /bin/bash

workspace="$( cd `dirname $0`/../..; pwd )"

. ../scripts/jshutest.inc

jshu_pkgname=h316_emul

INSTALLDIR="${INSTALLATION:-install}"

run_vt()
{
  name=$1
  rm -f logfile.txt ${name}_actual.txt
  res=${jshuERROR}
  ${workspace}/${INSTALLDIR}/bin/h16 -t ${name}.txt |& tee logfile.txt
  if diff logfile.txt ${name}_expected.txt; then
      res=${jshuPASS}
  else
      mv logfile.txt ${name}_actual.txt
      res=${jshuFAIL}
  fi
  rm -f logfile.txt

  return ${res}
}

ab16_cct4_Test()
{
  run_vt ab16_cct4
  return $?
}

o16_11t1_Test()
{
  run_vt o16_11t1
  return $?
}

ab16_cmt5_Test()
{
  run_vt ab16_cmt5
  return $?
}

x16_08t1_Test()
{
  run_vt x16_08t1
  return $?
}

basic_Test()
(
  export PATH="${workspace}/${INSTALLDIR}/bin:$PATH"
  dir=$(mktemp -d) || exit "${jshuERROR}"
  trap 'rm -rf -- "$dir"' EXIT

  # Exercise the installed wrapper and tape with CRLF, a blank line
  # inside the program and no newline after END.
  printf '10 INPUT N\r\n\r\n20 PRINT N*6\r\n30 END' > "$dir/test program.bas"
  printf '7\n' | h16-basic "$dir/test program.bas" > "$dir/output" || exit "${jshuFAIL}"
  grep -Eq '^[[:space:]]*42[[:space:]]*$' "$dir/output" || exit "${jshuFAIL}"
  grep -q '^30 EXIT$' "$dir/output" || exit "${jshuFAIL}"

  # The emulator itself exits successfully even after a BASIC error.
  printf '10 PRINT 1/0\n20 END\n' > "$dir/error.bas"
  if h16-basic "$dir/error.bas" </dev/null > "$dir/output"; then
    exit "${jshuFAIL}"
  fi
  grep -q '^ERROR DZ LINE 10' "$dir/output"
)

##############################################################
# main
##############################################################
# initialize testsuite
jshuInit

# run unit tests in this script
jshuRunTests

# result summary
jshuFinalize

echo Done.
echo
let tot=failed+errors
exit $tot
