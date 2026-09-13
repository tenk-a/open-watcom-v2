@echo off
rem ---------------------------------------------------------------------------
rem  build.bat - build and run every check in this folder
rem
rem    build.bat                 use %WATCOM%
rem    build.bat <watcom-root>   use that installation instead
rem
rem  Every check prints one line: "ok: ..." when the behaviour is right, or a
rem  line starting with BROKEN when it is not.  A few of them are compile-only
rem  or link-only, and then the build failing IS the report.
rem
rem  Object files, executables and compiler output land in .\out\ .
rem ---------------------------------------------------------------------------
setlocal

if "%~1"=="" (set "OWDIR=%WATCOM%") else (set "OWDIR=%~1")
if not defined OWDIR goto nowatcom
if not exist "%OWDIR%\binnt64\wcc386.exe" if not exist "%OWDIR%\binnt\wcc386.exe" goto nowatcom

set "WATCOM=%OWDIR%"
set "PATH=%OWDIR%\binnt64;%OWDIR%\binnt;%PATH%"
set "INCLUDE=%OWDIR%\h;%OWDIR%\h\nt"

set "SRC=%~dp0"
set "OUT=%~dp0out"
if not exist "%OUT%" mkdir "%OUT%"
pushd "%OUT%"

set PASS=0
set FAIL=0

echo ===========================================================================
echo  Open Watcom : %OWDIR%
echo ===========================================================================

call :res 001_wres_unicode_string      "the length of a unicode string resource"
call :one 002_i64_bittest_zero    c    ""            "a zero test on a folded 64-bit AND"
call :one 003_i64_fold_wrap       c    "-ox"         "a folded 64-bit sum that wraps"
call :one 004_subnormal_literal   cpp  ""            "the smallest representable constants"
call :one 005_nan_compare         c    "-fpi"        "comparing against a NaN (x87)"
call :one 006_negative_zero       c    ""            "negative zero as a constant"
call :one 007_zero_compare_fpc    c    "-fpc"        "comparing against zero without an 8087"
call :one 008_fenv_header         c    ""            "the fenv.h header in a plain C compile"
call :one 009_tilde_functional_cast   cpp ""         "~T(0) where T is a type name"
call :one 010_empty_braces        cpp  ""            "the empty braced initializer"
call :two 011_mangle64_targ 011_mangle64_targ_b cpp "" "a 64-bit argument in a linked name"
call :one 012_static_cast_temp    cpp  ""            "the temporary made by static_cast"
call :one 013_forward_const_targ  cpp  ""            "forwarding a non-type parameter"
call :one 014_nontype_targ_width  cpp  ""            "matching on a 64-bit argument"
call :one 015_typename_default_targ   cpp ""         "typename in a default argument"
call :one 016_temp_in_class_scope cpp  ""            "a class temporary inside sizeof"
call :one 017_extern_c_return_type    cpp ""         "an extern C function-pointer return"
call :one 018_dependent_nontype_targ  cpp ""         "a dependent non-type argument"
call :one 019_cv_overload_tiebreak    cpp ""         "overloads differing in cv-qualifiers"
call :one 020_catch_indirect_inline   cpp "-xs"      "catching a class by reference"
call :one 021_operator_lookup_ns  cpp  ""            "an operator in the right namespace"
call :one 022_sizeof_odr_use      cpp  ""            "a construction inside sizeof"
call :one 023_inclass_template_friend cpp ""         "an in-class friend template"
echo.
echo === 024   (a fix inside the compiler's own debug build; nothing to run here)
call :one 025_dtor_state_xs       cpp  "-xs"         "an array of objects under -xs"
call :one 025b_temp_dtor_bound    cpp  "-xst"        "an object built from a temporary"
call :one 026_template_id_scope   cpp  ""            "a template-id followed by ::"
call :one 027_fp_overflow_inf     cpp  ""            "a constant that overflows"
call :one 028_value_init_zero     cpp  ""            "value-initialisation"
call :two 029_comdat_static_init 029_comdat_static_init_b cpp "" "a template static member's initialiser"
call :one 030_placement_delete    cpp  "-xs"            "placement operator delete"
call :one 031_defarg_tiebreak     cpp  ""            "a plain function against a template"
call :one 032_wctob_mbsrtowcs     c    ""            "wctob and mbsrtowcs"
call :one 033_mbrtowc_state       c    ""            "mbrtowc one byte at a time"
call :one 034_lconv_char_max      c    ""            "the C locale's lconv members"
call :one 035_scanf_hex_wide      c    ""            "hexadecimal floats and wide scansets"
call :one 036_printf_negative_zero    c ""           "printing a negative zero"
call :one 037_strtod_endptr       c    ""            "strtod's endptr on failure"
call :one 038_remainder           c    ""            "remainder()"
call :one 039_rint_half_even      c    ""            "rint() in the default mode"
call :one 040_math_errno          c    ""            "errno after a math error"

echo.
echo ===========================================================================
echo  passed %PASS%   failed %FAIL%
echo ===========================================================================
popd
endlocal
exit /b 0

rem ---------------------------------------------------------------------------
:one
setlocal
set "BASE=%~1"
set "EXT=%~2"
set "FLAGS=%~3"
set "DESC=%~4"
if "%EXT%"=="c" (set "CC=wcc386") else (set "CC=wpp386")
echo.
echo === %BASE%   (%DESC%)
%CC% "%SRC%%BASE%.%EXT%" -zq -bt=nt %FLAGS% >"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to compile:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
wlink option quiet system nt file %BASE%.obj name %BASE%.exe >>"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to link:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
"%OUT%\%BASE%.exe"
if errorlevel 1 (
    endlocal & set /a FAIL+=1 & goto :eof
)
endlocal & set /a PASS+=1 & goto :eof

rem ---------------------------------------------------------------------------
:two
setlocal
set "BASE=%~1"
set "BASE2=%~2"
set "EXT=%~3"
set "FLAGS=%~4"
set "DESC=%~5"
if "%EXT%"=="c" (set "CC=wcc386") else (set "CC=wpp386")
echo.
echo === %BASE%   (%DESC%)
%CC% "%SRC%%BASE%.%EXT%" -zq -bt=nt -i="%SRC%." %FLAGS% >"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to compile:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
%CC% "%SRC%%BASE2%.%EXT%" -zq -bt=nt -i="%SRC%." %FLAGS% >>"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to compile the second file:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
wlink option quiet system nt file %BASE%.obj file %BASE2%.obj name %BASE%.exe >>"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to link:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
"%OUT%\%BASE%.exe"
if errorlevel 1 (
    endlocal & set /a FAIL+=1 & goto :eof
)
endlocal & set /a PASS+=1 & goto :eof

rem ---------------------------------------------------------------------------
:res
setlocal
set "BASE=%~1"
set "DESC=%~2"
echo.
echo === %BASE%   (%DESC%)
wrc -q -r -zku8 -bt=nt -i="%SRC%." -fo="%BASE%.res" "%SRC%%BASE%.rc" >"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to compile the resource script:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
wcc386 "%SRC%%BASE%.c" -zq -bt=nt >>"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to compile:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
wlink option quiet system nt file %BASE%.obj name %BASE%.exe option resource=%BASE%.res >>"%BASE%.log" 2>&1
if errorlevel 1 (
    echo   FAILED to link:
    type "%BASE%.log"
    endlocal & set /a FAIL+=1 & goto :eof
)
"%OUT%\%BASE%.exe"
if errorlevel 1 (
    endlocal & set /a FAIL+=1 & goto :eof
)
endlocal & set /a PASS+=1 & goto :eof

rem ---------------------------------------------------------------------------
:nowatcom
echo Set WATCOM to an Open Watcom installation, or pass one on the command line:
echo     build.bat C:\WATCOM
exit /b 1
